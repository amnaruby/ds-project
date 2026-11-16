#ifndef VALIDATOR_H
#define VALIDATOR_H

#include "BinaryTree.h"
#include "BST.h"

class Validator
{
private:
    static bool checkBinaryNode(TreeNode* node, TreeNode* expectedParent,
        TreeNode** visited, int& used, int capacity);
    static bool checkBSTNode(BSTNode* node, BSTNode* expectedParent,
        long long low, long long high, TreeNode** visited, int& used, int capacity);

public:
    static bool validateBinaryTree(const BinaryTree& tree);
    static bool validateBST(const BST& tree);
};

#endif
