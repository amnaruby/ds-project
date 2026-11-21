#ifndef EVENTLOGPANEL_H
#define EVENTLOGPANEL_H

#include "raylib.h"
#include "../model/EventLog.h"

                                                                                       
                                                                            
class EventLogPanel
{
public:
                                                                                        
    void draw(Rectangle r, const EventLog& log, int played) const;
};

#endif
