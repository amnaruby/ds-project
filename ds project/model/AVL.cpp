#include "AVL.h"
#include <cstdlib>

AVL::AVL()
{
    root = NULL;
    nextId = 1;
    nodeCount = 0;
    rotationCount = 0;
}

AVL::~AVL()
{
    clear();
}

void AVL::deleteTree(AVLNode* node)
{
    if (!node) return;
    deleteTree((AVLNode*)node->left);
    deleteTree((AVLNode*)node->right);
    delete node;
}

void AVL::clear()
{
    deleteTree(root);
    root = NULL;
    nextId = 1;
    nodeCount = 0;
    rotationCount = 0;
}

AVLNode* AVL::getRoot() const
{
    return root;
}

int AVL::size() const
{
    return nodeCount;
}

bool AVL::empty() const
{
    return nodeCount == 0;
}

int AVL::getHeight(AVLNode* node) const
{
    return node ? node->height : 0;
}

int AVL::getSize(AVLNode* node) const
{
    return node ? node->size : 0;
}

int AVL::balanceFactor(AVLNode* node) const
{
    if (!node) return 0;
    return getHeight((AVLNode*)node->left) - getHeight((AVLNode*)node->right);
}

void AVL::updateNode(AVLNode* node, EventLog* events)
{
    if (!node) return;
    int lh = getHeight((AVLNode*)node->left);
    int rh = getHeight((AVLNode*)node->right);
    int newH = 1 + (lh > rh ? lh : rh);
    if (newH != node->height)
    {
        if (events) events->add(Event::UPDATE_HEIGHT, node->id, 0, 0, node->height, newH);
        node->height = newH;
    }

    int newS = 1 + getSize((AVLNode*)node->left) + getSize((AVLNode*)node->right);
    if (newS != node->size)
    {
        if (events) events->add(Event::UPDATE_SIZE, node->id, 0, 0, node->size, newS);
        node->size = newS;
    }
}

AVLNode* AVL::rotateRight(AVLNode* y, int rotType, EventLog* events)
{
    AVLNode* x = (AVLNode*)y->left;
    AVLNode* T2 = (AVLNode*)x->right;
    int parentId = y->parent ? y->parent->id : -1;

    if (events) events->add(Event::ROTATE, rotType, y->id, parentId, y->id, x->id);

    x->right = y;
    y->left = T2;

    x->parent = y->parent;
    y->parent = x;
    if (T2) T2->parent = y;

    rotationCount++;
    updateNode(y, events);
    updateNode(x, events);
    return x;
}

AVLNode* AVL::rotateLeft(AVLNode* x, int rotType, EventLog* events)
{
    AVLNode* y = (AVLNode*)x->right;
    AVLNode* T2 = (AVLNode*)y->left;
    int parentId = x->parent ? x->parent->id : -1;

    if (events) events->add(Event::ROTATE, rotType, x->id, parentId, x->id, y->id);

    y->left = x;
    x->right = T2;

    y->parent = x->parent;
    x->parent = y;
    if (T2) T2->parent = x;

    rotationCount++;
    updateNode(x, events);
    updateNode(y, events);
    return y;
}

AVLNode* AVL::rotateLeft(AVLNode* node)
{
    if (!node || !node->right) return node;
    return rotateLeft(node, Event::ROT_RR, NULL);
}

AVLNode* AVL::rotateRight(AVLNode* node)
{
    if (!node || !node->left) return node;
    return rotateRight(node, Event::ROT_LL, NULL);
}

AVLNode* AVL::rebalance(AVLNode* node, EventLog* events)
{
    if (!node) return NULL;
    updateNode(node, events);
    int bf = balanceFactor(node);

    if (bf > 1)
    {
        if (events) events->add(Event::BALANCE_ALERT, node->id, bf);
        AVLNode* leftChild = (AVLNode*)node->left;
        if (balanceFactor(leftChild) >= 0)
        {
            return rotateRight(node, Event::ROT_LL, events);
        }
        else
        {
            node->left = rotateLeft(leftChild, Event::ROT_LR, events);
            if (node->left) node->left->parent = node;
            return rotateRight(node, Event::ROT_LR, events);
        }
    }

    if (bf < -1)
    {
        if (events) events->add(Event::BALANCE_ALERT, node->id, bf);
        AVLNode* rightChild = (AVLNode*)node->right;
        if (balanceFactor(rightChild) <= 0)
        {
            return rotateLeft(node, Event::ROT_RR, events);
        }
        else
        {
            node->right = rotateRight(rightChild, Event::ROT_RL, events);
            if (node->right) node->right->parent = node;
            return rotateLeft(node, Event::ROT_RL, events);
        }
    }

    return node;
}

AVLNode* AVL::rebalance(AVLNode* node)
{
    return rebalance(node, NULL);
}

bool AVL::insertUnbalanced(int key, EventLog* events)
{
    AVLNode* parent = NULL;
    AVLNode* node = root;
    int side = -1;

    while (node)
    {
        parent = node;
        if (key < node->key)
        {
            if (events) events->add(Event::COMPARE, node->id, key, -1);
            side = 0;
            node = (AVLNode*)node->left;
        }
        else if (key > node->key)
        {
            if (events) events->add(Event::COMPARE, node->id, key, 1);
            side = 1;
            node = (AVLNode*)node->right;
        }
        else
        {
            if (events) events->add(Event::COMPARE, node->id, key, 0);
            return false;
        }
    }

    AVLNode* added = new AVLNode(key, nextId++);
    added->parent = parent;
    if (!parent)
        root = added;
    else if (side == 0)
        parent->left = added;
    else
        parent->right = added;

    nodeCount++;
    if (events) events->add(Event::INSERT, added->id, parent ? parent->id : -1, side, 0, key);

    for (AVLNode* ancestor = parent; ancestor; ancestor = (AVLNode*)ancestor->parent)
        updateNode(ancestor, events);

    return true;
}

bool AVL::rotateAt(int nodeId, bool rotateLeftDirection, EventLog* events)
{
    AVLNode* pivot = NULL;
    DynArray<AVLNode*> pending;
    if (root) pending.push_back(root);
    for (int i = 0; i < pending.size(); i++)
    {
        AVLNode* current = pending[i];
        if (current->id == nodeId)
        {
            pivot = current;
            break;
        }
        if (current->left) pending.push_back((AVLNode*)current->left);
        if (current->right) pending.push_back((AVLNode*)current->right);
    }
    if (!pivot) return false;

    AVLNode* parent = (AVLNode*)pivot->parent;
    if ((rotateLeftDirection && !pivot->right) || (!rotateLeftDirection && !pivot->left))
        return false;

    AVLNode* replacement = rotateLeftDirection
        ? rotateLeft(pivot, Event::ROT_RR, events)
        : rotateRight(pivot, Event::ROT_LL, events);

    if (!parent)
        root = replacement;
    else if (parent->left == pivot)
        parent->left = replacement;
    else
        parent->right = replacement;

    replacement->parent = parent;
    for (AVLNode* ancestor = parent; ancestor; ancestor = (AVLNode*)ancestor->parent)
        updateNode(ancestor, events);

    return true;
}

AVLNode* AVL::insertRec(AVLNode* node, AVLNode* parent, int side, int key, bool& inserted, EventLog* events)
{
    if (!node)
    {
        AVLNode* created = new AVLNode(key, nextId++);
        created->parent = parent;
        nodeCount++;
        inserted = true;
        if (events) events->add(Event::INSERT, created->id, parent ? parent->id : -1, side, 0, key);
        return created;
    }

    if (key < node->key)
    {
        if (events) events->add(Event::COMPARE, node->id, key, -1);
        node->left = insertRec((AVLNode*)node->left, node, 0, key, inserted, events);
        if (node->left) node->left->parent = node;
    }
    else if (key > node->key)
    {
        if (events) events->add(Event::COMPARE, node->id, key, 1);
        node->right = insertRec((AVLNode*)node->right, node, 1, key, inserted, events);
        if (node->right) node->right->parent = node;
    }
    else
    {
        if (events) events->add(Event::COMPARE, node->id, key, 0);
        inserted = false;
        return node;
    }

    if (!inserted) return node;
    return rebalance(node, events);
}

bool AVL::insert(int key, EventLog* events)
{
    bool inserted = false;
    root = insertRec(root, NULL, -1, key, inserted, events);
    if (root) root->parent = NULL;
    return inserted;
}

AVLNode* AVL::findMinNode(AVLNode* node) const
{
    if (!node) return NULL;
    while (node->left) node = (AVLNode*)node->left;
    return node;
}

AVLNode* AVL::removeRec(AVLNode* node, int key, bool& removed, EventLog* events)
{
    if (!node)
    {
        removed = false;
        return NULL;
    }

    if (key < node->key)
    {
        if (events) events->add(Event::COMPARE, node->id, key, -1);
        node->left = removeRec((AVLNode*)node->left, key, removed, events);
        if (node->left) node->left->parent = node;
    }
    else if (key > node->key)
    {
        if (events) events->add(Event::COMPARE, node->id, key, 1);
        node->right = removeRec((AVLNode*)node->right, key, removed, events);
        if (node->right) node->right->parent = node;
    }
    else
    {
        if (events) events->add(Event::COMPARE, node->id, key, 0);
        removed = true;

        if (!node->left || !node->right)
        {
            AVLNode* child = (AVLNode*)(node->left ? node->left : node->right);
            int parentId = node->parent ? node->parent->id : -1;
            int side = -1;
            if (node->parent) side = (node->parent->left == node) ? 0 : 1;

            if (events) events->add(Event::UNLINK, node->id, parentId, side, node->key, 0);

            if (child) child->parent = node->parent;
            delete node;
            nodeCount--;
            return child;
        }
        else
        {
            AVLNode* succ = findMinNode((AVLNode*)node->right);
            if (events) events->add(Event::SWAP_VALUE, node->id, succ->id, 0, node->key, succ->key);
            node->key = succ->key;
            node->value = succ->key;
            bool dummy = false;
            node->right = removeRec((AVLNode*)node->right, succ->key, dummy, events);
            if (node->right) node->right->parent = node;
        }
    }

    if (!removed) return node;
    return rebalance(node, events);
}

bool AVL::remove(int key, EventLog* events)
{
    bool removed = false;
    root = removeRec(root, key, removed, events);
    if (root) root->parent = NULL;
    return removed;
}

void AVL::deleteNode(int key, EventLog* events)
{
    remove(key, events);
}

AVLNode* AVL::search(int key, EventLog* events) const
{
    AVLNode* cur = root;
    while (cur)
    {
        if (key < cur->key)
        {
            if (events) events->add(Event::COMPARE, cur->id, key, -1);
            cur = (AVLNode*)cur->left;
        }
        else if (key > cur->key)
        {
            if (events) events->add(Event::COMPARE, cur->id, key, 1);
            cur = (AVLNode*)cur->right;
        }
        else
        {
            if (events) events->add(Event::COMPARE, cur->id, key, 0);
            return cur;
        }
    }
    return NULL;
}

AVLNode* AVL::findMin() const
{
    return findMinNode(root);
}

AVLNode* AVL::findMax() const
{
    AVLNode* cur = root;
    if (!cur) return NULL;
    while (cur->right) cur = (AVLNode*)cur->right;
    return cur;
}

AVLNode* AVL::kth(int k) const
{
    if (k < 1 || k > nodeCount) return NULL;
    AVLNode* cur = root;
    while (cur)
    {
        int leftSize = getSize((AVLNode*)cur->left);
        if (k == leftSize + 1) return cur;
        if (k <= leftSize)
            cur = (AVLNode*)cur->left;
        else
        {
            k -= (leftSize + 1);
            cur = (AVLNode*)cur->right;
        }
    }
    return NULL;
}

int AVL::kthSmallest(int k) const
{
    AVLNode* node = kth(k);
    return node ? node->key : -1;
}

int AVL::rank(int key) const
{
    int res = 0;
    AVLNode* cur = root;
    while (cur)
    {
        if (key < cur->key)
            cur = (AVLNode*)cur->left;
        else if (key > cur->key)
        {
            res += getSize((AVLNode*)cur->left) + 1;
            cur = (AVLNode*)cur->right;
        }
        else
        {
            res += getSize((AVLNode*)cur->left) + 1;
            return res;
        }
    }
    return res;
}

int AVL::countInRange(int lo, int hi) const
{
    if (lo > hi) return 0;
    return rank(hi) - rank(lo - 1);
}

bool AVL::checkBalancedRec(AVLNode* node) const
{
    if (!node) return true;
    int bf = balanceFactor(node);
    if (bf < -1 || bf > 1) return false;
    return checkBalancedRec((AVLNode*)node->left) && checkBalancedRec((AVLNode*)node->right);
}

bool AVL::isBalanced() const
{
    return checkBalancedRec(root);
}

long long AVL::getRotationCount() const
{
    return rotationCount;
}

void AVL::resetRotationCount()
{
    rotationCount = 0;
}

void AVL::serializeRec(AVLNode* node, std::string& out) const
{
    if (!node)
    {
        out += "# ";
        return;
    }
    out += std::to_string(node->key) + " ";
    serializeRec((AVLNode*)node->left, out);
    serializeRec((AVLNode*)node->right, out);
}

std::string AVL::serialize() const
{
    std::string out;
    serializeRec(root, out);
    return out;
}

AVLNode* AVL::deserializeRec(const std::string& data, int& pos, AVLNode* parent)
{
    int n = (int)data.size();
    while (pos < n && data[pos] == ' ') pos++;
    if (pos >= n) return NULL;

    if (data[pos] == '#')
    {
        pos++;
        return NULL;
    }

    int start = pos;
    if (data[pos] == '-') pos++;
    while (pos < n && data[pos] >= '0' && data[pos] <= '9') pos++;
    int val = std::atoi(data.substr(start, pos - start).c_str());

    AVLNode* node = new AVLNode(val, nextId++);
    node->parent = parent;
    nodeCount++;
    node->left = deserializeRec(data, pos, node);
    node->right = deserializeRec(data, pos, node);
    updateNode(node, NULL);
    return node;
}

void AVL::deserialize(const std::string& data)
{
    clear();
    int pos = 0;
    root = deserializeRec(data, pos, NULL);
}
