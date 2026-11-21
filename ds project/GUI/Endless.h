#ifndef ENDLESS_H
#define ENDLESS_H

#include "raylib.h"
#include "../model/AVL.h"
#include "../model/DynArray.h"
#include "LayoutEngine.h"
#include "Renderer.h"
#include "AnimationController.h"
#include "Leaderboard.h"
#include "Theme.h"

class Endless
{
private:
    AVL tree;
    LayoutEngine layout;
    Renderer rend;
    AnimationController anim;
    DynArray<int> states;

    unsigned int rng;
    float spawnTimer;
    float survivedTime;
    float requestTimeLeft;
    int pendingOperation; // 0 = waiting, 1 = insert, 2 = delete
    int pendingKey;
    bool gameOver;
    bool scoreSaved;
    char info[160];

    int nextRand(int limit);
    void queueOperation();
    void applyPendingOperation(bool insert, Leaderboard& board);
    void endRun(Leaderboard& board, const char* message);

public:
    Endless();

    void start();
    int frame(float dt, Leaderboard& board, bool showTags);
};

#endif
