#ifndef CAMPAIGNMAP_H
#define CAMPAIGNMAP_H

#include "LevelManager.h"

class CampaignMap
{
private:
    int selectedLevel;

public:
    CampaignMap() : selectedLevel(0) {}
    int selected() const { return selectedLevel; }

    // Returns Scr::LEVEL when a level was chosen, Scr::MENU for back, else Scr::NONE.
    int frame(const LevelManager& levels);
};

#endif
