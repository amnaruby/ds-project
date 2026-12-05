#include "BST.h"

BST::BST()
{
    root = NULL;
    nextId = 1;
    nodeCount = 0;
}

BST::~BST() { clear(); }

void BST::deleteTree(BSTNode* node)
{
    // Repeated right rotations turn the tree into a vine that can be freed
    // without recursion, even when sorted inserts produced a very deep chain.
    while (node)
    {
        if (node->left)
        {
            BSTNode* left = (BSTNode*)node->left;
            node->left = left->right;
            left->right = node;
            node = left;
        }
        else
        {
            BSTNode* next = (BSTNode*)node->right;
            delete node;
            node = next;
        }
    }
}

void BST::clear()
{
    deleteTree(root);
    root = NULL;
    nodeCount = 0;
    nextId = 1;
}

BSTNode* BST::getRoot() const { return root; }
int BST::size() const { return nodeCount; }
bool BST::empty() const { return root == NULL; }

bool BST::insert(int key, EventLog* events)
{
    BSTNode* parent = NULL;
    BSTNode* current = root;
    while (current)
    {
        parent = current;
        int result = key < current->key ? -1 : key > current->key ? 1 : 0;
        if (events) events->add(Event::COMPARE, current->id, key, result);
        if (result == 0) return false;
        if (result < 0) current = (BSTNode*)current->left;
        else current = (BSTNode*)current->right;
    }

    BSTNode* node = new BSTNode(key, nextId++);
    node->parent = parent;
    if (!parent) root = node;
    else if (key < parent->key) parent->left = node;
    else parent->right = node;
    nodeCount++;

    if (events) events->add(Event::INSERT, node->id, parent ? parent->id : -1,
        !parent ? -1 : key < parent->key ? 0 : 1, 0, key);
    return true;
}

BSTNode* BST::search(int key, EventLog* events) const
{
    BSTNode* current = root;
    while (current)
    {
        int result = key < current->key ? -1 : key > current->key ? 1 : 0;
        if (events) events->add(Event::COMPARE, current->id, key, result);
        if (result == 0) return current;
        if (result < 0) current = (BSTNode*)current->left;
        else current = (BSTNode*)current->right;
    }
    return NULL;
}

BSTNode* BST::findMinNode(BSTNode* node) const
{
    if (!node) return NULL;
    while (node->left) node = (BSTNode*)node->left;
    return node;
}
BSTNode* BST::findMaxNode(BSTNode* node) const
{
    if (!node) return NULL;
    while (node->right) node = (BSTNode*)node->right;
    return node;
}
BSTNode* BST::findMin() const { return findMinNode(root); }
BSTNode* BST::findMax() const { return findMaxNode(root); }

BSTNode* BST::successor(int key) const
{
    BSTNode* node = (BSTNode*)search(key);
    if (!node) return NULL;
    if (node->right) return findMinNode((BSTNode*)node->right);
    BSTNode* parent = (BSTNode*)node->parent;
    while (parent && node == parent->right)
    {
        node = parent;
        parent = (BSTNode*)parent->parent;
    }
    return parent;
}

BSTNode* BST::predecessor(int key) const
{
    BSTNode* node = (BSTNode*)search(key);
    if (!node) return NULL;
    if (node->left) return findMaxNode((BSTNode*)node->left);
    BSTNode* parent = (BSTNode*)node->parent;
    while (parent && node == parent->left)
    {
        node = parent;
        parent = (BSTNode*)parent->parent;
    }
    return parent;
}

bool BST::remove(int key, EventLog* events)
{
    BSTNode* node = search(key, events);
    if (!node) return false;

    if (node->left && node->right)
    {
        BSTNode* next = findMinNode((BSTNode*)node->right);
        if (events) events->add(Event::SWAP_VALUE, node->id, next->id, 0, node->key, next->key);
        int temp = node->key; node->key = next->key; next->key = temp;
        temp = node->value; node->value = next->value; next->value = temp;
        node = next;
    }

    BSTNode* child = node->left ? (BSTNode*)node->left : (BSTNode*)node->right;
    BSTNode* parent = (BSTNode*)node->parent;
    int side = -1;
    if (parent)
    {
        if (parent->left == node) { parent->left = child; side = 0; }
        else { parent->right = child; side = 1; }
    }
    else root = child;
    if (child) child->parent = parent;

    if (events) events->add(Event::UNLINK, node->id, parent ? parent->id : -1,
        side, node->key, 0);
    delete node;
    nodeCount--;
    return true;
}

void BST::fillRange(BSTNode* node, int low, int high, int* values, int& index, EventLog* events) const
{
    if (!node) return;
    if (events) events->add(Event::VISIT, node->id);
    if (node->key > low)
        fillRange((BSTNode*)node->left, low, high, values, index, events);
    else if (node->left && events)
        events->add(Event::HIGHLIGHT_SUBTREE, node->left->id, Event::MODE_SKIPPED);

    if (node->key >= low && node->key <= high)
    {
        values[index++] = node->key;
        if (events) events->add(Event::HIGHLIGHT_SUBTREE, node->id, Event::MODE_RESULT);
    }

    if (node->key < high)
        fillRange((BSTNode*)node->right, low, high, values, index, events);
    else if (node->right && events)
        events->add(Event::HIGHLIGHT_SUBTREE, node->right->id, Event::MODE_SKIPPED);
}

int* BST::rangeQuery(int low, int high, int& count, EventLog* events) const
{
    count = 0;
    if (low > high || nodeCount == 0) return NULL;
    int* values = new int[nodeCount];
    fillRange(root, low, high, values, count, events);
    if (count == 0) { delete[] values; return NULL; }
    return values;
}

void BST::fillInorder(BSTNode* node, int* values, int& index) const
{
    if (!node) return;
    fillInorder((BSTNode*)node->left, values, index);
    values[index++] = node->key;
    fillInorder((BSTNode*)node->right, values, index);
}

int* BST::inorderKeys(int& count) const
{
    count = nodeCount;
    if (!count) return NULL;
    int* values = new int[count]; int index = 0;
    fillInorder(root, values, index);
    return values;
}

BSTNode* BST::kthSmallest(int k) const
{
    if (k < 1 || k > nodeCount) return NULL;
    DynArray<BSTNode*> pending;
    BSTNode* current = root;
    int visited = 0;
    while (current || !pending.empty())
    {
        while (current)
        {
            pending.push_back(current);
            current = (BSTNode*)current->left;
        }
        current = pending.back();
        pending.pop_back();
        if (++visited == k) return current;
        current = (BSTNode*)current->right;
    }
    return NULL;
}

BSTNode* BST::findById(BSTNode* node, int id) const
{
    if (!node) return NULL;
    if (node->id == id) return node;
    BSTNode* found = findById((BSTNode*)node->left, id);
    if (found) return found;
    return findById((BSTNode*)node->right, id);
}

BSTNode* BST::lcaBST(int keyA, int keyB) const
{
    if (!search(keyA) || !search(keyB)) return NULL;
    BSTNode* current = root;
    while (current)
    {
        if (keyA < current->key && keyB < current->key) current = (BSTNode*)current->left;
        else if (keyA > current->key && keyB > current->key) current = (BSTNode*)current->right;
        else return current;
    }
    return NULL;
}
