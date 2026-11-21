#ifndef ANIMATIONCONTROLLER_H
#define ANIMATIONCONTROLLER_H

#include "../model/EventLog.h"
#include "../model/TreeNode.h"
#include "../model/DynArray.h"

                                                                                              
                                                                               
                                                            
                                                  
                                           
                             
                                                                                                
class AnimationController
{
public:
                                                                         
    static constexpr int ST_NONE = 0;
    static constexpr int ST_VISITED = 1;
    static constexpr int ST_CURRENT = 2;
    static constexpr int ST_SKIPPED = 3;
    static constexpr int ST_RESULT = 4;
    static constexpr int ST_FOUND = 5;
    static constexpr int ST_ALERT = 6;
    static constexpr int ST_SWAP = 7;
    static constexpr int ST_TARGET = 8;
    static constexpr int ST_CORRECT = 9;
    static constexpr int ST_SELECTED = 10;

private:
    EventLog log;
    int index;                                            
    float timer;
    float speed;                    
    bool isPlaying;

    float stepSeconds() const { return 0.65f / speed; }
    static void setState(DynArray<int>& st, int id, int value);
    static void markSubtree(TreeNode* node, DynArray<int>& st, int value);
    static TreeNode* findNode(TreeNode* node, int id);

public:
    AnimationController();

    void load(const EventLog& newLog, bool autoPlay = true);
    void clear();
    void update(float dt);

    void play() { if (index < log.size()) isPlaying = true; }
    void pause() { isPlaying = false; }
    void toggle() { if (isPlaying) pause(); else { if (index >= log.size()) index = 0; play(); } }
    void stepForward();
    void stepBack();
    void restart();
    void finishAll();

    void setSpeed(float s);
    float getSpeed() const { return speed; }

    bool playing() const { return isPlaying; }
    bool finished() const { return index >= log.size(); }
    bool hasLog() const { return log.size() > 0; }
    int  position() const { return index; }
    int  size() const { return log.size(); }
    const EventLog& getLog() const { return log; }

                                                                                 
    float stepProgress() const;

                                                     
    const Event* current() const;

    int alarmSoFar() const;

                                                               
    void computeStates(TreeNode* root, DynArray<int>& states) const;

    bool isRevealed(int id) const;                                                                        
    bool isUnlinkPending(int id) const;                                                                  
    int  displayValue(int id, int actual) const;                                                        
    int  unlinkValue(int id, int fallback) const;                                                
};

#endif
