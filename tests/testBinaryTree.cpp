#include <iostream>
#include "TestStats.h"
#include "../model/BinaryTree.h"
#include "../model/Validator.h"

void runBinaryTreeTests(TestStats& t)
{
    std::cout << "--- BinaryTree ---" << std::endl;
    BinaryTree tree;
    t.check(tree.empty() && tree.size() == 0 && tree.height() == 0, "new tree is empty");

    tree.insertLevelOrder(10);
    tree.insertLevelOrder(20);
    tree.insertLevelOrder(30);
    tree.insertLevelOrder(40);
    tree.insertLevelOrder(50);
    t.check(tree.size() == 5 && tree.height() == 3, "level order insertion and height");

    int n = 0;
    int* pre = tree.preorder(n);
    t.check(n == 5 && pre[0] == 1 && pre[1] == 2 && pre[2] == 4 &&
        pre[3] == 5 && pre[4] == 3, "recursive preorder");
    delete[] pre;

    int* in = tree.inorder(n);
    t.check(n == 5 && in[0] == 4 && in[1] == 2 && in[2] == 5 &&
        in[3] == 1 && in[4] == 3, "recursive inorder");
    delete[] in;

    int* post = tree.postorder(n);
    t.check(n == 5 && post[0] == 4 && post[1] == 5 && post[2] == 2 &&
        post[3] == 3 && post[4] == 1, "recursive postorder");
    delete[] post;

    int* level = tree.levelOrder(n);
    t.check(n == 5 && level[0] == 1 && level[1] == 2 && level[2] == 3 &&
        level[3] == 4 && level[4] == 5, "level order");
    delete[] level;

    int* ipre = tree.preorderIterative(n);
    int* iin = tree.inorderIterative(n);
    int* ipost = tree.postorderIterative(n);
    bool same = n == 5;
    int count2 = 0;
    int* rpre = tree.preorder(count2);
    for (int i = 0; i < n; i++) if (ipre[i] != rpre[i]) same = false;
    delete[] rpre;
    int* rin = tree.inorder(count2);
    for (int i = 0; i < n; i++) if (iin[i] != rin[i]) same = false;
    delete[] rin;
    int* rpost = tree.postorder(count2);
    for (int i = 0; i < n; i++) if (ipost[i] != rpost[i]) same = false;
    delete[] rpost;
    delete[] ipre; delete[] iin; delete[] ipost;
    t.check(same, "iterative traversals match recursive traversals");

    t.check(tree.diameter() == 3, "diameter measured in edges");
    TreeNode* ancestor = tree.lca(4, 5);
    t.check(ancestor != NULL && ancestor->id == 2, "LCA of sibling nodes");
    t.check(tree.lca(4, 99) == NULL, "LCA rejects missing node");

    int* path = tree.pathTo(5, n);
    t.check(n == 3 && path[0] == 1 && path[1] == 2 && path[2] == 5, "root to node path");
    delete[] path;
    path = tree.pathTo(99, n);
    t.check(path == NULL && n == 0, "path rejects missing node");

    t.check(Validator::validateBinaryTree(tree), "validator accepts valid tree");
    TreeNode* savedParent = tree.getRoot()->left->parent;
    tree.getRoot()->left->parent = NULL;
    t.check(!Validator::validateBinaryTree(tree), "validator detects wrong parent pointer");
    tree.getRoot()->left->parent = savedParent;
    BinaryTree copy;
    copy.insertLevelOrder(10); copy.insertLevelOrder(20); copy.insertLevelOrder(30);
    copy.insertLevelOrder(40); copy.insertLevelOrder(50);
    t.check(tree.isSameTree(copy) && tree.isSymmetric() == false, "tree comparison and symmetry");
    tree.mirror();
    t.check(tree.getRoot()->left->value == 30 && tree.getRoot()->right->value == 20,
        "mirror swaps children");
    t.check(Validator::validateBinaryTree(tree), "validator accepts mirrored tree");

    int preValues[] = { 1, 2, 4, 5, 3 };
    int inValues[] = { 4, 2, 5, 1, 3 };
    BinaryTree built;
    t.check(built.buildFromPreIn(preValues, inValues, 5), "build from preorder and inorder");
    t.check(built.getRoot()->value == 1 && built.getRoot()->left->value == 2 &&
        built.getRoot()->right->value == 3 && built.height() == 3, "preorder build structure");

    int postValues[] = { 4, 5, 2, 3, 1 };
    BinaryTree built2;
    t.check(built2.buildFromPostIn(postValues, inValues, 5), "build from postorder and inorder");
    t.check(built2.getRoot()->value == 1 && built2.getRoot()->left->value == 2,
        "postorder build structure");

    int badPre[] = { 1, 2, 3 };
    int badIn[] = { 3, 1, 2 };
    BinaryTree bad;
    t.check(!bad.buildFromPreIn(badPre, badIn, 3) && bad.empty(), "reject inconsistent traversals");

    tree.clear();
    t.check(tree.empty() && tree.size() == 0 && Validator::validateBinaryTree(tree),
        "clear leaves valid empty tree");
}
