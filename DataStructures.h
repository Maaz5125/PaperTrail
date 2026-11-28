#pragma once

#include <iostream>
#include <string>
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
    //additions made by member 3 cuz he always last frfr
    void removeAT(int index)
    {
        if (index <= 0 || index >= count)
        {
            return;
        }
        for (int i = index, i < count - 1;++i)
        {
            items[i] = items[i + 1]; //ez left shifting
        }
        pop();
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

template <typename Key, typename Value>
class HashMap
{
private:
    struct Node
    {
        Key key;
        Value value;
        unsigned long long hashCode;
        Node* next;
    };

    Node** buckets;
    int capacity;
    int count = 0;

    unsigned long long hash(unsigned long long key) const
    {
        return (key * 2654435761ULL) % 4294967296ULL;
    }

    unsigned long long hash(const std::string& key) const
    {
        unsigned long long result = 2166136261ULL;
        for (unsigned char letter : key)
        {
            result = (result ^ letter) * 16777619ULL % 4294967296ULL;
        }
        return result;
    }

public:
    HashMap() : buckets(new Node*[8]{}), capacity(8)
    {
    }

    HashMap(const HashMap&) = delete;
    HashMap& operator=(const HashMap&) = delete;

    ~HashMap()
    {
        for (int i = 0; i < capacity; i++)
        {

            Node* current = buckets[i];

            while (current != nullptr)
            {
                Node* next = current->next;

                delete current;
                current = next;
            }
        }

        delete[] buckets;
    }

    int getCount() const
    {
        return count;
    }

    Value* find(const Key& key)
    {
        unsigned long long hashCode = hash(key);

        Node* current = buckets[hashCode % capacity];
        while (current != nullptr)
        {
            if (current->key == key)
            {
                return &current->value;
            }
            current = current->next;
        }
        return nullptr;
    }

    bool insert(const Key& key, const Value& value)
    {
        Value* existing = find(key);
        if (existing != nullptr)
        {
            *existing = value;
            return true;
        }

        int limit = (capacity / 4) * 3;
        int countAfterInsert = count + 1;
        if (countAfterInsert > limit)
        {
            //checking that doubling the capacity fits in an int.
            if (capacity > 2147483647 / 2)
            {
                return false;
            }

            int newCapacity = capacity * 2;
            Node** newBuckets = new Node*[newCapacity]{};
            for (int i = 0; i < capacity; i++)
            {
                Node* current = buckets[i];
                while (current != nullptr)
                {
                    Node* next = current->next;
                    current->next = nullptr;
                    unsigned long long bucket = current->hashCode % newCapacity;
                    Node* first = newBuckets[bucket];
                    if (first == nullptr)
                    {
                        newBuckets[bucket] = current;
                    }
                    else
                    {
                        Node* last = first;
                        while (last->next != nullptr)
                        {
                            last = last->next;
                        }
                        last->next = current;
                    }
                    current = next;
                }
            }

            delete[] buckets;
            buckets = newBuckets;
            capacity = newCapacity;
        }

        unsigned long long hashCode = hash(key);

        unsigned long long bucket = hashCode % capacity;
        Node* first = buckets[bucket];
        Node* node = new Node{key, value, hashCode, nullptr};
        if (first == nullptr)
        {
            buckets[bucket] = node;
        }
        else
        {
            Node* last = first;
            while (last->next != nullptr)
            {
                last = last->next;
            }
            last->next = node;
        }

        count++;
        return true;
    }

    bool remove(const Key& key)
    {
        unsigned long long hashCode = hash(key);

        unsigned long long bucket = hashCode % capacity;
        Node* current = buckets[bucket];
        Node* previous = nullptr;

        while (current != nullptr)
        {
            if (current->key == key)
            {
                if (previous == nullptr)
                {
                    buckets[bucket] = current->next;
                }
                else
                {
                    previous->next = current->next;
                }
                delete current;
                count--;
                return true;
            }
            previous = current;
            current = current->next;
        }
        return false;
    }
};

template <typename T>
class BoundedMinHeap
{
private:
    struct Node
    {
        T item;
        double score;
        unsigned long long visit;
    };

    DynamicArray<Node> items;
    int limit;
    unsigned long long nextVisit = 0;

public:
    BoundedMinHeap(int maxCount) : limit(maxCount)
    {
    }

    int getCount() const
    {
        return items.getCount();
    }

    bool empty() const
    {
        return items.empty();
    }

    bool push(const T& item, double score)
    {
        if (limit <= 0)
        {
            return false;
        }

        if (getCount() < limit)
        {
            Node node{item, score, nextVisit};
            if (!items.push(node))
            {
                return false;
            }
            nextVisit++;

            int index = getCount() - 1;
            while (index > 0)
            {
                int parent = (index - 1) / 2;
                const Node& parentNode = items[parent];
                //a later visit ranks lower when scores tie
                bool smaller = node.score < parentNode.score || (node.score == parentNode.score && node.visit > parentNode.visit);
                if (!smaller)
                {
                    break;
                }
                Node temp = items[index];
                items[index] = items[parent];
                items[parent] = temp;
                index = parent;
            }
            return true;
        }

        if (score <= items[0].score)
        {
            return false;
        }

        items[0] = Node{item, score, nextVisit++};
        int index = 0;
        int count = getCount();
        while (index < count / 2)
        {
            int left = 2 * index + 1;
            int right = left + 1;
            int smallest = index;

            if (items[left].score < items[smallest].score || (items[left].score == items[smallest].score && items[left].visit > items[smallest].visit))
            {
                smallest = left;
            }
            if (right < count && (items[right].score < items[smallest].score || (items[right].score == items[smallest].score && items[right].visit > items[smallest].visit)))
            {
                smallest = right;
            }
            if (smallest == index)
            {
                break;
            }

            Node temp = items[index];
            items[index] = items[smallest];
            items[smallest] = temp;
            index = smallest;
        }
        return true;
    }

    bool pop(T& item, double& score)
    {
        if (empty())
        {
            return false;
        }

        item = items[0].item;
        score = items[0].score;
        if (getCount() > 1)
        {
            items[0] = items[getCount() - 1];
        }
        items.pop();

        int index = 0;
        int count = getCount();
        while (index < count / 2)
        {
            int left = 2 * index + 1;
            int right = left + 1;
            int smallest = index;

            if (items[left].score < items[smallest].score || (items[left].score == items[smallest].score && items[left].visit > items[smallest].visit))
            {
                smallest = left;
            }
            if (right < count && (items[right].score < items[smallest].score || (items[right].score == items[smallest].score && items[right].visit > items[smallest].visit)))
            {
                smallest = right;
            }
            if (smallest == index)
            {
                break;
            }

            Node temp = items[index];
            items[index] = items[smallest];
            items[smallest] = temp;
            index = smallest;
        }
        return true;
    }
};



inline void stableMergeSort(DynamicArray<int>& items, int first, int last, bool descending = false)
{
    if (first >= last)
    {
        return;
    }

    int middle = first + (last - first) / 2;
    stableMergeSort(items, first, middle, descending);
    stableMergeSort(items, middle + 1, last, descending);

    int length = last - first + 1;
    int* merged = new int[length];
    int left = first;
    int right = middle + 1;
    int next = 0;

    //take the next valude from the front or the first or second half
    while (left <= middle && right <= last)
    {
        bool takeLeft = descending  ? items[left] >= items[right] : items[left] <= items[right];

        if (takeLeft)
        {
            merged[next++] = items[left++];
        }
        else
        {
            merged[next++] = items[right++];
        }
    }
     //copy whats left
    while (left <= middle)
    {
        merged[next++] = items[left++];
    }
    while (right <= last)
    {
        merged[next++] = items[right++];
    }

    for (int i = 0; i < length; i++)
    {
        items[first + i] = merged[i];
    }

    delete[] merged;
}