#ifndef BST_H
#define BST_H

#include "TreeNode.h"

class BST
{
protected:
    BSTNode* root;
    int nextId;

private:
    void deleteTree(BSTNode* node);

public:
    BST();
    virtual ~BST();

    BSTNode* getRoot() const;
    bool insert(int key);
    BSTNode* search(int key) const;
};

#endif
