#ifndef BST_H
#define BST_H

#include "TreeNode.h"
#include "EventLog.h"

class BST
{
protected:
    BSTNode* root;
    int nextId;
    int nodeCount;

private:
    void deleteTree(BSTNode* node);
    BSTNode* findMinNode(BSTNode* node) const;
    BSTNode* findMaxNode(BSTNode* node) const;
    void fillRange(BSTNode* node, int low, int high, int* values, int& index, EventLog* events) const;
    void fillInorder(BSTNode* node, int* values, int& index) const;
    BSTNode* findById(BSTNode* node, int id) const;

public:
    BST();
    virtual ~BST();

    BSTNode* getRoot() const;
    int size() const;
    bool empty() const;
    void clear();

    bool insert(int key, EventLog* events = NULL);
    BSTNode* search(int key, EventLog* events = NULL) const;
    bool remove(int key, EventLog* events = NULL);
    bool deleteKey(int key, EventLog* events = NULL) { return remove(key, events); }

    BSTNode* findMin() const;
    BSTNode* findMax() const;
    BSTNode* successor(int key) const;
    BSTNode* predecessor(int key) const;

    // Returned arrays contain keys. Caller must use delete[].
    int* rangeQuery(int low, int high, int& count, EventLog* events = NULL) const;
    BSTNode* kthSmallest(int k) const; // k is 1-based.
    BSTNode* lcaBST(int keyA, int keyB) const;
    int* inorderKeys(int& count) const;
};

#endif
