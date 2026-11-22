#include "ResultScreen.h"
#include "Theme.h"
#include "UIWidgets.h"


Texture2D ResultScreen::loseBackground = {};
bool ResultScreen::backgroundLoaded = false;
bool ResultScreen::backgroundAttempted = false;

int ResultScreen::frame(const LevelResult& r)
{
    if (!r.success)
    {
        loadBackground();

        if (backgroundLoaded)
        {
            DrawTexturePro(
                loseBackground,
                Rectangle{ 0, 0, (float)loseBackground.width, (float)loseBackground.height },
                Rectangle{ 0, 0, (float)Theme::SCREEN_W, (float)Theme::SCREEN_H },
                Vector2{ 0, 0 },
                0.0f,
                WHITE
            );

            DrawRectangle(0, 0, Theme::SCREEN_W, Theme::SCREEN_H,
                Color{ 0, 0, 0, 110 });
        }
    }

    int result = -1;
    float cx = Theme::SCREEN_W / 2.0f;

    UI::TextCentered(r.success ? "LEVEL COMPLETE" : "ALARM FULL - YOU WERE CAUGHT",
        Rectangle{ 0, 50, (float)Theme::SCREEN_W, 50 }, 42, r.success ? Theme::Gold() : Theme::Red());
    UI::TextCentered("Level " + r.levelId + "  -  " + r.title, Rectangle{ 0, 105, (float)Theme::SCREEN_W, 28 }, 22, Theme::TextDim());

    for (int k = 0; k < 3; k++)
    {
        Vector2 c{ cx - 70 + k * 70.0f, 190.0f };
        if (k < r.stars) DrawCircleV(c, 26.0f, Theme::Gold());
        else DrawCircleLines((int)c.x, (int)c.y, 26.0f, Theme::TextDim());
        DrawCircleLines((int)c.x, (int)c.y, 26.0f, Theme::Text());
    }
    UI::TextCentered(UI::Num(r.stars) + " / 3 stars", Rectangle{ 0, 224, (float)Theme::SCREEN_W, 24 }, 20, Theme::Text());

    Rectangle box{ cx - 230, 270, 460, 170 };
    UI::Panel(box);
    UI::Text("Steps taken:    " + UI::Num(r.steps) + "   (optimal " + UI::Num(r.optimal) + ")", box.x + 24, box.y + 20, 22, Theme::Text());
    UI::Text("Penalties:      " + UI::Num(r.penalties), box.x + 24, box.y + 60, 22, Theme::Text());
    UI::Text("Score:          " + UI::Num(r.score), box.x + 24, box.y + 100, 22, Theme::Gold());

    if (!r.outro.empty() && r.success)
        UI::WrappedText(r.outro, Rectangle{ cx - 330, 460, 660, 80 }, 18, Theme::TextDim());

    float y = Theme::SCREEN_H - 110.0f;
    if (UI::Button(Rectangle{ cx - 330, y, 200, 50 }, "Retry", true, false, 22)) result = RETRY;
    if (UI::Button(Rectangle{ cx - 100, y, 200, 50 }, "Campaign map", true, false, 22)) result = MAP;
    if (UI::Button(Rectangle{ cx + 130, y, 200, 50 }, "Next level", r.success && r.hasNext, false, 22)) result = NEXT;
    return result;
}


void ResultScreen::loadBackground()
{
    if (backgroundAttempted)
        return;

    backgroundAttempted = true;

    const std::string assetPath = "data/images/lose-background.png";

    std::string path;

    const char* prefixes[] = {
        "",
        "ds project/",
        "../ds project/",
        "../../ds project/",
        "../../../ds project/"
    };

    for (int i = 0; i < 5; i++)
    {
        std::string candidatePath = std::string(prefixes[i]) + assetPath;

        if (FileExists(candidatePath.c_str()))
        {
            path = candidatePath;
            break;
        }
    }

    if (path.empty())
        return;

    loseBackground = LoadTexture(path.c_str());
    backgroundLoaded = loseBackground.id > 0;
}

void ResultScreen::unloadBackground()
{
    if (backgroundLoaded)
    {
        UnloadTexture(loseBackground);
        loseBackground = {};
        backgroundLoaded = false;
    }

    backgroundAttempted = false;
}