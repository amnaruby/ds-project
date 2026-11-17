#include "HeapView.h"
#include "Theme.h"
#include "UIWidgets.h"
#include "Renderer.h"
#include <cmath>

void HeapView::setSnapshot(const DynArray<int>& arr, int activeSize)
{
    startValues = arr;
    startActive = activeSize;
    values = arr;
    active = activeSize;
    sorted.clear();
    for (int i = 0; i < arr.size(); i++) sorted.push_back(i >= activeSize);
    layout.layoutHeap(arr.size());
}

void HeapView::replay(const AnimationController& anim)
{
    values = startValues;
    active = startActive;
    sorted.clear();
    for (int i = 0; i < values.size(); i++) sorted.push_back(i >= startActive);

    const EventLog& log = anim.getLog();
    for (int i = 0; i < anim.position() && i < log.size(); i++)
    {
        const Event& e = log.get(i);
        if (e.type == Event::HEAP_SWAP && e.a >= 0 && e.b >= 0 && e.a < values.size() && e.b < values.size())
        {
            int t = values[e.a]; values[e.a] = values[e.b]; values[e.b] = t;
        }
        else if (e.type == Event::HEAP_SIZE_CHANGE)
            active = e.newVal;
        else if (e.type == Event::MARK_SORTED && e.a >= 0 && e.a < sorted.size())
            sorted[e.a] = true;
    }
}

void HeapView::draw(Rectangle canvas, const AnimationController& anim, bool showTags)
{
    replay(anim);
    int n = values.size();
    if (n == 0)
    {
        UI::TextCentered("Empty heap - use Insert or Random", canvas, 20, Theme::TextDim());
        return;
    }

    // --- which indices are highlighted by the event that just played
    int hiA = -1, hiB = -1, rootMax = -1, heapifyAt = -1;
    bool swapEvent = false;
    const Event* cur = anim.current();
    if (cur)
    {
        if (cur->type == Event::HEAP_SWAP) { hiA = cur->a; hiB = cur->b; swapEvent = true; }
        else if (cur->type == Event::EXTRACT_MAX) rootMax = cur->a;
        else if (cur->type == Event::HEAPIFY_START) heapifyAt = cur->a;
    }
    float prog = swapEvent ? anim.stepProgress() : 1.0f;   // slide the two swapped values
    float ease = prog * prog * (3.0f - 2.0f * prog);

    BeginScissorMode((int)canvas.x, (int)canvas.y, (int)canvas.width, (int)canvas.height);

    // ================= tree view (top part) =================
    float arrayH = 120.0f;
    Rectangle treeArea{ canvas.x, canvas.y + 24, canvas.width, canvas.height - arrayH - 24 };
    UI::Text("Heap tree view", canvas.x + 10, canvas.y + 4, 16, Theme::Gold());

    float margin = Theme::NODE_R + 14.0f;
    float w = (layout.right() - layout.left()) + 2 * margin;
    float h = layout.bottom() + 2 * margin;
    float zoom = treeArea.width / w;
    float zy = treeArea.height / h;
    if (zy < zoom) zoom = zy;
    if (zoom > 1.2f) zoom = 1.2f;
    float cx = (layout.left() + layout.right()) / 2.0f;
    float ox = treeArea.x + treeArea.width / 2.0f - cx * zoom;
    float oy = treeArea.y + margin * zoom;
    float r = Theme::NODE_R * zoom;

    Vector2 mouse = GetMousePosition();
    int hover = -1;

    // positions of the tree nodes (a swapped pair slides along the edge between them)
    auto nodePos = [&](int i) -> Vector2
    {
        const NodePos* p = layout.find(i);
        return Vector2{ ox + p->x * zoom, oy + p->y * zoom };
    };

    // edges + invalid-relationship markers
    for (int i = 1; i < active && i < n; i++)
    {
        int par = (i - 1) / 2;
        Vector2 a = nodePos(par), b = nodePos(i);
        bool bad = values[i] > values[par];
        DrawLineEx(a, b, 2.0f, bad ? Theme::Red() : Theme::Edge());
        if (bad)
            UI::TextCentered("!", Rectangle{ (a.x + b.x) / 2 - 8, (a.y + b.y) / 2 - 10, 16, 20 }, 18, Theme::Red());
    }

    for (int i = 0; i < active && i < n; i++)
    {
        Vector2 s = nodePos(i);
        int shownIndex = i;
        int val = values[i];

        // slide animation: the value now at i came from the other swapped index
        if (swapEvent && prog < 1.0f && (i == hiA || i == hiB))
        {
            int from = (i == hiA) ? hiB : hiA;
            if (from >= 0 && from < active)
            {
                Vector2 f = nodePos(from);
                s.x = f.x + (s.x - f.x) * ease;
                s.y = f.y + (s.y - f.y) * ease;
            }
        }

        int st = AnimationController::ST_NONE;
        if (i == hiA || i == hiB) st = AnimationController::ST_SWAP;
        else if (i == rootMax) st = AnimationController::ST_FOUND;
        else if (i == heapifyAt) st = AnimationController::ST_CURRENT;
        else if (i == 0) st = AnimationController::ST_TARGET;     // root = the maximum

        DrawCircleV(s, r, Renderer::ColorFor(st));
        DrawCircleLines((int)s.x, (int)s.y, r, Theme::Text());
        if (st != AnimationController::ST_NONE) DrawCircleLines((int)s.x, (int)s.y, r + 2, Theme::Text());
        int fs = (int)(18 * zoom);
        if (fs >= 8) UI::TextCentered(std::to_string(val), Rectangle{ s.x - r, s.y - r, r * 2, r * 2 }, fs, Theme::Text());
        if (showTags && zoom > 0.5f)
        {
            const char* tag = (i == 0 && st == AnimationController::ST_TARGET) ? "max" : Renderer::TagFor(st);
            if (tag[0]) UI::TextCentered(tag, Rectangle{ s.x - 40, s.y + r + 2, 80, 14 }, 11, Theme::Text());
        }

        float dx = mouse.x - s.x, dy = mouse.y - s.y;
        if (dx * dx + dy * dy <= r * r) hover = shownIndex;
    }

    // ================= array view (bottom part) =================
    float cell = (canvas.width - 40) / (float)n;
    if (cell > 62.0f) cell = 62.0f;
    float arrW = cell * n;
    float ax = canvas.x + (canvas.width - arrW) / 2.0f;
    float ay = canvas.y + canvas.height - 74.0f;
    UI::Text("Array view", canvas.x + 10, ay - 46, 16, Theme::Gold());

    // region labels (text + bracket, not only colour)
    if (active > 0)
    {
        DrawLine((int)ax, (int)(ay - 8), (int)(ax + cell * active), (int)(ay - 8), Theme::Green());
        UI::Text("ACTIVE HEAP (size " + UI::Num(active) + ")", ax, ay - 28, 14, Theme::Green());
    }
    if (active < n)
    {
        DrawLine((int)(ax + cell * active), (int)(ay - 8), (int)(ax + arrW), (int)(ay - 8), Theme::Gold());
        UI::Text("SORTED REGION", ax + cell * active, ay - 28, 14, Theme::Gold());
    }

    for (int i = 0; i < n; i++)
    {
        Rectangle c{ ax + i * cell, ay, cell - 3, 38 };
        bool inHeap = i < active;
        bool isSwap = (i == hiA || i == hiB);

        Color fill = isSwap ? Theme::Mix(Theme::Node(), Theme::Yellow(), 0.7f)
            : sorted[i] ? Theme::Mix(Theme::Node(), Theme::Gold(), 0.55f)
            : inHeap ? Theme::Mix(Theme::Node(), Theme::Green(), 0.4f) : Theme::Node();

        // sliding value in the array during a swap
        float vx = 0;
        if (isSwap && prog < 1.0f)
        {
            int from = (i == hiA) ? hiB : hiA;
            vx = (from - i) * cell * (1.0f - ease);
        }

        DrawRectangleRec(c, fill);
        DrawRectangleLinesEx(c, isSwap ? 3.0f : 1.0f, isSwap ? Theme::Yellow() : Theme::PanelEdge());
        Rectangle t = c;
        t.x += vx;
        UI::TextCentered(std::to_string(values[i]), t, 18, Theme::Text());
        UI::TextCentered(UI::Num(i), Rectangle{ c.x, c.y + 40, c.width, 16 }, 12, Theme::TextDim());

        if (CheckCollisionPointRec(mouse, c)) hover = i;
    }

    EndScissorMode();

    if (hover >= 0 && hover < n)
    {
        std::string tip = "Index " + UI::Num(hover) + "   value " + UI::Num(values[hover]);
        tip += hover < active ? "\nin the ACTIVE heap" : "\nin the SORTED region";
        if (hover < active)
        {
            if (hover > 0) tip += "\nparent: index " + UI::Num((hover - 1) / 2) + " (" + UI::Num(values[(hover - 1) / 2]) + ")";
            if (2 * hover + 1 < active) tip += "\nleft child: index " + UI::Num(2 * hover + 1) + " (" + UI::Num(values[2 * hover + 1]) + ")";
            if (2 * hover + 2 < active) tip += "\nright child: index " + UI::Num(2 * hover + 2) + " (" + UI::Num(values[2 * hover + 2]) + ")";
        }
        UI::Tooltip(mouse, tip);
    }
}
