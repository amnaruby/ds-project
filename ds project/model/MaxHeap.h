
#ifndef MAXHEAP_H
#define MAXHEAP_H

class MaxHeap
{
private:
    int* arr;
    int capacity;
    int heapSize;

    void resize();
    void siftUp(int index);
    void siftDown(int index);

public:
    MaxHeap(int size);

    void insert(int value);
    int extractMax();

    void buildMaxHeap(int input[], int size);
    void heapify(int index);

    void heapSort(int input[], int size);

    bool isMaxHeap();

    int getSize();
    int* getArray();

    ~MaxHeap();
};

#endif
