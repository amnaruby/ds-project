#ifndef EVENTLOG_H
#define EVENTLOG_H

#include <string>
#include "DynArray.h"
#include "Event.h"

// Ordered list of the events produced by ONE operation (or one whole level).
// Shared + frozen file. Model functions take an `EventLog*`; passing NULL disables
// event recording (used by the benchmarks).
class EventLog
{
private:
    DynArray<Event> events;

    static std::string num(int n) { return std::to_string(n); }

public:
    void add(const Event& e) { events.push_back(e); }

    void add(int type, int a = 0, int b = 0, int c = 0, int oldVal = 0, int newVal = 0)
    {
        events.push_back(Event(type, a, b, c, oldVal, newVal));
    }

    int size() const { return events.size(); }
    bool empty() const { return events.empty(); }
    void clear() { events.clear(); }

    const Event& get(int i) const { return events[i]; }

    int countOfType(int type) const
    {
        int n = 0;
        for (int i = 0; i < events.size(); i++)
            if (events[i].type == type)
                n++;
        return n;
    }

    // Alarm cost of everything in this log (VISIT + COMPARE events).
    int alarmSteps() const
    {
        int n = 0;
        for (int i = 0; i < events.size(); i++)
            if (events[i].costsAlarm())
                n++;
        return n;
    }

    // Undo log: the inverse of every event, in reverse order.
    EventLog reversed() const
    {
        EventLog result;
        for (int i = events.size() - 1; i >= 0; i--)
            result.add(events[i].inverse());
        return result;
    }

    // Human-readable line for the GUI's event log panel.
    std::string describe(int i) const
    {
        const Event& e = events[i];

        switch (e.type)
        {
        case Event::VISIT:
            return "Visit room " + num(e.a);
        case Event::COMPARE:
            if (e.c < 0) return "Compare key " + num(e.b) + " with room " + num(e.a) + ": smaller, go left";
            if (e.c > 0) return "Compare key " + num(e.b) + " with room " + num(e.a) + ": larger, go right";
            return "Compare key " + num(e.b) + " with room " + num(e.a) + ": match";
        case Event::INSERT:
            return "Insert key " + num(e.newVal) + " as room " + num(e.a) + " under room " + num(e.b);
        case Event::UNLINK:
            return "Remove room " + num(e.a) + " (key " + num(e.oldVal) + ")";
        case Event::SWAP_VALUE:
            return "Swap values of rooms " + num(e.a) + " and " + num(e.b);
        case Event::ROTATE:
        {
            const char* names[4] = { "LL", "RR", "LR", "RL" };
            std::string n = (e.a >= 0 && e.a < 4) ? names[e.a] : "?";
            return "Rotation " + n + " around room " + num(e.b);
        }
        case Event::UPDATE_HEIGHT:
            return "Height of room " + num(e.a) + ": " + num(e.oldVal) + " -> " + num(e.newVal);
        case Event::UPDATE_SIZE:
            return "Size of room " + num(e.a) + ": " + num(e.oldVal) + " -> " + num(e.newVal);
        case Event::BALANCE_ALERT:
            return "Room " + num(e.a) + " unbalanced (balance factor " + num(e.b) + ")";
        case Event::HIGHLIGHT_SUBTREE:
            return std::string(e.b == Event::MODE_SKIPPED ? "Skip" : e.b == Event::MODE_RESULT ? "Result in" : "Visit")
                + " subtree of room " + num(e.a);
        case Event::HEAP_BUILD:
            return "Build heap from index " + num(e.a) + " (size " + num(e.b) + ")";
        case Event::HEAP_SWAP:
            return "Swap array[" + num(e.a) + "] and array[" + num(e.b) + "]";
        case Event::HEAPIFY_START:
            return "Heapify from index " + num(e.a) + " (heap size " + num(e.b) + ")";
        case Event::HEAPIFY_DONE:
            return "Heapify done (heap size " + num(e.b) + ")";
        case Event::EXTRACT_MAX:
            return "Extract max " + num(e.oldVal) + " from index " + num(e.a);
        case Event::MARK_SORTED:
            return "Value " + num(e.oldVal) + " is now sorted at index " + num(e.a);
        case Event::HEAP_SIZE_CHANGE:
            return "Heap size: " + num(e.oldVal) + " -> " + num(e.newVal);
        case Event::HEAP_SORT_COMPLETE:
            return "Heap sort complete (" + num(e.a) + " elements)";
        case Event::DONE:
            return "Done";
        }
        return "Unknown event";
    }
};

#endif
