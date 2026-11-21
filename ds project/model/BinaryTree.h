#ifndef BINARYTREE_H
#define BINARYTREE_H

#include "TreeNode.h"
#include "EventLog.h"

class BinaryTree
{
private:
    TreeNode* root;
    int nextId;
    int nodeCount;
    int buildLimit;
    bool buildFailed;

    void deleteTree(TreeNode* node);
    int countNodes(TreeNode* node) const;
    int getHeight(TreeNode* node) const;
    int getDiameter(TreeNode* node, int& best) const;
    void fillPreorder(TreeNode* node, int* ids, int& index) const;
    void fillInorder(TreeNode* node, int* ids, int& index) const;
    void fillPostorder(TreeNode* node, int* ids, int& index) const;
    TreeNode* findById(TreeNode* node, int id) const;
    TreeNode* lcaNode(TreeNode* node, int a, int b) const;
    TreeNode* buildPreIn(int pre[], int in[], int start, int end, int& preIndex, TreeNode* parent);
    TreeNode* buildPostIn(int post[], int in[], int start, int end, int& postIndex, TreeNode* parent);
    bool same(TreeNode* a, TreeNode* b) const;
    void mirrorNodes(TreeNode* node);

public:
    BinaryTree();
    ~BinaryTree();

    TreeNode* getRoot() const;
    int size() const;
    bool empty() const;
    void clear();

    void insertLevelOrder(int value);

                                                                                        
    int* preorder(int& count) const;
    int* inorder(int& count) const;
    int* postorder(int& count) const;
    int* levelOrder(int& count) const;

    int* preorderIterative(int& count) const;
    int* inorderIterative(int& count) const;
    int* postorderIterative(int& count) const;
    int* levelOrderIterative(int& count) const;

                                                                       
    bool buildFromPreIn(int preorderValues[], int inorderValues[], int count);
    bool buildFromPostIn(int postorderValues[], int inorderValues[], int count);

    int height() const;                                                            
    int height(TreeNode* node) const;
    int diameter() const;                                             
    TreeNode* lca(int idA, int idB) const;
    int* pathTo(int nodeId, int& count) const;                     
    void mirror();
    bool isSameTree(const BinaryTree& other) const;
    bool isSymmetric() const;
};

#endif
