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

    const T& operator[](int index) const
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
        if (index < 0 || index >= count)
        {
            return;
        }
        for (int i = index; i < count - 1; ++i)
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




//b+ tree for the search index
struct SearchPosting
{
    int fileId;
    long long lineId;

    bool operator<(const SearchPosting& other) const
    {
        if (fileId != other.fileId)
        {
            return fileId < other.fileId;
        }
        return lineId < other.lineId;
    }


    bool operator==(const SearchPosting& other) const
    {
        return fileId == other.fileId && lineId == other.lineId;
    }
};
//fileid is the id of the file that contains the word
//lineid is the id of the line that contains the word

struct BPlusEntry
{
    string token;
    DynamicArray<SearchPosting> postings;
};
//entry contain botht the key and its posting
//key is the value it stores or what we search for
template <int Order>
struct BPlusNode
{
    bool isLeaf;
    int count = 0; //counts entries in leaves and children in internal nodes
    BPlusEntry* entries[Order]{};
    BPlusNode* children[Order + 1]{};
    string separators[Order];
    string firstToken;
    BPlusNode* next = nullptr;
};


template <int Order = 3>
class BPlusTree
{
    BPlusNode<Order>* root = nullptr;

public:
    static void free_nodes(BPlusNode<Order>* node)
    {
        if (node == nullptr)
        {
            return;
        }
        for (int i = 0; i < node->count; i++)
        {
            if (node->isLeaf)
            {
                delete node->entries[i];
            }
            else
            {
                free_nodes(node->children[i]);
            }
        }
        delete node;
    }

    /*
    update an internal node after its children change
    the first child gives the node its smallest token
    every other child gives the separator to its left
    seperator is liek a array of words like  ["flour", "honey"]
    */
    static void update_separators(BPlusNode<Order>* node)
    {
        for (int i = 0; i < node->count; i++)
        {
            const BPlusNode<Order>* child = node->children[i];

            string first;

            if (child->isLeaf)
            {
                first = child->entries[0]->token;
            }
            else
            {
                first = child->firstToken;
            }

            if (i == 0)
            {
                node->firstToken = first;
            }
            else
            {
                node->separators[i - 1] = first;
            }
        }
    }

    static int child_index(const BPlusNode<Order>* node, const string& token)
    {
        for (int i = 0; i < node->count - 1; i++)
        {
            if (token < node->separators[i])
            {
                return i;
            }
        }

        return node->count - 1;
    }

    static int entry_index(const BPlusNode<Order>* leaf, const string& token)
    {
        for (int i = 0; i < leaf->count; i++)
        {
            if (token <= leaf->entries[i]->token)
            {
                return i;
            }
        }

        return leaf->count;
    }

    static int posting_index(const DynamicArray<SearchPosting>& postings, const SearchPosting& posting)
    {
        int first = 0;
        int last = postings.getCount();
        while (first < last)
        {
            int middle = first + (last - first) / 2;
            if (postings[middle] < posting)
            {
                first = middle + 1;
            }
            else
            {
                last = middle;
            }
        }
        return first;
    }

    const BPlusNode<Order>* find_leaf(const string& token) const
    {
        const BPlusNode<Order>* node = root;
        while (node != nullptr && !node->isLeaf)
        {
            node = node->children[child_index(node, token)];
        }
        return node;
    }

    //move the entry with its posting list
    template <typename T>
    static void insert_pointer(T** items, int index, int count, T* item)
    {
        for (int i = count; i > index; i--)
        {
            items[i] = items[i - 1];
        }
        items[index] = item;
    }

    template <typename T>
    static T* remove_pointer(T** items, int index, int count)
    {
        T* item = items[index];
        for (int i = index; i + 1 < count; i++)
        {
            items[i] = items[i + 1];
        }
        items[count - 1] = nullptr;
        return item;
    }

    static BPlusNode<Order>* split_node(BPlusNode<Order>* node)
    {
        BPlusNode<Order>* right = new BPlusNode<Order>{node->isLeaf};
        int leftCount = node->count / 2;
        right->count = node->count - leftCount;
        if (node->isLeaf)
        {
            for (int i = 0; i < right->count; i++)
            {
                right->entries[i] = node->entries[leftCount + i];
                node->entries[leftCount + i] = nullptr;
            }
            right->next = node->next;
            node->next = right;
        }
        else
        {
            for (int i = 0; i < right->count; i++)
            {
                right->children[i] = node->children[leftCount + i];
                node->children[leftCount + i] = nullptr;
            }
            update_separators(right);
        }
        node->count = leftCount;
        if (!node->isLeaf)
        {
            update_separators(node);
        }
        return right;
    }

    static bool insert_recursive(BPlusNode<Order>* node, const string& token,
                                 const SearchPosting& posting, BPlusNode<Order>*& newRight)
    {
        if (node->isLeaf)
        {
            int index = entry_index(node, token);
            if (index < node->count && node->entries[index]->token == token)
            {
                DynamicArray<SearchPosting>& postings = node->entries[index]->postings;
                int position = posting_index(postings, posting);
                if (position < postings.getCount() && postings[position] == posting)
                {
                    return false;
                }
                if (!postings.push(posting))
                {
                    return false;
                }
                for (int i = postings.getCount() - 1; i > position; i--)
                {
                    postings[i] = postings[i - 1];
                }
                postings[position] = posting;
                return true;
            }

            BPlusEntry* entry = new BPlusEntry{token, {}};
            entry->postings.push(posting);
            insert_pointer(node->entries, index, node->count, entry);
            node->count++;
            if (node->count == Order)
            {
                newRight = split_node(node);
            }
            return true;
        }

        int index = child_index(node, token);
        BPlusNode<Order>* childRight = nullptr;
        if (!insert_recursive(node->children[index], token, posting, childRight))
        {
            return false;
        }
        if (childRight != nullptr)
        {
            insert_pointer(node->children, index + 1, node->count, childRight);
            node->count++;
        }
        //use the first token on the right as the separator
        //for an internal split the separator moves up to the parent
        update_separators(node);
        if (node->count > Order)
        {
            newRight = split_node(node);
        }
        return true;
    }

    /*
    fix a child that has too few entries or children after a delete
    borrow one item from a sibling that has more than the minimum
    if neither sibling can lend then merge and remove the extra child pointer
    the caller refreshes the parent and checks for underflow one level up
    */
    static void fix_underflow(BPlusNode<Order>* parent, int index)
    {
        BPlusNode<Order>* child = parent->children[index];
        int minimum;
        if (child->isLeaf)
        {
            minimum = Order / 2;
        }
        else
        {
            minimum = (Order + 1) / 2;
        }
        if (child->count >= minimum)
        {
            return;
        }

        BPlusNode<Order>* left = nullptr;
        if (index > 0)
        {
            left = parent->children[index - 1];
        }
        BPlusNode<Order>* right = nullptr;
        if (index + 1 < parent->count)
        {
            right = parent->children[index + 1];
        }
        bool fromLeft = left != nullptr && left->count > minimum;
        bool fromRight = right != nullptr && right->count > minimum;
        if (fromLeft || fromRight)
        {
            BPlusNode<Order>* sibling;
            int from;
            int to;
            if (fromLeft)
            {
                sibling = left;
                from = sibling->count - 1;
                to = 0;
            }
            else
            {
                sibling = right;
                from = 0;
                to = child->count;
            }
            if (child->isLeaf)
            {
                BPlusEntry* entry = remove_pointer(sibling->entries, from, sibling->count);
                insert_pointer(child->entries, to, child->count, entry);
            }
            else
            {
                BPlusNode<Order>* moved = remove_pointer(sibling->children, from, sibling->count);
                insert_pointer(child->children, to, child->count, moved);
            }
            sibling->count--;
            child->count++;
            if (!child->isLeaf)
            {
                update_separators(sibling);
                update_separators(child);
            }
            return;
        }

        //merge into the left node when neither sibling can lend an item
        int leftIndex = index;
        if (index > 0)
        {
            leftIndex = index - 1;
        }
        left = parent->children[leftIndex];
        right = parent->children[leftIndex + 1];
        for (int i = 0; i < right->count; i++)
        {
            if (left->isLeaf)
            {
                left->entries[left->count + i] = right->entries[i];
            }
            else
            {
                left->children[left->count + i] = right->children[i];
            }
        }
        left->count += right->count;
        if (left->isLeaf)
        {
            left->next = right->next;
        }
        else
        {
            update_separators(left);
        }
        remove_pointer(parent->children, leftIndex + 1, parent->count);
        parent->count--;
        delete right;
    }

    static bool remove_recursive(BPlusNode<Order>* node, const string& token,
                                 const SearchPosting& posting)
    {
        if (node->isLeaf)
        {
            int index = entry_index(node, token);
            if (index == node->count || node->entries[index]->token != token)
            {
                return false;
            }
            DynamicArray<SearchPosting>& postings = node->entries[index]->postings;
            int position = posting_index(postings, posting);
            if (position == postings.getCount() || !(postings[position] == posting))
            {
                return false;
            }

            postings.removeAT(position);
            if (postings.empty())
            {
                delete remove_pointer(node->entries, index, node->count);
                node->count--;
            }
            return true;
        }

        int index = child_index(node, token);
        if (!remove_recursive(node->children[index], token, posting))
        {
            return false;
        }


        fix_underflow(node, index);
        update_separators(node);
        return true;
    }

    BPlusTree() = default;

    //for the 5.12 checker
    const BPlusNode<Order>* getRoot() const
    {
        return root;
    }
    BPlusTree(const BPlusTree&) = delete;
    BPlusTree& operator=(const BPlusTree&) = delete;

    ~BPlusTree()
    {
        free_nodes(root);
    }

    //return false if the posting is already there
    bool add_posting(const string& token, const SearchPosting& posting)
    {
        if (root == nullptr)
        {
            root = new BPlusNode<Order>{true};
        }
        BPlusNode<Order>* newRight = nullptr;
        if (!insert_recursive(root, token, posting, newRight))
        {
            return false;
        }
        if (newRight != nullptr)
        {
            BPlusNode<Order>* newRoot = new BPlusNode<Order>{false};
            newRoot->children[0] = root;
            newRoot->children[1] = newRight;
            newRoot->count = 2;
            update_separators(newRoot);
            root = newRoot;
        }
        return true;
    }

    bool remove_posting(const string& token, const SearchPosting& posting)
    {
        if (root == nullptr || !remove_recursive(root, token, posting))
        {
            return false;
        }
        if (root->isLeaf && root->count == 0)
        {
            delete root;
            root = nullptr;
        }
        else if (!root->isLeaf && root->count == 1)
        {
            BPlusNode<Order>* oldRoot = root;
            root = oldRoot->children[0];
            delete oldRoot;
        }
        return true;
    }

    //use the list before changing the tree
    const DynamicArray<SearchPosting>* find_postings(const string& token) const
    {
        const BPlusNode<Order>* leaf = find_leaf(token);
        if (leaf == nullptr)
        {
            return nullptr;
        }
        int index = entry_index(leaf, token);
        if (index == leaf->count || leaf->entries[index]->token != token)
        {
            return nullptr;
        }
        return &leaf->entries[index]->postings;
    }

    /*

    int count_matches(const string& prefix) const
    {
        const BPlusNode<Order>* leaf = find_leaf(prefix);
        if (leaf == nullptr)
        {
            return 0;
        }

        int index = entry_index(leaf, prefix);
        int matches = 0;
        while (leaf != nullptr)
        {

            for (; index < leaf->count; index++)
            {
                const BPlusEntry* entry = leaf->entries[index];
                if (entry->token.compare(0, prefix.size(), prefix) != 0)
                {
                    return matches;
                }

                matches += entry->postings.getCount();
            }

            leaf = leaf->next;
            index = 0;
        }

        return matches;
    }
    */

    //append matching entries in leaf order and use them before changing the tree
    bool scan_prefix(const string& prefix, DynamicArray<const BPlusEntry*>& entries) const
    {
        const BPlusNode<Order>* leaf = find_leaf(prefix);
        if (leaf == nullptr)
        {
            return true;
        }
        int index = entry_index(leaf, prefix);
        while (leaf != nullptr)
        {
            for (; index < leaf->count; index++)
            {
                const BPlusEntry* entry = leaf->entries[index];
                if (entry->token.compare(0, prefix.size(), prefix) != 0)
                {
                    return true;
                }
                if (!entries.push(entry))
                {
                    return false;
                }
            }
            leaf = leaf->next;
            index = 0;
        }
        return true;
    }
};


#include <string>

using namespace std;

class BloomFilter
{
private:
    static const int BYTE_COUNT = 4096;
    static const int BIT_COUNT = BYTE_COUNT * 8;
    static const int HASH_COUNT = 3;

    unsigned char bits[BYTE_COUNT]{};

    void word_hashes(const string& word, unsigned long long& first,  unsigned long long& step) const
    {
        first = 2166136261ULL;
        step = 5381ULL;

        for (unsigned char byte : word)
        {
            first = ((first ^ byte) * 16777619ULL) & 0xFFFFFFFFULL;
            step = step * 33ULL + byte;
        }

        //make the djb2 step odd
        if (step % 2 == 0)
        {
            step++;
        }
    }

    unsigned long long hash_position(unsigned long long first, unsigned long long step,  int i) const
    {
        return (first + i * step) % BIT_COUNT;
    }

public:
    void add_word(const string& word)
    {
        unsigned long long first;
        unsigned long long step;
        word_hashes(word, first, step);

        for (int i = 0; i < HASH_COUNT; i++)
        {
            unsigned long long position = hash_position(first, step, i);
            unsigned long long byteIndex = position / 8;
            unsigned int mask = 1U << (position % 8);

            bits[byteIndex] |= mask;
        }
    }

    bool might_contain(const string& word) const
    {
        unsigned long long first;
        unsigned long long step;
        word_hashes(word, first, step);

        for (int i = 0; i < HASH_COUNT; i++)
        {
            unsigned long long position = hash_position(first, step, i);
            unsigned long long byteIndex = position / 8;
            unsigned int mask = 1U << (position % 8);

            if ((bits[byteIndex] & mask) == 0)
            {
                return false;
            }
        }

        return true;
    }

    void merge_filter(const BloomFilter& other)
    {
        for (int i = 0; i < BYTE_COUNT; i++)
        {
            bits[i] |= other.bits[i];
        }
    }
};
