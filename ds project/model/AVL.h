
#ifndef AVL_H
#define AVL_H

#include "TreeNode.h"

class AVL
{
private:
    TreeNode* root;
    int nextId;

    int getHeight(TreeNode* node);
    int getSize(TreeNode* node);

    int balanceFactor(TreeNode* node);

    TreeNode* rotateLeft(TreeNode* node);
    TreeNode* rotateRight(TreeNode* node);

    void updateNode(TreeNode* node);
    TreeNode* rebalance(TreeNode* node);

public:
    AVL();

    TreeNode* getRoot();

    void insert(int value);
    void deleteNode(int value);

    int kthSmallest(int k);
    int rank(int value);

    ~AVL();
};

#endif
