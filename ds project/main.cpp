// Vault Heist - the ONE main() of the whole project (Person A + Person B).
//   VaultHeist.exe            -> starts the game (GUI)
//   VaultHeist.exe --test     -> runs Person A's unit tests in the console
// Keep every other file free of main(): tests/testMain.cpp, GUI/Source.cpp and any benchmark main
// must NOT be part of the build (or be renamed to a function, see README).
#include <cstring>
#include "raylib.h"
#include "gui/ScreenManager.h"
#include "gui/Theme.h"
#include "tests/TestStats.h"

// Test runners written by Person A (declared here so TestStats.h need not change).
// When A adds runAVLTests / runMaxHeapTests / runBenchmarks, add one line for each here.
void runBinaryTreeTests(TestStats& t);   // tests/testBinaryTree.cpp
void runBSTTests(TestStats& t);          // tests/testBST.cpp

static int runTests()
{
    TestStats t;
    runDynArrayTests(t);
    runEventLogTests(t);
    runBinaryTreeTests(t);
    runBSTTests(t);
    t.report();
    return t.failed == 0 ? 0 : 1;
}

int main(int argc, char** argv)
{
    if (argc > 1 && std::strcmp(argv[1], "--test") == 0)
        return runTests();

    InitWindow(Theme::SCREEN_W, Theme::SCREEN_H, "Vault Heist: The Living Vault");
    SetExitKey(KEY_NULL);          // Esc means "back", it must not close the window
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

    CloseWindow();
    return 0;
}