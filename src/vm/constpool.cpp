#include "constpool.hpp"

void ConstPool::grow() {
    auto tmp = data;
    data = new StackItem[2*maxN];
    for (int i = 0; i < n; i++) {
        data[i] = tmp[i];
    }
    delete [] tmp;
    maxN *= 2;
}

int ConstPool::nextAddress() {
    if (n+1 == maxN) {
        grow();
    }
    n += 1;
    return n;
}

ConstPool::ConstPool() {
    n = 0;
    maxN = 1024;
    data = new StackItem[maxN];
}

ConstPool::~ConstPool() {
    for (int i = 0; i < maxN; i++) {
        if (data[i].type == OBJECT) {
            alloc.free(data[i].objval);
        }
    }
    delete [] data;
}

ConstPool::ConstPool(const ConstPool& cp) {
    n = cp.n;
    maxN = cp.maxN;
    data = new StackItem[maxN];
    for (int i = 0; i < maxN; i++)
        data[i] = cp.data[i];
    stringPool = cp.stringPool;
}

ConstPool& ConstPool::operator=(const ConstPool& cp) {
    if (this != &cp) {
        n = cp.n;
        maxN = cp.maxN;
        data = new StackItem[maxN];
        for (int i = 0; i < n; i++)
            data[i] = cp.data[i];
        stringPool = cp.stringPool;
    }
    return *this;
}
bool ConstPool::checkStringPool(string str) {
    return stringPool.find(str) != stringPool.end();
}
int ConstPool::getStringIndex(string str) {
    return stringPool.at(str);
}
int ConstPool::insert(StackItem item) {
    string strval;
    if (item.type == OBJECT && item.objval->type == STRING) {
        strval = item.toString();
        if (stringPool.find(strval) != stringPool.end()) {
            alloc.free(item.objval);
            return stringPool.at(strval);
        }
    } else {
        for (int i = 0; i < n; i++) {
            if (data[i].equals(item))
                return i;
        }
    }
    int addr = nextAddress();
    data[addr] = item;
    if (item.type == OBJECT && item.objval->type == STRING) {
        if (!strval.empty()) {
            stringPool.insert(make_pair(strval, addr));
        }
    } else if (item.type == OBJECT && item.asObject()->type == BUILTIN) {
        builtins.insert(make_pair(item.asObject()->asBuiltin()->name, addr));
    }
    return addr;
}

StackItem& ConstPool::fetchMethod(int indx, string objName) {
    if (data[indx].type == OBJECT && data[indx].objval->type == STRING) {
        string name = *(data[indx].objval->strval);
        name = objName+"_"+name;
        for (int i = 0; i < n; i++) {
            if (data[i].type == OBJECT && data[i].objval->type == CLOSURE && data[i].objval->closure->func.name == name) {
                    return data[i];
            }
        }
    }
    return data[n];
}


StackItem& ConstPool::get(int indx) {
    return data[indx];
}

unordered_map<string, int>& ConstPool::builtIns() {
    return builtins;
}

int ConstPool::size() {
    return n;
}