#include <iostream>
#include "TestStats.h"
#include "../model/DynArray.h"
#include "../model/EventLog.h"
using namespace std;

void runDynArrayTests(TestStats& t)
{
    cout << "--- DynArray ---" << endl;

    DynArray<int> a;
    t.check(a.empty() && a.size() == 0, "new array is empty");

    for (int i = 0; i < 1000; i++)
        a.push_back(i * 2);
    t.check(a.size() == 1000, "size after 1000 pushes");
    t.check(a[0] == 0 && a[500] == 1000 && a[999] == 1998, "values survive growth");
    t.check(a.back() == 1998, "back()");

    a.push_back(a[0]);                                                                      
    t.check(a[1000] == 0, "push_back of own element");

    a.pop_back();
    t.check(a.size() == 1000, "pop_back");

    DynArray<int> b = a;                            
    b[0] = -5;
    t.check(a[0] == 0 && b[0] == -5, "copy is independent");

    DynArray<int> c;
    c.push_back(1);
    c = b;                                    
    c[1] = 77;
    t.check(b[1] == 2 && c[1] == 77 && c.size() == 1000, "assignment is deep");

    DynArray<int> d;
    for (int i = 0; i < 5; i++) d.push_back(i);
    d.removeAt(1);
    t.check(d.size() == 4 && d[0] == 0 && d[1] == 2 && d[3] == 4, "removeAt keeps order");

    d.clear();
    t.check(d.empty(), "clear");
    d.push_back(9);
    t.check(d[0] == 9 && d.size() == 1, "reuse after clear");
}

void runEventLogTests(TestStats& t)
{
    cout << "--- Event / EventLog ---" << endl;

    EventLog log;
    t.check(log.empty(), "new log empty");

    log.add(Event::VISIT, 1);
    log.add(Event::COMPARE, 1, 40, -1);
    log.add(Event::COMPARE, 2, 40, 0);
    log.add(Event::HEAP_SWAP, 0, 3, Event::REASON_SIFT_DOWN, 10, 5);
    log.add(Event::DONE);

    t.check(log.size() == 5, "size");
    t.check(log.get(1).b == 40 && log.get(1).c == -1, "payload stored");
    t.check(log.countOfType(Event::COMPARE) == 2, "countOfType");
    t.check(log.alarmSteps() == 3, "alarm = VISIT + COMPARE only");

              
    Event ins(Event::INSERT, 7, 3, 1, 0, 55);
    Event inv = ins.inverse();
    t.check(inv.type == Event::UNLINK && inv.oldVal == 55 && inv.newVal == 0, "INSERT inverse is UNLINK");
    t.check(inv.inverse().type == Event::INSERT && inv.inverse().newVal == 55, "inverse of inverse");

    Event h(Event::UPDATE_HEIGHT, 4, 0, 0, 2, 3);
    t.check(h.inverse().oldVal == 3 && h.inverse().newVal == 2, "UPDATE_HEIGHT inverse swaps old/new");

    Event v(Event::VISIT, 9);
    t.check(v.inverse().type == Event::VISIT && v.inverse().a == 9, "VISIT inverse unchanged");

                   
    EventLog u;
    u.add(Event::INSERT, 1, 0, -1, 0, 50);
    u.add(Event::UPDATE_SIZE, 1, 0, 0, 0, 1);
    EventLog r = u.reversed();
    t.check(r.size() == 2, "reversed size");
    t.check(r.get(0).type == Event::UPDATE_SIZE && r.get(0).newVal == 0, "reversed order + inverted");
    t.check(r.get(1).type == Event::UNLINK && r.get(1).oldVal == 50, "reversed last is UNLINK");
    t.check(u.size() == 2 && u.get(0).type == Event::INSERT, "original untouched");

                                             
    bool allDescribed = true;
    for (int type = 0; type < Event::TYPE_COUNT; type++)
    {
        EventLog one;
        one.add(type, 1, 2, 3, 4, 5);
        std::string s = one.describe(0);
        if (s.empty() || s == "Unknown event")
            allDescribed = false;
    }
    t.check(allDescribed, "describe() covers every event type");

    log.clear();
    t.check(log.empty() && log.alarmSteps() == 0, "clear");
}
