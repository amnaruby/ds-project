#ifndef HUD_H
#define HUD_H

#include <string>
#include "raylib.h"
#include "ScoreSystem.h"

// Alarm meter, score, objective and steps. Drawn on the level screen (and reused for Act 4).
class HUD
{
public:
    static void draw(Rectangle r, const ScoreSystem& score, const std::string& levelTitle,
                     const std::string& objective);

    // Just the alarm meter bar (colour + text label, so colour is never the only signal).
    static void drawAlarm(Rectangle r, int alarm, int capacity);
};

#endif
