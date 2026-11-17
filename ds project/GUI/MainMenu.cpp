#include "MainMenu.h"
#include "ScreenIds.h"
#include "Theme.h"
#include "UIWidgets.h"
#include "raylib.h"
#include <cmath>

int MainMenu::frame()
{
    float cx = Theme::SCREEN_W / 2.0f;

    // slow floating "vault" decoration behind the title
    double t = GetTime();
    for (int i = 0; i < 7; i++)
    {
        float x = cx + (float)cos(t * 0.4 + i) * (180.0f + i * 40.0f);
        float y = 130.0f + (float)sin(t * 0.5 + i * 1.7) * 30.0f;
        DrawCircleV(Vector2{ x, y }, 10.0f + i, Theme::Alpha(Theme::Blue(), 0.10f));
    }

    UI::TextCentered("VAULT HEIST", Rectangle{ 0, 60, (float)Theme::SCREEN_W, 70 }, 64, Theme::Gold());
    UI::TextCentered("The Living Vault  -  a data structures puzzle game", Rectangle{ 0, 130, (float)Theme::SCREEN_W, 30 }, 22, Theme::TextDim());

    const char* names[6] = { "Campaign", "Endless Mode", "Sandbox", "Leaderboard", "Settings", "Quit" };
    int targets[6] = { Scr::CAMPAIGN, Scr::ENDLESS, Scr::SANDBOX, Scr::LEADERBOARD, Scr::SETTINGS, Scr::QUIT };

    int result = Scr::NONE;
    for (int i = 0; i < 6; i++)
    {
        Rectangle r{ cx - 160, 220.0f + i * 70.0f, 320, 54 };
        if (UI::Button(r, names[i], true, false, 24))
            result = targets[i];
    }
    UI::TextCentered("Mouse: click   |   Space: play/pause   |   Left/Right: step   |   Z: undo   |   H: hint   |   Esc: back",
        Rectangle{ 0, (float)Theme::SCREEN_H - 36, (float)Theme::SCREEN_W, 24 }, 16, Theme::TextDim());
    return result;
}
