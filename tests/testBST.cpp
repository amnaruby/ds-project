#include <iostream>
#include "TestStats.h"
#include "../model/BST.h"
#include "../model/Validator.h"

void runBSTTests(TestStats& t)
{
    std::cout << "--- BST ---" << std::endl;
    BST tree;
    EventLog events;
    t.check(tree.empty() && tree.size() == 0, "new BST is empty");

    t.check(tree.insert(50, &events), "insert root");
    t.check(tree.insert(30, &events), "insert left child");
    t.check(tree.insert(70, &events), "insert right child");
    t.check(tree.insert(20, &events) && tree.insert(40, &events) &&
        tree.insert(60, &events) && tree.insert(80, &events), "insert remaining keys");
    t.check(!tree.insert(30, &events), "duplicate key rejected");
    t.check(events.countOfType(Event::INSERT) == 7, "insert events recorded");
    t.check(events.countOfType(Event::COMPARE) > 0, "insert comparisons recorded");
    t.check(Validator::validateBST(tree), "validator accepts valid BST");
    BSTNode* leftNode = (BSTNode*)tree.getRoot()->left;
    int savedKey = leftNode->key;
    int savedValue = leftNode->value;
    leftNode->key = 1000; leftNode->value = 1000;
    t.check(!Validator::validateBST(tree), "validator detects ordering violation");
    leftNode->key = savedKey; leftNode->value = savedValue;

    EventLog searchEvents;
    BSTNode* found = tree.search(40, &searchEvents);
    t.check(found != NULL && found->key == 40 && found->value == 40,
        "search finds key and node");
    t.check(searchEvents.countOfType(Event::COMPARE) == 3, "search emits comparisons");
    t.check(tree.search(99) == NULL, "search missing key");

    t.check(tree.findMin()->key == 20 && tree.findMax()->key == 80, "minimum and maximum");
    t.check(tree.successor(40)->key == 50 && tree.predecessor(40)->key == 30,
        "successor and predecessor with parent links");
    t.check(tree.successor(80) == NULL && tree.predecessor(20) == NULL,
        "no successor or predecessor at extremes");

    int count = 0;
    int* range = tree.rangeQuery(35, 65, count);
    t.check(count == 3 && range[0] == 40 && range[1] == 50 && range[2] == 60,
        "range query returns sorted values");
    delete[] range;
    range = tree.rangeQuery(100, 200, count);
    t.check(range == NULL && count == 0, "empty range query");
    range = tree.rangeQuery(70, 20, count);
    t.check(range == NULL && count == 0, "invalid range query");

    t.check(tree.kthSmallest(1)->key == 20 && tree.kthSmallest(4)->key == 50 &&
        tree.kthSmallest(7)->key == 80, "kth smallest");
    t.check(tree.kthSmallest(0) == NULL && tree.kthSmallest(8) == NULL,
        "kth rejects invalid k");
    t.check(tree.lcaBST(20, 40)->key == 30 && tree.lcaBST(20, 80)->key == 50,
        "BST lowest common ancestor");
    t.check(tree.lcaBST(20, 999) == NULL, "LCA rejects missing key");

    EventLog deleteEvents;
    t.check(tree.remove(20, &deleteEvents), "delete leaf");
    t.check(tree.search(20) == NULL && deleteEvents.countOfType(Event::UNLINK) == 1,
        "leaf deletion unlinks node");
    t.check(tree.remove(30, &deleteEvents), "delete node with one child");
    t.check(tree.search(30) == NULL && ((BSTNode*)tree.getRoot()->left)->key == 40,
        "one-child deletion reconnects child");
    t.check(tree.remove(50, &deleteEvents), "delete node with two children");
    t.check(tree.search(50) == NULL && tree.getRoot()->key == 60,
        "two-child deletion uses inorder successor");
    t.check(deleteEvents.countOfType(Event::SWAP_VALUE) == 1,
        "two-child deletion records value swap");
    t.check(Validator::validateBST(tree), "validator accepts BST after deletions");

    t.check(!tree.remove(999), "deleting missing key fails");
    tree.clear();
    t.check(tree.empty() && tree.size() == 0 && Validator::validateBST(tree),
        "clear leaves valid empty BST");

    BST skewed;
    skewed.insert(1); skewed.insert(2); skewed.insert(3); skewed.insert(4);
    t.check(((BSTNode*)skewed.getRoot()->right->right->right)->key == 4,
        "sorted insertion creates right leaning chain");
    t.check(Validator::validateBST(skewed), "validator accepts skewed BST");

    BST deep;
    for (int key = 1; key <= 10000; ++key) deep.insert(key);
    BSTNode* lastByRank = deep.kthSmallest(10000);
    t.check(lastByRank != NULL && lastByRank->key == 10000,
        "iterative kth-smallest handles a 10000-node chain");
    deep.clear();
    t.check(deep.empty(), "iterative clear handles a 10000-node chain");
}
