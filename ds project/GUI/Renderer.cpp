#include "Renderer.h"
#include "Theme.h"
#include "UIWidgets.h"
#include <cmath>

Renderer::Renderer() : zoom(1.0f), offX(0), offY(0), autoFit(true), dragging(false) {}

void Renderer::reset()
{
    drawn.clear();
    autoFit = true;
    dragging = false;
}

int Renderer::findDrawn(int id) const
{
    for (int i = 0; i < drawn.size(); i++)
        if (drawn[i].id == id) return i;
    return -1;
}

Vector2 Renderer::toScreen(Rectangle canvas, float x, float y) const
{
    return Vector2{ canvas.x + offX + x * zoom, canvas.y + offY + y * zoom };
}

const char* Renderer::TagFor(int state)
{
    switch (state)
    {
    case AnimationController::ST_VISITED:  return "visited";
    case AnimationController::ST_CURRENT:  return "now";
    case AnimationController::ST_SKIPPED:  return "skipped";
    case AnimationController::ST_RESULT:   return "result";
    case AnimationController::ST_FOUND:    return "found";
    case AnimationController::ST_ALERT:    return "wrong!";
    case AnimationController::ST_SWAP:     return "swap";
    case AnimationController::ST_TARGET:   return "target";
    case AnimationController::ST_CORRECT:  return "ok";
    case AnimationController::ST_SELECTED: return "picked";
    }
    return "";
}

Color Renderer::ColorFor(int state)
{
    switch (state)
    {
    case AnimationController::ST_VISITED:  return Theme::Mix(Theme::Node(), Theme::Blue(), 0.55f);
    case AnimationController::ST_CURRENT:  return Theme::Blue();
    case AnimationController::ST_SKIPPED:  return Theme::Grey();
    case AnimationController::ST_RESULT:   return Theme::Green();
    case AnimationController::ST_FOUND:    return Theme::Gold();
    case AnimationController::ST_ALERT:    return Theme::Red();
    case AnimationController::ST_SWAP:     return Theme::Yellow();
    case AnimationController::ST_TARGET:   return Theme::Mix(Theme::Node(), Theme::Gold(), 0.6f);
    case AnimationController::ST_CORRECT:  return Theme::Mix(Theme::Node(), Theme::Green(), 0.7f);
    case AnimationController::ST_SELECTED: return Theme::Mix(Theme::Node(), Color{ 255, 255, 255, 255 }, 0.35f);
    }
    return Theme::Node();
}

void Renderer::handleView(Rectangle canvas, const LayoutEngine& layout)
{
    Vector2 m = GetMousePosition();
    bool inside = CheckCollisionPointRec(m, canvas);

    if (inside)
    {
        float wheel = GetMouseWheelMove();
        if (wheel != 0.0f)
        {
            float oldZoom = zoom;
            zoom *= (1.0f + wheel * 0.12f);
            if (zoom < 0.15f) zoom = 0.15f;
            if (zoom > 3.0f) zoom = 3.0f;
            // keep the world point under the mouse fixed
            float wx = (m.x - canvas.x - offX) / oldZoom;
            float wy = (m.y - canvas.y - offY) / oldZoom;
            offX = m.x - canvas.x - wx * zoom;
            offY = m.y - canvas.y - wy * zoom;
            autoFit = false;
        }
        if (IsMouseButtonPressed(MOUSE_BUTTON_LEFT) && nodeAt(m, canvas, layout) < 0)
            dragging = true;
    }
    if (dragging)
    {
        if (IsMouseButtonDown(MOUSE_BUTTON_LEFT))
        {
            Vector2 d = GetMouseDelta();
            offX += d.x;
            offY += d.y;
            if (d.x != 0.0f || d.y != 0.0f) autoFit = false;
        }
        else
            dragging = false;
    }
    if (IsKeyPressed(KEY_F)) autoFit = true;   // F = fit to screen
}

void Renderer::sync(float dt, Rectangle canvas, const LayoutEngine& layout,
                    const LayoutEngine* previous, const AnimationController* anim)
{
    float k = dt * 10.0f;
    if (k > 1.0f) k = 1.0f;

    // 1. nodes that exist in the model right now
    for (int i = 0; i < layout.count(); i++)
    {
        const NodePos& p = layout.at(i);
        int d = findDrawn(p.id);

        if (anim && !anim->isRevealed(p.id))
        {
            if (d >= 0) drawn.removeAt(d);      // keep it hidden until its INSERT event plays
            continue;
        }

        if (d < 0)
        {
            Drawn n;
            n.id = p.id;
            n.x = p.x;
            n.y = p.y;
            n.scale = 0.0f;
            n.alpha = 1.0f;
            n.ghost = false;
            n.value = p.node ? p.node->value : 0;
            if (p.node && p.node->parent)       // grow out of the parent
            {
                int pd = findDrawn(p.node->parent->id);
                if (pd >= 0) { n.x = drawn[pd].x; n.y = drawn[pd].y; }
            }
            drawn.push_back(n);
            d = drawn.size() - 1;
        }

        Drawn& n = drawn[d];
        n.ghost = false;
        n.x += (p.x - n.x) * k;
        n.y += (p.y - n.y) * k;
        n.scale += (1.0f - n.scale) * k;
        n.alpha = 1.0f;
        if (p.node) n.value = p.node->value;
    }

    // 2. nodes that disappeared from the model: keep them as ghosts until their UNLINK event plays
    for (int i = drawn.size() - 1; i >= 0; i--)
    {
        if (layout.find(drawn[i].id)) continue;
        Drawn& n = drawn[i];
        n.ghost = true;
        bool waiting = anim && anim->isUnlinkPending(n.id);
        if (!waiting)
        {
            n.alpha -= dt * 3.0f;
            n.scale *= (1.0f - dt * 2.0f);
        }
        if (n.alpha <= 0.02f) drawn.removeAt(i);
    }

    // 3. camera: smoothly fit the whole tree into the canvas while autoFit is on
    if (autoFit && layout.count() > 0)
    {
        float margin = Theme::NODE_R + 30.0f;
        float w = (layout.right() - layout.left()) + 2 * margin;
        float h = layout.bottom() + 2 * margin + 20.0f;
        float zx = canvas.width / w;
        float zy = canvas.height / h;
        float targetZoom = zx < zy ? zx : zy;
        if (targetZoom > 1.3f) targetZoom = 1.3f;
        if (targetZoom < 0.15f) targetZoom = 0.15f;
        float cx = (layout.left() + layout.right()) / 2.0f;
        float targetOffX = canvas.width / 2.0f - cx * targetZoom;
        float targetOffY = margin * targetZoom;
        float e = dt * 6.0f;
        if (e > 1.0f) e = 1.0f;
        zoom += (targetZoom - zoom) * e;
        offX += (targetOffX - offX) * e;
        offY += (targetOffY - offY) * e;
    }
    (void)previous;
}

int Renderer::nodeAt(Vector2 mouse, Rectangle canvas, const LayoutEngine& layout) const
{
    if (!CheckCollisionPointRec(mouse, canvas)) return -1;
    for (int i = 0; i < layout.count(); i++)
    {
        int d = findDrawn(layout.at(i).id);
        if (d < 0 || drawn[d].ghost || drawn[d].scale < 0.5f) continue;
        Vector2 s = toScreen(canvas, drawn[d].x, drawn[d].y);
        float r = Theme::NODE_R * zoom;
        float dx = mouse.x - s.x, dy = mouse.y - s.y;
        if (dx * dx + dy * dy <= r * r) return layout.at(i).id;
    }
    return -1;
}

void Renderer::drawTree(Rectangle canvas, const LayoutEngine& layout, const AnimationController* anim,
                        const DynArray<int>& states, const DynArray<int>* notes, bool showTags, int hoverId)
{
    BeginScissorMode((int)canvas.x, (int)canvas.y, (int)canvas.width, (int)canvas.height);

    float r = Theme::NODE_R * zoom;
    float lineW = zoom * 2.5f < 1.0f ? 1.0f : zoom * 2.5f;
    double now = GetTime();

    // ---- edges (parent -> child), drawn first so nodes cover their ends
    for (int i = 0; i < layout.count(); i++)
    {
        TreeNode* n = layout.at(i).node;
        if (!n) continue;
        int pd = findDrawn(n->id);
        if (pd < 0) continue;
        TreeNode* kids[2] = { n->left, n->right };
        for (int k = 0; k < 2; k++)
        {
            if (!kids[k]) continue;
            int cd = findDrawn(kids[k]->id);
            if (cd < 0) continue;
            int st = (kids[k]->id < states.size()) ? states[kids[k]->id] : 0;
            Color c = Theme::Edge();
            if (st == AnimationController::ST_SKIPPED) c = Theme::Alpha(Theme::Grey(), 0.5f);
            else if (st == AnimationController::ST_VISITED || st == AnimationController::ST_CURRENT ||
                st == AnimationController::ST_FOUND) c = Theme::Blue();
            Vector2 a = toScreen(canvas, drawn[pd].x, drawn[pd].y);
            Vector2 b = toScreen(canvas, drawn[cd].x, drawn[cd].y);
            DrawLineEx(a, b, lineW, Theme::Alpha(c, drawn[cd].alpha * drawn[cd].scale));
        }
    }

    // ---- nodes
    for (int i = 0; i < drawn.size(); i++)
    {
        const Drawn& d = drawn[i];
        Vector2 s = toScreen(canvas, d.x, d.y);
        float rr = r * d.scale;
        if (rr < 1.0f) continue;

        if (d.ghost)
        {
            DrawCircleV(s, rr, Theme::Alpha(Theme::Red(), 0.25f * d.alpha));
            DrawCircleLines((int)s.x, (int)s.y, rr, Theme::Alpha(Theme::Red(), d.alpha));
            int shown = d.value;
            if (anim) shown = anim->displayValue(d.id, anim->unlinkValue(d.id, d.value));
            std::string label = std::to_string(shown);
            int fs = (int)(18 * zoom * d.scale);
            if (fs >= 8) UI::TextCentered(label, Rectangle{ s.x - rr, s.y - rr, rr * 2, rr * 2 }, fs, Theme::Alpha(Theme::Text(), d.alpha));
            if (showTags && zoom > 0.5f)
                UI::TextCentered("removed", Rectangle{ s.x - 40, s.y + rr + 2, 80, 14 }, (int)(11 * zoom) < 9 ? 9 : (int)(11 * zoom), Theme::Alpha(Theme::Red(), d.alpha));
            continue;
        }

        int st = (d.id >= 0 && d.id < states.size()) ? states[d.id] : 0;
        Color fill = ColorFor(st);

        if (st == AnimationController::ST_CURRENT)
        {
            float pulse = 0.5f + 0.5f * (float)sin(now * 8.0);
            DrawCircleV(s, rr + 5.0f * zoom * (0.5f + pulse), Theme::Alpha(Theme::Blue(), 0.25f));
        }

        DrawCircleV(s, rr, fill);

        // outline: colour is never the only signal -> thicker / dashed-style outline per state
        Color edge = (d.id == hoverId) ? Theme::Gold() : Theme::Mix(fill, Color{ 255, 255, 255, 255 }, 0.45f);
        DrawCircleLines((int)s.x, (int)s.y, rr, edge);
        if (st != AnimationController::ST_NONE || d.id == hoverId)
            DrawCircleLines((int)s.x, (int)s.y, rr + 2.0f, edge);
        if (st == AnimationController::ST_SKIPPED)
            DrawLineEx(Vector2{ s.x - rr * 0.6f, s.y + rr * 0.6f }, Vector2{ s.x + rr * 0.6f, s.y - rr * 0.6f }, lineW, Theme::Alpha(Theme::Text(), 0.5f));

        // value text
        int shown = d.value;
        if (anim)
        {
            TreeNode* tn = NULL;
            const NodePos* p = layout.find(d.id);
            if (p) tn = p->node;
            if (tn) shown = anim->displayValue(d.id, tn->value);
        }
        int fs = (int)(18 * zoom);
        if (fs >= 8)
        {
            Color tc = (st == AnimationController::ST_FOUND) ? Color{ 20, 16, 30, 255 } : Theme::Text();
            UI::TextCentered(std::to_string(shown), Rectangle{ s.x - rr, s.y - rr, rr * 2, rr * 2 }, fs, tc);
        }

        // tag under the node (text next to colour)
        if (showTags && st != AnimationController::ST_NONE && zoom > 0.5f)
        {
            int ts = (int)(11 * zoom);
            if (ts < 9) ts = 9;
            UI::TextCentered(TagFor(st), Rectangle{ s.x - 40, s.y + rr + 2, 80, 14 }, ts, Theme::Text());
        }

        // optional note (for example a height) above the node
        if (notes && d.id >= 0 && d.id < notes->size() && (*notes)[d.id] >= 0)
        {
            int ns = (int)(13 * zoom);
            if (ns < 9) ns = 9;
            UI::TextCentered("h=" + std::to_string((*notes)[d.id]), Rectangle{ s.x - 30, s.y - rr - 18, 60, 14 }, ns, Theme::Gold());
        }
    }

    EndScissorMode();
}
