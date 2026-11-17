#include <iostream>
#include <climits>
#include "../model/MaxHeap.h"
#include "../model/Validator.h"
#include "TestStats.h"

using namespace std;

static void check(TestStats& stats, bool cond, const char* name)
{
    if (cond) stats.passed++;
    else
    {
        stats.failed++;
        cout << "FAIL [MaxHeap]: " << name << endl;
    }
}

void runMaxHeapTests(TestStats& stats)
{
    {
        MaxHeap h;
        check(stats, Validator::validateMaxHeap(h), "empty heap valid");
        check(stats, h.extractMax() == INT_MIN, "empty extractMax");
        int emptyArr[1] = { 0 };
        h.heapSort(emptyArr, 0);
        check(stats, h.getTotalSize() == 0, "empty heapSort");
    }

    {
        MaxHeap h;
        EventLog log;
        int vals[] = { 15, 40, 10, 50, 30, 20, 60 };
        for (int i = 0; i < 7; i++)
        {
            check(stats, h.insert(vals[i], &log), "insert into heap");
            check(stats, Validator::validateMaxHeap(h), "valid after insert");
        }
        check(stats, h.peekMax() == 60, "peekMax is 60");
        check(stats, h.extractMax(&log) == 60, "extractMax returns 60");
        check(stats, h.getSize() == 6 && h.getTotalSize() == 7, "active size 6, total 7");
        check(stats, Validator::validateMaxHeap(h), "valid after extractMax");
        check(stats, !h.insert(99), "reject insert when partially sorted");
    }

    {
        MaxHeap h;
        int rev[] = { 1, 2, 3, 4, 5, 6, 7, 8 };
        h.buildMaxHeap(rev, 8);
        check(stats, Validator::validateMaxHeap(h), "buildMaxHeap reverse sorted");
        check(stats, h.peekMax() == 8, "buildMaxHeap max is 8");
    }

    {
        MaxHeap h;
        int data[] = { 5, -3, 12, 5, 0, -10, 8, 12, 1 };
        int expected[] = { -10, -3, 0, 1, 5, 5, 8, 12, 12 };
        EventLog log;
        h.heapSort(data, 9, &log);
        bool sortedOk = true;
        for (int i = 0; i < 9; i++)
            if (data[i] != expected[i]) sortedOk = false;
        check(stats, sortedOk, "heapSort handles negatives and duplicates");
        check(stats, log.countOfType(Event::HEAP_SORT_COMPLETE) == 1, "heapSort emitted complete event");
    }

    {
        MaxHeap h;
        int a[] = { 10, 30, 20, 50, 40 };
        h.buildMaxHeap(a, 5);
        h.extractMax();
        string snap = h.serialize();
        MaxHeap restored;
        restored.deserialize(snap);
        check(stats, restored.getSize() == 4 && restored.getTotalSize() == 5, "heap deserialize sizes");
        check(stats, Validator::validateMaxHeap(restored), "heap deserialize valid");
    }
}