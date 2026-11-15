#ifndef TREENODE_H
#define TREENODE_H

#include <cstddef> //this library is for NULL
#include<iostream>

// Shared node for the general Binary Tree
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

// BST nodes inherit the common tree information and also store their key.
struct BSTNode : public TreeNode
{
    int key;

    BSTNode(int nodeKey, int nodeId) : TreeNode(nodeKey, nodeId)
    {
        key = nodeKey;
    }
};

#endif
