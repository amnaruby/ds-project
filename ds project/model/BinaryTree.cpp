#include "BinaryTree.h"

BinaryTree::BinaryTree() //consuhturoct
{
    root = NULL;
    nextId = 1;
    nodeCount = 0;
}

BinaryTree::~BinaryTree() //desuteocir
{
    deleteTree(root);
}

void BinaryTree::deleteTree(TreeNode* node)
{
    if (node == NULL)
        return;

    deleteTree(node->left);
    deleteTree(node->right);
    delete node;
}

TreeNode* BinaryTree::getRoot() const
{
    return root;
}

void BinaryTree::insertLevelOrder(int value)
{
    TreeNode* newNode = new TreeNode(value, nextId);
    nextId++;

    if (root == NULL)
    {
        root = newNode;
        nodeCount++;
        return;
    }

    TreeNode** queue = new TreeNode * [nodeCount + 1];
    int front = 0;
    int rear = 0;

    queue[rear] = root;
    rear++;

    while (front < rear)
    {
        TreeNode* current = queue[front];
        front++;

        if (current->left == NULL)
        {
            current->left = newNode;
            newNode->parent = current;
            break;
        }
        else
        {
            queue[rear] = current->left;
            rear++;
        }

        if (current->right == NULL)
        {
            current->right = newNode;
            newNode->parent = current;
            break;
        }
        else
        {
            queue[rear] = current->right;
            rear++;
        }
    }

    delete[] queue;
    nodeCount++;
}

int BinaryTree::countNodes(TreeNode* node) const
{
    if (node == NULL)
        return 0;

    return 1 + countNodes(node->left) + countNodes(node->right);
}

void BinaryTree::fillPreorder(TreeNode* node, int* ids, int& index) const
{
    if (node == NULL)
        return;

    ids[index] = node->id;
    index++;

    fillPreorder(node->left, ids, index);
    fillPreorder(node->right, ids, index);
}

void BinaryTree::fillInorder(TreeNode* node, int* ids, int& index) const
{
    if (node == NULL)
        return;

    fillInorder(node->left, ids, index);
    ids[index] = node->id;
    index++;
    fillInorder(node->right, ids, index);
}

void BinaryTree::fillPostorder(TreeNode* node, int* ids, int& index) const
{
    if (node == NULL)
        return;

    fillPostorder(node->left, ids, index);
    fillPostorder(node->right, ids, index);
    ids[index] = node->id;
    index++;
}

int* BinaryTree::preorder(int& count) const
{
    count = countNodes(root);
    if (count == 0)
        return NULL;

    int* ids = new int[count];
    int index = 0;
    fillPreorder(root, ids, index);
    return ids;
}

int* BinaryTree::inorder(int& count) const
{
    count = countNodes(root);
    if (count == 0)
        return NULL;

    int* ids = new int[count];
    int index = 0;
    fillInorder(root, ids, index);
    return ids;
}

int* BinaryTree::postorder(int& count) const
{
    count = countNodes(root);
    if (count == 0)
        return NULL;

    int* ids = new int[count];
    int index = 0;
    fillPostorder(root, ids, index);
    return ids;
}

int* BinaryTree::levelOrder(int& count) const
{
    count = countNodes(root);
    if (count == 0)
        return NULL;

    int* ids = new int[count];
    TreeNode** queue = new TreeNode * [count];
    int front = 0;
    int rear = 0;
    int index = 0;

    queue[rear] = root;
    rear++;

    while (front < rear)
    {
        TreeNode* current = queue[front];
        front++;

        ids[index] = current->id;
        index++;

        if (current->left != NULL)
        {
            queue[rear] = current->left;
            rear++;
        }

        if (current->right != NULL)
        {
            queue[rear] = current->right;
            rear++;
        }
    }

    delete[] queue;
    return ids;
}

int BinaryTree::getHeight(TreeNode* node) const
{
    if (node == NULL)
        return 0;

    int leftHeight = getHeight(node->left);
    int rightHeight = getHeight(node->right);

    if (leftHeight > rightHeight)
        return leftHeight + 1;
    return rightHeight + 1;
}

int BinaryTree::height() const
{
    return getHeight(root);
}
