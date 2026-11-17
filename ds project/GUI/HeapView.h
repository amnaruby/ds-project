#ifndef HEAPVIEW_H
#define HEAPVIEW_H

#include "raylib.h"
#include "../model/DynArray.h"
#include "AnimationController.h"
#include "LayoutEngine.h"

// Act 4 view: the heap as a tree AND as an array, always in sync.
// It stores a snapshot of the array from BEFORE an operation and replays the HEAP_* events
// up to the animation position, so both views change together (HEAP_SWAP drives both).
class HeapView
{
private:
    DynArray<int> startValues;
    int startActive;

    DynArray<int> values;       // array after replaying the events played so far
    DynArray<bool> sorted;
    int active;                 // current active heap size
    LayoutEngine layout;

    void replay(const AnimationController& anim);

public:
    HeapView() : startActive(0), active(0) {}

    // Snapshot of the whole array and the active heap size BEFORE the operation.
    void setSnapshot(const DynArray<int>& arr, int activeSize);

    int activeSize() const { return active; }
    int arraySize() const { return values.size(); }

    // Draws both views inside `canvas` and shows tooltips. anim may have an empty log.
    void draw(Rectangle canvas, const AnimationController& anim, bool showTags);
};

#endif
