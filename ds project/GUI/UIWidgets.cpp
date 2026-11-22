#include "UIWidgets.h"
#include "Theme.h"
#include "LevelManager.h"
#include <cstdlib>
#include <string>

                                                                              
namespace
{
    struct FontHolder
    {
        Font font;
        bool loaded;
        float userScale;
        FontHolder() : loaded(false), userScale(1.4f) { font = Font{}; }
    };

    FontHolder& holder()
    {
        static FontHolder h;
        return h;
    }

                                                                                                          
    int px(int size)
    {
        FontHolder& h = holder();
        float scale = h.loaded ? h.userScale : 1.0f;
        int v = (int)(size * scale + 0.5f);
        return v < 8 ? 8 : v;
    }

    void drawStr(const char* text, int x, int y, int pixelSize, Color c)
    {
        FontHolder& h = holder();
        if (h.loaded) DrawTextEx(h.font, text, Vector2{ (float)x, (float)y }, (float)pixelSize, 0.0f, c);
        else DrawText(text, x, y, pixelSize, c);
    }

    int measureStr(const char* text, int pixelSize)
    {
        FontHolder& h = holder();
        if (h.loaded) return (int)(MeasureTextEx(h.font, text, (float)pixelSize, 0.0f).x + 0.5f);
        return MeasureText(text, pixelSize);
    }
}

void UI::LoadFonts()
{
    FontHolder& h = holder();
    if (h.loaded) return;

    std::string bundledFontPath = LevelManager::FindData("data/fonts/JollyLodger-Regular.ttf");
    if (!bundledFontPath.empty() && FileExists(bundledFontPath.c_str()))
    {
        Font f = LoadFontEx(bundledFontPath.c_str(), 64, NULL, 0);
        if (f.texture.id > 0)
        {
            SetTextureFilter(f.texture, TEXTURE_FILTER_BILINEAR);
            h.font = f;
            h.loaded = true;
            return;
        }
    }

    const char* candidates[7] = {
        "C:/Windows/Fonts/segoeui.ttf", "C:/Windows/Fonts/calibri.ttf", "C:/Windows/Fonts/arial.ttf",
        "C:/Windows/Fonts/tahoma.ttf", "/usr/share/fonts/truetype/dejavu/DejaVuSans.ttf",
        "/System/Library/Fonts/Helvetica.ttc", "/Library/Fonts/Arial.ttf" };
    for (int i = 0; i < 7; i++)
    {
        if (!FileExists(candidates[i])) continue;
        Font f = LoadFontEx(candidates[i], 64, NULL, 0);                                          
        if (f.texture.id > 0)
        {
            SetTextureFilter(f.texture, TEXTURE_FILTER_BILINEAR);
            h.font = f;
            h.loaded = true;
            return;
        }
    }
}

bool UI::Hover(Rectangle r)
{
    return CheckCollisionPointRec(GetMousePosition(), r);
}

bool UI::Clicked(Rectangle r)
{
    return IsMouseButtonPressed(MOUSE_BUTTON_LEFT) && Hover(r);
}

std::string UI::Num(int n)
{
    return std::to_string(n);
}

void UI::SetTextScale(float scale)
{
    if (scale < 1.0f) scale = 1.0f;
    if (scale > 1.8f) scale = 1.8f;
    holder().userScale = scale;
}

float UI::GetTextScale()
{
    return holder().userScale;
}

int UI::LineHeight(int size)
{
    return px(size) + 5;
}

int UI::TextWidth(const std::string& t, int size)
{
    return measureStr(t.c_str(), px(size));
}

void UI::Text(const std::string& t, float x, float y, int size, Color c)
{
    drawStr(t.c_str(), (int)x, (int)y, px(size), c);
}

void UI::TextCentered(const std::string& t, Rectangle r, int size, Color c)
{
    int p = px(size);
    while (p > 8 && measureStr(t.c_str(), p) > r.width - 4) p--;                                                
    int w = measureStr(t.c_str(), p);
    drawStr(t.c_str(), (int)(r.x + (r.width - w) / 2), (int)(r.y + (r.height - p) / 2), p, c);
}

bool UI::Button(Rectangle r, const char* label, bool enabled, bool selected, int fontSize, float roundness, bool drawBorder)
{
    bool hot = enabled && Hover(r);
    Color fill = !enabled ? Theme::Alpha(Theme::Button(), 0.5f)
        : selected ? Theme::Mix(Theme::ButtonHot(), Theme::Gold(), 0.35f)
        : hot ? Theme::ButtonHot() : Theme::Button();
    DrawRectangleRounded(r, roundness, 6, fill);
    if (drawBorder)
        DrawRectangleLinesEx(r, selected ? 2.0f : 1.0f, selected ? Theme::Gold() : Theme::PanelEdge());
    UI::TextCentered(label, r, fontSize, enabled ? Theme::Text() : Theme::TextDim());
    return enabled && hot && IsMouseButtonPressed(MOUSE_BUTTON_LEFT);
}

void UI::Panel(Rectangle r, const char* title)
{
    DrawRectangleRounded(r, 0.03f, 6, Theme::Panel());
    DrawRectangleLinesEx(r, 1.0f, Theme::PanelEdge());
    if (title)
        UI::Text(title, r.x + 10, r.y + 6, 16, Theme::Gold());
}

float UI::WrappedText(const std::string& text, Rectangle r, int size, Color c)
{
    int p = px(size);
    float y = r.y;
    std::string line;
    std::string word;
    size_t i = 0;
    while (i <= text.size())
    {
        char ch = (i < text.size()) ? text[i] : ' ';
        bool forced = (ch == '\n');
        if (ch == ' ' || forced || i == text.size())
        {
            if (!word.empty())
            {
                std::string test = line.empty() ? word : line + " " + word;
                if (measureStr(test.c_str(), p) > r.width && !line.empty())
                {
                    drawStr(line.c_str(), (int)r.x, (int)y, p, c);
                    y += p + 4;
                    line = word;
                }
                else
                    line = test;
                word.clear();
            }
            if (forced)
            {
                drawStr(line.c_str(), (int)r.x, (int)y, p, c);
                y += p + 4;
                line.clear();
            }
        }
        else
            word += ch;
        i++;
    }
    if (!line.empty())
    {
        drawStr(line.c_str(), (int)r.x, (int)y, p, c);
        y += p + 4;
    }
    return y;
}

void UI::Tooltip(Vector2 mouse, const std::string& text)
{
    const int size = px(16);
    int widest = 0;
    int lines = 1;
    std::string cur;
    for (size_t i = 0; i <= text.size(); i++)
    {
        if (i == text.size() || text[i] == '\n')
        {
            int w = measureStr(cur.c_str(), size);
            if (w > widest) widest = w;
            cur.clear();
            if (i < text.size()) lines++;
        }
        else
            cur += text[i];
    }
    float w = (float)widest + 16;
    float h = (float)lines * (size + 4) + 10;
    float x = mouse.x + 16;
    float y = mouse.y + 16;
    if (x + w > Theme::SCREEN_W) x = mouse.x - w - 8;
    if (y + h > Theme::SCREEN_H) y = mouse.y - h - 8;
    DrawRectangleRounded(Rectangle{ x, y, w, h }, 0.15f, 6, Color{ 10, 8, 20, 240 });
    DrawRectangleLinesEx(Rectangle{ x, y, w, h }, 1.0f, Theme::Gold());

    cur.clear();
    float ty = y + 5;
    for (size_t i = 0; i <= text.size(); i++)
    {
        if (i == text.size() || text[i] == '\n')
        {
            drawStr(cur.c_str(), (int)(x + 8), (int)ty, size, Theme::Text());
            ty += size + 4;
            cur.clear();
        }
        else
            cur += text[i];
    }
}

                                                                               
void NumberInput::setValue(int v) { text = std::to_string(v); }
bool NumberInput::hasValue() const { return !text.empty() && text != "-"; }
int  NumberInput::value(int fallback) const { return hasValue() ? std::atoi(text.c_str()) : fallback; }
void NumberInput::clear() { text.clear(); fresh = false; }

void NumberInput::frame(Rectangle r, const char* label)
{
    entered = false;

    if (IsMouseButtonPressed(MOUSE_BUTTON_LEFT) && !keepFocus)
    {
        bool was = focused;
        focused = UI::Hover(r);
        if (focused && !was) fresh = true;                                               
    }
    keepFocus = false;

    if (focused)
    {
        int ch = GetCharPressed();
        while (ch > 0)
        {
            if (fresh && ((ch >= '0' && ch <= '9') || ch == '-')) { text.clear(); fresh = false; }
            if (((ch >= '0' && ch <= '9') || (ch == '-' && text.empty())) && text.size() < 9)
                text += (char)ch;
            ch = GetCharPressed();
        }
        if (IsKeyPressed(KEY_BACKSPACE) && !text.empty())
        {
            if (fresh) text.clear();
            else text.erase(text.size() - 1);
            fresh = false;
        }
        if (IsKeyPressed(KEY_ENTER) || IsKeyPressed(KEY_KP_ENTER))
            entered = true;
    }

    int lp = px(16), vp = px(18);
    drawStr(label, (int)r.x - measureStr(label, lp) - 8, (int)(r.y + (r.height - lp) / 2), lp, Theme::TextDim());
    DrawRectangleRec(r, Color{ 12, 10, 22, 255 });
    DrawRectangleLinesEx(r, focused ? 2.0f : 1.0f, focused ? Theme::Gold() : Theme::PanelEdge());
    std::string shown = text;
    if (focused && ((int)(GetTime() * 2.0) % 2 == 0)) shown += "|";
    drawStr(shown.c_str(), (int)r.x + 8, (int)(r.y + (r.height - vp) / 2), vp, Theme::Text());
}
