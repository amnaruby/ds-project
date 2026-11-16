#ifndef EVENT_H
#define EVENT_H

// =====================================================================================
//  EVENT CONTRACT  (shared + frozen: change only if BOTH partners agree)
//
//  The model (data structures) never touches the GUI. Every operation describes what
//  happened as a list of Events; the GUI plays them back as animation.
//
//  No enums / globals are allowed, so the type codes are static const ints inside Event.
//
//  Every event carries up to three ints (a, b, c) plus oldVal/newVal for undo.
//  Meaning of the fields per type:
//
//  type               a            b             c              oldVal        newVal
//  -----------------  -----------  ------------  -------------  ------------  ----------
//  VISIT              nodeId       -             -              -             -
//  COMPARE            nodeId       searchKey     result(-1,0,1) -             -
//  INSERT             nodeId       parentId      side           0             key
//  UNLINK             nodeId       parentId      side           key           0
//  SWAP_VALUE         nodeA id     nodeB id      -              valueA(before) valueB(before)
//  ROTATE             rotation     pivotId       parentId or -1 oldSubRootId  newSubRootId
//  UPDATE_HEIGHT      nodeId       -             -              old height    new height
//  UPDATE_SIZE        nodeId       -             -              old size      new size
//  BALANCE_ALERT      nodeId       balanceFactor -              -             -
//  HIGHLIGHT_SUBTREE  nodeId       mode          -              -             -
//  HEAP_BUILD         startIndex   heapSize      -              -             -
//  HEAP_SWAP          indexA       indexB        reason         valueA(before) valueB(before)
//  HEAPIFY_START      startIndex   heapSize      -              -             -
//  HEAPIFY_DONE       startIndex   heapSize      -              -             -
//  EXTRACT_MAX        rootIndex    heapSize      -              max value     -
//  MARK_SORTED        index        -             -              value         -
//  HEAP_SIZE_CHANGE   -            -             -              old size      new size
//  HEAP_SORT_COMPLETE n (length)   -             -              -             -
//  DONE               -            -             -              -             -
//
//  Codes used inside the fields:
//    COMPARE c:  -1 = search key is smaller (go left), 0 = equal (found), 1 = larger (go right)
//    side:       0 = left child, 1 = right child, -1 = the node became/was the root
//    rotation:   ROT_LL, ROT_RR, ROT_LR, ROT_RL (below)
//    mode:       MODE_VISITED, MODE_SKIPPED, MODE_RESULT (below)
//    reason:     REASON_BUILD, REASON_SIFT_UP, REASON_SIFT_DOWN, REASON_EXTRACT, REASON_PLAYER
//
//  ALARM RULE: every node a player "touches" is reported by exactly ONE event, either
//  VISIT (traversals) or COMPARE (searching / inserting / deleting by key), never both.
//  So the alarm cost of an operation = number of VISIT + COMPARE events
//  (see EventLog::alarmSteps()). Penalties (wrong clicks etc.) are added by the GUI.
//
//  UNDO: INSERT/UNLINK, UPDATE_* and HEAP_SIZE_CHANGE can be inverted by swapping
//  oldVal/newVal (Event::inverse). Rotations / extractions are undone with snapshots
//  (serialization), as the spec recommends ("snapshots first").
// =====================================================================================

struct Event
{
    // ----- event types -----
    static const int VISIT = 0;
    static const int COMPARE = 1;
    static const int INSERT = 2;
    static const int UNLINK = 3;
    static const int SWAP_VALUE = 4;
    static const int ROTATE = 5;
    static const int UPDATE_HEIGHT = 6;
    static const int UPDATE_SIZE = 7;
    static const int BALANCE_ALERT = 8;
    static const int HIGHLIGHT_SUBTREE = 9;
    static const int HEAP_BUILD = 10;
    static const int HEAP_SWAP = 11;
    static const int HEAPIFY_START = 12;
    static const int HEAPIFY_DONE = 13;
    static const int EXTRACT_MAX = 14;
    static const int MARK_SORTED = 15;
    static const int HEAP_SIZE_CHANGE = 16;
    static const int HEAP_SORT_COMPLETE = 17;
    static const int DONE = 18;
    static const int TYPE_COUNT = 19;

    // ----- rotation codes (ROTATE.a) -----
    static const int ROT_LL = 0;
    static const int ROT_RR = 1;
    static const int ROT_LR = 2;
    static const int ROT_RL = 3;

    // ----- HIGHLIGHT_SUBTREE modes (.b) -----
    static const int MODE_VISITED = 0;
    static const int MODE_SKIPPED = 1;
    static const int MODE_RESULT = 2;

    // ----- HEAP_SWAP reasons (.c) -----
    static const int REASON_BUILD = 0;
    static const int REASON_SIFT_UP = 1;
    static const int REASON_SIFT_DOWN = 2;
    static const int REASON_EXTRACT = 3;
    static const int REASON_PLAYER = 4;   // swap made by the player in Act 4

    // ----- data -----
    int type;
    int a;
    int b;
    int c;
    int oldVal;
    int newVal;

    Event() : type(DONE), a(0), b(0), c(0), oldVal(0), newVal(0) {}

    Event(int t, int a_, int b_ = 0, int c_ = 0, int oldV = 0, int newV = 0)
        : type(t), a(a_), b(b_), c(c_), oldVal(oldV), newVal(newV) {
    }

    // Does this event cost the player one alarm step?
    bool costsAlarm() const
    {
        return type == VISIT || type == COMPARE;
    }

    // The event that undoes this one (see UNDO note above).
    // Events that change no state (VISIT, COMPARE, highlights...) and events that are
    // their own inverse (SWAP_VALUE, HEAP_SWAP) are returned unchanged.
    Event inverse() const
    {
        Event e = *this;

        if (type == INSERT)
            e.type = UNLINK;
        else if (type == UNLINK)
            e.type = INSERT;
        else if (type != UPDATE_HEIGHT && type != UPDATE_SIZE &&
            type != HEAP_SIZE_CHANGE && type != ROTATE)
            return e;

        e.oldVal = newVal;
        e.newVal = oldVal;
        return e;
    }
};

#endif
