#ifndef SCREENMANAGER_H
#define SCREENMANAGER_H
#include "raylib.h"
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

                                                                              
class ScreenManager
{
private:
    int current;
    bool quitRequested;
    Music backgroundMusic;
    bool audioDeviceReady;
    bool musicLoaded;
    bool musicEnabled;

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
    void init();                                                              
    void shutdown();
    void frame(float dt);                                           
    bool wantsQuit() const { return quitRequested; }
};

#endif
