#include "BST.h"

BST::BST() //constructor
{
    root = NULL;
    nextId = 1;
}

BST::~BST() //destructorior
{
    deleteTree(root);
}

void BST::deleteTree(BSTNode* node) //DELEITNG NODE 
{
    if (node == NULL)
        return;

    deleteTree((BSTNode*)node->left);
    deleteTree((BSTNode*)node->right);
    delete node;
}

BSTNode* BST::getRoot() const
{
    return root;
}

bool BST::insert(int key) //INSERTING NODE IN BST
{
    BSTNode* newNode = new BSTNode(key, nextId);

    if (root == NULL)
    {
        root = newNode;
        nextId++;
        return true;
    }

    BSTNode* current = root;
    BSTNode* parent = NULL;

    while (current != NULL)
    {
        parent = current;

        if (key < current->key)
            current = (BSTNode*)current->left;

        else if (key > current->key)
            current = (BSTNode*)current->right;

        else
        {
            delete newNode;
            return false;
        }
    }

    newNode->parent = parent;

    if (key < parent->key)
        parent->left = newNode;

    else
        parent->right = newNode;

    nextId++;
    return true;
}

BSTNode* BST::search(int key) const
{
    BSTNode* current = root;

    while (current != NULL)
    {
        if (key == current->key)
            return current;

        else if (key < current->key)
            current = (BSTNode*)current->left;

        else
            current = (BSTNode*)current->right;
    }

    return NULL;
}
