#include "Validator.h"
#include <climits>

bool Validator::checkBinaryNode(TreeNode* node, TreeNode* expectedParent,
    TreeNode** visited, int& used, int capacity)
{
    if (!node) return true;
    if (used >= capacity) return false;
    for (int i = 0; i < used; i++)
        if (visited[i] == node) return false;
    visited[used++] = node;
    if (node->parent != expectedParent) return false;
    return checkBinaryNode(node->left, node, visited, used, capacity) &&
        checkBinaryNode(node->right, node, visited, used, capacity);
}

bool Validator::checkBSTNode(BSTNode* node, BSTNode* expectedParent,
    long long low, long long high, TreeNode** visited, int& used, int capacity)
{
    if (!node) return true;
    if (used >= capacity) return false;
    for (int i = 0; i < used; i++)
        if (visited[i] == node) return false;
    visited[used++] = node;
    if (node->parent != expectedParent) return false;
    if (node->key <= low || node->key >= high) return false;
    if (node->value != node->key) return false;
    return checkBSTNode((BSTNode*)node->left, node, low, node->key, visited, used, capacity) &&
        checkBSTNode((BSTNode*)node->right, node, node->key, high, visited, used, capacity);
}

bool Validator::checkAVLNode(AVLNode* node, AVLNode* expectedParent,
    long long low, long long high, TreeNode** visited, int& used, int capacity,
    int& outHeight, int& outSize)
{
    if (!node)
    {
        outHeight = 0;
        outSize = 0;
        return true;
    }
    if (used >= capacity) return false;
    for (int i = 0; i < used; i++)
        if (visited[i] == node) return false;
    visited[used++] = node;

    if (node->parent != expectedParent) return false;
    if (node->key <= low || node->key >= high) return false;
    if (node->value != node->key) return false;

    int lh = 0, ls = 0, rh = 0, rs = 0;
    if (!checkAVLNode((AVLNode*)node->left, node, low, node->key, visited, used, capacity, lh, ls))
        return false;
    if (!checkAVLNode((AVLNode*)node->right, node, node->key, high, visited, used, capacity, rh, rs))
        return false;

    int bf = lh - rh;
    if (bf < -1 || bf > 1) return false;

    outHeight = 1 + (lh > rh ? lh : rh);
    outSize = 1 + ls + rs;

    if (node->height != outHeight) return false;
    if (node->size != outSize) return false;

    return true;
}

bool Validator::validateBinaryTree(const BinaryTree& tree)
{
    int capacity = tree.size();
    if (!tree.getRoot()) return capacity == 0;
    if (capacity <= 0 || tree.getRoot()->parent != NULL) return false;
    TreeNode** visited = new TreeNode * [capacity];
    int used = 0;
    bool valid = checkBinaryNode(tree.getRoot(), NULL, visited, used, capacity);
    if (valid)
        for (int i = 0; i < used; i++)
            for (int j = i + 1; j < used; j++)
                if (visited[i]->id == visited[j]->id) valid = false;
    delete[] visited;
    return valid && used == capacity;
}

bool Validator::validateBST(const BST& tree)
{
    int capacity = tree.size();
    if (!tree.getRoot()) return capacity == 0;
    if (capacity <= 0 || tree.getRoot()->parent != NULL) return false;
    TreeNode** visited = new TreeNode * [capacity];
    int used = 0;
    bool valid = checkBSTNode(tree.getRoot(), NULL, LLONG_MIN, LLONG_MAX,
        visited, used, capacity);
    if (valid)
        for (int i = 0; i < used; i++)
            for (int j = i + 1; j < used; j++)
                if (visited[i]->id == visited[j]->id) valid = false;
    delete[] visited;
    return valid && used == capacity;
}

bool Validator::validateAVL(const AVL& tree)
{
    int capacity = tree.size();
    if (!tree.getRoot()) return capacity == 0;
    if (capacity <= 0 || tree.getRoot()->parent != NULL) return false;
    TreeNode** visited = new TreeNode * [capacity];
    int used = 0;
    int h = 0, s = 0;
    bool valid = checkAVLNode(tree.getRoot(), NULL, LLONG_MIN, LLONG_MAX,
        visited, used, capacity, h, s);
    if (valid)
        for (int i = 0; i < used; i++)
            for (int j = i + 1; j < used; j++)
                if (visited[i]->id == visited[j]->id) valid = false;
    delete[] visited;
    return valid && used == capacity && s == capacity;
}

bool Validator::validateMaxHeap(const MaxHeap& heap)
{
    int active = heap.getSize();
    int total = heap.getTotalSize();
    const int* arr = heap.getArray();
    if (active < 0 || total < 0 || active > total) return false;
    if (total > 0 && !arr) return false;
    for (int i = 0; i < active; i++)
    {
        int left = 2 * i + 1;
        int right = 2 * i + 2;
        if (left < active && arr[i] < arr[left]) return false;
        if (right < active && arr[i] < arr[right]) return false;
    }
    return true;
}