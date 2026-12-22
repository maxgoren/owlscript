#ifndef hashtable_hpp
#define hashtable_hpp
#include "../stackitem.hpp"


class HTItem {
    private:
        StackItem key;
        StackItem item;
        HTItem* next;
        HTItem* prev;
    public:
        HTItem(StackItem& si);
        HTItem(StackItem& key, StackItem& val);
        HTItem();
        bool empty();
        bool equals(StackItem& si);
        void clear();
        const StackItem& getKey() const;
        StackItem& get();
        HTItem* getNext();
        void setNext(HTItem* n);
        HTItem* getPrev();
        void setPrev(HTItem* n);
        void setItem(StackItem& it);
};

class HashTableIterator {
    private:
        HTItem* pos;
        HTItem* end;
    public:
        HashTableIterator(HTItem* h, HTItem* t) : pos(h), end(t) { }
        bool done() { return pos == end; }
        HTItem& get();
        void next() { pos = pos->getNext(); }
        HTItem& operator*();
        HashTableIterator operator++() {
            next();
            return *this;
        }
        HashTableIterator operator++(int) {
            ++*this;
            return *this;
        }
        bool operator==(const HashTableIterator& it) const {
            return pos == it.pos;
        }
        bool operator!=(const HashTableIterator& it) const {
            return !(*this == it);
        }
};

class HashTable {
    private:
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
        HashTableIterator begin();
        HashTableIterator end();
        const HashTableIterator begin() const;
        const HashTableIterator end() const;
};


#endif