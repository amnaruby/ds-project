#ifndef HUD_H
#define HUD_H

#include <string>
#include "raylib.h"
#include "ScoreSystem.h"

class HUD
{
public:
    static void draw(Rectangle r, const ScoreSystem& score, const std::string& levelTitle,
                     const std::string& objective, float& objectiveScroll);
    static void drawAlarm(Rectangle r, int alarm, int capacity);
};

#endif
