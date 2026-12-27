#include <iomanip>
#include "hashtable.hpp"
#include "../stackitem.hpp"
#include "../../util/stringhash.hpp"
using namespace std;

HTItem::HTItem(StackItem& k, StackItem& v) : key(k), item(v) { is_empty = false; distance = 0; }
HTItem::HTItem(StackItem& si) : key(si), item(si) { is_empty = false; distance = 0; }
HTItem::HTItem() : key(StackItem()), item(StackItem()) { is_empty = true; distance = 0; }
bool HTItem::empty() {
    return is_empty;
}

void HTItem::setDist(int d) {
    distance = d;
}

int HTItem::getDist() {
    return distance;
}

void HTItem::clear() {
    key = StackItem();
    item = StackItem();
    is_empty = true;
}

bool HTItem::equals(StackItem& item) {
    return is_empty == false && key.equals(item);
}

const StackItem& HTItem::getKey() const {
    return key;
}


StackItem& HTItem::getValue() {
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
        StackItem val = it.get().getValue();
        put(key, val);
        it.next();
    }
}

HashTable::~HashTable() { 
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
        StackItem val = it.get().getValue();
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
            StackItem val = t[i].getValue();
            put(keyval, val);
        }
    }
    delete [] t;
}

void HashTable::put(StackItem& item) { 
    put(item, item);
}

bool HashTable::contains(StackItem& key) {
    int idx = key.hashCode(maxN);
    while (!data[idx].empty()) {
        if (data[idx].equals(key)) {
            return true;
        }
        if (idx+1 < maxN) idx++;
        else idx = 1;
    }
    return false;
}

void HashTable::put(StackItem& key, StackItem& item) { 
    int idx = key.hashCode(maxN);
    HTItem to_insert(key, item);
    int d = 0;
    while (!data[idx].empty()) {
        if (data[idx].equals(key)) {
            data[idx].setItem(item);
            return;
        }
        if (data[idx].getDist() < d) {
            auto tmp = data[idx];
            data[idx] = to_insert;
            data[idx].setDist(d);
            to_insert = tmp;
            d = tmp.getDist();
        }
        idx = (idx+1) % maxN;
        d++;
    }
    data[idx] = to_insert;
    data[idx].setDist(d);
    n++;
    if (double(n)/double(maxN) > 0.75) {
        grow();
    }
}

HTItem HashTable::get(StackItem item) { 
    int idx = item.hashCode(maxN);
    int d = 0;
    while (!data[idx].empty()) {
        if (data[idx].getDist() < d)
            break;
        if (data[idx].equals(item)) 
            return data[idx];    
        idx = (idx+1) % maxN;
        d++;
    }
    return nfSent;
}

void HashTable::erase(StackItem item) { 
    int idx = item.hashCode(maxN);
    bool did_find = false;
    int d = 0;
    while (!data[idx].empty()) {
        if (data[idx].getDist() < d)
            return;
        if (data[idx].equals(item)) {
            data[idx].clear(); n--;
            did_find = true;
            break;
        }
        idx = (idx+1) % maxN;
        d++;
    }
    if (did_find == false) return;
    for (idx = (idx+1) % maxN; !data[idx].empty(); idx = (idx+1) % maxN) {
        StackItem key = data[idx].getKey();
        StackItem val = data[idx].getValue();
        data[idx].clear(); n--;
        put(key, val);
    }
}

HashTableIterator HashTable::iter() { 
    return HashTableIterator(data, 0, maxN);
}