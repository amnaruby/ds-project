#ifndef VALIDATOR_H
#define VALIDATOR_H

#include "BinaryTree.h"
#include "BST.h"
#include "AVL.h"
#include "MaxHeap.h"

class Validator
{
private:
    static bool checkBinaryNode(TreeNode* node, TreeNode* expectedParent,
        TreeNode** visited, int& used, int capacity);
    static bool checkBSTNode(BSTNode* node, BSTNode* expectedParent,
        long long low, long long high, TreeNode** visited, int& used, int capacity);
    static bool checkAVLNode(AVLNode* node, AVLNode* expectedParent,
        long long low, long long high, TreeNode** visited, int& used, int capacity,
        int& outHeight, int& outSize);

public:
    static bool validateBinaryTree(const BinaryTree& tree);
    static bool validateBST(const BST& tree);
    static bool validateAVL(const AVL& tree);
    static bool validateMaxHeap(const MaxHeap& heap);
};

#endif