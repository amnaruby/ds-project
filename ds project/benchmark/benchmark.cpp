#include "../model/AVL.h"
#include "../model/BST.h"
#include "../model/MaxHeap.h"
#include <algorithm> //remove later
#include <chrono> //also remove later
#include <iomanip>
#include <iostream>
#include <random>
#include <string>
#include <utility>//remove
#include <vector>//remove l8er

namespace
{
    using Clock = std::chrono::steady_clock;

    double milliseconds(Clock::time_point begin, Clock::time_point end)
    {
        return std::chrono::duration<double, std::milli>(end - begin).count();
    }

    int treeHeight(const TreeNode* node)
    {
        if (!node) return 0;
        std::vector<std::pair<const TreeNode*, int>> pending;
        pending.push_back(std::make_pair(node, 1));
        int maximum = 0;
        while (!pending.empty())
        {
            const TreeNode* current = pending.back().first;
            int depth = pending.back().second;
            pending.pop_back();
            if (depth > maximum) maximum = depth;
            if (current->left) pending.push_back(std::make_pair(current->left, depth + 1));
            if (current->right) pending.push_back(std::make_pair(current->right, depth + 1));
        }
        return maximum;
    }

    std::vector<int> makeKeys(int n, bool shuffled, unsigned int seed)
    {
        std::vector<int> values(n);
        for (int i = 0; i < n; ++i) values[i] = i + 1;
        if (shuffled)
        {
            std::mt19937 rng(seed);
            std::shuffle(values.begin(), values.end(), rng);
        }
        return values;
    }

    long long countBstSearchComparisons(const BSTNode* root, int key)
    {
        long long count = 0;
        while (root)
        {
            ++count;
            if (key == root->key) break;
            root = key < root->key
                ? static_cast<const BSTNode*>(root->left)
                : static_cast<const BSTNode*>(root->right);
        }
        return count;
    }

    long long countAvlSearchComparisons(const AVLNode* root, int key)
    {
        long long count = 0;
        while (root)
        {
            ++count;
            if (key == root->key) break;
            root = key < root->key
                ? static_cast<const AVLNode*>(root->left)
                : static_cast<const AVLNode*>(root->right);
        }
        return count;
    }

    void printRow(const char* section, const char* algorithm, const char* input,
        int n, double timeMs, double comparisons, long long swaps,
        long long heightOrValid, const char* note)
    {
        std::cout << section << ',' << algorithm << ',' << input << ',' << n << ','
            << std::fixed << std::setprecision(4) << timeMs << ','
            << std::setprecision(3) << comparisons << ',' << swaps << ','
            << heightOrValid << ',' << note << '\n';
    }

    void mergeSortRange(std::vector<int>& values, std::vector<int>& temp,
        int first, int last, long long& comparisons)
    {
        if (last - first < 2) return;
        int middle = first + (last - first) / 2;
        mergeSortRange(values, temp, first, middle, comparisons);
        mergeSortRange(values, temp, middle, last, comparisons);
        int left = first, right = middle, out = first;
        while (left < middle && right < last)
        {
            ++comparisons;
            if (values[left] <= values[right]) temp[out++] = values[left++];
            else temp[out++] = values[right++];
        }
        while (left < middle) temp[out++] = values[left++];
        while (right < last) temp[out++] = values[right++];
        for (int i = first; i < last; ++i) values[i] = temp[i];
    }

    std::vector<int> makeHeapInput(int n, const char* pattern, unsigned int seed)
    {
        std::vector<int> values(n);
        std::mt19937 rng(seed);
        if (std::string(pattern) == "ascending")
        {
            for (int i = 0; i < n; ++i) values[i] = i;
        }
        else if (std::string(pattern) == "reverse")
        {
            for (int i = 0; i < n; ++i) values[i] = n - i;
        }
        else if (std::string(pattern) == "duplicate-heavy")
        {
            std::uniform_int_distribution<int> pick(0, n > 0 ? n / 20 : 0);
            for (int& value : values) value = pick(rng);
        }
        else
        {
            std::uniform_int_distribution<int> pick(0, n > 0 ? n * 4 : 0);
            for (int& value : values) value = pick(rng);
        }
        return values;
    }
}

void runBenchmarks()
{
    const int sizes[] = { 100, 1000, 10000 };
    const int searchCount = 10000;
    const int orderQueryCount = 1000;
    std::cout << "section,algorithm,input,n,time_ms,comparisons,swaps,height_or_valid,note\n";

    for (int n : sizes)
    {
        for (int randomCase = 0; randomCase < 2; ++randomCase)
        {
            const char* inputName = randomCase ? "random" : "sorted";
            std::vector<int> keys = makeKeys(n, randomCase != 0, 117u + n);

            BST bst;
            auto start = Clock::now();
            for (int key : keys) bst.insert(key, NULL);
            double bstBuildMs = milliseconds(start, Clock::now());
            int bstHeight = treeHeight(bst.getRoot());
            printRow("tree_build", "BST", inputName, n, bstBuildMs, 0, 0,
                bstHeight, "height_in_nodes");

            AVL avl;
            start = Clock::now();
            for (int key : keys) avl.insert(key, NULL);
            double avlBuildMs = milliseconds(start, Clock::now());
            int avlHeight = treeHeight(avl.getRoot());
            printRow("tree_build", "AVL", inputName, n, avlBuildMs, 0,
                avl.getRotationCount(), avlHeight, "swaps_field_is_rotation_count");

            std::mt19937 queryRng(914u + n + randomCase);
            std::uniform_int_distribution<int> query(1, n);
            std::vector<int> queries(searchCount);
            for (int& key : queries) key = query(queryRng);

            long long bstComparisons = 0;
            for (int key : queries) bstComparisons += countBstSearchComparisons(bst.getRoot(), key);
            start = Clock::now();
            for (int key : queries) (void)bst.search(key, NULL);
            double bstSearchMs = milliseconds(start, Clock::now());
            printRow("search", "BST", inputName, n, bstSearchMs,
                (double)bstComparisons / searchCount, 0, bstHeight, "10000_successful_queries_avg_comparisons");

            long long avlComparisons = 0;
            for (int key : queries) avlComparisons += countAvlSearchComparisons(avl.getRoot(), key);
            start = Clock::now();
            for (int key : queries) (void)avl.search(key, NULL);
            double avlSearchMs = milliseconds(start, Clock::now());
            printRow("search", "AVL", inputName, n, avlSearchMs,
                (double)avlComparisons / searchCount, 0, avlHeight, "10000_successful_queries_avg_comparisons");

            if (randomCase == 0)
            {
                for (int randomInsert = 0; randomInsert < 2; ++randomInsert)
                {
                    std::vector<int> insertKeys = makeKeys(n, randomInsert != 0, 440u + n);
                    AVL insertTree;
                    start = Clock::now();
                    for (int key : insertKeys) insertTree.insert(key, NULL);
                    double insertMs = milliseconds(start, Clock::now());
                    long long rotations = insertTree.getRotationCount();
                    printRow("AVL_insert_rotations", "AVL", randomInsert ? "random" : "sorted",
                        n, insertMs, (double)rotations / n, rotations,
                        treeHeight(insertTree.getRoot()), "comparisons_field_is_avg_rotations_per_insert");

                    AVL deleteTree;
                    for (int key : insertKeys) deleteTree.insert(key, NULL);
                    deleteTree.resetRotationCount();
                    std::vector<int> deleteKeys = insertKeys;
                    if (randomInsert)
                    {
                        std::mt19937 deleteRng(994u + n);
                        std::shuffle(deleteKeys.begin(), deleteKeys.end(), deleteRng);
                    }
                    long long deleteRotations = 0;
                    long long maxRotations = 0;
                    start = Clock::now();
                    for (int key : deleteKeys)
                    {
                        long long before = deleteTree.getRotationCount();
                        deleteTree.remove(key, NULL);
                        long long delta = deleteTree.getRotationCount() - before;
                        deleteRotations += delta;
                        if (delta > maxRotations) maxRotations = delta;
                    }
                    double deleteMs = milliseconds(start, Clock::now());
                    printRow("AVL_delete_rotations", "AVL", randomInsert ? "random_delete" : "sorted_delete",
                        n, deleteMs, (double)deleteRotations / n, deleteRotations,
                        maxRotations, "height_field_is_max_rotations_for_one_delete");
                }
            }

            std::vector<int> kth(orderQueryCount);
            std::uniform_int_distribution<int> pickK(1, n);
            for (int& k : kth) k = pickK(queryRng);
            start = Clock::now();
            for (int k : kth) (void)bst.kthSmallest(k);
            double bstKthMs = milliseconds(start, Clock::now());
            printRow("order_statistics", "BST_kthSmallest", inputName, n,
                bstKthMs, 0, 0, bstHeight, "1000_queries_iterative_inorder_scan");
            start = Clock::now();
            for (int k : kth) (void)avl.kthSmallest(k);
            double avlKthMs = milliseconds(start, Clock::now());
            printRow("order_statistics", "AVL_kthSmallest", inputName, n,
                avlKthMs, 0, 0, avlHeight, "1000_queries_subtree_size");
        }

        for (const char* pattern : { "random", "ascending", "reverse" })
        {
            std::vector<int> input = makeHeapInput(n, pattern, 731u + n);
            MaxHeap heap(n);
            heap.resetStats();
            auto start = Clock::now();
            heap.buildMaxHeap(input.data(), n, NULL);
            double buildMs = milliseconds(start, Clock::now());
            printRow("heap_build", "bottom_up_MaxHeap", pattern, n, buildMs,
                (double)heap.getComparisons(), heap.getSwaps(), heap.isMaxHeap() ? 1 : 0,
                "validity_flag_one_means_true");
        }

        for (const char* pattern : { "random", "ascending", "reverse", "duplicate-heavy" })
        {
            std::vector<int> input = makeHeapInput(n, pattern, 901u + n);
            std::vector<int> expected = input;
            std::sort(expected.begin(), expected.end());

            MaxHeap heap(n);
            heap.buildMaxHeap(input.data(), n, NULL);
            heap.resetStats();
            auto start = Clock::now();
            bool accepted = heap.heapSortInPlace(NULL);
            double heapSortMs = milliseconds(start, Clock::now());
            bool heapSorted = accepted && heap.getSize() == 0;
            const int* heapResult = heap.getArray();
            for (int i = 0; i < n && heapSorted; ++i)
                if (heapResult[i] != expected[i]) heapSorted = false;
            printRow("sort", "HeapSort_in_place", pattern, n, heapSortMs,
                (double)heap.getComparisons(), heap.getSwaps(), heapSorted ? 1 : 0,
                "validity_flag_one_means_sorted_O1_auxiliary");

            std::vector<int> mergeValues = input;
            std::vector<int> temp(n);
            long long mergeComparisons = 0;
            start = Clock::now();
            mergeSortRange(mergeValues, temp, 0, n, mergeComparisons);
            double mergeMs = milliseconds(start, Clock::now());
            bool mergeSorted = mergeValues == expected;
            printRow("sort", "MergeSort", pattern, n, mergeMs,
                (double)mergeComparisons, 0, mergeSorted ? 1 : 0,
                "validity_flag_one_means_sorted_ON_auxiliary");
        }
    }
}

