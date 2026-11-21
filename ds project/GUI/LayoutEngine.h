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
    TreeNode* node;                             
};

                                                                                                      
                                                                       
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

                                                  
    void layoutTree(TreeNode* root);

                                                             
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
