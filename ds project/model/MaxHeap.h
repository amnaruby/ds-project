#ifndef MAXHEAP_H
#define MAXHEAP_H

#include <string>
#include "EventLog.h"

class MaxHeap
{
private:
    int* arr;
    int capacity;
    int totalSize;
    int heapSize;
    long long comparisons;
    long long swaps;

    void resize(int minCap);
    void swapAt(int i, int j, int reason, EventLog* events);
    void siftUp(int index, EventLog* events);
    void siftDown(int index, int size, int reason, EventLog* events);
    void extractStep(EventLog* events);

public:
    MaxHeap(int initialCapacity = 16);
    ~MaxHeap();

    void clear();
    bool insert(int value, EventLog* events = NULL);
    int extractMax(EventLog* events = NULL);
    int peekMax() const;

    void buildMaxHeap(const int input[], int size, EventLog* events = NULL);
    void heapify(int index, EventLog* events = NULL);
    void siftDown(int index, int size, EventLog* events = NULL);
    void siftUp(int index);

    void heapSort(int input[], int size, EventLog* events = NULL);
    bool heapSortInPlace(EventLog* events = NULL);

    bool isMaxHeap() const;

    int getSize() const;
    int getTotalSize() const;
    int* getArray() const;

    long long getComparisons() const;
    long long getSwaps() const;
    void resetStats();

    std::string serialize() const;
    void deserialize(const std::string& data);
};

#endif