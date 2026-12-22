#ifndef hashtable_hpp
#define hashtable_hpp
#include "../stackitem.hpp"


class HTItem {
    private:
        StackItem key;
        StackItem item;
        bool is_empty;
    public:
        HTItem(StackItem& si);
        HTItem(StackItem& key, StackItem& val);
        HTItem();
        bool empty();
        bool equals(StackItem& si);
        void clear();
        const StackItem& getKey() const;
        StackItem& get();
        void setItem(StackItem& it);
};

class HashTableIterator {
    private:
        HTItem* tableptr;
        int tpos;
        int fpos;
    public:
        HashTableIterator(HTItem* h, int sp, int fp) : tableptr(h), tpos(sp), fpos(fp) { 
            if (sp != fp) {
                do {
                    tpos++;
                } while (tpos < fp && (tableptr+tpos)->empty());
            }
        }
        bool done() { return tpos == fpos; }
        HTItem& get();
        void next() { 
            if (tpos != fpos) {
                do {
                    tpos++;
                } while (tpos < fpos && (tableptr+tpos)->empty());
            }
        }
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
            return tableptr == it.tableptr;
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
        void grow();
        void init(int sz);
        HTItem nfSent;
    public:
        HashTable(int tableSize = 211);
        HashTable(const HashTable& ht);
        ~HashTable();
        HashTable& operator=(const HashTable& ht);
        bool empty();
        int size();
        void insert(StackItem& item);
        void insert(StackItem& key, StackItem& item);
        HTItem search(StackItem item);
        void erase(StackItem item);
        HashTableIterator iter();
};


#endif