#ifndef UIWIDGETS_H
#define UIWIDGETS_H

#include <string>
#include "raylib.h"

                                                                                    
struct UI
{
    static bool Hover(Rectangle r);
    static bool Clicked(Rectangle r);                                 

                                                       
    static bool Button(Rectangle r, const char* label, bool enabled = true,
                       bool selected = false, int fontSize = 18, float roundness = 0.25f,
                       bool drawBorder = true);

    static void Text(const std::string& t, float x, float y, int size, Color c);
    static void TextCentered(const std::string& t, Rectangle r, int size, Color c);
    static int  TextWidth(const std::string& t, int size);

    static void Panel(Rectangle r, const char* title = NULL);

                                                                                
    static float WrappedText(const std::string& text, Rectangle r, int size, Color c);

                                                       
    static void Tooltip(Vector2 mouse, const std::string& text);

    static std::string Num(int n);

                                                                                        
    static void LoadFonts();

                                                                                                               
    static void  SetTextScale(float scale);
    static float GetTextScale();
    static int   LineHeight(int size);                                                   
};

                                                                           
class NumberInput
{
private:
    std::string text;
    bool focused;
    bool entered;
    bool fresh;                                                         
    bool keepFocus;                                                                   

public:
    NumberInput() : focused(false), entered(false), fresh(false), keepFocus(false) {}

    void setValue(int v);
    bool hasValue() const;
    int  value(int fallback = 0) const;
    void clear();
    void setFocus(bool f) { focused = f; keepFocus = f; }
    bool isFocused() const { return focused; }
    bool enterPressed() const { return entered; }

                                                                     
    void frame(Rectangle r, const char* label);
};

#endif
