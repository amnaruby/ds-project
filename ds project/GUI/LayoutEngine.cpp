#include "LayoutEngine.h"
#include "Theme.h"

LayoutEngine::LayoutEngine() : minX(0), maxX(0), maxY(0), counter(0) {}

void LayoutEngine::place(TreeNode* node, int depth)
{
    if (!node) return;
    place(node->left, depth + 1);

    NodePos p;
    p.id = node->id;
    p.x = counter * Theme::H_GAP;
    p.y = depth * Theme::V_GAP;
    p.depth = depth;
    p.node = node;
    pos.push_back(p);
    counter++;

    place(node->right, depth + 1);
}

void LayoutEngine::finishBounds()
{
    if (pos.empty()) { minX = maxX = maxY = 0; return; }
    minX = maxX = pos[0].x;
    maxY = pos[0].y;
    for (int i = 1; i < pos.size(); i++)
    {
        if (pos[i].x < minX) minX = pos[i].x;
        if (pos[i].x > maxX) maxX = pos[i].x;
        if (pos[i].y > maxY) maxY = pos[i].y;
    }
}

void LayoutEngine::layoutTree(TreeNode* root)
{
    pos.clear();
    counter = 0;
    place(root, 0);
    finishBounds();
}

void LayoutEngine::layoutHeap(int count)
{
    pos.clear();
    if (count > 0)
    {
        int levels = 1;
        while (((1 << levels) - 1) < count) levels++;
        float totalWidth = (float)(1 << (levels - 1)) * Theme::H_GAP;

        for (int i = 0; i < count; i++)
        {
            int level = 0;
            while (((1 << (level + 1)) - 1) <= i) level++;
            int indexInLevel = i - ((1 << level) - 1);
            float slot = totalWidth / (float)(1 << level);

            NodePos p;
            p.id = i;
            p.x = (indexInLevel + 0.5f) * slot;
            p.y = level * Theme::V_GAP;
            p.depth = level;
            p.node = NULL;
            pos.push_back(p);
        }
    }
    finishBounds();
}

const NodePos* LayoutEngine::find(int id) const
{
    for (int i = 0; i < pos.size(); i++)
        if (pos[i].id == id) return &pos[i];
    return NULL;
}

int LayoutEngine::maxId() const
{
    int best = 0;
    for (int i = 0; i < pos.size(); i++)
        if (pos[i].id > best) best = pos[i].id;
    return best;
}
