#ifndef CAMPAIGNMAP_H
#define CAMPAIGNMAP_H

#include "raylib.h"
#include "LevelManager.h"

class CampaignMap
{
private:
    Texture2D background;
    bool backgroundLoaded;
    int selectedLevel;

public:
    CampaignMap() : background{}, backgroundLoaded(false), selectedLevel(0) {}
    int selected() const { return selectedLevel; }
    void loadBackground();
    void unloadBackground();

                                                                                      
    int frame(const LevelManager& levels);
};

#endif
