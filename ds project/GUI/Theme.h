#ifndef THEME_H
#define THEME_H

#include "raylib.h"

                                                                
                                                                            
struct Theme
{
    static constexpr int SCREEN_W = 1280;
    static constexpr int SCREEN_H = 720;
    static constexpr int TOP_H = 56;                   
    static constexpr int RIGHT_W = 372;                       
    static constexpr int BOTTOM_H = 48;                               

    static constexpr float NODE_R = 22.0f;                         
    static constexpr float H_GAP = 50.0f;                                     
    static constexpr float V_GAP = 78.0f;                                    

                                                      
    static Rectangle Canvas()
    {
        return Rectangle{ 0.0f, (float)TOP_H, (float)(SCREEN_W - RIGHT_W),
                          (float)(SCREEN_H - TOP_H - BOTTOM_H) };
    }
    static Rectangle SidePanel()
    {
        return Rectangle{ (float)(SCREEN_W - RIGHT_W), (float)TOP_H, (float)RIGHT_W,
                          (float)(SCREEN_H - TOP_H) };
    }
    static Rectangle Toolbar()
    {
        return Rectangle{ 0.0f, (float)(SCREEN_H - BOTTOM_H), (float)(SCREEN_W - RIGHT_W), (float)BOTTOM_H };
    }

                                                                                      
                                                     
    static Color Bg()        { return Color{ 16, 14, 28, 255 }; }
    static Color Panel()     { return Color{ 30, 27, 48, 255 }; }
    static Color PanelEdge() { return Color{ 82, 72, 120, 255 }; }
    static Color Text()      { return Color{ 236, 232, 246, 255 }; }
    static Color TextDim()   { return Color{ 150, 144, 176, 255 }; }
    static Color Node()      { return Color{ 62, 56, 98, 255 }; }
    static Color Edge()      { return Color{ 120, 112, 160, 255 }; }
    static Color Green()     { return Color{ 70, 190, 110, 255 }; }
    static Color Yellow()    { return Color{ 235, 200, 70, 255 }; }
    static Color Red()       { return Color{ 225, 75, 80, 255 }; }
    static Color Blue()      { return Color{ 80, 150, 240, 255 }; }
    static Color Grey()      { return Color{ 95, 95, 110, 255 }; }
    static Color Gold()      { return Color{ 245, 190, 40, 255 }; }
    static Color Button()    { return Color{ 52, 46, 86, 255 }; }
    static Color ButtonHot() { return Color{ 86, 74, 140, 255 }; }

    static Color Alpha(Color c, float a)
    {
        if (a < 0.0f) a = 0.0f;
        if (a > 1.0f) a = 1.0f;
        c.a = (unsigned char)(255.0f * a);
        return c;
    }

    static Color Mix(Color a, Color b, float t)
    {
        if (t < 0.0f) t = 0.0f;
        if (t > 1.0f) t = 1.0f;
        return Color{ (unsigned char)(a.r + (b.r - a.r) * t), (unsigned char)(a.g + (b.g - a.g) * t),
                      (unsigned char)(a.b + (b.b - a.b) * t), (unsigned char)(a.a + (b.a - a.a) * t) };
    }
};

                                                              
struct Settings
{
    float animSpeed;              
    bool showTags;                                                      
    float textScale;                                           

    Settings() : animSpeed(1.0f), showTags(true), textScale(1.25f) {}
};

#endif
