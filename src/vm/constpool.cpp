#include "constpool.hpp"
#include "alloc.hpp"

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
    sysargs = -1;
    n = 0;
    maxN = 1024;
    data = new StackItem[maxN];
}

ConstPool::~ConstPool() {
    for (int i = 0; i <= n; i++) {
        if (data[i].type == OBJECT && data[i].objval != nullptr) {
           data[i].objval->marked = WHITE;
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
int ConstPool::getArgs() {
    return sysargs;
}

int ConstPool::setArgs(StackItem args) {
    if (sysargs == -1) {
        sysargs = nextAddress();
        data[sysargs] = args;
    }
    return sysargs;
}

bool ConstPool::checkStringPool(string str) {
    return stringPool.find(str) != stringPool.end();
}
int ConstPool::getStringIndex(string str) {
    return stringPool.at(str);
}
int ConstPool::insert(StackItem item) {
    string strval;
    if (item.type == OBJECT && item.asObject()->type == STRING) {
        strval = item.toString();
        if (stringPool.find(strval) != stringPool.end()) {
            return stringPool.at(strval);
        }
    } else if (item.type == OBJECT && item.asObject()->type == BUILTIN) {
        strval = item.asObject()->asBuiltin()->name;
        if (builtins.find(strval) != builtins.end()) {
            return builtins.at(strval);
        }
    } else if (item.type == OBJECT && item.asObject()->type == MODULE) {
        strval = item.asObject()->asModule()->name;
        if (builtins.find(strval) != builtins.end()) {
            return builtins.at(strval);
        }        
    } else {
        for (int i = 0; i < n; i++) {
            if (data[i].type != OBJECT && data[i].equals(item))
                return i;
        }
    }
    int addr = nextAddress();
    data[addr] = item;
    if (item.type == OBJECT && item.asObject()->type == STRING) {
        if (!strval.empty()) {
            stringPool.insert(make_pair(strval, addr));
        }
    } else if (item.type == OBJECT && item.asObject()->type == BUILTIN) {
        builtins.insert(make_pair(item.asObject()->asBuiltin()->name, addr));
    } else if (item.type == OBJECT && item.asObject()->type == MODULE) {
        builtins.insert(make_pair(item.asObject()->asModule()->name, addr));
    } 
    return addr;
}

StackItem& ConstPool::fetchMethod(int indx, string objName) {
    if (data[indx].type == OBJECT && data[indx].asObject()->type == STRING) {
        string name = data[indx].asObject()->toString();
        name = objName+"_"+name;
        for (int i = 0; i < n; i++) {
            if (data[i].type == OBJECT && data[i].asObject()->type == CLOSURE && data[i].asObject()->asClosure()->func.name == name) {
                return data[i];
            }
        }
    }
    return data[n];
}

StackItem& ConstPool::fetchBuiltIn(int indx) {
    string name = data[indx].asObject()->toString();
    if (builtins.find(name) != builtins.end()) {
        return data[builtins[name]];
    }
    return data[n];
}

void ConstPool::print() {
    for (int i = 1; i <= n; i++) {
        cout<<i<<": {"<<data[i].toString()<<"}"<<endl;
    }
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