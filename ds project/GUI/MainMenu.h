#ifndef MAINMENU_H
#define MAINMENU_H

#include "raylib.h"

class MainMenu
{
private:
    Texture2D background;
    Texture2D selector;
    bool backgroundLoaded;
    bool selectorLoaded;
    bool keyboardSelectionActive;
    int selectedOption;

public:
    MainMenu();
    void loadBackground();
    void unloadBackground();
    void drawBackground(float overlayAlpha);
    int frame();
};

#endif
