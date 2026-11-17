#include "ScreenManager.h"
#include "UIWidgets.h"

ScreenManager::ScreenManager() : current(Scr::MENU), quitRequested(false) {}

void ScreenManager::init()
{
    UI::LoadFonts();        // smooth font instead of raylib's pixel font
    levels.loadAll();
    board.load(levels.dataPath("data/leaderboard.txt"));
}

void ScreenManager::startLevel(int index)
{
    bool nextExists = false;
    for (int j = index + 1; j < levels.count(); j++)
        if (levels.get(j).playable()) { nextExists = true; break; }
    level.start(levels.get(index), index, nextExists, &settings);
    current = Scr::LEVEL;
}

void ScreenManager::goTo(int screen)
{
    if (screen == Scr::QUIT) { quitRequested = true; return; }
    if (screen == Scr::SANDBOX) sandbox.start(&settings);
    if (screen == Scr::LEVEL) { startLevel(campaign.selected()); return; }
    current = screen;
}

void ScreenManager::drawPlaceholder(const char* title, const char* text)
{
    UI::TextCentered(title, Rectangle{ 0, 90, (float)Theme::SCREEN_W, 50 }, 40, Theme::Gold());
    UI::WrappedText(text, Rectangle{ Theme::SCREEN_W / 2.0f - 300, 220, 600, 200 }, 22, Theme::Text());
}

int ScreenManager::drawSettings()
{
    int next = Scr::NONE;
    UI::TextCentered("SETTINGS", Rectangle{ 0, 60, (float)Theme::SCREEN_W, 50 }, 40, Theme::Gold());
    float cx = Theme::SCREEN_W / 2.0f;

    UI::Text("Animation speed: " + UI::Num((int)(settings.animSpeed * 100)) + "%", cx - 200, 200, 24, Theme::Text());
    if (UI::Button(Rectangle{ cx + 110, 192, 44, 40 }, "-")) { settings.animSpeed /= 1.5f; if (settings.animSpeed < 0.25f) settings.animSpeed = 0.25f; }
    if (UI::Button(Rectangle{ cx + 160, 192, 44, 40 }, "+")) { settings.animSpeed *= 1.5f; if (settings.animSpeed > 4.0f) settings.animSpeed = 4.0f; }

    UI::Text("Text tags next to colours: " + std::string(settings.showTags ? "ON" : "OFF"), cx - 200, 270, 24, Theme::Text());
    if (UI::Button(Rectangle{ cx + 110, 262, 94, 40 }, settings.showTags ? "Turn off" : "Turn on")) settings.showTags = !settings.showTags;

    if (UI::Button(Rectangle{ cx - 100, 400, 200, 50 }, "Back", true, false, 22) || IsKeyPressed(KEY_ESCAPE)) next = Scr::MENU;
    return next;
}

int ScreenManager::drawLeaderboard()
{
    int next = Scr::NONE;
    UI::TextCentered("LEADERBOARD", Rectangle{ 0, 40, (float)Theme::SCREEN_W, 50 }, 40, Theme::Gold());
    UI::TextCentered("Best local scores (saved in data/leaderboard.txt)", Rectangle{ 0, 92, (float)Theme::SCREEN_W, 24 }, 18, Theme::TextDim());
    float cx = Theme::SCREEN_W / 2.0f;
    Rectangle box{ cx - 260, 140, 520, 400 };
    UI::Panel(box);
    if (board.count() == 0)
        UI::TextCentered("No scores yet - finish a level!", box, 20, Theme::TextDim());
    for (int i = 0; i < board.count(); i++)
    {
        float y = box.y + 14 + i * 36.0f;
        UI::Text(UI::Num(i + 1) + ".", box.x + 24, y, 22, Theme::Gold());
        UI::Text(board.nameAt(i), box.x + 80, y, 22, Theme::Text());
        UI::Text(UI::Num(board.scoreAt(i)), box.x + 400, y, 22, Theme::Text());
    }
    if (UI::Button(Rectangle{ cx - 100, 580, 200, 50 }, "Back", true, false, 22) || IsKeyPressed(KEY_ESCAPE)) next = Scr::MENU;
    return next;
}

void ScreenManager::frame(float dt)
{
    int next = Scr::NONE;

    switch (current)
    {
    case Scr::MENU:
        next = menu.frame();
        break;

    case Scr::CAMPAIGN:
        next = campaign.frame(levels);
        break;

    case Scr::LEVEL:
        next = level.frame(dt, lastResult);
        if (next == Scr::RESULT)
        {
            if (lastResult.success)
            {
                levels.setStars(lastResult.levelIndex, lastResult.stars);
                board.add("Level " + lastResult.levelId, lastResult.score);
            }
            current = Scr::RESULT;
            return;
        }
        if (next == Scr::CAMPAIGN) { current = Scr::CAMPAIGN; return; }
        next = Scr::NONE;
        break;

    case Scr::RESULT:
    {
        int choice = resultScreen.frame(lastResult);
        if (choice == ResultScreen::RETRY) startLevel(lastResult.levelIndex);
        else if (choice == ResultScreen::MAP) current = Scr::CAMPAIGN;
        else if (choice == ResultScreen::NEXT)
        {
            int j = lastResult.levelIndex + 1;
            while (j < levels.count() && !levels.get(j).playable()) j++;
            if (j < levels.count()) startLevel(j);
            else current = Scr::CAMPAIGN;
        }
        return;
    }

    case Scr::SANDBOX:
        next = sandbox.frame(dt);
        break;

    case Scr::ENDLESS:
        drawPlaceholder("ENDLESS MODE",
            "Endless survival needs the AVL tree (insert + delete with rotations and events) from Person A.\n\n"
            "It will be switched on as soon as AVL is merged. Try the Campaign or the Sandbox meanwhile.");
        if (UI::Button(Rectangle{ Theme::SCREEN_W / 2.0f - 100, 480, 200, 50 }, "Back", true, false, 22) || IsKeyPressed(KEY_ESCAPE))
            next = Scr::MENU;
        break;

    case Scr::LEADERBOARD:
        next = drawLeaderboard();
        break;

    case Scr::SETTINGS:
        next = drawSettings();
        break;
    }

    if (next != Scr::NONE) goTo(next);
}
