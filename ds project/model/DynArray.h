#ifndef DYNARRAY_H
#define DYNARRAY_H

#include <cstddef>   // NULL
#include <cassert>

// Our own growable array (the STL is not allowed, so this replaces std::vector).
// Shared + frozen file: do not change the public interface without telling your partner.
template <typename T>
class DynArray
{
private:
    T* data;
    int count;      // elements in use
    int capacity;   // allocated slots

    void grow(int minCapacity)
    {
        int newCap = (capacity == 0) ? 8 : capacity;
        while (newCap < minCapacity)
            newCap *= 2;

        T* newData = new T[newCap];

        int toCopy = (count < newCap) ? count : newCap;   // never copy more than fits
        for (int i = 0; i < toCopy; i++)
            newData[i] = data[i];

        delete[] data;
        data = newData;
        capacity = newCap;
    }

    void copyFrom(const DynArray& other)   // only called on an empty array
    {
        if (other.count > 0)
        {
            T* newData = new T[other.count];
            for (int i = 0; i < other.count; i++)
                newData[i] = other.data[i];
            data = newData;
            capacity = other.count;
        }
        count = other.count;
    }

public:
    DynArray() : data(NULL), count(0), capacity(0) {}

    DynArray(const DynArray& other) : data(NULL), count(0), capacity(0)
    {
        copyFrom(other);
    }

    DynArray& operator=(const DynArray& other)
    {
        if (this != &other)
        {
            delete[] data;
            data = NULL;
            count = 0;
            capacity = 0;
            copyFrom(other);
        }
        return *this;
    }

    ~DynArray() { delete[] data; }

    void push_back(const T& value)
    {
        T copy = value;                  // value may live inside this array; grow() would free it
        if (count == capacity)
            grow(count + 1);
        data[count] = copy;
        count++;
    }

    void pop_back()
    {
        assert(count > 0);
        count--;
    }

    // Remove element i and shift the rest left (keeps order).
    void removeAt(int i)
    {
        assert(i >= 0 && i < count);
        for (int j = i; j < count - 1; j++)
            data[j] = data[j + 1];
        count--;
    }

    void reserve(int minCapacity)
    {
        if (minCapacity > capacity)
            grow(minCapacity);
    }

    T& operator[](int i) { assert(i >= 0 && i < count); return data[i]; }
    const T& operator[](int i) const { assert(i >= 0 && i < count); return data[i]; }

    T& back() { assert(count > 0); return data[count - 1]; }
    const T& back() const { assert(count > 0); return data[count - 1]; }

    int size() const { return count; }
    bool empty() const { return count == 0; }
    void clear() { count = 0; }   // keeps the memory for reuse
};

#endif