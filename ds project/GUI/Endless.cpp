#include "Endless.h"
#include "ScreenIds.h"
#include <ctime>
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
    : rng(424242u), spawnTimer(0.0f), survivedTime(0.0f), requestTimeLeft(0.0f),
      pendingOperation(0), pendingKey(0), gameOver(false), scoreSaved(false)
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
    static unsigned int seedCounter = 0;
    rng = (unsigned int)time(NULL) + seedCounter++;
    spawnTimer = 0.0f;
    survivedTime = 0.0f;
    requestTimeLeft = 0.0f;
    pendingOperation = 0;
    pendingKey = 0;
    gameOver = false;
    scoreSaved = false;
    copyStr(info, "AVL Endless Survival active.", 160);
}

void Endless::queueOperation()
{
                                                                                   
                                                                                   
    bool doInsert = tree.empty() || (tree.size() < 80 && nextRand(100) < 55);
    if (tree.size() >= 80) doInsert = false;

    pendingOperation = doInsert ? 1 : 2;
    if (doInsert)
    {
        pendingKey = 1 + nextRand(9999);
        int attempts = 0;
        while (tree.search(pendingKey) && attempts < 100)
        {
            pendingKey = 1 + nextRand(9999);
            attempts++;
        }
        if (tree.search(pendingKey))
        {
            pendingKey = 1;
            while (tree.search(pendingKey)) pendingKey++;
        }
    }
    else
    {
        AVLNode* victim = tree.kth(1 + nextRand(tree.size()));
                                                                                   
        if (!victim)
        {
            pendingOperation = 1;
            pendingKey = 1 + nextRand(9999);
        }
        else pendingKey = victim->key;
    }

                                                                   
    requestTimeLeft = 3.0f - survivedTime * 0.025f;
    if (requestTimeLeft < 0.9f) requestTimeLeft = 0.9f;
    spawnTimer = 0.0f;
}

void Endless::endRun(Leaderboard& board, const char* message)
{
    gameOver = true;
    pendingOperation = 0;
    if (!scoreSaved)
    {
        board.add("Endless AVL", (int)(survivedTime * 25.0f));
        scoreSaved = true;
    }
    copyStr(info, message, 160);
}

void Endless::applyPendingOperation(bool insert, Leaderboard& board)
{
    if (gameOver || pendingOperation == 0 || !anim.finished()) return;

    if (insert != (pendingOperation == 1))
    {
        endRun(board, "Wrong operation. The vault alarm reached you.");
        return;
    }

    const int key = pendingKey;
    EventLog log;
    bool succeeded = false;
    if (insert) succeeded = tree.insert(key, &log);
    else succeeded = tree.remove(key, &log);

    if (!succeeded)
    {
        endRun(board, "Operation failed. The vault alarm reached you.");
        return;
    }

    log.add(Event::DONE);
    anim.load(log, true);
    pendingOperation = 0;
    requestTimeLeft = 0.0f;
    spawnTimer = 0.0f;

    copyStr(info, insert ? "Inserted key " : "Removed key ", 160);
    appendInt(info, key, 160);
    appendStr(info, " | rotations=", 160);
    appendInt(info, (int)tree.getRotationCount(), 160);

    if (!Validator::validateAVL(tree)) endRun(board, "AVL validation failed. Game over.");
}

int Endless::frame(float dt, Leaderboard& board, bool showTags)
{
    int next = Scr::NONE;

    if (!gameOver)
    {
        survivedTime += dt;
        if (pendingOperation != 0)
        {
            requestTimeLeft -= dt;
            if (requestTimeLeft <= 0.0f)
            {
                endRun(board, "Too slow. The vault alarm reached you.");
            }
        }
        else if (anim.finished())
        {
            spawnTimer += dt;
            float interval = 1.35f - survivedTime * 0.0125f;
            if (interval < 0.45f) interval = 0.45f;
            if (spawnTimer >= interval) queueOperation();
        }
    }

    anim.update(dt);
    layout.layoutTree((TreeNode*)tree.getRoot());

    Rectangle treeArea{ 0.0f, 286.0f, (float)Theme::SCREEN_W,
        (float)Theme::SCREEN_H - 286.0f - 114.0f };
    DrawRectangleRec(Rectangle{ 0.0f, 0.0f, (float)Theme::SCREEN_W, (float)Theme::SCREEN_H }, Color{ 10, 8, 20, 255 });
    rend.handleView(treeArea, layout);
    rend.sync(dt, treeArea, layout, NULL, &anim);
    anim.computeStates((TreeNode*)tree.getRoot(), states);
    rend.drawTree(treeArea, layout, &anim, states, NULL, showTags, -1);

    UI::TextCentered("ENDLESS AVL SURVIVAL", Rectangle{ 0, 24, (float)Theme::SCREEN_W, 40 }, 34, Theme::Gold());
    UI::Text("Survived: " + UI::Num((int)survivedTime) + "s   Score: " + UI::Num((int)(survivedTime * 25.0f)) +
        "   Nodes: " + UI::Num(tree.size()) + "   Rotations: " + UI::Num((int)tree.getRotationCount()), 36, 74, 18, Theme::Text());
    UI::Text(info, 36, 102, 16, gameOver ? Theme::Red() : Theme::TextDim());

    if (pendingOperation != 0 && !gameOver)
    {
        UI::Text(pendingOperation == 1 ? "REQUEST: INSERT KEY" : "REQUEST: DELETE KEY", 36, 136, 22, Theme::Gold());
        UI::Text("Key: " + UI::Num(pendingKey) + "     Time left: " + UI::Num((int)(requestTimeLeft * 10.0f)) + " tenths",
            36, 166, 20, Theme::Text());

        Rectangle meter{ 36, 196, 280, 14 };
        DrawRectangleRec(meter, Theme::Panel());
        float maxWindow = 3.0f - survivedTime * 0.025f;
        if (maxWindow < 0.9f) maxWindow = 0.9f;
        float fill = requestTimeLeft / maxWindow;
        if (fill < 0.0f) fill = 0.0f;
        if (fill > 1.0f) fill = 1.0f;
        DrawRectangleRec(Rectangle{ meter.x, meter.y, meter.width * fill, meter.height },
            fill < 0.3f ? Theme::Red() : Theme::Green());

        bool canAnswer = anim.finished();
        if (UI::Button(Rectangle{ 36, 238, 150, 42 }, "Insert (I)", canAnswer) || IsKeyPressed(KEY_I))
            applyPendingOperation(true, board);
        if (UI::Button(Rectangle{ 198, 238, 150, 42 }, "Delete (D)", canAnswer) || IsKeyPressed(KEY_D))
            applyPendingOperation(false, board);
    }
    else if (!gameOver)
    {
        UI::WrappedText("A request arrives after each animation. Choose the matching insert or delete before time runs out. "
            "Requests speed up as you survive. Score = seconds survived x 25.",
            Rectangle{ 36, 144, 760, 64 }, 15, Theme::TextDim());
    }

    float cx = Theme::SCREEN_W / 2.0f;
    if (gameOver)
    {
        float actionY = (float)Theme::SCREEN_H - 70.0f;
        if (UI::Button(Rectangle{ cx - 210.0f, actionY, 180, 46 }, "Restart"))
        {
            start();
        }
        if (UI::Button(Rectangle{ cx + 30.0f, actionY, 180, 46 }, "Back") || IsKeyPressed(KEY_ESCAPE))
        {
            if (!scoreSaved && survivedTime >= 1.0f)
            {
                board.add("Endless AVL", (int)(survivedTime * 25.0f));
                scoreSaved = true;
            }
            next = Scr::MENU;
        }
    }
    else if (UI::Button(Rectangle{ cx - 90.0f, (float)Theme::SCREEN_H - 70.0f, 180, 46 }, "Back") || IsKeyPressed(KEY_ESCAPE))
    {
        if (!scoreSaved && survivedTime >= 1.0f)
        {
            board.add("Endless AVL", (int)(survivedTime * 25.0f));
            scoreSaved = true;
        }
        next = Scr::MENU;
    }

    return next;
}
