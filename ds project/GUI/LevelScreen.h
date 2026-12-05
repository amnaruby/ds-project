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

class LevelScreen
{
private:
    static constexpr int ST_MAIN = 0;
    static constexpr int ST_INPUT2 = 1;
    static constexpr int ST_CASE = 2;
    static constexpr int ST_ANIM = 3;
    static constexpr int ST_DONE = 4;
    static constexpr int ST_CHOOSE_CASE = 5;

    LevelDef def;
    int levelIndex;
    bool hasNext;
    Settings* settings;

    BinaryTree bt;
    BinaryTree targetBt;
    BST bst;
    AVL avl;
    MaxHeap heap;
    HeapView heapView;

    int treeMode;
    bool useHeap;
    Texture2D levelBackground;
    bool levelBackgroundLoaded;
    std::string loadedBackgroundLevel;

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
    int rotationDragId;
    int idA, idB, lcaId;
    int labelled;
    int targetCount;
    int expectedRotType;
    int expectedRotPivotId;
    int doubleRotStep;
    bool pendingWinAfterAnim;

    DynArray<int> reconTokens;
    DynArray<bool> reconUsed;
    int reconSelected;
    int reconDragging;
    int reconNextId;
    bool reconShowPost;

    DynArray<int> mirrorQueue;
    int mirrorAnimIdx;

    int rangeTotalMatches;
    int rangeFoundMatches;
    int rangeRemainingFrontier;

    DynArray<int> workHeap;
    int workActive;
    int swapPickA;
    int heapBossPhase;
    int heapExtractPhase;
    unsigned int heapBossSeed;
    float raceTimeLeft;
    float raceMaxTime;

    int hintId;
    float hintTimer;
    int flashId;
    float flashTimer;
    char message[256];
    Color messageColor;
    float messageTimer;
    bool finished;
    bool finishSuccess;
    float endTimer;
    float objectiveScroll;

    TreeNode* rootNode() const;
    void say(const char* text, Color c);
    void setMark(int id, int value);
    void loadRound();
    void refreshLayout();
    void wrong(const char* why, int points = 0);
    void finish(bool success);
    void onNodeClick(int id);
    void onHeapClick(int idx);
    void onSubmit();
    void doInsert();
    void doDelete();
    void doRangeQuery();
    void doMirrorAuto();
    void onMirrorNodeClick(int id);
    bool isMirroredComplete() const;
    bool isReconKind() const;
    TreeNode* targetNodeForSlot(TreeNode* slot) const;
    void pruneEmptySlots(TreeNode* node);
    void tryPlaceReconToken(int tokenIdx, int slotId);
    void drawReconTray(Rectangle treeArea);
    void loadLevelBackground();
    void drawLevelBackground(Rectangle treeArea) const;
    void markSubtreeState(TreeNode* node, int state);
    void highlightLcaPaths();
    void onRangeNodeClick(int id);
    void doAvlInsertWithAnim(bool winAfter);
    void finishManualAvlRotation(int draggedId, int pivotId);
    int predictRotationForInsert(int key, int* pivotId = NULL) const;
    int deleteCaseOfTarget();
    int heapIndexAt(Vector2 mouse, Rectangle treeArea) const;
    bool isWorkMaxHeap() const;
    int countMaxHeapSwaps(const DynArray<int>& arr, int activeLen) const;
    int countExtractMaxSwaps(const DynArray<int>& arr, int activeLen, int extracts) const;
    void generateFreshBossHeap();
    void syncWorkHeapView();
    void runModelHeapBuild();
    void runModelHeapExtract();
    void runModelHeapSort();
    void buildObjective(char* out, int maxLen) const;
    void buildBanner(char* out, int maxLen) const;
    void buildTooltip(int id, char* out, int maxLen) const;
    int computeHint() const;

public:
    LevelScreen();
    void unloadBackground();

    void start(const LevelDef& level, int index, bool nextExists, Settings* s);

    int frame(float dt, LevelResult& out);
};

#endif