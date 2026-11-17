#ifndef ANIMATIONCONTROLLER_H
#define ANIMATIONCONTROLLER_H

#include "../model/EventLog.h"
#include "../model/TreeNode.h"
#include "../model/DynArray.h"

// Plays an EventLog one event at a time. The model has already finished the operation, so the
// controller works out "what should be on screen after N events" from the log:
//   * which nodes are visited / current / skipped / result,
//   * which inserted nodes have not appeared yet,
//   * which values are still swapped back,
//   * the alarm cost so far.
// Because everything is derived from the index N, stepping back and the scrubber come for free.
class AnimationController
{
public:
    // Node display states (also used by the levels for their own marks).
    static constexpr int ST_NONE = 0;
    static constexpr int ST_VISITED = 1;
    static constexpr int ST_CURRENT = 2;
    static constexpr int ST_SKIPPED = 3;
    static constexpr int ST_RESULT = 4;
    static constexpr int ST_FOUND = 5;
    static constexpr int ST_ALERT = 6;
    static constexpr int ST_SWAP = 7;
    static constexpr int ST_TARGET = 8;
    static constexpr int ST_CORRECT = 9;
    static constexpr int ST_SELECTED = 10;

private:
    EventLog log;
    int index;          // number of events already played
    float timer;
    float speed;        // 0.25 .. 4
    bool isPlaying;

    float stepSeconds() const { return 0.65f / speed; }
    static void setState(DynArray<int>& st, int id, int value);
    static void markSubtree(TreeNode* node, DynArray<int>& st, int value);
    static TreeNode* findNode(TreeNode* node, int id);

public:
    AnimationController();

    void load(const EventLog& newLog, bool autoPlay = true);
    void clear();
    void update(float dt);

    void play() { if (index < log.size()) isPlaying = true; }
    void pause() { isPlaying = false; }
    void toggle() { if (isPlaying) pause(); else { if (index >= log.size()) index = 0; play(); } }
    void stepForward();
    void stepBack();
    void restart();
    void finishAll();

    void setSpeed(float s);
    float getSpeed() const { return speed; }

    bool playing() const { return isPlaying; }
    bool finished() const { return index >= log.size(); }
    bool hasLog() const { return log.size() > 0; }
    int  position() const { return index; }
    int  size() const { return log.size(); }
    const EventLog& getLog() const { return log; }

    // 0..1 progress inside the current step (1 when paused / stepping manually).
    float stepProgress() const;

    // Event that was played last (NULL if none yet).
    const Event* current() const;

    int alarmSoFar() const;

    // Fills `states` (indexed by node id) for the tree `root`.
    void computeStates(TreeNode* root, DynArray<int>& states) const;

    bool isRevealed(int id) const;                  // false while an INSERT of this node is still to come
    bool isUnlinkPending(int id) const;             // true while an UNLINK of this node is still to come
    int  displayValue(int id, int actual) const;    // undoes SWAP_VALUE events that have not played yet
    int  unlinkValue(int id, int fallback) const;   // key of a node that is about to be unlinked
};

#endif
