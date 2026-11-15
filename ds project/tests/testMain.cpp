#include <iostream>
#include "../model/BinaryTree.h"
#include "../model/BST.h"
using namespace std;

void printIDs(int* ids, int count)
{
    for (int i = 0; i < count; i++)
        cout << ids[i] << " ";
    cout << endl;
}

int main()
{
    cout << "===== BINARY TREE TESTS =====" << endl;

    BinaryTree tree;
    tree.insertLevelOrder(10);
    tree.insertLevelOrder(20);
    tree.insertLevelOrder(30);
    tree.insertLevelOrder(40);
    tree.insertLevelOrder(50);

    int count = 0;
    int* ids = tree.preorder(count);
    cout << "Preorder node IDs: ";
    printIDs(ids, count);
    delete[] ids;

    ids = tree.inorder(count);
    cout << "Inorder node IDs: ";
    printIDs(ids, count);
    delete[] ids;

    ids = tree.postorder(count);
    cout << "Postorder node IDs: ";
    printIDs(ids, count);
    delete[] ids;

    ids = tree.levelOrder(count);
    cout << "Level order node IDs: ";
    printIDs(ids, count);
    delete[] ids;

    cout << "Tree height: " << tree.height() << endl;

    cout << endl << "===== BST TESTS =====" << endl;

    BST bst;

    cout << "Insert 50: " << (bst.insert(50) ? "SUCCESS" : "DUPLICATE") << endl;
    cout << "Insert 30: " << (bst.insert(30) ? "SUCCESS" : "DUPLICATE") << endl;
    cout << "Insert 70: " << (bst.insert(70) ? "SUCCESS" : "DUPLICATE") << endl;
    cout << "Insert 20: " << (bst.insert(20) ? "SUCCESS" : "DUPLICATE") << endl;
    cout << "Insert 40: " << (bst.insert(40) ? "SUCCESS" : "DUPLICATE") << endl;
    cout << "Insert 60: " << (bst.insert(60) ? "SUCCESS" : "DUPLICATE") << endl;
    cout << "Insert 80: " << (bst.insert(80) ? "SUCCESS" : "DUPLICATE") << endl;

    cout << "Insert duplicate 30: " << (bst.insert(30) ? "SUCCESS (ERROR)" : "REJECTED (CORRECT)") << endl;

    BSTNode* found = bst.search(40);
    if (found != NULL)
        cout << "Search 40: FOUND, node ID = " << found->id << endl;
    else
        cout << "Search 40: NOT FOUND (ERROR)" << endl;

    found = bst.search(90);
    if (found == NULL)
        cout << "Search 90: NOT FOUND (CORRECT)" << endl;
    else
        cout << "Search 90: FOUND (ERROR)" << endl;

    cout << "Search root key 50: " << (bst.search(50) != NULL ? "FOUND (CORRECT)" : "NOT FOUND (ERROR)") << endl;

    return 0;
}
