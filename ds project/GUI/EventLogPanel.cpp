#include "EventLogPanel.h"
#include "Theme.h"
#include "UIWidgets.h"

void EventLogPanel::draw(Rectangle r, const EventLog& log, int played) const
{
    UI::Panel(r, "Event log");

    const int lineH = UI::LineHeight(14);
    int visible = (int)((r.height - 34) / lineH);
    if (visible < 1) visible = 1;

    int total = log.size();
    if (total == 0)
    {
        UI::Text("(no operation yet)", r.x + 10, r.y + 30, 14, Theme::TextDim());
        return;
    }

    // keep the current line visible
    int start = played - visible + 2;
    if (start > total - visible) start = total - visible;
    if (start < 0) start = 0;

    BeginScissorMode((int)r.x, (int)r.y + 26, (int)r.width, (int)r.height - 28);
    for (int i = start; i < total && i < start + visible; i++)
    {
        float y = r.y + 30 + (i - start) * lineH;
        bool current = (i == played - 1);
        bool future = (i >= played);

        if (current)
            DrawRectangleRec(Rectangle{ r.x + 4, y - 2, r.width - 8, (float)lineH }, Theme::Alpha(Theme::Blue(), 0.35f));

        std::string line = (current ? "> " : "  ") + UI::Num(i + 1) + ". " + log.describe(i);
        UI::Text(line, r.x + 8, y, 14, future ? Theme::TextDim() : Theme::Text());
    }
    EndScissorMode();
}
