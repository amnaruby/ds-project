#include "TestStats.h"

void runBinaryTreeTests(TestStats& stats);
void runBSTTests(TestStats& stats);
void runAVLTests(TestStats& stats);
void runMaxHeapTests(TestStats& stats);

int main()
{
    // Keep a separate counter for each data structure so the report
    // shows exactly which test suite passed or failed.
    TestStats dynArrayStats;
    TestStats eventLogStats;
    TestStats binaryTreeStats;
    TestStats bstStats;
    TestStats avlStats;
    TestStats maxHeapStats;

    runDynArrayTests(dynArrayStats);
    runEventLogTests(eventLogStats);
    runBinaryTreeTests(binaryTreeStats);
    runBSTTests(bstStats);
    runAVLTests(avlStats);
    runMaxHeapTests(maxHeapStats);

    std::cout << "\n========== TEST RESULTS BY DATA STRUCTURE ==========\n";
    dynArrayStats.report("Dynamic Array");
    eventLogStats.report("Event Log");
    binaryTreeStats.report("Binary Tree");
    bstStats.report("Binary Search Tree");
    avlStats.report("AVL Tree");
    maxHeapStats.report("Max Heap");

    const int totalPassed =
        dynArrayStats.passed + eventLogStats.passed +
        binaryTreeStats.passed + bstStats.passed +
        avlStats.passed + maxHeapStats.passed;

    const int totalFailed =
        dynArrayStats.failed + eventLogStats.failed +
        binaryTreeStats.failed + bstStats.failed +
        avlStats.failed + maxHeapStats.failed;

    std::cout << "----------------------------------------------------\n";
    std::cout << "OVERALL | Passed: " << totalPassed
        << " | Failed: " << totalFailed
        << " | Total: " << (totalPassed + totalFailed)
        << "\n====================================================\n";

    return totalFailed == 0 ? 0 : 1;
}
