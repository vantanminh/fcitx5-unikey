/*
 * SPDX-FileCopyrightText: 2026 Owen
 *
 * SPDX-License-Identifier: GPL-2.0-or-later
 *
 */

#include "unikey-directcommit.h"
#include "unikey-config.h"
#include "unikey-im.h"
#include <algorithm>
#include <cstddef>
#include <cstdint>
#include <cstdlib>
#include <ctime>
#include <fcitx-utils/capabilityflags.h>
#include <fcitx-utils/event.h>
#include <fcitx-utils/key.h>
#include <fcitx-utils/keysym.h>
#include <fcitx-utils/utf8.h>
#include <fcitx/inputcontext.h>
#include <fcitx/inputpanel.h>
#include <fcitx/instance.h>
#include <fcitx/userinterface.h>
#include <string>
#include <string_view>
#include <utility>
#include <xcb/xcb.h>
#include <xcb/xtest.h>

namespace fcitx {

namespace {
constexpr uint64_t CommitCoalesceGapUsec = 3000;
constexpr uint64_t WaitSurroundingTimeoutUsec = 20000;
constexpr uint64_t WaitSurroundingRecentWindowUsec = 50000;
constexpr uint64_t CommitSettleDelayUsec = 15000;
constexpr uint64_t ForwardedDeletePreDelayUsec = 5000;
constexpr uint64_t BrowserCleanupDelayUsec = 20000;
constexpr uint64_t MinimumPostDeleteDelayUsec = 20000;
constexpr uint64_t PerBackspaceDelayUsec = 8000;
constexpr uint64_t ResumeReplayDelayUsec = 15000;
constexpr uint64_t XTestFallbackExtraUsec = 250000;
constexpr uint64_t SelfResetIgnoreWindowUsec = 200000;
constexpr uint64_t FocusOutBounceDelayUsec = 50000;
constexpr size_t MaxVerifySuffixBytes = 64;

bool isModifierKey(KeySym sym) {
    return (sym >= FcitxKey_Shift_L && sym <= FcitxKey_Hyper_R) ||
           sym == FcitxKey_Caps_Lock || sym == FcitxKey_Num_Lock ||
           sym == FcitxKey_Scroll_Lock || sym == FcitxKey_ISO_Level3_Shift ||
           sym == FcitxKey_ISO_Level5_Shift;
}

bool isPlainTextKey(const Key &key) {
    if (key.states().testAny(
            KeyStates{KeyState::Ctrl, KeyState::Alt, KeyState::Super})) {
        return false;
    }
    const auto chr = Key::keySymToUnicode(key.sym());
    return chr >= 0x20 && chr != 0x7f;
}

bool matchesCommittedOrPrefix(std::string_view beforeCursor,
                              std::string_view committed) {
    if (committed.empty()) {
        return true;
    }
    if (beforeCursor.size() >= committed.size() &&
        beforeCursor.ends_with(committed)) {
        return true;
    }
    // A surrounding-text update can lag 1+ keystrokes behind our latest commit,
    // so matching any non-empty UTF-8 prefix of committedStr_ indicates an
    // in-flight update rather than an external cursor jump.
    for (auto it = committed.begin(); it != committed.end();) {
        it = utf8::nextChar(it);
        if (it == committed.end()) {
            break;
        }
        const std::string_view prefix(
            committed.data(), static_cast<size_t>(it - committed.begin()));
        if (beforeCursor.size() >= prefix.size() &&
            beforeCursor.ends_with(prefix)) {
            return true;
        }
    }
    return false;
}

} // namespace

DirectCommit::DirectCommit(UnikeyEngine *engine, InputContext *ic,
                           std::function<void(KeyEvent &)> processKey,
                           std::function<void()> resetState)
    : engine_(engine), ic_(ic), processKey_(std::move(processKey)),
      resetState_(std::move(resetState)) {}

DirectCommit::~DirectCommit() = default;

bool DirectCommit::isWaylandFrontend() const {
    return std::string_view(ic_->frontend()).starts_with("wayland");
}

bool DirectCommit::isWaylandCommitBuffered() const {
    const std::string_view fe(ic_->frontend());
    return fe == "ibus" || fe.starts_with("wayland");
}

bool DirectCommit::isSharedCompositorIC() const {
    const auto &program = ic_->program();
    return program.empty() || program == "gnome-shell";
}

void DirectCommit::clearPreeditIfNeeded() {
    if (modeListOpen_) {
        return;
    }
    auto &panel = ic_->inputPanel();
    if (!panel.clientPreedit().empty() || !panel.preedit().empty()) {
        panel.reset();
        ic_->updatePreedit();
        ic_->updateUserInterface(UserInterfaceComponent::InputPanel);
    }
}

void DirectCommit::commitStringNow(const std::string &str) {
    if (str.empty()) {
        return;
    }
    if (verifySurroundingPending_) {
        if (verifyBadSuffix_.size() + str.size() <= MaxVerifySuffixBytes) {
            verifyGoodSuffix_ += str;
            verifyBadSuffix_ += str;
        } else {
            verifySurroundingPending_ = false;
            verifyGoodSuffix_.clear();
            verifyBadSuffix_.clear();
        }
    }
    lastCommitAt_ = now(CLOCK_MONOTONIC);
    lastEditSurroundingEpoch_ = surroundingEpoch_;
    ic_->commitString(str);
}

void DirectCommit::forwardKeyNow(const Key &key, bool isRelease) {
    // Wayland input-method v2 synthesizes press+release on forwardKey(false),
    // so forwarding an explicit release after a press sends a duplicate
    // release.
    if (isRelease && isWaylandFrontend()) {
        return;
    }
    ic_->forwardKey(key, isRelease);
}

bool DirectCommit::hasQueuedNonTextKeyPress(KeySym sym) const {
    for (const auto &item : queue_) {
        if (!item.isRelease && item.key.sym() == sym &&
            !isPlainTextKey(item.key)) {
            return true;
        }
    }
    return false;
}

void DirectCommit::keyEvent(KeyEvent &keyEvent) {
    if (focusOutTimer_) {
        focusOutTimer_.reset();
    }
    if (waiting_) {
        const auto sym = keyEvent.rawKey().sym();
        if (keyEvent.isRelease()) {
            if (isModifierKey(sym)) {
                // Let modifier releases reach both UnikeyState (to clear
                // lastShiftPressed_) and the client immediately so modifiers
                // are never held down across forwarded BackSpaces.
                processKey_(keyEvent);
                return;
            }
            if (hasQueuedNonTextKeyPress(sym)) {
                queueKey(keyEvent.rawKey(), true, false);
                keyEvent.filterAndAccept();
            }
            return;
        }
        if (isModifierKey(sym)) {
            // Do not swallow physical modifier presses into the text queue;
            // subsequent shifted keys already carry KeyState::Shift on rawKey.
            return;
        }
        queueKey(keyEvent.rawKey(), false, false);
        keyEvent.filterAndAccept();
        return;
    }
    processKey_(keyEvent);
    // The key would go to the client before the pending commit.
    if (waiting_ && !keyEvent.filtered()) {
        queueKey(keyEvent.rawKey(), keyEvent.isRelease(), true);
        keyEvent.filterAndAccept();
    }
}

bool DirectCommit::handleFakeBackspace(const KeyEvent &keyEvent) {
    if (fakeBackspace_ <= 0 || keyEvent.rawKey().sym() != FcitxKey_BackSpace) {
        return false;
    }
    if (keyEvent.isRelease() && --fakeBackspace_ == 0) {
        // Give the client a moment to apply the last BackSpace.
        armTimer(5000);
    }
    return true;
}

void DirectCommit::queueKey(const Key &key, bool isRelease, bool processed) {
    QueuedKey item{key, isRelease, processed};
    if (replaying_) {
        queue_.insert(queue_.begin() + replayInsert_++, item);
    } else {
        queue_.push_back(item);
    }
}

bool DirectCommit::passBackspace(const std::string &text) {
    if (!enabled() || waiting_ || replaying_ ||
        utf8::length(text) + 1 != utf8::length(committedStr_) ||
        committedStr_.compare(0, text.size(), text) != 0) {
        return false;
    }
    committedStr_ = text;
    if (committedStr_.empty()) {
        firstCorrectionInWord_ = true;
    }
    lastCommitAt_ = now(CLOCK_MONOTONIC);
    lastEditSurroundingEpoch_ = surroundingEpoch_;
    verifySurroundingPending_ = false;
    verifyGoodSuffix_.clear();
    verifyBadSuffix_.clear();
    return true;
}

void DirectCommit::commit(const std::string &text) {
    if (waiting_ && !replaying_) {
        // IM switch or mode switch: finish pending correction first.
        finishPendingNow();
    }
    update(text);
    committedStr_.clear();
    firstCorrectionInWord_ = true;
}

void DirectCommit::reset() {
    if (modeListOpen_) {
        closeModeList();
    }
    focusOutTimer_.reset();
    verifyFocusBounceSurrounding_ = false;
    committedStr_.clear();
    firstCorrectionInWord_ = true;
    verifySurroundingPending_ = false;
    verifyGoodSuffix_.clear();
    verifyBadSuffix_.clear();
}

void DirectCommit::syncCommitted(const std::string &text) {
    committedStr_ = text;
    firstCorrectionInWord_ = true;
}

void DirectCommit::noteExternalBackspace() {
    lastCommitAt_ = now(CLOCK_MONOTONIC);
    lastEditSurroundingEpoch_ = surroundingEpoch_;
    verifySurroundingPending_ = false;
    verifyGoodSuffix_.clear();
    verifyBadSuffix_.clear();
}

bool DirectCommit::hasFreshSurroundingText() const {
    return !waiting_ && !replaying_ &&
           ic_->capabilityFlags().test(CapabilityFlag::SurroundingText) &&
           ic_->surroundingText().isValid() &&
           surroundingEpoch_ > lastEditSurroundingEpoch_;
}

void DirectCommit::disarmTimer() {
    if (timer_) {
        timer_->setEnabled(false);
    }
}

void DirectCommit::clearPendingState() {
    waiting_ = false;
    fakeBackspace_ = 0;
    pendingCommit_.clear();
    pendingOldWord_.clear();
    pendingNewWord_.clear();
    pendingDeleteText_.clear();
    pendingDeleteCount_ = 0;
    pendingPhase_ = PendingPhase::None;
    browserCleanup_ = false;
    browserCleanupCommitted_ = false;
    selectionDeletePending_ = false;
    disarmTimer();
}

void DirectCommit::onSurroundingTextUpdated() {
    ++surroundingEpoch_;
    const auto &surrounding = ic_->surroundingText();
    if (!surrounding.isValid()) {
        return;
    }
    hasVerifiedSurroundingText_ = true;

    // Self-verify that a previous deleteSurroundingText actually removed the
    // old text rather than being ignored by a client that advertises
    // SurroundingText without implementing deletion.
    if (verifySurroundingPending_ &&
        surrounding.cursor() == surrounding.anchor()) {
        const auto &text = surrounding.text();
        const auto length = utf8::lengthValidated(text);
        const auto cursor = surrounding.cursor();
        if (length != utf8::INVALID_LENGTH && cursor <= length) {
            const auto cursorBytes =
                utf8::ncharByteLength(text.begin(), cursor);
            if (cursorBytes >= 0) {
                const std::string_view beforeCursor(
                    text.data(), static_cast<size_t>(cursorBytes));
                if (!verifyBadSuffix_.empty() &&
                    beforeCursor.size() >= verifyBadSuffix_.size() &&
                    beforeCursor.ends_with(verifyBadSuffix_)) {
                    surroundingDeleteUnsupported_ = true;
                    verifySurroundingPending_ = false;
                    verifyGoodSuffix_.clear();
                    verifyBadSuffix_.clear();
                } else if (!verifyGoodSuffix_.empty() &&
                           beforeCursor.size() >= verifyGoodSuffix_.size() &&
                           beforeCursor.ends_with(verifyGoodSuffix_)) {
                    verifySurroundingPending_ = false;
                    verifyGoodSuffix_.clear();
                    verifyBadSuffix_.clear();
                }
            }
        }
    }

    // Complete immediately if we were waiting for fresh surrounding text after
    // a fast keystroke.
    if (waiting_ && pendingPhase_ == PendingPhase::WaitSurrounding &&
        !replaying_ && !surroundingDeleteUnsupported_ &&
        canUseSurroundingDelete(pendingOldWord_, pendingDeleteText_,
                                /*requireFresh=*/true)) {
        const auto pace = commitPacingRemaining();
        if (pace > 0) {
            armTimer(pace);
            return;
        }
        const std::string oldWord = pendingOldWord_;
        const std::string deletedText = pendingDeleteText_;
        const size_t toDelete = pendingDeleteCount_;
        flushWithLeadingDelete(oldWord, deletedText, toDelete);
        return;
    }

    // After surviving a FocusOut -> FocusIn bounce on a shared compositor IC
    // (GNOME Shell), verify that the newly focused text field actually still
    // matches our active word; if the user switched windows, reset now.
    if (verifyFocusBounceSurrounding_) {
        verifyFocusBounceSurrounding_ = false;
        if (!waiting_ && !replaying_ && !committedStr_.empty()) {
            const auto &text = surrounding.text();
            const auto length = utf8::lengthValidated(text);
            const auto cursor = surrounding.cursor();
            if (length != utf8::INVALID_LENGTH && cursor <= length) {
                const auto cursorBytes =
                    utf8::ncharByteLength(text.begin(), cursor);
                if (cursorBytes >= 0) {
                    const std::string_view beforeCursor(
                        text.data(), static_cast<size_t>(cursorBytes));
                    const bool matches =
                        surrounding.cursor() == surrounding.anchor() &&
                        matchesCommittedOrPrefix(beforeCursor, committedStr_);
                    if (!matches && resetState_) {
                        resetState_();
                        return;
                    }
                }
            }
        }
    }

    // In direct-commit mode there is no active preedit, so Wayland clients
    // like Chromium may move the caret on mouse click by updating surrounding
    // text without sending Reset. If the text before the cursor no longer
    // matches our current word well after our last edit, reset the word state.
    if (!waiting_ && !replaying_ && !committedStr_.empty() &&
        lastCommitAt_ != 0 &&
        now(CLOCK_MONOTONIC) - lastCommitAt_ > SelfResetIgnoreWindowUsec) {
        const auto &text = surrounding.text();
        const auto length = utf8::lengthValidated(text);
        const auto cursor = surrounding.cursor();
        if (length != utf8::INVALID_LENGTH && cursor <= length) {
            const auto cursorBytes =
                utf8::ncharByteLength(text.begin(), cursor);
            if (cursorBytes >= 0) {
                const std::string_view beforeCursor(
                    text.data(), static_cast<size_t>(cursorBytes));
                const bool matches =
                    surrounding.cursor() == surrounding.anchor() &&
                    beforeCursor.size() >= committedStr_.size() &&
                    beforeCursor.ends_with(committedStr_);
                if (!matches && resetState_) {
                    resetState_();
                }
            }
        }
    }
}

bool DirectCommit::handleClientReset() {
    const bool hadFreshSurrounding =
        surroundingEpoch_ > lastEditSurroundingEpoch_;
    // GNOME Shell's InputMethod.vfunc_reset() clears its cached
    // _surroundingText until the next SetSurroundingText arrives. Mark
    // surrounding text stale so we never call deleteSurroundingText while
    // GNOME Shell would silently drop it.
    if (ic_->capabilityFlags().test(CapabilityFlag::SurroundingText)) {
        lastEditSurroundingEpoch_ = surroundingEpoch_;
    }

    if (waiting_) {
        // Browsers and rich web editors frequently emit Reset in response to
        // our own commit/delete events. Let the active correction finish in
        // proper order instead of dropping it or rushing BackSpace+commit.
        return false;
    }
    if (committedStr_.empty()) {
        return true;
    }
    const auto nowUs = now(CLOCK_MONOTONIC);
    if (lastCommitAt_ == 0 || nowUs < lastCommitAt_ ||
        nowUs - lastCommitAt_ > SelfResetIgnoreWindowUsec) {
        return true;
    }
    // Only trust surrounding text to prove an external cursor move if a fresh
    // update had already arrived after our last edit AND does not merely match
    // an in-flight prefix from an earlier keystroke.
    if (hadFreshSurrounding) {
        const auto &surrounding = ic_->surroundingText();
        if (surrounding.isValid()) {
            const auto &text = surrounding.text();
            const auto length = utf8::lengthValidated(text);
            const auto cursor = surrounding.cursor();
            if (length != utf8::INVALID_LENGTH && cursor <= length) {
                const auto cursorBytes =
                    utf8::ncharByteLength(text.begin(), cursor);
                if (cursorBytes >= 0) {
                    const std::string_view beforeCursor(
                        text.data(), static_cast<size_t>(cursorBytes));
                    const bool matchesCommitted =
                        surrounding.cursor() == surrounding.anchor() &&
                        matchesCommittedOrPrefix(beforeCursor, committedStr_);
                    if (!matchesCommitted) {
                        return true;
                    }
                }
            }
        }
    }
    return false;
}

bool DirectCommit::handleFocusOut() {
    if (waiting_) {
        // Chromium GTK and Electron/Ozone-Wayland Reset() synchronously fire
        // focus_out() followed by focus_in(). Defer aborting until the timer
        // fires so a focus bounce lets the correction finish cleanly while a
        // real window switch aborts safely.
        pendingResetOnFocusOut_ = true;
        return false;
    }
    pendingResetOnFocusOut_ = false;
    const auto nowUs = now(CLOCK_MONOTONIC);
    if (!committedStr_.empty() && lastCommitAt_ != 0 &&
        nowUs >= lastCommitAt_ &&
        nowUs - lastCommitAt_ <= SelfResetIgnoreWindowUsec) {
        // Even when no correction is pending, Electron / Chromium rich editors
        // frequently trigger Reset() -> FocusOut -> FocusIn after a normal
        // character commit. Defer resetting briefly so a focus bounce keeps
        // mid-word Vietnamese composition intact while a real focus loss resets
        // cleanly.
        focusOutTimer_.reset();
        focusOutTimer_ = engine_->instance()->eventLoop().addTimeEvent(
            CLOCK_MONOTONIC, nowUs + FocusOutBounceDelayUsec, 0,
            [this](EventSourceTime *, uint64_t) {
                focusOutTimer_.reset();
                if (!ic_->hasFocus()) {
                    if (isSharedCompositorIC()) {
                        surroundingDeleteUnsupported_ = false;
                        hasVerifiedSurroundingText_ = false;
                    }
                    if (resetState_) {
                        resetState_();
                    }
                }
                return false;
            });
        return false;
    }
    focusOutTimer_.reset();
    if (isSharedCompositorIC()) {
        // GNOME Shell reuses one IBus InputContext across all windows, so
        // per-app surrounding capabilities must be re-probed on window switch.
        surroundingDeleteUnsupported_ = false;
        hasVerifiedSurroundingText_ = false;
    }
    return true;
}

void DirectCommit::handleFocusIn() {
    pendingResetOnFocusOut_ = false;
    if (focusOutTimer_) {
        focusOutTimer_.reset();
        if (ic_->capabilityFlags().test(CapabilityFlag::SurroundingText)) {
            lastEditSurroundingEpoch_ = surroundingEpoch_;
            if (isSharedCompositorIC()) {
                verifyFocusBounceSurrounding_ = true;
            }
        }
    }
}

void DirectCommit::cancelPending() {
    pendingResetOnFocusOut_ = false;
    focusOutTimer_.reset();
    verifyFocusBounceSurrounding_ = false;
    // Drain any pending correction completely so state->reset() never runs
    // while a timer or queued correction is still armed.
    for (int guard = 0; waiting_ && guard < 32; ++guard) {
        finishPendingNow();
    }
    clearPendingState();
    queue_.clear();
}

void DirectCommit::update(const std::string &text) {
    clearPreeditIfNeeded();

    const std::string oldCommitted = committedStr_;
    // Find the common prefix of committed and new text in whole utf8 chars.
    auto oldEnd = oldCommitted.end();
    auto newIter = text.begin();
    auto oldIter = oldCommitted.begin();
    while (oldIter != oldEnd && newIter != text.end()) {
        auto oldNext = utf8::nextChar(oldIter);
        auto newNext = utf8::nextChar(newIter);
        if (std::string_view(&*oldIter, oldNext - oldIter) !=
            std::string_view(&*newIter, newNext - newIter)) {
            break;
        }
        oldIter = oldNext;
        newIter = newNext;
    }
    size_t toDelete = utf8::length(oldIter, oldEnd);
    std::string deletedText(oldIter, oldEnd);
    std::string toCommit(newIter, text.end());
    committedStr_ = text;
    std::string clientOldWord = oldCommitted;

    // While replaying queued keys, coalesce consecutive appends and apply
    // deletions directly to the uncommitted replayBatch_ (and any not-yet-sent
    // leading surrounding delete) in memory. This guarantees at most one
    // commitString() per event-loop tick (avoiding Wayland text-input-v3 /
    // Mutter overwrites) and eliminates extra BackSpace round-trips.
    if (replayBatchActive_) {
        if (toDelete == 0) {
            replayBatch_ += toCommit;
            return;
        }
        if (replayBatch_.size() >= deletedText.size() &&
            replayBatch_.compare(replayBatch_.size() - deletedText.size(),
                                 deletedText.size(), deletedText) == 0) {
            replayBatch_.erase(replayBatch_.size() - deletedText.size());
            replayBatch_ += toCommit;
            return;
        }
        if (deletedText.size() >= replayBatch_.size() &&
            (replayBatch_.empty() ||
             deletedText.compare(deletedText.size() - replayBatch_.size(),
                                 replayBatch_.size(), replayBatch_) == 0)) {
            const size_t strippedBytes = replayBatch_.size();
            deletedText.erase(deletedText.size() - strippedBytes);
            if (strippedBytes > 0 && clientOldWord.size() >= strippedBytes &&
                clientOldWord.compare(clientOldWord.size() - strippedBytes,
                                      strippedBytes, replayBatch_) == 0) {
                clientOldWord.erase(clientOldWord.size() - strippedBytes);
            }
            toDelete = utf8::length(deletedText);
            replayBatch_.clear();
            if (replayLeadingDeleteCount_ > 0 &&
                replayLeadingDeleteKeptPrefix_.size() >= deletedText.size() &&
                replayLeadingDeleteKeptPrefix_.compare(
                    replayLeadingDeleteKeptPrefix_.size() - deletedText.size(),
                    deletedText.size(), deletedText) == 0) {
                replayLeadingDeleteKeptPrefix_.erase(
                    replayLeadingDeleteKeptPrefix_.size() - deletedText.size());
                replayLeadingDeleteCount_ += toDelete;
                replayBatch_ = std::move(toCommit);
                return;
            }
        } else {
            emitReplayBatch(/*allowVerify=*/false);
        }
    }

    if (toDelete == 0) {
        if (waiting_) {
            pendingCommit_ += toCommit;
            return;
        }
        if (!toCommit.empty()) {
            if (commitPacingRemaining() > 0) {
                startCommitPacing(std::move(toCommit));
            } else {
                commitStringNow(toCommit);
            }
        }
        return;
    }

    if (waiting_) {
        // Should not happen during normal typing since keys are queued while
        // waiting.
        finishPendingNow();
    }

    auto mode = inputMode();
    if (mode == InputMode::ForwardAsCommit) {
        // Terminals turn "\b" into ^H which the shell treats as BackSpace.
        std::string out = std::string(toDelete, '\b') + toCommit;
        if (replayBatchActive_) {
            replayBatch_ += out;
            return;
        }
        if (commitPacingRemaining() > 0) {
            startCommitPacing(std::move(out));
        } else {
            commitStringNow(out);
        }
        return;
    }

    if (mode == InputMode::SurroundingText && !surroundingDeleteUnsupported_ &&
        ic_->capabilityFlags().test(CapabilityFlag::SurroundingText)) {
        if (!replayCommitted_ &&
            canUseSurroundingDelete(clientOldWord, deletedText,
                                    /*requireFresh=*/true)) {
            if (replayBatchActive_) {
                replayLeadingDeleteOldWord_ = clientOldWord;
                replayLeadingDeleteKeptPrefix_ =
                    clientOldWord.size() >= deletedText.size()
                        ? clientOldWord.substr(0, clientOldWord.size() -
                                                      deletedText.size())
                        : std::string();
                replayLeadingDeleteCount_ = toDelete;
                replayBatch_ = std::move(toCommit);
                return;
            }
            const auto pace = commitPacingRemaining();
            if (pace > 0) {
                pendingMode_ = InputMode::SurroundingText;
                pendingOldWord_ = clientOldWord;
                pendingNewWord_ = text;
                pendingDeleteCount_ = toDelete;
                pendingDeleteText_ = std::move(deletedText);
                pendingCommit_ = std::move(toCommit);
                browserCleanup_ = false;
                browserCleanupCommitted_ = false;
                selectionDeletePending_ = false;
                waiting_ = true;
                pendingPhase_ = PendingPhase::WaitSurrounding;
                armTimer(pace);
                return;
            }
            applySurroundingReplacement(clientOldWord, text, toDelete,
                                        toCommit);
            return;
        }
        // If this client reports valid surrounding text and is just a few ms
        // behind our previous commit (e.g. rapid double-tap "dd" or burst
        // typing where an older character's surrounding update arrived first),
        // wait briefly for InputContextSurroundingTextUpdated so we can still
        // do an atomic surrounding replacement instead of BackSpace.
        const auto nowUs = now(CLOCK_MONOTONIC);
        const bool recentEdit =
            lastCommitAt_ != 0 && nowUs >= lastCommitAt_ &&
            nowUs - lastCommitAt_ <= WaitSurroundingRecentWindowUsec;
        if (hasVerifiedSurroundingText_ &&
            (surroundingEpoch_ == lastEditSurroundingEpoch_ || recentEdit) &&
            (!ic_->surroundingText().isValid() ||
             ic_->surroundingText().cursor() ==
                 ic_->surroundingText().anchor())) {
            pendingMode_ = InputMode::SurroundingText;
            pendingOldWord_ = clientOldWord;
            pendingNewWord_ = text;
            pendingDeleteCount_ = toDelete;
            pendingDeleteText_ = std::move(deletedText);
            pendingCommit_ = std::move(toCommit);
            browserCleanup_ = false;
            browserCleanupCommitted_ = false;
            selectionDeletePending_ = false;
            waiting_ = true;
            pendingPhase_ = PendingPhase::WaitSurrounding;
            armTimer(WaitSurroundingTimeoutUsec);
            return;
        }
        // Client doesn't provide matching surrounding text (e.g. Chrome GTK)
        // or currently has an active selection (e.g. URL autocomplete).
        mode = InputMode::ForwardKeyEventI;
    }

    startDelayedCorrection(mode, clientOldWord, text, toDelete,
                           std::move(deletedText), std::move(toCommit));
}

void DirectCommit::forwardBackspace(size_t n) {
    // Clients drop forwarded keys without a keycode, so pass the xkb keycode
    // of BackSpace (evdev 14 + 8).
    const Key backspace(FcitxKey_BackSpace, KeyStates(), 22);
    const bool wayland = isWaylandFrontend();
    for (size_t i = 0; i < n; i++) {
        ic_->forwardKey(backspace, false);
        if (!wayland) {
            ic_->forwardKey(backspace, true);
        }
    }
}

void DirectCommit::forwardShiftLeft(size_t n) {
    // Select the old text, the following commit replaces the selection.
    const Key left(FcitxKey_Left, KeyState::Shift, 113);
    const bool wayland = isWaylandFrontend();
    if (!wayland) {
        ic_->forwardKey(Key(FcitxKey_Shift_L, KeyStates(), 50), false);
    }
    for (size_t i = 0; i < n; i++) {
        ic_->forwardKey(left, false);
        if (!wayland) {
            ic_->forwardKey(left, true);
        }
    }
    if (!wayland) {
        ic_->forwardKey(Key(FcitxKey_Shift_L, KeyState::Shift, 50), true);
    }
}

bool DirectCommit::canUseSurroundingDelete(
    std::string_view expectedBeforeCursor, std::string_view deletedText,
    bool requireFresh) const {
    if (surroundingDeleteUnsupported_ ||
        !ic_->capabilityFlags().test(CapabilityFlag::SurroundingText) ||
        deletedText.empty()) {
        return false;
    }
    if (requireFresh && surroundingEpoch_ <= lastEditSurroundingEpoch_) {
        return false;
    }

    const auto &surrounding = ic_->surroundingText();
    if (!surrounding.isValid()) {
        return false;
    }
    // Avoid surrounding deletion when there is an active selection (such as
    // URL bar inline autocomplete), because selection offset semantics vary.
    if (surrounding.cursor() != surrounding.anchor()) {
        return false;
    }
    const auto &text = surrounding.text();
    const auto length = utf8::lengthValidated(text);
    const auto cursor = surrounding.cursor();
    if (length == utf8::INVALID_LENGTH || cursor > length) {
        return false;
    }
    const auto cursorBytes = utf8::ncharByteLength(text.begin(), cursor);
    if (cursorBytes < 0) {
        return false;
    }
    const std::string_view beforeCursor(text.data(),
                                        static_cast<size_t>(cursorBytes));
    if (!expectedBeforeCursor.empty() &&
        beforeCursor.size() >= expectedBeforeCursor.size()) {
        return beforeCursor.ends_with(expectedBeforeCursor);
    }
    return beforeCursor.size() >= deletedText.size() &&
           beforeCursor.ends_with(deletedText);
}

bool DirectCommit::shouldUseBrowserCleanup(InputMode mode) const {
    if (mode != InputMode::ForwardKeyEventI &&
        mode != InputMode::XTestFakeKeyEvent) {
        return false;
    }
    const auto &surrounding = ic_->surroundingText();
    if (surrounding.isValid()) {
        if (surrounding.cursor() != surrounding.anchor()) {
            // Active mid-word selection (e.g. URL/search inline autocomplete)
            // must be collapsed before BackSpace deletes our typed text.
            return true;
        }
        // Valid surrounding text confirms there is no active selection, so no
        // inline autocomplete cleanup is needed.
        if (!ic_->capabilityFlags().test(CapabilityFlag::Url)) {
            return false;
        }
    }
    if (ic_->capabilityFlags().test(CapabilityFlag::Url)) {
        return true;
    }
    if (!browserContext()) {
        return false;
    }
    // In browsers without surrounding text (e.g. Chrome GTK/XWayland), clear
    // potential Omnibox inline autocomplete once per word, like ibus-bamboo.
    return firstCorrectionInWord_;
}

void DirectCommit::applySurroundingReplacement(const std::string &oldWord,
                                               const std::string &newWord,
                                               size_t toDelete,
                                               const std::string &toCommit) {
    if (!toCommit.empty() &&
        oldWord.size() + toCommit.size() <= MaxVerifySuffixBytes) {
        verifyGoodSuffix_ = newWord;
        verifyBadSuffix_ = oldWord + toCommit;
        verifySurroundingPending_ = (verifyBadSuffix_ != verifyGoodSuffix_);
    } else {
        verifySurroundingPending_ = false;
        verifyGoodSuffix_.clear();
        verifyBadSuffix_.clear();
    }
    // Emit deleteSurroundingText and commitString back-to-back synchronously.
    // On Wayland text-input-v3 (including GNOME Shell / Mutter) and GTK, both
    // are applied atomically in order with zero delay and zero key race.
    lastCommitAt_ = now(CLOCK_MONOTONIC);
    lastEditSurroundingEpoch_ = surroundingEpoch_;
    ic_->deleteSurroundingText(-static_cast<int>(toDelete), toDelete);
    if (!toCommit.empty()) {
        ic_->commitString(toCommit);
    }
}

void DirectCommit::startCommitPacing(std::string toCommit) {
    pendingCommit_ = std::move(toCommit);
    pendingOldWord_.clear();
    pendingNewWord_.clear();
    pendingDeleteText_.clear();
    pendingDeleteCount_ = 0;
    browserCleanup_ = false;
    browserCleanupCommitted_ = false;
    selectionDeletePending_ = false;
    waiting_ = true;
    pendingPhase_ = PendingPhase::PaceCommit;
    armTimer(commitPacingRemaining());
}

void DirectCommit::startDelayedCorrection(
    InputMode mode, const std::string &oldWord, const std::string &newWord,
    size_t toDelete, std::string deletedText, std::string toCommit) {
    pendingMode_ = mode;
    pendingOldWord_ = oldWord;
    pendingNewWord_ = newWord;
    pendingDeleteCount_ = toDelete;
    pendingDeleteText_ = std::move(deletedText);
    pendingCommit_ = std::move(toCommit);
    browserCleanup_ = shouldUseBrowserCleanup(mode);
    browserCleanupCommitted_ = false;
    selectionDeletePending_ = false;
    waiting_ = true;

    if (browserCleanup_) {
        firstCorrectionInWord_ = false;
        const auto settle = commitSettleRemaining();
        if (settle == 0) {
            commitStringNow(" ");
            browserCleanupCommitted_ = true;
            pendingPhase_ = PendingPhase::Delete;
            armTimer(BrowserCleanupDelayUsec);
        } else {
            pendingPhase_ = PendingPhase::BrowserCleanup;
            armTimer(settle);
        }
        return;
    }

    pendingPhase_ = PendingPhase::Delete;
    armTimer(preDeleteDelay());
}

uint64_t DirectCommit::commitPacingRemaining() const {
    if (!isWaylandCommitBuffered() || lastCommitAt_ == 0) {
        return 0;
    }
    const auto nowUs = now(CLOCK_MONOTONIC);
    if (nowUs <= lastCommitAt_) {
        return CommitCoalesceGapUsec;
    }
    const auto elapsed = nowUs - lastCommitAt_;
    return elapsed < CommitCoalesceGapUsec ? CommitCoalesceGapUsec - elapsed
                                           : 0;
}

uint64_t DirectCommit::commitSettleRemaining() const {
    if (lastCommitAt_ == 0) {
        return 0;
    }
    const auto nowUs = now(CLOCK_MONOTONIC);
    if (nowUs <= lastCommitAt_) {
        return CommitSettleDelayUsec;
    }
    const auto elapsed = nowUs - lastCommitAt_;
    return elapsed < CommitSettleDelayUsec ? CommitSettleDelayUsec - elapsed
                                           : 0;
}

uint64_t DirectCommit::preDeleteDelay() const {
    return std::max(ForwardedDeletePreDelayUsec, commitSettleRemaining());
}

uint64_t DirectCommit::postDeleteDelay(size_t n) const {
    const uint64_t configured =
        static_cast<uint64_t>(*engine_->config().directCommitDelay) * 1000ULL;
    const uint64_t base = std::max(configured, MinimumPostDeleteDelayUsec);
    return base + n * PerBackspaceDelayUsec;
}

size_t DirectCommit::performPendingDelete() {
    const size_t baseCount = pendingDeleteCount_;
    if (baseCount == 0) {
        return 0;
    }
    pendingDeleteCount_ = 0;

    const size_t count = baseCount + (browserCleanupCommitted_ ? 1 : 0);
    const auto mode = pendingMode_;

    if (mode == InputMode::ForwardKeyEventII) {
        forwardShiftLeft(baseCount);
        if (pendingCommit_.empty()) {
            // Shift+Left only selects the old text. Without replacement text
            // it still needs one BackSpace to remove the selection.
            forwardBackspace(1);
            selectionDeletePending_ = false;
        } else {
            selectionDeletePending_ = true;
        }
        return baseCount;
    }
    if (mode == InputMode::XTestFakeKeyEvent &&
        engine_->sendFakeBackspace(static_cast<int>(count))) {
        fakeBackspace_ = static_cast<int>(count);
        return count;
    }
    forwardBackspace(count);
    return count;
}

void DirectCommit::finishPendingNow() {
    if (!waiting_ || replaying_) {
        return;
    }
    if (pendingPhase_ == PendingPhase::WaitSurrounding) {
        if (canUseSurroundingDelete(pendingOldWord_, pendingDeleteText_,
                                    /*requireFresh=*/false)) {
            const std::string oldWord = pendingOldWord_;
            const std::string deletedText = pendingDeleteText_;
            const size_t toDelete = pendingDeleteCount_;
            flushWithLeadingDelete(oldWord, deletedText, toDelete);
            return;
        }
        pendingMode_ = InputMode::ForwardKeyEventI;
        performPendingDelete();
    } else if (pendingPhase_ == PendingPhase::BrowserCleanup) {
        // Avoid committing a space and immediately forwarding BackSpace +
        // replacement with 0ms delay. Just delete the outdated text directly.
        browserCleanupCommitted_ = false;
        performPendingDelete();
    } else if (pendingPhase_ == PendingPhase::Delete) {
        performPendingDelete();
    }
    pendingPhase_ = PendingPhase::Commit;
    flush();
}

void DirectCommit::continuePending() {
    if (!waiting_) {
        return;
    }
    if (pendingResetOnFocusOut_ && !ic_->hasFocus()) {
        clearPendingState();
        queue_.clear();
        pendingResetOnFocusOut_ = false;
        if (isSharedCompositorIC()) {
            surroundingDeleteUnsupported_ = false;
            hasVerifiedSurroundingText_ = false;
        }
        if (resetState_) {
            resetState_();
        }
        return;
    }
    pendingResetOnFocusOut_ = false;

    if (pendingPhase_ == PendingPhase::WaitSurrounding) {
        if (canUseSurroundingDelete(pendingOldWord_, pendingDeleteText_,
                                    /*requireFresh=*/true)) {
            const std::string oldWord = pendingOldWord_;
            const std::string deletedText = pendingDeleteText_;
            const size_t toDelete = pendingDeleteCount_;
            flushWithLeadingDelete(oldWord, deletedText, toDelete);
            return;
        }
        // Surrounding text did not catch up in time (or has an active
        // selection): fall back to ForwardKeyEventI.
        pendingMode_ = InputMode::ForwardKeyEventI;
        browserCleanup_ = shouldUseBrowserCleanup(pendingMode_);
        browserCleanupCommitted_ = false;
        if (browserCleanup_) {
            firstCorrectionInWord_ = false;
            commitStringNow(" ");
            browserCleanupCommitted_ = true;
            pendingPhase_ = PendingPhase::Delete;
            armTimer(BrowserCleanupDelayUsec);
            return;
        }
        const auto deleted = performPendingDelete();
        pendingPhase_ = PendingPhase::Commit;
        armTimer(fakeBackspace_ > 0
                     ? postDeleteDelay(deleted) + XTestFallbackExtraUsec
                     : postDeleteDelay(deleted));
        return;
    }
    if (pendingPhase_ == PendingPhase::BrowserCleanup) {
        commitStringNow(" ");
        browserCleanupCommitted_ = true;
        pendingPhase_ = PendingPhase::Delete;
        armTimer(BrowserCleanupDelayUsec);
        return;
    }
    if (pendingPhase_ == PendingPhase::Delete) {
        const auto deleted = performPendingDelete();
        pendingPhase_ = PendingPhase::Commit;
        armTimer(fakeBackspace_ > 0
                     ? postDeleteDelay(deleted) + XTestFallbackExtraUsec
                     : postDeleteDelay(deleted));
        return;
    }
    flush();
}

void DirectCommit::armTimer(uint64_t usec) {
    // Create a fresh source for every phase. Besides being simpler, this is
    // safe because fcitx event sources may be destroyed from their callback.
    timer_.reset();
    timer_ = engine_->instance()->eventLoop().addTimeEvent(
        CLOCK_MONOTONIC, now(CLOCK_MONOTONIC) + usec, 0,
        [this](EventSourceTime *, uint64_t) {
            continuePending();
            return true;
        });
}

bool DirectCommit::emitReplayBatch(bool allowVerify) {
    if (replayLeadingDeleteCount_ == 0 && replayBatch_.empty()) {
        return false;
    }
    const size_t deleteCount = replayLeadingDeleteCount_;
    const bool didDelete = deleteCount > 0;
    std::string oldWord = std::move(replayLeadingDeleteOldWord_);
    std::string keptPrefix = std::move(replayLeadingDeleteKeptPrefix_);
    std::string batch = std::move(replayBatch_);
    replayLeadingDeleteCount_ = 0;
    replayLeadingDeleteOldWord_.clear();
    replayLeadingDeleteKeptPrefix_.clear();
    replayBatch_.clear();
    replayCommitted_ = true;

    if (didDelete) {
        if (allowVerify && !batch.empty() &&
            oldWord.size() + batch.size() <= MaxVerifySuffixBytes) {
            verifyGoodSuffix_ = keptPrefix + batch;
            verifyBadSuffix_ = oldWord + batch;
            verifySurroundingPending_ = (verifyBadSuffix_ != verifyGoodSuffix_);
        } else {
            verifySurroundingPending_ = false;
            verifyGoodSuffix_.clear();
            verifyBadSuffix_.clear();
        }
        lastCommitAt_ = now(CLOCK_MONOTONIC);
        lastEditSurroundingEpoch_ = surroundingEpoch_;
        ic_->deleteSurroundingText(-static_cast<int>(deleteCount), deleteCount);
        if (!batch.empty()) {
            ic_->commitString(batch);
        }
    } else if (!batch.empty()) {
        commitStringNow(batch);
    }
    return true;
}

void DirectCommit::replayPending(size_t leadingDelete, std::string oldWord,
                                 std::string keptPrefix) {
    if (!waiting_ || replaying_) {
        return;
    }
    const bool hadSelectionDelete = selectionDeletePending_;
    std::string replacement = std::move(pendingCommit_);
    clearPendingState();

    replayLeadingDeleteCount_ = leadingDelete;
    replayLeadingDeleteOldWord_ = std::move(oldWord);
    replayLeadingDeleteKeptPrefix_ = std::move(keptPrefix);
    replayBatch_ = std::move(replacement);
    replayCommitted_ = false;
    replaying_ = true;
    replayBatchActive_ = true;
    bool committedSomething = false;
    while (!waiting_ && !queue_.empty()) {
        auto item = queue_.front();
        queue_.pop_front();
        replayInsert_ = 0;
        bool filtered = false;
        if (!item.processed) {
            KeyEvent event(ic_, item.key, item.isRelease);
            keyEvent(event);
            filtered = event.filtered();
        }
        if (filtered) {
            continue;
        }
        if (!item.isRelease && isPlainTextKey(item.key)) {
            // Coalesce plain text with replayBatch_ so it lands in a single
            // commitString call instead of racing or overwriting on Wayland.
            replayBatch_ +=
                utf8::UCS4ToUTF8(Key::keySymToUnicode(item.key.sym()));
        } else {
            const bool flushedNow = emitReplayBatch(/*allowVerify=*/false);
            if (flushedNow) {
                committedSomething = true;
                if (isWaylandCommitBuffered() && !item.isRelease) {
                    // Let Mutter flush .done for our commit before forwarding a
                    // non-text key such as Return or BackSpace.
                    item.processed = true;
                    queue_.push_front(item);
                    waiting_ = true;
                    pendingPhase_ = PendingPhase::ResumeReplay;
                    armTimer(CommitCoalesceGapUsec);
                    break;
                }
            }
            forwardKeyNow(item.key, item.isRelease);
            if (!item.isRelease && !queue_.empty()) {
                waiting_ = true;
                pendingPhase_ = PendingPhase::ResumeReplay;
                armTimer(item.key.sym() == FcitxKey_BackSpace
                             ? postDeleteDelay(1)
                             : ResumeReplayDelayUsec);
                break;
            }
        }
    }
    replayBatchActive_ = false;
    replaying_ = false;

    if (emitReplayBatch(/*allowVerify=*/!waiting_)) {
        committedSomething = true;
    } else if (hadSelectionDelete && !committedSomething && !waiting_) {
        // Shift+Left selected the old text expecting a replacement commit, but
        // queued BackSpace(s) removed the replacement text completely. Delete
        // the leftover selection now.
        forwardBackspace(1);
    }
    replayCommitted_ = false;
}

void DirectCommit::flushWithLeadingDelete(const std::string &oldWord,
                                          const std::string &deletedText,
                                          size_t toDelete) {
    const std::string keptPrefix =
        oldWord.size() >= deletedText.size()
            ? oldWord.substr(0, oldWord.size() - deletedText.size())
            : std::string();
    replayPending(toDelete, oldWord, keptPrefix);
}

void DirectCommit::flush() { replayPending(0, {}, {}); }

void UnikeyEngine::XcbDisconnect::operator()(xcb_connection_t *conn) const {
    xcb_disconnect(conn);
}

bool UnikeyEngine::sendFakeBackspace(int n) {
    if (!xtestConn_) {
        const char *display = std::getenv("DISPLAY");
        if (!display || !*display) {
            return false;
        }
        xtestConn_.reset(xcb_connect(display, nullptr));
    }
    if (!xtestConn_ || xcb_connection_has_error(xtestConn_.get())) {
        xtestConn_.reset();
        return false;
    }
    const auto *xtest = xcb_get_extension_data(xtestConn_.get(), &xcb_test_id);
    if (!xtest || !xtest->present) {
        return false;
    }
    // X keycode of BackSpace (evdev 14 + 8).
    constexpr uint8_t backspace = 22;
    for (int i = 0; i < n; i++) {
        xcb_test_fake_input(xtestConn_.get(), XCB_KEY_PRESS, backspace,
                            XCB_CURRENT_TIME, XCB_NONE, 0, 0, 0);
        xcb_test_fake_input(xtestConn_.get(), XCB_KEY_RELEASE, backspace,
                            XCB_CURRENT_TIME, XCB_NONE, 0, 0, 0);
    }
    xcb_flush(xtestConn_.get());
    return true;
}

} // namespace fcitx
