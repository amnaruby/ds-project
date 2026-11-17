#ifndef SANDBOX_H
#define SANDBOX_H

#include <string>
#include "../model/BinaryTree.h"
#include "../model/BST.h"
#include "../model/DynArray.h"
#include "Theme.h"
#include "UIWidgets.h"
#include "LayoutEngine.h"
#include "Renderer.h"
#include "AnimationController.h"
#include "EventLogPanel.h"
#include "HeapView.h"
#include "UndoManager.h"

// Free-form editor: try any operation on a Binary tree, a BST or a Max Heap and watch the
// events being played back. Each tree type keeps its own structure while you switch tabs.
//
// AVL: the tab is greyed out until Person A's AVL class emits events (see README, section
// "Plugging in AVL and MaxHeap").
//
// HEAP NOTE: until Person A's MaxHeap is finished, the heap tab uses a small TEMPORARY heap
// (struct DemoHeap in Sandbox.cpp) that produces events exactly as described in Event.h.
// The HeapView and animation do not care where the events come from.
class Sandbox
{
private:
    static constexpr int M_BINARY = 0;
    static constexpr int M_BST = 1;
    static constexpr int M_HEAP = 2;

    int mode;
    Settings* settings;

    BinaryTree bt;
    BST bst;
    DynArray<int> heapArr;     // TEMP heap (all elements, active + sorted)
    int heapActive;
    HeapView heapView;

    UndoManager history[3];
    bool iterative;
    unsigned int seed;

    LayoutEngine layout;
    Renderer rend;
    AnimationController anim;
    EventLogPanel logPanel;
    DynArray<int> states;
    NumberInput inA, inB;
    std::string status;

    TreeNode* rootNode() const;
    void refreshLayout();
    void setMode(int m);
    int  nextRandom(int limit);

    void applySilently(int m, int kind, int value);
    void rebuild(int m);
    void undo();
    void randomFill();
    void clearAll();

    void binaryOp(int op);
    void bstOp(int op);
    void heapOp(int op);
    void showEvents(const EventLog& log);
    void heapSnapshotAndPlay(const DynArray<int>& before, int beforeActive, const EventLog& log);

public:
    Sandbox();

    void start(Settings* s);

    // Returns Scr::MENU when the player leaves, otherwise Scr::NONE.
    int frame(float dt);
};

#endif
