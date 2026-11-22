#include "MainMenu.h"
#include "ScreenIds.h"
#include "Theme.h"
#include "UIWidgets.h"
#include "LevelManager.h"
#include "raylib.h"
#include <algorithm>
#include <string>

static std::string findMenuAsset(const char* relativePath)
{
    std::string path = LevelManager::FindData(relativePath);
    if (!path.empty()) return path;

    const char* prefixes[] = { "ds project/", "../ds project/", "../../ds project/", "../../../ds project/" };
    for (int i = 0; i < 4; i++)
    {
        std::string candidate = std::string(prefixes[i]) + relativePath;
        if (FileExists(candidate.c_str())) return candidate;
    }
    return "";
}

MainMenu::MainMenu()
    : background{}, selector{}, backgroundLoaded(false), selectorLoaded(false),
      keyboardSelectionActive(false), selectedOption(0) {}

void MainMenu::loadBackground()
{
    if (!backgroundLoaded)
    {
        std::string path = findMenuAsset("data/images/bg.png");
        if (!path.empty())
        {
            background = LoadTexture(path.c_str());
            backgroundLoaded = background.id > 0;
        }
    }

    if (!selectorLoaded)
    {
        std::string path = findMenuAsset("data/images/arrow.png");
        if (!path.empty())
        {
            selector = LoadTexture(path.c_str());
            selectorLoaded = selector.id > 0;
        }
    }
}

void MainMenu::unloadBackground()
{
    if (backgroundLoaded) UnloadTexture(background);
    if (selectorLoaded) UnloadTexture(selector);
    background = Texture2D{};
    selector = Texture2D{};
    backgroundLoaded = false;
    selectorLoaded = false;
}

void MainMenu::drawBackground(float overlayAlpha)
{
    Rectangle screen{ 0, 0, (float)Theme::SCREEN_W, (float)Theme::SCREEN_H };
    if (backgroundLoaded)
    {
        float scale = std::max(screen.width / background.width, screen.height / background.height);
        float sourceWidth = screen.width / scale;
        float sourceHeight = screen.height / scale;
        Rectangle source{ (background.width - sourceWidth) / 2.0f,
            (background.height - sourceHeight) / 2.0f, sourceWidth, sourceHeight };
        DrawTexturePro(background, source, screen, Vector2{ 0, 0 }, 0.0f, WHITE);
        DrawRectangleRec(screen, Theme::Alpha(Color{ 0, 0, 0, 255 }, overlayAlpha));
    }
    else
    {
        DrawRectangleRec(screen, Theme::Bg());
    }
}

int MainMenu::frame()
{
    float cx = Theme::SCREEN_W / 2.0f;
    drawBackground(0.48f);

    Vector2 mouseDelta = GetMouseDelta();
    if (mouseDelta.x != 0.0f || mouseDelta.y != 0.0f || IsMouseButtonPressed(MOUSE_BUTTON_LEFT))
        keyboardSelectionActive = false;
    if (IsKeyPressed(KEY_DOWN))
    {
        selectedOption = (selectedOption + 1) % 6;
        keyboardSelectionActive = true;
    }
    if (IsKeyPressed(KEY_UP))
    {
        selectedOption = (selectedOption + 5) % 6;
        keyboardSelectionActive = true;
    }

    const char* names[6] = { "Campaign", "Endless Mode", "Sandbox", "Leaderboard", "Settings", "Quit" };
    int targets[6] = { Scr::CAMPAIGN, Scr::ENDLESS, Scr::SANDBOX, Scr::LEADERBOARD, Scr::SETTINGS, Scr::QUIT };

    int result = Scr::NONE;
    for (int i = 0; i < 6; i++)
    {
        Rectangle r{ cx - 160, 220.0f + i * 70.0f, 320, 54 };
        if (!keyboardSelectionActive && UI::Hover(r)) selectedOption = i;
        if (UI::Button(r, names[i], true, false, 24, 0.72f, false))
        {
            selectedOption = i;
            result = targets[i];
        }
    }

    UI::TextCentered("VAULT HEIST", Rectangle{ 0, 60, (float)Theme::SCREEN_W, 70 }, 64, Theme::Gold());
    UI::TextCentered("The Living Vault  -  a data structures puzzle game", Rectangle{ 0, 130, (float)Theme::SCREEN_W, 30 }, 22, Theme::TextDim());

    if (selectorLoaded)
    {
        float y = 220.0f + selectedOption * 70.0f + 11.0f;
        DrawTexturePro(selector,
            Rectangle{ 0, 0, (float)selector.width, (float)selector.height },
            Rectangle{ cx - 215.0f, y, 42.0f, 30.0f }, Vector2{ 0, 0 }, 0.0f, WHITE);
    }

    if (IsKeyPressed(KEY_ENTER) || IsKeyPressed(KEY_KP_ENTER)) result = targets[selectedOption];

    UI::TextCentered("Mouse: hover and click   |   Up/Down: select   |   Enter: open",
        Rectangle{ 0, (float)Theme::SCREEN_H - 36, (float)Theme::SCREEN_W, 24 }, 16, Theme::TextDim());
    return result;
}
