#include "Endless.h"
#include "ScreenIds.h"
#include "UIWidgets.h"
#include "../model/Validator.h"
#include "../model/EventLog.h"

static void copyStr(char* dst, const char* src, int maxLen)
{
    int i = 0;
    while (src[i] != '\0' && i < maxLen - 1)
    {
        dst[i] = src[i];
        i++;
    }
    dst[i] = '\0';
}

static void appendStr(char* dst, const char* src, int maxLen)
{
    int i = 0;
    while (dst[i] != '\0' && i < maxLen - 1) i++;
    int j = 0;
    while (src[j] != '\0' && i < maxLen - 1)
    {
        dst[i++] = src[j++];
    }
    dst[i] = '\0';
}

static void appendInt(char* dst, int val, int maxLen)
{
    char numBuf[32];
    if (val == 0)
    {
        appendStr(dst, "0", maxLen);
        return;
    }

    bool neg = false;
    unsigned int u = 0;
    if (val < 0)
    {
        neg = true;
        u = (unsigned int)(-(val + 1)) + 1u;
    }
    else
    {
        u = (unsigned int)val;
    }

    int pos = 0;
    while (u > 0 && pos < 30)
    {
        numBuf[pos++] = (char)('0' + (u % 10u));
        u /= 10u;
    }
    if (neg && pos < 30) numBuf[pos++] = '-';
    numBuf[pos] = '\0';

    char rev[32];
    for (int k = 0; k < pos; k++) rev[k] = numBuf[pos - 1 - k];
    rev[pos] = '\0';
    appendStr(dst, rev, maxLen);
}

Endless::Endless()
    : rng(424242u), spawnTimer(0.0f), survivedTime(0.0f), gameOver(false), scoreSaved(false)
{
    copyStr(info, "AVL Endless Survival active.", 160);
}

int Endless::nextRand(int limit)
{
    rng = rng * 1103515245u + 12345u;
    return (int)((rng >> 16) & 0x7fff) % limit;
}

void Endless::start()
{
    tree.clear();
    tree.resetRotationCount();
    anim.clear();
    rend.reset();
    states.clear();
    rng = 424242u;
    spawnTimer = 0.0f;
    survivedTime = 0.0f;
    gameOver = false;
    scoreSaved = false;
    copyStr(info, "AVL Endless Survival active.", 160);
}

int Endless::frame(float dt, Leaderboard& board, bool showTags)
{
    int next = Scr::NONE;

    if (!gameOver)
    {
        survivedTime += dt;
        spawnTimer += dt;
        float interval = 1.6f - survivedTime * 0.02f;
        if (interval < 0.45f) interval = 0.45f;

        if (spawnTimer >= interval)
        {
            spawnTimer = 0.0f;
            int rVal = nextRand(100);
            EventLog log;

            if (tree.size() < 4 || rVal < 62)
            {
                int k = 1 + nextRand(99);
                if (tree.insert(k, &log))
                {
                    log.add(Event::DONE);
                    anim.load(log, true);
                    copyStr(info, "Inserted key ", 160);
                    appendInt(info, k, 160);
                    appendStr(info, " | rot=", 160);
                    appendInt(info, (int)tree.getRotationCount(), 160);
                }
            }
            else
            {
                int idx = 1 + nextRand(tree.size());
                AVLNode* victim = tree.kth(idx);
                if (victim && tree.remove(victim->key, &log))
                {
                    log.add(Event::DONE);
                    anim.load(log, true);
                    copyStr(info, "Removed key ", 160);
                    appendInt(info, victim->key, 160);
                    appendStr(info, " | rot=", 160);
                    appendInt(info, (int)tree.getRotationCount(), 160);
                }
            }

            if (!Validator::validateAVL(tree))
            {
                gameOver = true;
                scoreSaved = true;
                board.add("Endless AVL", (int)(survivedTime * 25.0f));
                copyStr(info, "AVL validation failed. Game over.", 160);
            }
        }
    }

    anim.update(dt);
    layout.layoutTree((TreeNode*)tree.getRoot());

    Rectangle canvas = Theme::Canvas();
    DrawRectangleRec(canvas, Color{ 10, 8, 20, 255 });
    rend.handleView(canvas, layout);
    rend.sync(dt, canvas, layout, NULL, &anim);
    anim.computeStates((TreeNode*)tree.getRoot(), states);
    rend.drawTree(canvas, layout, &anim, states, NULL, showTags, -1);

    UI::TextCentered("ENDLESS AVL SURVIVAL", Rectangle{ 0, 24, (float)Theme::SCREEN_W, 40 }, 34, Theme::Gold());
    UI::Text("Survived: " + UI::Num((int)survivedTime) + "s   Nodes: " + UI::Num(tree.size()) + "   Rotations: " + UI::Num((int)tree.getRotationCount()), 36, 74, 20, Theme::Text());
    UI::Text(info, 36, 102, 16, gameOver ? Theme::Red() : Theme::TextDim());

    UI::WrappedText("Watch the AVL tree survive a stream of random inserts and deletes that gets faster every second. "
        "Score = seconds survived x 25. Press Back to bank your score on the leaderboard.",
        Rectangle{ 36, 132, 520, 80 }, 15, Theme::TextDim());

    float cx = Theme::SCREEN_W / 2.0f;
    if (gameOver && UI::Button(Rectangle{ cx - 220, (float)Theme::SCREEN_H - 76, 180, 46 }, "Restart"))
    {
        start();
    }
    if (UI::Button(Rectangle{ cx + 40, (float)Theme::SCREEN_H - 76, 180, 46 }, "Back") || IsKeyPressed(KEY_ESCAPE))
    {
        if (!scoreSaved && survivedTime >= 1.0f)          // leaving ends the run: bank the score
        {
            board.add("Endless AVL", (int)(survivedTime * 25.0f));
            scoreSaved = true;
        }
        next = Scr::MENU;
    }

    return next;
}