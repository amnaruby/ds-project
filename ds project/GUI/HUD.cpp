#include "HUD.h"
#include "Theme.h"
#include "UIWidgets.h"

void HUD::drawAlarm(Rectangle r, int alarm, int capacity)
{
    float frac = capacity > 0 ? (float)alarm / (float)capacity : 1.0f;
    if (frac > 1.0f) frac = 1.0f;

    const char* word = frac < 0.5f ? "SAFE" : frac < 0.8f ? "WARNING" : "DANGER";
    Color c = frac < 0.5f ? Theme::Green() : frac < 0.8f ? Theme::Yellow() : Theme::Red();

    DrawRectangleRec(r, Color{ 12, 10, 22, 255 });
    DrawRectangleRec(Rectangle{ r.x, r.y, r.width * frac, r.height }, c);
    DrawRectangleLinesEx(r, 1.0f, Theme::PanelEdge());

    // tick marks every step when the meter is small enough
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
               const std::string& objective)
{
    UI::Panel(r);
    UI::Text(levelTitle, r.x + 10, r.y + 8, 20, Theme::Gold());

    drawAlarm(Rectangle{ r.x + 10, r.y + 36, r.width - 20, 24 }, score.alarm(), score.getCapacity());

    std::string line = "Score " + UI::Num(score.score()) + "   Steps " + UI::Num(score.getSteps()) +
        " (optimal " + UI::Num(score.getOptimal()) + ")   Penalties " + UI::Num(score.getPenaltyCount());
    UI::Text(line, r.x + 10, r.y + 68, 14, Theme::Text());

    UI::WrappedText(objective, Rectangle{ r.x + 10, r.y + 92, r.width - 20, r.height - 96 }, 15, Theme::TextDim());
}
