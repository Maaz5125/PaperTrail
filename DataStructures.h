#pragma once

#include <iostream>
using namespace std;

template <typename T>
class DynamicArray
{
private:
    T* items = nullptr;
    int count = 0;
    int capacity = 0;

    bool grow(const T& value)
    {
        if (capacity > 2147483647 / 2)
        {
            return false;
        }

        const int newCapacity = capacity == 0 ? 1 : capacity * 2;
        DynamicArray replacement;
        replacement.items = new T[newCapacity];
        for (int i = 0; i < count; i++)
        {
            replacement.items[i] = items[i];
        }

        replacement.items[count] = value;
        T* oldItems = items;
        items = replacement.items;
        replacement.items = oldItems;
        capacity = newCapacity;
        return true;
    }

public:
    DynamicArray() = default;
    DynamicArray(const DynamicArray&) = delete;
    DynamicArray& operator=(const DynamicArray&) = delete;

    

    int getCount() const
    {
        return count;
    }

    bool empty() const
    {
        return count == 0;
    }

    T& operator[](int index)
    {
        return items[index];
    }

    bool push(const T& value)
    {
        if (count < capacity)
        {
            items[count] = value;
        }
        else if (!grow(value))
        {
            return false;
        }
        count++;
        return true;
    }

    void pop()
    {
        if (empty())
        {
            return;
        }
        items[count - 1] = T{};//resets the last element
        count--;
    }


    ~DynamicArray()
    {
        delete[] items;
    }

};

template <typename T>
class CircularQueue
{
private:
    T* items = nullptr;
    int front = 0;
    int rear = 0;
    int count = 0;
    int capacity = 0;

    bool grow(const T& value)
    {
        if (capacity > 2147483647 / 2)
        {
            return false;
        }

        const int newCapacity = capacity == 0 ? 1 : capacity * 2;
        CircularQueue replacement;
        replacement.items = new T[newCapacity];
        for (int i = 0; i < count; i++)
        {
            replacement.items[i] = get(i);
        }

        replacement.items[count] = value;
        T* oldItems = items;
        items = replacement.items;
        replacement.items = oldItems;
        capacity = newCapacity;
        front = 0;
        rear = count;
        return true;
    }

public:
    CircularQueue() = default;
    CircularQueue(const CircularQueue&) = delete;
    CircularQueue& operator=(const CircularQueue&) = delete;

    ~CircularQueue()
    {
        delete[] items;
    }

    int getCount() const
    {
        return count;
    }

    bool empty() const
    {
        return count == 0;
    }

    bool push(const T& value)
    {
        if (count < capacity)
        {
            items[rear] = value;
        }
        else if (!grow(value))
        {
            return false;
        }

        rear = (rear + 1) % capacity;
        count++;
        return true;
    }

    bool pop(T& value)
    {
        if (empty())
        {
            return false;
        }

        value = items[front];
        items[front] = T{};
        front = (front + 1) % capacity;
        count--;
        return true;
    }

    const T& get(int index) const
    {
        return items[(front + index) % capacity];
    }

};

template <typename T>
class Stack
{
private:
    DynamicArray<T> items;

public:
    bool push(const T& item)
    {
        return items.push(item);
    }

    bool pop()
    {
        if (isEmpty())
        {
            return false;
        }

        items.pop();
        return true;
    }

    bool peek(T& item)
    {
        if (isEmpty())
        {
            return false;
        }

        item = items[items.getCount() - 1];
        return true;
    }

    void clear()
    {
        while (!isEmpty())
        {
            items.pop();
        }
    }

    bool isEmpty() const
    {
        return items.empty();
    }

    void print()
    {
        for (int i = items.getCount() - 1; i >= 0; i--)
        {
            cout << items[i] << " ";
        }
    }
};
