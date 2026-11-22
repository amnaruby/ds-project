#ifndef AVL_H
#define AVL_H

#include <string>
#include "TreeNode.h"
#include "EventLog.h"

class AVL
{
private:
    AVLNode* root;
    int nextId;
    int nodeCount;
    long long rotationCount;

    void deleteTree(AVLNode* node);
    void updateNode(AVLNode* node, EventLog* events);
    AVLNode* rotateLeft(AVLNode* x, int rotType, EventLog* events);
    AVLNode* rotateRight(AVLNode* y, int rotType, EventLog* events);
    AVLNode* rebalance(AVLNode* node, EventLog* events);
    AVLNode* insertRec(AVLNode* node, AVLNode* parent, int side, int key, bool& inserted, EventLog* events);
    AVLNode* findMinNode(AVLNode* node) const;
    AVLNode* removeRec(AVLNode* node, int key, bool& removed, EventLog* events);
    bool checkBalancedRec(AVLNode* node) const;
    void serializeRec(AVLNode* node, std::string& out) const;
    AVLNode* deserializeRec(const std::string& data, int& pos, AVLNode* parent);

public:
    AVL();
    ~AVL();

    AVLNode* getRoot() const;
    int size() const;
    bool empty() const;
    void clear();

    int getHeight(AVLNode* node) const;
    int getSize(AVLNode* node) const;
    int balanceFactor(AVLNode* node) const;

    AVLNode* rotateLeft(AVLNode* node);
    AVLNode* rotateRight(AVLNode* node);
    AVLNode* rebalance(AVLNode* node);
    bool insertUnbalanced(int key, EventLog* events = NULL);
    bool rotateAt(int nodeId, bool rotateLeftDirection, EventLog* events = NULL);

    bool insert(int key, EventLog* events = NULL);
    bool remove(int key, EventLog* events = NULL);
    void deleteNode(int key, EventLog* events = NULL);
    AVLNode* search(int key, EventLog* events = NULL) const;

    AVLNode* findMin() const;
    AVLNode* findMax() const;

    AVLNode* kth(int k) const;
    int kthSmallest(int k) const;
    int rank(int key) const;
    int countInRange(int lo, int hi) const;

    bool isBalanced() const;
    long long getRotationCount() const;
    void resetRotationCount();

    std::string serialize() const;
    void deserialize(const std::string& data);
};

#endif
