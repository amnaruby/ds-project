#include "Validator.h"
#include <climits>
/* defines macro constants for the minimum and maximum limits of fundamental integer data 
types(such as int, char, short, long, and long long)
*/

bool Validator::checkBinaryNode(TreeNode* node, TreeNode* expectedParent,
    TreeNode** visited, int& used, int capacity)
{
    if (!node) return true;
    if (used >= capacity) return false;
    for (int i = 0; i < used; i++)
        if (visited[i] == node) return false; // cycle or shared child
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
