/*
 * SPDX-FileCopyrightText: 2026 Owen
 *
 * SPDX-License-Identifier: GPL-2.0-or-later
 *
 */
#ifndef _FCITX5_UNIKEY_UNIKEY_DIRECTCOMMIT_H_
#define _FCITX5_UNIKEY_UNIKEY_DIRECTCOMMIT_H_

#include "unikey-config.h"
#include <cstddef>
#include <cstdint>
#include <deque>
#include <fcitx-utils/eventloopinterface.h>
#include <fcitx-utils/key.h>
#include <fcitx/event.h>
#include <functional>
#include <memory>
#include <string>
#include <string_view>

namespace fcitx {

class InputContext;
class UnikeyEngine;

// Keywords of the per app mode, the index is the InputMode value.
// AppModeGlobal means the app has no entry and uses the global input mode.
inline constexpr const char *AppModeNames[] = {"preedit",
                                               "surroundingtext",
                                               "forwardkeyevent1",
                                               "forwardkeyevent2",
                                               "forwardascommit",
                                               "xtest",
                                               "off"};
inline constexpr int AppModeOff = static_cast<int>(InputMode::Off);
inline constexpr int AppModeGlobal = 7;

// Commits text directly and fixes it afterwards with one of the ibus-bamboo
// like input modes, instead of showing it as preedit. Also handles the per
// app input mode and the popup to choose it. One per input context.
class DirectCommit {
public:
    // processKey handles a key with unikey. resetState clears the owning
    // UnikeyState when a deferred focus-out cancels a pending correction.
    DirectCommit(UnikeyEngine *engine, InputContext *ic,
                 std::function<void(KeyEvent &)> processKey,
                 std::function<void()> resetState);
    ~DirectCommit();

    // Resolve the input mode for this app, the per app mode overrides the
    // global one. Returns false if Vietnamese is turned off for the app.
    bool resolveMode(InputMode *mode) const;
    InputMode inputMode() const;
    // Whether this input context belongs to a terminal, including common
    // terminal programs that do not report the terminal input hint.
    bool terminalContext() const;
    // Whether this input context belongs to a known browser.
    bool browserContext() const;
    // Whether text is committed directly instead of shown as preedit.
    bool enabled() const {
        auto mode = inputMode();
        return mode != InputMode::Preedit && mode != InputMode::Off;
    }
    bool waiting() const { return waiting_; }

    // Handle keys before unikey sees them: fake BackSpace sent by XTest, the
    // input mode popup and its shortcut, apps with Vietnamese turned off.
    // commit finishes the current word. Returns true if the key is done.
    bool preKeyEvent(KeyEvent &keyEvent, const std::function<void()> &commit);
    // Pass the key to processKey. While waiting for erased text to be applied
    // by the client, keys are held so they reach it after our commit.
    void keyEvent(KeyEvent &keyEvent);

    // Sync text of the current word to the client by committing the new part
    // and erasing the part that changed.
    void update(const std::string &text);
    // Returns true if a real BackSpace only removes the last char of the
    // current word, so it can go to the client as is. A fake BackSpace sent
    // while the same key is held down gets dropped by some clients.
    bool passBackspace(const std::string &text);
    // Finish the current word.
    void commit(const std::string &text);
    // Forget the current word, the text stays in the client.
    void reset();
    // Synchronize committedStr_ to an existing word already in the client
    // buffer (e.g. after rebuilding word state from surrounding text or
    // backspacing over a trailing separator) without emitting any edit.
    void syncCommitted(const std::string &text);
    // Record that a client-handled BackSpace just modified the buffer so
    // surrounding text is marked stale and commit pacing/settle stays safe.
    void noteExternalBackspace();
    // Returns true if valid surrounding text has been received since our last
    // edit.
    bool hasFreshSurroundingText() const;
    // Called on InputContextSurroundingTextUpdated. Advances surrounding-text
    // synchronization, self-verifies deleteSurroundingText support, and
    // immediately completes a correction waiting for fresh surrounding text.
    void onSurroundingTextUpdated();
    // Called on EventType::InputContextReset while direct mode is active.
    // Returns true if the caller should also reset UnikeyState; returns false
    // for self-induced resets during an active correction or edit window.
    bool handleClientReset();
    // Called on EventType::InputContextFocusOut while direct mode is active.
    // Returns true if the caller should reset UnikeyState immediately.
    bool handleFocusOut();
    // Called on activate() / FocusIn to cancel any deferred focus-out reset
    // (for example Chromium GTK's Reset -> FocusOut -> FocusIn bounce).
    void handleFocusIn();
    // Force-finish any pending correction (used on IM switch or mode switch).
    void cancelPending();

    // Save mode (an index of AppModeNames, or AppModeGlobal to remove the
    // entry) for the current app.
    void selectMode(int mode);

private:
    enum class PendingPhase {
        None,
        PaceCommit,
        WaitSurrounding,
        BrowserCleanup,
        Delete,
        Commit,
        ResumeReplay,
    };

    bool handleFakeBackspace(const KeyEvent &keyEvent);
    void openModeList();
    void closeModeList();
    void handleModeListKey(KeyEvent &keyEvent);
    void clearPreeditIfNeeded();
    void commitStringNow(const std::string &str);
    void forwardKeyNow(const Key &key, bool isRelease);
    void armTimer(uint64_t usec);
    void disarmTimer();
    void clearPendingState();
    void forwardBackspace(size_t n);
    void forwardShiftLeft(size_t n);
    bool isWaylandFrontend() const;
    bool isWaylandCommitBuffered() const;
    bool isSharedCompositorIC() const;
    bool canUseSurroundingDelete(std::string_view expectedBeforeCursor,
                                 std::string_view deletedText,
                                 bool requireFresh) const;
    bool shouldUseBrowserCleanup(InputMode mode) const;
    void applySurroundingReplacement(const std::string &oldWord,
                                     const std::string &newWord,
                                     size_t toDelete,
                                     const std::string &toCommit);
    void startCommitPacing(std::string toCommit);
    void startDelayedCorrection(InputMode mode, const std::string &oldWord,
                                const std::string &newWord, size_t toDelete,
                                std::string deletedText, std::string toCommit);
    size_t performPendingDelete();
    void finishPendingNow();
    void continuePending();
    uint64_t commitPacingRemaining() const;
    uint64_t commitSettleRemaining() const;
    uint64_t preDeleteDelay() const;
    uint64_t postDeleteDelay(size_t n) const;
    bool emitReplayBatch(bool allowVerify);
    // Commit text held back by deletion/pacing and replay queued keys,
    // coalescing consecutive commits (and an optional leading surrounding
    // delete) into a single atomic commitString so Wayland text-input-v3 /
    // Mutter never overwrites uncommitted double-buffered strings.
    void replayPending(size_t leadingDelete, std::string oldWord,
                       std::string keptPrefix);
    void flush();
    void flushWithLeadingDelete(const std::string &oldWord,
                                const std::string &deletedText,
                                size_t toDelete);
    void queueKey(const Key &key, bool isRelease, bool processed);
    bool hasQueuedNonTextKeyPress(KeySym sym) const;

    UnikeyEngine *engine_;
    InputContext *ic_;
    std::function<void(KeyEvent &)> processKey_;
    std::function<void()> resetState_;
    // Text of the current word logically present in the client (including any
    // uncommitted pendingCommit_ / replayBatch_ suffix for this word).
    std::string committedStr_;
    // Text to commit once pending deletion or pacing finishes.
    std::string pendingCommit_;
    // Word state saved for surrounding-text verification and fallback.
    std::string pendingOldWord_;
    std::string pendingNewWord_;
    std::string pendingDeleteText_;
    size_t pendingDeleteCount_ = 0;
    InputMode pendingMode_ = InputMode::ForwardKeyEventI;
    PendingPhase pendingPhase_ = PendingPhase::None;
    uint64_t lastCommitAt_ = 0;
    uint64_t surroundingEpoch_ = 0;
    uint64_t lastEditSurroundingEpoch_ = 0;
    bool hasVerifiedSurroundingText_ = false;
    bool surroundingDeleteUnsupported_ = false;
    bool verifySurroundingPending_ = false;
    std::string verifyGoodSuffix_;
    std::string verifyBadSuffix_;
    bool firstCorrectionInWord_ = true;
    bool browserCleanup_ = false;
    bool browserCleanupCommitted_ = false;
    bool selectionDeletePending_ = false;
    bool pendingResetOnFocusOut_ = false;
    bool verifyFocusBounceSurrounding_ = false;
    bool surroundingMatchedCurrentWord_ = false;
    bool waiting_ = false;
    int fakeBackspace_ = 0;
    struct QueuedKey {
        Key key;
        bool isRelease;
        // Already handled by unikey, only needs to be passed on.
        bool processed;
    };
    std::deque<QueuedKey> queue_;
    bool replaying_ = false;
    bool replayBatchActive_ = false;
    bool replayCommitted_ = false;
    std::string replayBatch_;
    size_t replayLeadingDeleteCount_ = 0;
    std::string replayLeadingDeleteOldWord_;
    std::string replayLeadingDeleteKeptPrefix_;
    size_t replayInsert_ = 0;
    std::unique_ptr<EventSourceTime> timer_;
    std::unique_ptr<EventSourceTime> focusOutTimer_;
    bool modeListOpen_ = false;
};

} // namespace fcitx

#endif // _FCITX5_UNIKEY_UNIKEY_DIRECTCOMMIT_H_
