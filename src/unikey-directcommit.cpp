/*
 * SPDX-FileCopyrightText: 2026 Owen
 *
 * SPDX-License-Identifier: GPL-2.0-or-later
 *
 */

#include "unikey-directcommit.h"
#include "unikey-config.h"
#include "unikey-im.h"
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
constexpr uint64_t PreDeleteDelayUsec = 20000;
constexpr uint64_t BrowserCleanupDelayUsec = 10000;
constexpr uint64_t MinimumPostDeleteDelayUsec = 30000;
constexpr uint64_t PerBackspaceDelayUsec = 5000;
} // namespace

DirectCommit::DirectCommit(UnikeyEngine *engine, InputContext *ic,
                           std::function<void(KeyEvent &)> processKey)
    : engine_(engine), ic_(ic), processKey_(std::move(processKey)) {}

DirectCommit::~DirectCommit() = default;

void DirectCommit::keyEvent(KeyEvent &keyEvent) {
    if (waiting_) {
        queueKey(keyEvent.rawKey(), keyEvent.isRelease(), false);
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
    if (!enabled() || waiting_ ||
        utf8::length(text) + 1 != utf8::length(committedStr_) ||
        committedStr_.compare(0, text.size(), text) != 0) {
        return false;
    }
    committedStr_ = text;
    return true;
}

void DirectCommit::commit(const std::string &text) {
    if (waiting_ && !replaying_) {
        // Focus change or similar, don't wait any longer.
        finishPendingNow();
    }
    update(text);
    committedStr_.clear();
}

void DirectCommit::reset() {
    if (modeListOpen_) {
        closeModeList();
    }
    committedStr_.clear();
}

void DirectCommit::cancelPending() {
    waiting_ = false;
    fakeBackspace_ = 0;
    pendingCommit_.clear();
    pendingDeleteText_.clear();
    pendingDeleteCount_ = 0;
    pendingPhase_ = 0;
    browserCleanup_ = false;
    browserCleanupCommitted_ = false;
    queue_.clear();
    if (timer_) {
        timer_->setEnabled(false);
    }
}

void DirectCommit::update(const std::string &text) {
    ic_->inputPanel().reset();
    ic_->updatePreedit();
    ic_->updateUserInterface(UserInterfaceComponent::InputPanel);

    // Find the common prefix of committed and new text in whole utf8 chars.
    auto committedEnd = committedStr_.end();
    auto newIter = text.begin();
    auto oldIter = committedStr_.begin();
    while (oldIter != committedEnd && newIter != text.end()) {
        auto oldNext = utf8::nextChar(oldIter);
        auto newNext = utf8::nextChar(newIter);
        if (std::string_view(&*oldIter, oldNext - oldIter) !=
            std::string_view(&*newIter, newNext - newIter)) {
            break;
        }
        oldIter = oldNext;
        newIter = newNext;
    }
    auto toDelete = utf8::length(oldIter, committedEnd);
    std::string toCommit(newIter, text.end());
    std::string deletedText(oldIter, committedEnd);
    committedStr_ = text;
    if (toDelete == 0 && waiting_) {
        pendingCommit_ += toCommit;
        return;
    }
    if (toDelete == 0) {
        if (!toCommit.empty()) {
            ic_->commitString(toCommit);
        }
        return;
    }

    if (waiting_) {
        // Should not happen since keys are queued while waiting.
        finishPendingNow();
    }

    auto mode = inputMode();
    if (mode == InputMode::ForwardAsCommit) {
        // Terminals turn "\b" into ^H which the shell treats as BackSpace.
        ic_->commitString(std::string(toDelete, '\b') + toCommit);
        return;
    }

    // Browser address bars often keep an autocompletion selection after the
    // first commit. A plain BackSpace would delete that selection instead of
    // the character that needs correction. Committing and then removing one
    // space first clears the selection, matching ibus-bamboo's workaround.
    browserCleanup_ = ic_->capabilityFlags().test(CapabilityFlag::Url) &&
                      mode != InputMode::ForwardKeyEventII;
    browserCleanupCommitted_ = false;
    pendingDeleteCount_ = toDelete + (browserCleanup_ ? 1 : 0);
    pendingDeleteText_ = std::move(deletedText);
    pendingCommit_ = std::move(toCommit);
    waiting_ = true;
    pendingPhase_ = 1;
    armTimer(PreDeleteDelayUsec);
}

void DirectCommit::forwardBackspace(size_t n) {
    // Clients drop forwarded keys without a keycode, so pass the xkb keycode
    // of BackSpace (evdev 14 + 8).
    const Key backspace(FcitxKey_BackSpace, KeyStates(), 22);
    for (size_t i = 0; i < n; i++) {
        ic_->forwardKey(backspace, false);
        ic_->forwardKey(backspace, true);
    }
}

void DirectCommit::forwardShiftLeft(size_t n) {
    // Select the old text, the following commit replaces the selection.
    const Key left(FcitxKey_Left, KeyState::Shift, 113);
    ic_->forwardKey(Key(FcitxKey_Shift_L, KeyStates(), 50), false);
    for (size_t i = 0; i < n; i++) {
        ic_->forwardKey(left, false);
        ic_->forwardKey(left, true);
    }
    ic_->forwardKey(Key(FcitxKey_Shift_L, KeyState::Shift, 50), true);
}

bool DirectCommit::canUseSurroundingDelete() const {
    if (!ic_->capabilityFlags().test(CapabilityFlag::SurroundingText) ||
        ic_->capabilityFlags().test(CapabilityFlag::Url) ||
        pendingDeleteText_.empty()) {
        return false;
    }
    // IBus clients may advertise surrounding text while ignoring deletion.
    // Native Wayland input method clients implement it through the protocol.
    if (std::string_view(ic_->frontend()).substr(0, 7) != "wayland") {
        return false;
    }

    const auto &surrounding = ic_->surroundingText();
    if (!surrounding.isValid()) {
        return false;
    }
    const auto &text = surrounding.text();
    const auto length = utf8::lengthValidated(text);
    const auto cursor = surrounding.cursor();
    if (length == utf8::INVALID_LENGTH || cursor < 0 || cursor > length) {
        return false;
    }
    const auto cursorBytes = utf8::ncharByteLength(text.begin(), cursor);
    if (cursorBytes < 0 ||
        static_cast<size_t>(cursorBytes) < pendingDeleteText_.size()) {
        return false;
    }
    return text.compare(cursorBytes - pendingDeleteText_.size(),
                        pendingDeleteText_.size(), pendingDeleteText_) == 0;
}

uint64_t DirectCommit::postDeleteDelay(size_t n) const {
    const uint64_t configured =
        static_cast<uint64_t>(*engine_->config().directCommitDelay) * 1000ULL;
    const uint64_t base = configured > MinimumPostDeleteDelayUsec
                              ? configured
                              : MinimumPostDeleteDelayUsec;
    return base + n * PerBackspaceDelayUsec;
}

size_t DirectCommit::performPendingDelete() {
    const size_t count = pendingDeleteCount_;
    if (count == 0) {
        return 0;
    }
    pendingDeleteCount_ = 0;

    auto mode = inputMode();
    if (mode == InputMode::SurroundingText) {
        if (canUseSurroundingDelete()) {
            ic_->deleteSurroundingText(-static_cast<int>(count), count);
            return count;
        }
        // The surrounding text cache is not synchronized yet or the frontend
        // does not reliably implement deletion. Forwarded keys are ordered the
        // same way as real typing and do not depend on that cache.
        mode = InputMode::ForwardKeyEventI;
    }
    if (mode == InputMode::ForwardKeyEventII) {
        forwardShiftLeft(count);
        if (pendingCommit_.empty()) {
            // Shift+Left only selects the old text. Without replacement text
            // it still needs one BackSpace to remove the selection.
            forwardBackspace(1);
        }
        return count;
    }
    if (mode == InputMode::XTestFakeKeyEvent &&
        engine_->sendFakeBackspace(count)) {
        fakeBackspace_ = count;
        return count;
    }
    forwardBackspace(count);
    return count;
}

void DirectCommit::finishPendingNow() {
    if (!waiting_) {
        return;
    }
    if (pendingPhase_ == 1 || pendingPhase_ == 2) {
        if (browserCleanup_ && !browserCleanupCommitted_) {
            ic_->commitString(" ");
            browserCleanupCommitted_ = true;
        }
        performPendingDelete();
    }
    pendingPhase_ = 3;
    flush();
}

void DirectCommit::continuePending() {
    if (!waiting_) {
        return;
    }
    if (pendingPhase_ == 1) {
        if (browserCleanup_ && !browserCleanupCommitted_) {
            ic_->commitString(" ");
            browserCleanupCommitted_ = true;
            pendingPhase_ = 2;
            armTimer(BrowserCleanupDelayUsec);
            return;
        }
        const auto deleted = performPendingDelete();
        pendingPhase_ = 3;
        armTimer(postDeleteDelay(deleted));
        return;
    }
    if (pendingPhase_ == 2) {
        const auto deleted = performPendingDelete();
        pendingPhase_ = 3;
        armTimer(postDeleteDelay(deleted));
        return;
    }
    flush();
}

void DirectCommit::armTimer(uint64_t usec) {
    auto when = now(CLOCK_MONOTONIC) + usec;
    if (timer_) {
        timer_->setTime(when);
        timer_->setOneShot();
        // One-shot timers are disabled before their callback runs, so reusing
        // the timer for the next correction phase must enable it again.
        timer_->setEnabled(true);
        return;
    }
    timer_ = engine_->instance()->eventLoop().addTimeEvent(
        CLOCK_MONOTONIC, when, 0, [this](EventSourceTime *, uint64_t) {
            continuePending();
            return true;
        });
}

void DirectCommit::flush() {
    if (!waiting_) {
        return;
    }
    waiting_ = false;
    fakeBackspace_ = 0;
    pendingDeleteCount_ = 0;
    pendingDeleteText_.clear();
    pendingPhase_ = 0;
    browserCleanup_ = false;
    browserCleanupCommitted_ = false;
    if (timer_) {
        timer_->setEnabled(false);
    }
    if (!pendingCommit_.empty()) {
        ic_->commitString(pendingCommit_);
        pendingCommit_.clear();
    }
    // A replayed key may start waiting again; keys it queues go in front of
    // the remaining ones to keep the order.
    replaying_ = true;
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
        auto chr = Key::keySymToUnicode(item.key.sym());
        if (!item.isRelease && chr >= 0x20 && chr != 0x7f &&
            !item.key.states().testAny(
                KeyStates{KeyState::Ctrl, KeyState::Alt, KeyState::Super})) {
            // Plain text is committed so it stays ordered with our commits.
            ic_->commitString(utf8::UCS4ToUTF8(chr));
        } else {
            ic_->forwardKey(item.key, item.isRelease);
        }
    }
    replaying_ = false;
}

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
