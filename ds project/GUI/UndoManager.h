#ifndef UNDOMANAGER_H
#define UNDOMANAGER_H

#include "../model/DynArray.h"

// Undo for the Sandbox by "operation replay": every successful state-changing operation is
// stored, and undo = throw away the last operation (or group) and rebuild the structure by
// running the remaining operations again. It needs nothing from the model except its normal
// public functions, so it works with Person A's classes exactly as they are.
// (When Person A's save/load snapshots exist, they can replace this.)
class UndoManager
{
public:
    static constexpr int OP_INSERT = 0;
    static constexpr int OP_DELETE = 1;
    static constexpr int OP_MIRROR = 2;
    static constexpr int OP_EXTRACT = 3;
    static constexpr int OP_SORT = 4;

private:
    DynArray<int> kinds;
    DynArray<int> values;
    DynArray<int> groups;     // operations with the same group number are undone together
    int nextGroup;

public:
    UndoManager() : nextGroup(1) {}

    void clear() { kinds.clear(); values.clear(); groups.clear(); nextGroup = 1; }
    int  beginGroup() { return nextGroup++; }
    void push(int kind, int value, int group = 0)
    {
        kinds.push_back(kind);
        values.push_back(value);
        groups.push_back(group == 0 ? nextGroup++ : group);
    }

    // Removes the last operation (or the whole last group). Returns false if there is nothing to undo.
    bool undo()
    {
        if (kinds.empty()) return false;
        int g = groups.back();
        while (!kinds.empty() && groups.back() == g)
        {
            kinds.pop_back();
            values.pop_back();
            groups.pop_back();
        }
        return true;
    }

    int  count() const { return kinds.size(); }
    int  kindAt(int i) const { return kinds[i]; }
    int  valueAt(int i) const { return values[i]; }
    bool canUndo() const { return !kinds.empty(); }
};

#endif
