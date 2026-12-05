#include <cstring>
#include<iostream>
#include "raylib.h"
#include "gui/ScreenManager.h"
#include "gui/Theme.h"
#include "tests/TestStats.h"



void runBinaryTreeTests(TestStats& t);
void runBSTTests(TestStats& t);
void runAVLTests(TestStats& t);
void runMaxHeapTests(TestStats& t);
void runBenchmarks();

static int runTests()
{
    TestStats dynArray;
    TestStats eventLog;
    TestStats binaryTree;
    TestStats bst;
    TestStats avl;
    TestStats maxHeap;

    runDynArrayTests(dynArray);
    runEventLogTests(eventLog);
    runBinaryTreeTests(binaryTree);
    runBSTTests(bst);
    runAVLTests(avl);
    runMaxHeapTests(maxHeap);

    std::cout << "\n========== TEST RESULTS ==========\n";

    dynArray.report("Dynamic Array");
    eventLog.report("Event Log");
    binaryTree.report("Binary Tree");
    bst.report("Binary Search Tree");
    avl.report("AVL Tree");
    maxHeap.report("Max Heap");

    int totalPassed =
        dynArray.passed + eventLog.passed +
        binaryTree.passed + bst.passed +
        avl.passed + maxHeap.passed;

    int totalFailed =
        dynArray.failed + eventLog.failed +
        binaryTree.failed + bst.failed +
        avl.failed + maxHeap.failed;

    std::cout << "----------------------------------\n";
    std::cout << "OVERALL Passed: " << totalPassed
        << " | Failed: " << totalFailed
        << " | Total: " << totalPassed + totalFailed
        << "\n==================================\n";

    return totalFailed == 0 ? 0 : 1;
}

int main(int argc, char** argv)
{
    if (argc > 1 && std::strcmp(argv[1], "--test") == 0)
        return runTests();
    if (argc > 1 && std::strcmp(argv[1], "--benchmark") == 0)
    {
        runBenchmarks();
        return 0;
    }

    InitWindow(Theme::SCREEN_W, Theme::SCREEN_H, "Vault Heist: The Living Vault");
    SetExitKey(KEY_NULL);
    SetTargetFPS(60);

    ScreenManager screens;
    screens.init();

    while (!WindowShouldClose() && !screens.wantsQuit())
    {
        BeginDrawing();
        ClearBackground(Theme::Bg());
        screens.frame(GetFrameTime());
        EndDrawing();
    }

    screens.shutdown();
    CloseWindow();
    return 0;
}
