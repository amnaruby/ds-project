#include "CampaignMap.h"
#include "ScreenIds.h"
#include "Theme.h"
#include "UIWidgets.h"
#include <algorithm>
#include <string>

void CampaignMap::loadBackground()
{
    if (backgroundLoaded) return;

    std::string path = LevelManager::FindData("data/images/campaign.png");
    const char* prefixes[] = { "ds project/", "../ds project/", "../../ds project/", "../../../ds project/" };
    for (int i = 0; path.empty() && i < 4; i++)
    {
        std::string candidate = std::string(prefixes[i]) + "data/images/campaign.png";
        if (FileExists(candidate.c_str())) path = candidate;
    }

    if (!path.empty())
    {
        background = LoadTexture(path.c_str());
        backgroundLoaded = background.id > 0;
    }
}

void CampaignMap::unloadBackground()
{
    if (backgroundLoaded) UnloadTexture(background);
    background = Texture2D{};
    backgroundLoaded = false;
}

int CampaignMap::frame(const LevelManager& levels)
{
    int result = Scr::NONE;
    Rectangle screen{ 0, 0, (float)Theme::SCREEN_W, (float)Theme::SCREEN_H };
    if (backgroundLoaded)
    {
        float scale = std::max(screen.width / background.width, screen.height / background.height);
        float sourceWidth = screen.width / scale;
        float sourceHeight = screen.height / scale;
        Rectangle source{ (background.width - sourceWidth) / 2.0f,
            (background.height - sourceHeight) / 2.0f, sourceWidth, sourceHeight };
        DrawTexturePro(background, source, screen, Vector2{ 0, 0 }, 0.0f, WHITE);
        DrawRectangleRec(screen, Theme::Alpha(Color{ 0, 0, 0, 255 }, 0.52f));
    }
    else
    {
        DrawRectangleRec(screen, Theme::Bg());
    }
    UI::TextCentered("CAMPAIGN MAP", Rectangle{ 0, 20, (float)Theme::SCREEN_W, 54 }, 34, Theme::Gold());

    const char* actNames[4] = {
        "Act 1: The Blueprint Wing  (Binary Tree)",
        "Act 2: The Sorted Wing  (BST)",
        "Act 3: The Architect's Wing  (AVL)",
        "Act 4: The Heap Fortress  (Max Heap)" };

    Vector2 mouse = GetMousePosition();
    std::string tip;

    for (int act = 0; act < 4; act++)
    {
        float y = 170.0f + act * 132.0f;
        UI::Text(actNames[act], 60, y - 64, 20, Theme::Text());

        for (int n = 0; n < 5; n++)
        {
            int idx = act * 5 + n;
            if (idx >= levels.count()) continue;
            const LevelDef& d = levels.get(idx);
            float x = 190.0f + n * 220.0f;

            bool playable = d.playable();
            bool open = playable && levels.unlocked(idx);

            if (n > 0)
                DrawLineEx(Vector2{ x - 220.0f + 36.0f, y }, Vector2{ x - 36.0f, y }, 3.0f, Theme::PanelEdge());

            Rectangle hit{ x - 36, y - 36, 72, 72 };
            bool hover = CheckCollisionPointRec(mouse, hit);

            Color fill = !playable ? Theme::Alpha(Theme::Grey(), 0.5f)
                : !open ? Theme::Grey()
                : levels.starsOf(idx) > 0 ? Theme::Mix(Theme::Node(), Theme::Green(), 0.6f)
                : Theme::Mix(Theme::Node(), Theme::Blue(), 0.5f);
            DrawCircleV(Vector2{ x, y }, 34.0f, fill);
            DrawCircleLines((int)x, (int)y, 34.0f, hover && open ? Theme::Gold() : Theme::Text());
            if (hover && open) DrawCircleLines((int)x, (int)y, 37.0f, Theme::Gold());
            UI::TextCentered(d.id, Rectangle{ x - 34, y - 34, 68, 68 }, 22, Theme::Text());

                                                                        
            if (!playable)
                UI::TextCentered("coming soon", Rectangle{ x - 60, y + 40, 120, 16 }, 14, Theme::TextDim());
            else if (!open)
                UI::TextCentered("LOCKED", Rectangle{ x - 60, y + 40, 120, 16 }, 14, Theme::TextDim());
            else
            {
                int s = levels.starsOf(idx);
                for (int k = 0; k < 3; k++)
                {
                    Vector2 c{ x - 18 + k * 18.0f, y + 40.0f };
                    if (k < s) DrawCircleV(c, 6.0f, Theme::Gold());
                    else DrawCircleLines((int)c.x, (int)c.y, 6.0f, Theme::TextDim());
                }
                UI::TextCentered(UI::Num(s) + "/3", Rectangle{ x - 30, y + 48, 60, 14 }, 12, Theme::TextDim());
            }

            if (hover)
                tip = d.id + "  " + d.title + (playable ? (open ? "" : "\n(finish the previous level first)") : "\n(not built yet)");
            if (open && hover && IsMouseButtonPressed(MOUSE_BUTTON_LEFT))
            {
                selectedLevel = idx;
                result = Scr::LEVEL;
            }
        }
    }

    if (UI::Button(Rectangle{ 24, (float)Theme::SCREEN_H - 56, 160, 40 }, "< Main menu"))
        result = Scr::MENU;
    if (IsKeyPressed(KEY_ESCAPE)) result = Scr::MENU;

    if (!levels.error().empty())
        UI::Text("Level file problem: " + levels.error(), 200, Theme::SCREEN_H - 46, 14, Theme::Red());

    if (!tip.empty()) UI::Tooltip(mouse, tip);
    return result;
}
