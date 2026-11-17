#ifndef EVENTLOGPANEL_H
#define EVENTLOGPANEL_H

#include "raylib.h"
#include "../model/EventLog.h"

// Shows the human-readable lines of an EventLog (EventLog::describe) and marks the one
// that is playing now. Re-used by the level screens, the sandbox and Act 4.
class EventLogPanel
{
public:
    // `played` = how many events have already happened (the current one is played - 1).
    void draw(Rectangle r, const EventLog& log, int played) const;
};

#endif
