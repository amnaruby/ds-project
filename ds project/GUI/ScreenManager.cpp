#include "ScreenManager.h"
#include "UIWidgets.h"
#include "../model/AVL.h"
#include "../model/Validator.h"
#include "../model/EventLog.h"
#include "LayoutEngine.h"
#include "Renderer.h"
#include "AnimationController.h"

static void copyStr(char* dst, const char* src, int maxLen)
{
    int i = 0;
    while (src[i] != '\0' && i < maxLen - 1)
    {
        dst[i] = src[i];
        i++;
    }
    dst[i] = '\0';
}

static void appendStr(char* dst, const char* src, int maxLen)
{
    int i = 0;
    while (dst[i] != '\0' && i < maxLen - 1) i++;
    int j = 0;
    while (src[j] != '\0' && i < maxLen - 1)
    {
        dst[i++] = src[j++];
    }
    dst[i] = '\0';
}

static void appendInt(char* dst, int val, int maxLen)
{
    char numBuf[32];
    if (val == 0)
    {
        appendStr(dst, "0", maxLen);
        return;
    }
    bool neg = false;
    unsigned int u = 0;
    if (val < 0)
    {
        neg = true;
        u = (unsigned int)(-(val + 1)) + 1u;
    }
    else
    {
        u = (unsigned int)val;
    }
    int pos = 0;
    while (u > 0 && pos < 30)
    {
        numBuf[pos++] = (char)('0' + (u % 10u));
        u /= 10u;
    }
    if (neg && pos < 30) numBuf[pos++] = '-';
    numBuf[pos] = '\0';

    char rev[32];
    for (int k = 0; k < pos; k++) rev[k] = numBuf[pos - 1 - k];
    rev[pos] = '\0';
    appendStr(dst, rev, maxLen);
}

ScreenManager::ScreenManager()
{
    current = Scr::MENU;
    quitRequested = false;
    backgroundMusic = Music{};
    audioDeviceReady = false;
    musicLoaded = false;
    musicEnabled = false;
}

void ScreenManager::init()
{
    UI::LoadFonts();
    UI::SetTextScale(settings.textScale);
    levels.loadAll();
    board.load(levels.dataPath("data/leaderboard.txt"));
    menu.loadBackground();
    campaign.loadBackground();
    InitAudioDevice();
    audioDeviceReady = IsAudioDeviceReady();
    if (audioDeviceReady)
    {
        std::string musicPath = LevelManager::FindData("data/audio/background.mp3");
        const char* prefixes[] = { "ds project/", "../ds project/", "../../ds project/", "../../../ds project/" };
        for (int i = 0; musicPath.empty() && i < 4; i++)
        {
            std::string candidate = std::string(prefixes[i]) + "data/audio/background.mp3";
            if (FileExists(candidate.c_str())) musicPath = candidate;
        }
        if (!musicPath.empty())
        {
            backgroundMusic = LoadMusicStream(musicPath.c_str());
            musicLoaded = true;
            backgroundMusic.looping = true;
            SetMusicVolume(backgroundMusic, 0.45f);
            PlayMusicStream(backgroundMusic);
            musicEnabled = true;
        }
    }
}

void ScreenManager::shutdown()
{
    menu.unloadBackground();
    campaign.unloadBackground();
    if (musicLoaded)
    {
        StopMusicStream(backgroundMusic);
        UnloadMusicStream(backgroundMusic);
        musicLoaded = false;
    }
    if (audioDeviceReady)
    {
        CloseAudioDevice();
        audioDeviceReady = false;
    }
}

void ScreenManager::startLevel(int index)
{
    bool nextExists = false;
    for (int j = index + 1; j < levels.count(); j++)
    {
        if (levels.get(j).playable())
        {
            nextExists = true;
            break;
        }
    }
    level.start(levels.get(index), index, nextExists, &settings);
    current = Scr::LEVEL;
}

void ScreenManager::goTo(int screen)
{
    if (screen == Scr::QUIT)
    {
        quitRequested = true;
        return;
    }
    if (screen == Scr::SANDBOX) sandbox.start(&settings);
    if (screen == Scr::ENDLESS) endless.start();
    if (screen == Scr::LEVEL) startLevel(campaign.selected());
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
    menu.drawBackground(0.62f);
    UI::TextCentered("SETTINGS", Rectangle{ 0, 60, (float)Theme::SCREEN_W, 50 }, 40, Theme::Gold());
    float cx = Theme::SCREEN_W / 2.0f;

    UI::Text("Animation speed: " + UI::Num((int)(settings.animSpeed * 100)) + "%", cx - 200, 200, 24, Theme::Text());
    if (UI::Button(Rectangle{ cx + 110, 192, 44, 40 }, "-"))
    {
        settings.animSpeed /= 1.5f;
        if (settings.animSpeed < 0.25f) settings.animSpeed = 0.25f;
    }
    if (UI::Button(Rectangle{ cx + 160, 192, 44, 40 }, "+"))
    {
        settings.animSpeed *= 1.5f;
        if (settings.animSpeed > 4.0f) settings.animSpeed = 4.0f;
    }

    UI::Text("Text size: " + UI::Num((int)(settings.textScale * 100 + 0.5f)) + "%", cx - 200, 270, 24, Theme::Text());
    if (UI::Button(Rectangle{ cx + 110, 262, 44, 40 }, "-"))
    {
        settings.textScale -= 0.1f;
        if (settings.textScale < 1.0f) settings.textScale = 1.0f;
        UI::SetTextScale(settings.textScale);
    }
    if (UI::Button(Rectangle{ cx + 160, 262, 44, 40 }, "+"))
    {
        settings.textScale += 0.1f;
        if (settings.textScale > 1.8f) settings.textScale = 1.8f;
        UI::SetTextScale(settings.textScale);
    }

    UI::Text("Background music", cx - 200, 352, 24, Theme::Text());
    Vector2 musicCheckCenter{ cx + 165, 364 };
    Rectangle musicCheckHitbox{ musicCheckCenter.x - 18, musicCheckCenter.y - 18, 36, 36 };
    if (CheckCollisionPointRec(GetMousePosition(), musicCheckHitbox) && IsMouseButtonPressed(MOUSE_BUTTON_LEFT))
    {
        musicEnabled = !musicEnabled;
        if (musicLoaded)
        {
            if (musicEnabled) ResumeMusicStream(backgroundMusic);
            else PauseMusicStream(backgroundMusic);
        }
    }
    bool musicCheckHovered = CheckCollisionPointRec(GetMousePosition(), musicCheckHitbox);
    if (musicCheckHovered) DrawCircleV(musicCheckCenter, 18.0f, Theme::ButtonHot());
    DrawCircleLines((int)musicCheckCenter.x, (int)musicCheckCenter.y, 14.0f,
        musicCheckHovered ? Theme::Gold() : Theme::PanelEdge());
    if (musicEnabled) DrawCircleV(musicCheckCenter, 7.0f, Theme::Gold());

    if (UI::Button(Rectangle{ cx - 100, 430, 200, 50 }, "Back", true, false, 22) || IsKeyPressed(KEY_ESCAPE))
    {
        next = Scr::MENU;
    }
    return next;
}

int ScreenManager::drawLeaderboard()
{
    int next = Scr::NONE;
    menu.drawBackground(0.62f);
    UI::TextCentered("LEADERBOARD", Rectangle{ 0, 40, (float)Theme::SCREEN_W, 50 }, 40, Theme::Gold());
    UI::TextCentered("Best local scores (saved in data/leaderboard.txt)", Rectangle{ 0, 92, (float)Theme::SCREEN_W, 24 }, 18, Theme::TextDim());
    float cx = Theme::SCREEN_W / 2.0f;
    Rectangle box{ cx - 260, 140, 520, 400 };
    UI::Panel(box);
    if (board.count() == 0)
    {
        UI::TextCentered("No scores yet - finish a level!", box, 20, Theme::TextDim());
    }
    for (int i = 0; i < board.count(); i++)
    {
        float y = box.y + 14 + i * 36.0f;
        UI::Text(UI::Num(i + 1) + ".", box.x + 24, y, 22, Theme::Gold());
        UI::Text(board.nameAt(i), box.x + 80, y, 22, Theme::Text());
        UI::Text(UI::Num(board.scoreAt(i)), box.x + 400, y, 22, Theme::Text());
    }
    if (UI::Button(Rectangle{ cx - 100, 580, 200, 50 }, "Back", true, false, 22) || IsKeyPressed(KEY_ESCAPE))
    {
        next = Scr::MENU;
    }
    return next;
}

void ScreenManager::frame(float dt)
{
    int next = Scr::NONE;
    if (musicLoaded && musicEnabled) UpdateMusicStream(backgroundMusic);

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
        if (next == Scr::CAMPAIGN)
        {
            current = Scr::CAMPAIGN;
            return;
        }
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
        next = endless.frame(dt, board);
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
