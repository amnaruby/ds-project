#ifndef LEVELSCREEN_H
#define LEVELSCREEN_H

#include <string>
#include "../model/BinaryTree.h"
#include "../model/BST.h"
#include "../model/AVL.h"
#include "../model/MaxHeap.h"
#include "../model/DynArray.h"
#include "LevelManager.h"
#include "ScoreSystem.h"
#include "LayoutEngine.h"
#include "Renderer.h"
#include "AnimationController.h"
#include "EventLogPanel.h"
#include "HeapView.h"
#include "UIWidgets.h"
#include "ResultScreen.h"
#include "Theme.h"

// Plays one campaign level across Act 1 (BinaryTree), Act 2 (BST),
// Act 3 (AVL), and Act 4 (MaxHeap & Heap Sort) loaded from data/levels/actN.json.
class LevelScreen
{
private:
    static constexpr int ST_MAIN = 0;      // primary interactive phase
    static constexpr int ST_INPUT2 = 1;    // secondary numeric answer (diameter / path / rank)
    static constexpr int ST_CASE = 2;      // choose delete case or rotation type
    static constexpr int ST_ANIM = 3;      // playing model EventLog animation
    static constexpr int ST_DONE = 4;

    LevelDef def;
    int levelIndex;
    bool hasNext;
    Settings* settings;

    BinaryTree bt;
    BST bst;
    AVL avl;
    MaxHeap heap;
    HeapView heapView;

    int treeMode;                          // 0 = BinaryTree, 1 = BST, 2 = AVL
    bool useHeap;

    ScoreSystem score;
    LayoutEngine layout;
    Renderer rend;
    AnimationController anim;
    EventLogPanel logPanel;
    EventLog playLog;
    DynArray<int> states;
    DynArray<int> marks;
    DynArray<int> notes;
    NumberInput input;

    int stage;
    int round;
    int pos;
    DynArray<int> expected;
    int currentId;
    int selectedId;
    int idA, idB, lcaId;
    int labelled;
    int targetCount;
    int expectedRotType;                   // 0=None, 1=LL, 2=RR, 3=LR, 4=RL
    bool pendingWinAfterAnim;

    // Interactive heap working state for Act 4 manual swaps
    DynArray<int> workHeap;
    int workActive;
    int swapPickA;

    int hintId;
    float hintTimer;
    int flashId;
    float flashTimer;
    std::string message;
    Color messageColor;
    float messageTimer;
    bool finished;
    bool finishSuccess;
    float endTimer;

    TreeNode* rootNode() const;
    void say(const std::string& text, Color c);
    void setMark(int id, int value);
    void loadRound();
    void refreshLayout();
    void wrong(const std::string& why, int points = 0);
    void finish(bool success);
    void onNodeClick(int id);
    void onHeapClick(int idx);
    void onSubmit();
    void doInsert();
    void doDelete();
    void doAvlInsertWithAnim(bool winAfter);
    int  predictRotationForInsert(int key) const;
    int  deleteCaseOfTarget();
    int  heapIndexAt(Vector2 mouse, Rectangle treeArea) const;
    bool isWorkMaxHeap() const;
    void syncWorkHeapView();
    void runModelHeapBuild();
    void runModelHeapExtract();
    void runModelHeapSort();
    std::string objective() const;
    std::string bannerText() const;
    std::string tooltipFor(int id) const;
    int  computeHint() const;

public:
    LevelScreen();

    void start(const LevelDef& level, int index, bool nextExists, Settings* s);

    // Returns Scr::CAMPAIGN (back), Scr::RESULT (finished, `out` filled) or Scr::NONE.
    int frame(float dt, LevelResult& out);
};

#endif