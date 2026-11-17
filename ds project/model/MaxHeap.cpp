#include "MaxHeap.h"
#include <cstdlib>
#include <climits>

MaxHeap::MaxHeap(int initialCapacity)
{
    capacity = initialCapacity > 4 ? initialCapacity : 16;
    arr = new int[capacity];
    totalSize = 0;
    heapSize = 0;
    comparisons = 0;
    swaps = 0;
}

MaxHeap::~MaxHeap()
{
    delete[] arr;
}

void MaxHeap::clear()
{
    totalSize = 0;
    heapSize = 0;
    comparisons = 0;
    swaps = 0;
}

void MaxHeap::resize(int minCap)
{
    if (minCap <= capacity) return;
    int newCap = capacity * 2;
    if (newCap < minCap) newCap = minCap;
    int* next = new int[newCap];
    for (int i = 0; i < totalSize; i++)
        next[i] = arr[i];
    delete[] arr;
    arr = next;
    capacity = newCap;
}

void MaxHeap::swapAt(int i, int j, int reason, EventLog* events)
{
    if (i == j) return;
    if (events) events->add(Event::HEAP_SWAP, i, j, reason, arr[i], arr[j]);
    int tmp = arr[i];
    arr[i] = arr[j];
    arr[j] = tmp;
    swaps++;
}

void MaxHeap::siftUp(int index, EventLog* events)
{
    while (index > 0)
    {
        int parent = (index - 1) / 2;
        comparisons++;
        if (arr[parent] >= arr[index]) break;
        swapAt(parent, index, Event::REASON_SIFT_UP, events);
        index = parent;
    }
}

void MaxHeap::siftUp(int index)
{
    siftUp(index, NULL);
}

void MaxHeap::siftDown(int index, int size, int reason, EventLog* events)
{
    while (true)
    {
        int left = 2 * index + 1;
        int right = 2 * index + 2;
        int largest = index;

        if (left < size)
        {
            comparisons++;
            if (arr[left] > arr[largest]) largest = left;
        }
        if (right < size)
        {
            comparisons++;
            if (arr[right] > arr[largest]) largest = right;
        }
        if (largest == index) break;

        swapAt(index, largest, reason, events);
        index = largest;
    }
}

void MaxHeap::siftDown(int index, int size, EventLog* events)
{
    siftDown(index, size, Event::REASON_SIFT_DOWN, events);
}

void MaxHeap::heapify(int index, EventLog* events)
{
    if (index < 0 || index >= heapSize) return;
    if (events) events->add(Event::HEAPIFY_START, index, heapSize);
    siftDown(index, heapSize, Event::REASON_SIFT_DOWN, events);
    if (events) events->add(Event::HEAPIFY_DONE, index, heapSize);
}

bool MaxHeap::insert(int value, EventLog* events)
{
    if (heapSize != totalSize) return false;
    resize(totalSize + 1);
    int oldSize = heapSize;
    arr[totalSize] = value;
    totalSize++;
    heapSize++;
    if (events) events->add(Event::HEAP_SIZE_CHANGE, 0, 0, 0, oldSize, heapSize);
    siftUp(heapSize - 1, events);
    return true;
}

void MaxHeap::extractStep(EventLog* events)
{
    int size = heapSize;
    int maxVal = arr[0];
    if (events) events->add(Event::EXTRACT_MAX, 0, size, 0, maxVal, 0);
    if (size > 1) swapAt(0, size - 1, Event::REASON_EXTRACT, events);
    if (events) events->add(Event::MARK_SORTED, size - 1, 0, 0, maxVal, 0);
    if (events) events->add(Event::HEAP_SIZE_CHANGE, 0, 0, 0, size, size - 1);
    heapSize = size - 1;
    if (heapSize > 1)
    {
        if (events) events->add(Event::HEAPIFY_START, 0, heapSize);
        siftDown(0, heapSize, Event::REASON_SIFT_DOWN, events);
        if (events) events->add(Event::HEAPIFY_DONE, 0, heapSize);
    }
}

int MaxHeap::extractMax(EventLog* events)
{
    if (heapSize <= 0) return INT_MIN;
    int maxVal = arr[0];
    extractStep(events);
    return maxVal;
}

int MaxHeap::peekMax() const
{
    if (heapSize <= 0) return INT_MIN;
    return arr[0];
}

void MaxHeap::buildMaxHeap(const int input[], int size, EventLog* events)
{
    if (size < 0) size = 0;
    resize(size);
    for (int i = 0; i < size; i++)
        arr[i] = input[i];
    totalSize = size;
    heapSize = size;

    if (size > 1 && events) events->add(Event::HEAP_BUILD, size / 2 - 1, size);
    for (int i = size / 2 - 1; i >= 0; i--)
    {
        if (events) events->add(Event::HEAPIFY_START, i, size);
        siftDown(i, size, Event::REASON_BUILD, events);
        if (events) events->add(Event::HEAPIFY_DONE, i, size);
    }
}

bool MaxHeap::heapSortInPlace(EventLog* events)
{
    if (totalSize == 0 || heapSize != totalSize) return false;
    if (totalSize > 1 && events) events->add(Event::HEAP_BUILD, totalSize / 2 - 1, totalSize);
    for (int i = totalSize / 2 - 1; i >= 0; i--)
    {
        if (events) events->add(Event::HEAPIFY_START, i, totalSize);
        siftDown(i, totalSize, Event::REASON_BUILD, events);
        if (events) events->add(Event::HEAPIFY_DONE, i, totalSize);
    }
    while (heapSize > 0)
        extractStep(events);
    if (events) events->add(Event::HEAP_SORT_COMPLETE, totalSize);
    return true;
}

void MaxHeap::heapSort(int input[], int size, EventLog* events)
{
    if (size <= 0)
    {
        clear();
        return;
    }
    buildMaxHeap(input, size, events);
    while (heapSize > 0)
        extractStep(events);
    for (int i = 0; i < size; i++)
        input[i] = arr[i];
    if (events) events->add(Event::HEAP_SORT_COMPLETE, size);
}

bool MaxHeap::isMaxHeap() const
{
    if (heapSize < 0 || heapSize > totalSize) return false;
    for (int i = 0; i < heapSize; i++)
    {
        int left = 2 * i + 1;
        int right = 2 * i + 2;
        if (left < heapSize && arr[i] < arr[left]) return false;
        if (right < heapSize && arr[i] < arr[right]) return false;
    }
    return true;
}

int MaxHeap::getSize() const
{
    return heapSize;
}

int MaxHeap::getTotalSize() const
{
    return totalSize;
}

int* MaxHeap::getArray() const
{
    return arr;
}

long long MaxHeap::getComparisons() const
{
    return comparisons;
}

long long MaxHeap::getSwaps() const
{
    return swaps;
}

void MaxHeap::resetStats()
{
    comparisons = 0;
    swaps = 0;
}

std::string MaxHeap::serialize() const
{
    std::string out = std::to_string(totalSize) + " " + std::to_string(heapSize);
    for (int i = 0; i < totalSize; i++)
        out += " " + std::to_string(arr[i]);
    return out;
}

void MaxHeap::deserialize(const std::string& data)
{
    clear();
    int n = (int)data.size();
    int pos = 0;

    auto nextInt = [&](int& outVal) -> bool
        {
            while (pos < n && data[pos] == ' ') pos++;
            if (pos >= n) return false;
            int start = pos;
            if (data[pos] == '-') pos++;
            while (pos < n && data[pos] >= '0' && data[pos] <= '9') pos++;
            if (start == pos) return false;
            outVal = std::atoi(data.substr(start, pos - start).c_str());
            return true;
        };

    int tSize = 0, hSize = 0;
    if (!nextInt(tSize) || !nextInt(hSize)) return;
    if (tSize < 0) tSize = 0;
    if (hSize < 0) hSize = 0;
    if (hSize > tSize) hSize = tSize;

    resize(tSize);
    for (int i = 0; i < tSize; i++)
    {
        int v = 0;
        if (!nextInt(v)) break;
        arr[totalSize++] = v;
    }
    heapSize = hSize <= totalSize ? hSize : totalSize;
}