#ifndef hashtable_hpp
#define hashtable_hpp
#include "../stackitem.hpp"


class HTItem {
    private:
        StackItem key;
        StackItem item;
        HTItem* next;
    public:
        HTItem(StackItem& si);
        HTItem(StackItem& key, StackItem& val);
        HTItem();
        bool empty();
        bool equals(StackItem& si);
        const StackItem& getKey() const;
        StackItem& get();
        HTItem* getNext();
        void setNext(HTItem* n);
        void setItem(StackItem& it);
};

class HashTableIterator {
    private:
        HTItem* pos;
    public:
        HashTableIterator(HTItem* p) : pos(p) { }
        bool done() { return pos == nullptr; }
        HTItem& get();
        void next() { pos = pos->getNext(); }
};

class HashTable {
    private:
        friend void swap(HashTable& lhs, HashTable& rhs);
        HTItem* data;
        int n;
        int maxN;
        HTItem* inshead;
        HTItem* instail;
        void grow();
        void init(int sz);
    public:
        HashTable(int tableSize = 211);
        HashTable(const HashTable& ht);
        ~HashTable();
        HashTable& operator=(const HashTable& ht);
        bool empty();
        int size();
        void insert(StackItem& item);
        void insert(StackItem& key, StackItem& item);
        HashTableIterator find(StackItem item);
        void erase(StackItem item);
        HashTableIterator iter();
};


#endif