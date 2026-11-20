#ifndef SCREENMANAGER_H
#define SCREENMANAGER_H
#include "Endless.h"
#include "ScreenIds.h"
#include "Theme.h"
#include "LevelManager.h"
#include "Leaderboard.h"
#include "MainMenu.h"
#include "CampaignMap.h"
#include "LevelScreen.h"
#include "ResultScreen.h"
#include "Sandbox.h"

// The screen state machine: owns every screen and decides which one is shown.
class ScreenManager
{
private:
    int current;
    bool quitRequested;

    Endless endless;
    Settings settings;
    LevelManager levels;
    Leaderboard board;
    MainMenu menu;
    CampaignMap campaign;
    LevelScreen level;
    ResultScreen resultScreen;
    LevelResult lastResult;
    Sandbox sandbox;

    void goTo(int screen);
    void startLevel(int index);
    void drawPlaceholder(const char* title, const char* text);
    int  drawSettings();
    int  drawLeaderboard();

public:
    ScreenManager();
    void init();                 // loads levels, progress and the leaderboard
    void frame(float dt);        // update + draw the current screen
    bool wantsQuit() const { return quitRequested; }
};

#endif
