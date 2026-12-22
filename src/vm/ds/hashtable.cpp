#include "hashtable.hpp"
#include "../stackitem.hpp"
#include "../../util/stringhash.hpp"

HTItem::HTItem(StackItem& k, StackItem& v) : key(k), item(v) { is_empty = false; }
HTItem::HTItem(StackItem& si) : key(si), item(si) { is_empty = false; }
HTItem::HTItem() : key(StackItem()), item(StackItem()) { is_empty = true; }
bool HTItem::empty() {
    return is_empty;
}

void HTItem::clear() {
    key = StackItem();
    item = StackItem();
    is_empty = true;
}

bool HTItem::equals(StackItem& item) {
    return key.equals(item);
}

const StackItem& HTItem::getKey() const {
    return key;
}


StackItem& HTItem::get() {
    return item;
}

void HTItem::setItem(StackItem& i) {
    item = i;
}

HTItem& HashTableIterator::get() { 
    return *(tableptr+tpos); 
}


void HashTable::init(int sz) {
    n = 0;
    maxN = sz;
    data = new HTItem[maxN];
}

HashTable::HashTable(int tableSize) {
    init(tableSize);
}
HashTable::HashTable(const HashTable& ht) {
    init(ht.maxN);
    HashTableIterator it = (const_cast<HashTable&>(ht)).iter();
    while (!it.done()) {
        StackItem key = it.get().getKey();
        StackItem val = it.get().get();
        put(key, val);
        it.next();
    }
}

HashTable::~HashTable() { 
    cout<<"Adios from "<<maxN<<endl;
    delete [] data;
}

HashTable& HashTable::operator=(const HashTable& ht) {
    if (this == &ht) 
        return *this;
    delete [] data;
    init(ht.maxN);
    HashTableIterator it = (const_cast<HashTable&>(ht)).iter();
    while (!it.done()) {
        StackItem key = it.get().getKey();
        StackItem val = it.get().get();
        put(key, val);
        it.next();
    }
    return *this;
}


bool HashTable::empty() { 
    return n == 0;
}
int HashTable::size() { 
    return n;
}

void HashTable::grow() {
    HTItem* t = data;
    int oldN = maxN;
    init(2*oldN);
    for (int i = 0; i < oldN; i++) {
        if (!t[i].empty()) {
            StackItem keyval = t[i].getKey();
            put(keyval, t[i].get());
        }
    }
    delete [] t;
}

void HashTable::put(StackItem& item) { 
    put(item, item);
}

bool HashTable::contains(StackItem& key) {
        int idx = stringhash(key.toString(), maxN);
    while (!data[idx].empty()) {
        if (data[idx].equals(key)) {
            return true;
        }
        idx = (idx+1) % maxN;
    }
    return false;
}

void HashTable::put(StackItem& key, StackItem& item) { 
    int idx = stringhash(key.toString(), maxN);
    while (!data[idx].empty()) {
        if (data[idx].equals(key)) {
            data[idx].setItem(item);
            return;
        }
        idx = (idx+1) % maxN;
    }
    data[idx] = HTItem(key, item);
    n++;
    if (double(n)/double(maxN) > 0.75) {
        grow();
    }
}

HTItem HashTable::get(StackItem item) { 
    int idx = stringhash(item.toString(), maxN);
    while (!data[idx].empty()) {
        if (data[idx].equals(item)) 
            return data[idx];    
        idx = (idx+1) % maxN;
    }
    return nfSent;
}

void HashTable::erase(StackItem item) { 
    int idx = stringhash(item.toString(), maxN);
    while (!data[idx].empty()) {
        if (data[idx].equals(item)) {
            data[idx].clear(); n--;
            break;
        }
        idx = (idx+1) % maxN;
    }
    for (idx = (idx+1) % maxN; !data[idx].empty(); idx = (idx+1) % maxN) {
        StackItem key = data[idx].getKey();
        StackItem val = data[idx].get();
        data[idx].clear(); n--;
        put(key, val);
    }
}
HashTableIterator HashTable::iter() { 
    return HashTableIterator(data, 0, maxN);
}