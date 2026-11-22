#include "HUD.h"
#include "Theme.h"
#include "UIWidgets.h"
#include <algorithm>

void HUD::drawAlarm(Rectangle alarmBounds, int alarm, int capacity)
{
    float alarmFraction = capacity > 0 ? (float)alarm / (float)capacity : 1.0f;
    if (alarmFraction > 1.0f) alarmFraction = 1.0f;

    const char* alarmStatus = alarmFraction < 0.5f ? "SAFE" : alarmFraction < 0.8f ? "WARNING" : "DANGER";
    Color alarmColor = alarmFraction < 0.5f ? Theme::Green()
        : alarmFraction < 0.8f ? Theme::Yellow() : Theme::Red();

    DrawRectangleRec(alarmBounds, Color{ 12, 10, 22, 255 });
    DrawRectangleRec(Rectangle{ alarmBounds.x, alarmBounds.y, alarmBounds.width * alarmFraction, alarmBounds.height }, alarmColor);
    DrawRectangleLinesEx(alarmBounds, 1.0f, Theme::PanelEdge());

    if (capacity > 0 && capacity <= 40)
        for (int i = 1; i < capacity; i++)
        {
            float markerX = alarmBounds.x + alarmBounds.width * i / capacity;
            DrawLine((int)markerX, (int)(alarmBounds.y + alarmBounds.height - 5),
                (int)markerX, (int)(alarmBounds.y + alarmBounds.height), Theme::Alpha(Theme::Bg(), 0.8f));
        }

    std::string alarmLabel = std::string("ALARM ") + UI::Num(alarm) + " / " + UI::Num(capacity) + "  " + alarmStatus;
    UI::TextCentered(alarmLabel, alarmBounds, 16,
        alarmFraction < 0.5f ? Color{ 10, 20, 12, 255 } : Theme::Text());
    if (alarmFraction >= 0.5f)
        UI::TextCentered(alarmLabel, alarmBounds, 16,
            alarmFraction < 0.8f ? Color{ 30, 24, 0, 255 } : Theme::Text());
}

void HUD::draw(Rectangle panelBounds, const ScoreSystem& score, const std::string& levelTitle,
               const std::string& objective, float& objectiveScroll)
{
    UI::Panel(panelBounds);
    UI::Text(levelTitle, panelBounds.x + 10, panelBounds.y + 8, 20, Theme::Gold());

    drawAlarm(Rectangle{ panelBounds.x + 10, panelBounds.y + 36, panelBounds.width - 20, 24 },
        score.alarm(), score.getCapacity());

    std::string scoreSummary = "Score " + UI::Num(score.score()) + "   Steps " + UI::Num(score.getSteps()) +
        " (optimal " + UI::Num(score.getOptimal()) + ")   Penalties " + UI::Num(score.getPenaltyCount());
    UI::Text(scoreSummary, panelBounds.x + 10, panelBounds.y + 68, 14, Theme::Text());

    Rectangle objectiveArea{ panelBounds.x + 10, panelBounds.y + 92,
        panelBounds.width - 30, panelBounds.height - 96 };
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
        Rectangle track{ panelBounds.x + panelBounds.width - 10, objectiveArea.y, 4, objectiveArea.height };
        DrawRectangleRounded(track, 0.8f, 4, Theme::Alpha(Theme::PanelEdge(), 0.55f));
        float thumbHeight = std::max(20.0f, track.height * track.height / contentHeight);
        float thumbTravel = track.height - thumbHeight;
        float thumbY = track.y + (maxScroll > 0.0f ? objectiveScroll / maxScroll : 0.0f) * thumbTravel;
        DrawRectangleRounded(Rectangle{ track.x, thumbY, track.width, thumbHeight },
            0.8f, 4, Theme::TextDim());
    }
}
