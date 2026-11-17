#include "TestStats.h"

void runBinaryTreeTests(TestStats& stats);
void runBSTTests(TestStats& stats);
void runAVLTests(TestStats& stats);
void runMaxHeapTests(TestStats& stats);

int main()
{
    TestStats t;
    runDynArrayTests(t);
    runEventLogTests(t);
    runBinaryTreeTests(t);
    runBSTTests(t);
    runAVLTests(t);
    runMaxHeapTests(t);
    t.report();
    return 0;
}