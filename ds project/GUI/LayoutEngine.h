#ifndef LAYOUTENGINE_H
#define LAYOUTENGINE_H

#include "../model/TreeNode.h"
#include "../model/DynArray.h"

struct NodePos
{
    int id;
    float x;
    float y;
    int depth;
    TreeNode* node;     // NULL for heap layouts
};

// Computes (x, y) for every node. Works for BinaryTree / BST (TreeNode*) and for heaps (index maths).
// Coordinates are in "world" units; the Renderer applies zoom and pan.
class LayoutEngine
{
private:
    DynArray<NodePos> pos;
    float minX, maxX, maxY;
    int counter;

    void place(TreeNode* node, int depth);
    void finishBounds();

public:
    LayoutEngine();

    // x = inorder rank * H_GAP, y = depth * V_GAP
    void layoutTree(TreeNode* root);

    // Heap with `count` array slots: node id == array index.
    void layoutHeap(int count);

    int count() const { return pos.size(); }
    const NodePos& at(int i) const { return pos[i]; }
    const NodePos* find(int id) const;
    float left() const { return minX; }
    float right() const { return maxX; }
    float bottom() const { return maxY; }
    int maxId() const;
};

#endif
