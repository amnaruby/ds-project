                                                                           
                                                       
                                                                           
                                                                                                  
                                                                           
#include <cstring>
#include "raylib.h"
#include "gui/ScreenManager.h"
#include "gui/Theme.h"
#include "tests/TestStats.h"

                                                                                   
                                                                                         
void runBinaryTreeTests(TestStats& t);                              
void runBSTTests(TestStats& t);                              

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
