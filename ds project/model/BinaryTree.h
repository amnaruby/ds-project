#ifndef BINARYTREE_H
#define BINARYTREE_H

#include "TreeNode.h"

class BinaryTree
{
private:
    TreeNode* root;
    int nextId;
    int nodeCount;

    void deleteTree(TreeNode* node);

    int countNodes(TreeNode* node) const;

    int getHeight(TreeNode* node) const;

    void fillPreorder(TreeNode* node, int* ids, int& index) const;
    void fillInorder(TreeNode* node, int* ids, int& index) const;
    void fillPostorder(TreeNode* node, int* ids, int& index) const;

public:
    BinaryTree();
    ~BinaryTree();

    TreeNode* getRoot() const;

    void insertLevelOrder(int value);

    int* preorder(int& count) const;
    int* inorder(int& count) const;
    int* postorder(int& count) const;
    int* levelOrder(int& count) const;

    int height() const;
};

#endif
