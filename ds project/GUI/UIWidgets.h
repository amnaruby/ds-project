#ifndef UIWIDGETS_H
#define UIWIDGETS_H

#include <string>
#include "raylib.h"

// Small immediate-mode widgets. Every function draws AND handles input in one call.
struct UI
{
    static bool Hover(Rectangle r);
    static bool Clicked(Rectangle r);   // left mouse pressed inside r

    // Returns true on the frame the button is clicked.
    static bool Button(Rectangle r, const char* label, bool enabled = true,
                       bool selected = false, int fontSize = 18);

    static void Text(const std::string& t, float x, float y, int size, Color c);
    static void TextCentered(const std::string& t, Rectangle r, int size, Color c);
    static int  TextWidth(const std::string& t, int size);

    static void Panel(Rectangle r, const char* title = NULL);

    // Word-wrapped text inside r. Returns the y coordinate after the last line.
    static float WrappedText(const std::string& text, Rectangle r, int size, Color c);

    // Multi-line ('\n') tooltip box next to the mouse.
    static void Tooltip(Vector2 mouse, const std::string& text);

    static std::string Num(int n);

    // Loads a normal TTF font (Segoe UI / Calibri / Arial). Call once after InitWindow.
    static void LoadFonts();

    // Text size: every size used by the GUI is multiplied by this (1.0 .. 1.8) when the smooth font is loaded.
    static void  SetTextScale(float scale);
    static float GetTextScale();
    static int   LineHeight(int size);      // height of one text line, including spacing
};

// A text box that accepts whole numbers (digits and a leading minus sign).
class NumberInput
{
private:
    std::string text;
    bool focused;
    bool entered;
    bool fresh;          // text is 'selected': the next key replaces it
    bool keepFocus;      // focus was set by code this frame (e.g. a room was clicked)

public:
    NumberInput() : focused(false), entered(false), fresh(false), keepFocus(false) {}

    void setValue(int v);
    bool hasValue() const;
    int  value(int fallback = 0) const;
    void clear();
    void setFocus(bool f) { focused = f; keepFocus = f; }
    bool isFocused() const { return focused; }
    bool enterPressed() const { return entered; }

    // Handles typing and draws the box (label is drawn on the left).
    void frame(Rectangle r, const char* label);
};

#endif
