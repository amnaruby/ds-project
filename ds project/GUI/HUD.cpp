#include "HUD.h"
#include "Theme.h"
#include "UIWidgets.h"
#include <algorithm>

void HUD::drawAlarm(Rectangle r, int alarm, int capacity)
{
    float frac = capacity > 0 ? (float)alarm / (float)capacity : 1.0f;
    if (frac > 1.0f) frac = 1.0f;

    const char* word = frac < 0.5f ? "SAFE" : frac < 0.8f ? "WARNING" : "DANGER";
    Color c = frac < 0.5f ? Theme::Green() : frac < 0.8f ? Theme::Yellow() : Theme::Red();

    DrawRectangleRec(r, Color{ 12, 10, 22, 255 });
    DrawRectangleRec(Rectangle{ r.x, r.y, r.width * frac, r.height }, c);
    DrawRectangleLinesEx(r, 1.0f, Theme::PanelEdge());


    if (capacity > 0 && capacity <= 40)
        for (int i = 1; i < capacity; i++)
        {
            float x = r.x + r.width * i / capacity;
            DrawLine((int)x, (int)(r.y + r.height - 5), (int)x, (int)(r.y + r.height), Theme::Alpha(Theme::Bg(), 0.8f));
        }

    std::string label = std::string("ALARM ") + UI::Num(alarm) + " / " + UI::Num(capacity) + "  " + word;
    UI::TextCentered(label, r, 16, frac < 0.5f ? Color{ 10, 20, 12, 255 } : Theme::Text());
    if (frac >= 0.5f) UI::TextCentered(label, r, 16, frac < 0.8f ? Color{ 30, 24, 0, 255 } : Theme::Text());
}

void HUD::draw(Rectangle r, const ScoreSystem& score, const std::string& levelTitle,
               const std::string& objective, float& objectiveScroll)
{
    UI::Panel(r);
    UI::Text(levelTitle, r.x + 10, r.y + 8, 20, Theme::Gold());

    drawAlarm(Rectangle{ r.x + 10, r.y + 36, r.width - 20, 24 }, score.alarm(), score.getCapacity());

    std::string line = "Score " + UI::Num(score.score()) + "   Steps " + UI::Num(score.getSteps()) +
        " (optimal " + UI::Num(score.getOptimal()) + ")   Penalties " + UI::Num(score.getPenaltyCount());
    UI::Text(line, r.x + 10, r.y + 68, 14, Theme::Text());

    Rectangle objectiveArea{ r.x + 10, r.y + 92, r.width - 30, r.height - 96 };
    float measuredBottom = UI::WrappedText(objective, objectiveArea, 15, Theme::Alpha(Theme::TextDim(), 0.0f));
    float contentHeight = measuredBottom - objectiveArea.y;
    float maxScroll = std::max(0.0f, contentHeight - objectiveArea.height);
    if (maxScroll > 0.0f && CheckCollisionPointRec(GetMousePosition(), objectiveArea))
        objectiveScroll -= GetMouseWheelMove() * 32.0f;
    objectiveScroll = std::max(0.0f, std::min(objectiveScroll, maxScroll));

    BeginScissorMode((int)objectiveArea.x, (int)objectiveArea.y,
        (int)objectiveArea.width, (int)objectiveArea.height);
    UI::WrappedText(objective,
        Rectangle{ objectiveArea.x, objectiveArea.y - objectiveScroll, objectiveArea.width, objectiveArea.height },
        15, Theme::TextDim());
    EndScissorMode();

    if (maxScroll > 0.0f)
    {
        Rectangle track{ r.x + r.width - 10, objectiveArea.y, 4, objectiveArea.height };
        DrawRectangleRounded(track, 0.8f, 4, Theme::Alpha(Theme::PanelEdge(), 0.55f));
        float thumbHeight = std::max(20.0f, track.height * track.height / contentHeight);
        float thumbTravel = track.height - thumbHeight;
        float thumbY = track.y + (maxScroll > 0.0f ? objectiveScroll / maxScroll : 0.0f) * thumbTravel;
        DrawRectangleRounded(Rectangle{ track.x, thumbY, track.width, thumbHeight },
            0.8f, 4, Theme::TextDim());
    }
}
