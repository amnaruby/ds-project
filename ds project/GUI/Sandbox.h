#ifndef SANDBOX_H
#define SANDBOX_H
#include <string>
#include "../model/BinaryTree.h"
#include "../model/BST.h"
#include "../model/AVL.h"
#include "../model/MaxHeap.h"
#include "../model/Validator.h"
#include "../model/DynArray.h"
#include "Theme.h"
#include "UIWidgets.h"
#include "LayoutEngine.h"
#include "Renderer.h"
#include "AnimationController.h"
#include "EventLogPanel.h"
#include "HeapView.h"
#include "UndoManager.h"

class Sandbox
{
private:
    static constexpr int M_BINARY = 0;
    static constexpr int M_BST = 1;
    static constexpr int M_AVL = 2;
    static constexpr int M_HEAP = 3;

    int mode;
    Settings* settings;

    BinaryTree bt;
    BST bst;
    AVL avl;
    MaxHeap heap;
    HeapView heapView;

    UndoManager history[4];
    bool iterative;
    unsigned int seed;

    LayoutEngine layout;
    Renderer rend;
    AnimationController anim;
    EventLogPanel logPanel;
    DynArray<int> states;
    NumberInput inA, inB;
    char status[256];

    TreeNode* rootNode() const;
    void refreshLayout();
    void setMode(int m);
    int nextRandom(int limit);
    void syncHeapSnapshot(const int* src, int total, int active);
    void setStatus(const char* text);
    void setStatusNum(const char* prefix, int val);

    void applySilently(int m, int kind, int value);
    void rebuild(int m);
    void undo();
    void randomFill();
    void clearAll();

    void binaryOp(int op);
    void bstOp(int op);
    void avlOp(int op);
    void heapOp(int op);
    void showEvents(const EventLog& log);
    void heapSnapshotAndPlay(const DynArray<int>& before, int beforeActive, const EventLog& log);

public:
    Sandbox();
    void start(Settings* s);
    int frame(float dt);
};

#endif
