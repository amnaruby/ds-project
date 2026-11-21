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

                                                                                      
    int frame(const LevelManager& levels);
};

#endif
