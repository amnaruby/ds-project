#ifndef TREENODE_H
#define TREENODE_H

#include <cstddef>
#include <iostream>

struct TreeNode
{
    int id;
    int value;
    TreeNode* left;
    TreeNode* right;
    TreeNode* parent;

    virtual ~TreeNode() {}

    TreeNode(int nodeValue, int nodeId)
    {
        id = nodeId;
        value = nodeValue;
        left = NULL;
        right = NULL;
        parent = NULL;
    }
};

struct BSTNode : public TreeNode
{
    int key;

    BSTNode(int nodeKey, int nodeId) : TreeNode(nodeKey, nodeId)
    {
        key = nodeKey;
    }
};

struct AVLNode : public BSTNode
{
    int height;
    int size;

    AVLNode(int nodeKey, int nodeId) : BSTNode(nodeKey, nodeId)
    {
        height = 1;
        size = 1;
    }
};

#endif