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
    int selectedScreen = Scr::NONE;
    Rectangle screenBounds{ 0, 0, (float)Theme::SCREEN_W, (float)Theme::SCREEN_H };
    if (backgroundLoaded)
    {
        float coverScale = std::max(screenBounds.width / background.width, screenBounds.height / background.height);
        float sourceWidth = screenBounds.width / coverScale;
        float sourceHeight = screenBounds.height / coverScale;
        Rectangle sourceBounds{ (background.width - sourceWidth) / 2.0f,
            (background.height - sourceHeight) / 2.0f, sourceWidth, sourceHeight };
        DrawTexturePro(background, sourceBounds, screenBounds, Vector2{ 0, 0 }, 0.0f, WHITE);
        DrawRectangleRec(screenBounds, Theme::Alpha(Color{ 0, 0, 0, 255 }, 0.52f));
    }
    else
    {
        DrawRectangleRec(screenBounds, Theme::Bg());
    }
    UI::TextCentered("CAMPAIGN MAP", Rectangle{ 0, 20, (float)Theme::SCREEN_W, 54 }, 34, Theme::Gold());

    const char* actTitles[4] = {
        "Act 1: The Blueprint Wing  (Binary Tree)",
        "Act 2: The Sorted Wing  (BST)",
        "Act 3: The Architect's Wing  (AVL)",
        "Act 4: The Heap Fortress  (Max Heap)" };

    Vector2 mousePosition = GetMousePosition();
    std::string hoveredLevelTip;

    int rowOffset = 0;
    for (int actIndex = 0; actIndex < 4; actIndex++)
    {
        int actNumber = actIndex + 1;
        int firstLevelIndex = 0;
        while (firstLevelIndex < levels.count() && levels.get(firstLevelIndex).act < actNumber)
            ++firstLevelIndex;
        int actLevelCount = 0;
        while (firstLevelIndex + actLevelCount < levels.count() &&
            levels.get(firstLevelIndex + actLevelCount).act == actNumber)
            ++actLevelCount;
        int rowsForAct = (actLevelCount + 4) / 5;

        for (int actRow = 0; actRow < rowsForAct; ++actRow)
        {
            float rowCenterY = 145.0f + (rowOffset + actRow) * 108.0f;
            if (actRow == 0)
                UI::Text(actTitles[actIndex], 60, rowCenterY - 48, 20, Theme::Text());
            int firstOnRow = actRow * 5;
            int levelsOnRow = actLevelCount - firstOnRow;
            if (levelsOnRow > 5) levelsOnRow = 5;
            for (int column = 0; column < levelsOnRow; ++column)
            {
                int levelInAct = firstOnRow + column;
                int levelIndex = firstLevelIndex + levelInAct;
                const LevelDef& level = levels.get(levelIndex);
                float levelCenterX = 190.0f + column * 220.0f;
                bool isPlayable = level.playable();
                bool isUnlocked = isPlayable && levels.unlocked(levelIndex);

                if (column > 0)
                    DrawLineEx(Vector2{ levelCenterX - 220.0f + 36.0f, rowCenterY },
                        Vector2{ levelCenterX - 36.0f, rowCenterY }, 3.0f, Theme::PanelEdge());
                Rectangle levelHitBox{ levelCenterX - 36, rowCenterY - 36, 72, 72 };
                bool isHovered = CheckCollisionPointRec(mousePosition, levelHitBox);
                Color levelColor = !isPlayable ? Theme::Alpha(Theme::Grey(), 0.5f)
                    : !isUnlocked ? Theme::Grey()
                    : levels.starsOf(levelIndex) > 0 ? Theme::Mix(Theme::Node(), Theme::Green(), 0.6f)
                    : Theme::Mix(Theme::Node(), Theme::Blue(), 0.5f);
                DrawCircleV(Vector2{ levelCenterX, rowCenterY }, 34.0f, levelColor);
                DrawCircleLines((int)levelCenterX, (int)rowCenterY, 34.0f,
                    isHovered && isUnlocked ? Theme::Gold() : Theme::Text());
                if (isHovered && isUnlocked)
                    DrawCircleLines((int)levelCenterX, (int)rowCenterY, 37.0f, Theme::Gold());
                UI::TextCentered(level.id,
                    Rectangle{ levelCenterX - 34, rowCenterY - 34, 68, 68 }, 22, Theme::Text());
                if (!isPlayable)
                    UI::TextCentered("coming soon", Rectangle{ levelCenterX - 60, rowCenterY + 40, 120, 16 }, 14, Theme::TextDim());
                else if (!isUnlocked)
                    UI::TextCentered("LOCKED", Rectangle{ levelCenterX - 60, rowCenterY + 40, 120, 16 }, 14, Theme::TextDim());
                else
                {
                    int starCount = levels.starsOf(levelIndex);
                    for (int starIndex = 0; starIndex < 3; starIndex++)
                    {
                        Vector2 starCenter{ levelCenterX - 18 + starIndex * 18.0f, rowCenterY + 40.0f };
                        if (starIndex < starCount) DrawCircleV(starCenter, 6.0f, Theme::Gold());
                        else DrawCircleLines((int)starCenter.x, (int)starCenter.y, 6.0f, Theme::TextDim());
                    }
                    UI::TextCentered(UI::Num(starCount) + "/3",
                        Rectangle{ levelCenterX - 30, rowCenterY + 48, 60, 14 }, 12, Theme::TextDim());
                }
                if (isHovered)
                    hoveredLevelTip = level.id + "  " + level.title +
                    (isPlayable ? (isUnlocked ? "" : "\n(finish the previous level first)") : "\n(not built yet)");
                if (isUnlocked && isHovered && IsMouseButtonPressed(MOUSE_BUTTON_LEFT))
                {
                    selectedLevel = levelIndex;
                    selectedScreen = Scr::LEVEL;
                }
            }
        }
        rowOffset += rowsForAct;
    }

    if (UI::Button(Rectangle{ 24, (float)Theme::SCREEN_H - 56, 160, 40 }, "< Main menu"))
        selectedScreen = Scr::MENU;
    if (IsKeyPressed(KEY_ESCAPE)) selectedScreen = Scr::MENU;

    if (!levels.error().empty())
        UI::Text("Level file problem: " + levels.error(), 200, Theme::SCREEN_H - 46, 14, Theme::Red());

    if (!hoveredLevelTip.empty()) UI::Tooltip(mousePosition, hoveredLevelTip);
    return selectedScreen;
}
