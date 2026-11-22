#include <iostream>
#include "../model/AVL.h"
#include "../model/Validator.h"
#include "TestStats.h"

using namespace std;

static void check(TestStats& stats, bool cond, const char* name)
{
    if (cond) stats.passed++;
    else
    {
        stats.failed++;
        cout << "FAIL [AVL]: " << name << endl;
    }
}

void runAVLTests(TestStats& stats)
{
    {
        AVL t;
        check(stats, Validator::validateAVL(t), "empty tree valid");
        check(stats, t.kth(1) == NULL, "empty kth");
        check(stats, t.rank(10) == 0, "empty rank");
    }

    {
        AVL t;
        EventLog log;
        t.insert(30, &log);
        t.insert(20, &log);
        t.insert(10, &log);
        check(stats, t.getRoot() && t.getRoot()->key == 20, "LL root is 20");
        check(stats, log.countOfType(Event::ROTATE) == 1, "LL emitted 1 rotate");
        check(stats, Validator::validateAVL(t), "LL valid");
    }

    {
        AVL t;
        EventLog log;
        t.insert(10, &log);
        t.insert(20, &log);
        t.insert(30, &log);
        check(stats, t.getRoot() && t.getRoot()->key == 20, "RR root is 20");
        check(stats, log.countOfType(Event::ROTATE) == 1, "RR emitted 1 rotate");
        check(stats, Validator::validateAVL(t), "RR valid");
    }

    {
        AVL t;
        EventLog log;
        t.insert(30, &log);
        t.insert(10, &log);
        t.insert(20, &log);
        check(stats, t.getRoot() && t.getRoot()->key == 20, "LR root is 20");
        check(stats, log.countOfType(Event::ROTATE) == 2, "LR emitted 2 rotates");
        check(stats, Validator::validateAVL(t), "LR valid");
    }

    {
        AVL t;
        EventLog log;
        t.insert(10, &log);
        t.insert(30, &log);
        t.insert(20, &log);
        check(stats, t.getRoot() && t.getRoot()->key == 20, "RL root is 20");
        check(stats, log.countOfType(Event::ROTATE) == 2, "RL emitted 2 rotates");
        check(stats, Validator::validateAVL(t), "RL valid");
    }

    {
        AVL t;
        check(stats, t.insert(50), "insert 50");
        check(stats, !t.insert(50), "reject duplicate 50");
        check(stats, t.size() == 1, "size remains 1");
        check(stats, Validator::validateAVL(t), "valid after duplicate");
    }

    {
        AVL t;
        int keys[] = { 40, 20, 60, 10, 30, 50, 70 };
        for (int i = 0; i < 7; i++) t.insert(keys[i]);
        t.remove(10);
        t.remove(30);
        t.remove(20);
        check(stats, Validator::validateAVL(t), "delete rebalance valid");
        check(stats, !t.remove(999), "delete missing key returns false");
    }

    {
        AVL t;
        int keys[] = { 50, 20, 80, 10, 30, 70, 90, 25, 35 };
        int sorted[] = { 10, 20, 25, 30, 35, 50, 70, 80, 90 };
        for (int i = 0; i < 9; i++) t.insert(keys[i]);
        check(stats, Validator::validateAVL(t), "order stats tree valid");
        for (int i = 0; i < 9; i++)
        {
            check(stats, t.kthSmallest(i + 1) == sorted[i], "kthSmallest matches sorted");
            check(stats, t.rank(sorted[i]) == i + 1, "rank matches sorted");
        }
        check(stats, t.countInRange(20, 70) == 6, "countInRange [20,70] == 6");

        string snap = t.serialize();
        AVL restored;
        restored.deserialize(snap);
        check(stats, restored.serialize() == snap && Validator::validateAVL(restored), "serialize/deserialize roundtrip");
    }

    {
        AVL t;
        unsigned int seed = 42u;
        bool allOk = true;
        for (int step = 0; step < 500; step++)
        {
            seed = seed * 1103515245u + 12345u;
            int val = (int)((seed >> 16) % 100);
            if ((step % 3) != 0) t.insert(val);
            else t.remove(val);
            if (!Validator::validateAVL(t))
            {
                allOk = false;
                break;
            }
        }
        check(stats, allOk, "500 random AVL ops valid after every step");
    }
}