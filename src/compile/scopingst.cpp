#include "scopingst.hpp"
#include "../vm/alloc.hpp"
#include "../util/stringhash.hpp"
#include <unordered_set>
using namespace std;

BlockScopeIterator::BlockScopeIterator(SymbolTableEntry* s) {
    current = s;
}
bool BlockScopeIterator::done() {
    return current == nullptr;;
}
SymbolTableEntry& BlockScopeIterator::get() {
    return *current;
}
void BlockScopeIterator::next() {
    current = current->next;
}
BlockScope::BlockScope(BlockScope* parent = nullptr, string scopeName = "") {
    n = 0;
    enclosingScope = parent;
    nfSentinel = SymbolTableEntry("not found", -1, -1);
    is_class = false;
    scope_name = scopeName;
    ins_ord_head = nullptr;
    ins_ord_tail = nullptr;
}

BlockScope::~BlockScope() {

}

int BlockScope::size() {
    return n;
}

void BlockScope::insert(string name, SymbolTableEntry st) {
    if (n >= TABLE_SIZE) {
        display_err("Error: scope full.");
    }

    int idx = stringhash(name, TABLE_SIZE);
    while (data[idx].type != NONE) idx = (idx+1) % TABLE_SIZE;
    data[idx] = st;
    n++;
    if (ins_ord_head == nullptr) {
        ins_ord_head = &data[idx];
    } else {
        ins_ord_tail->next = &data[idx];
    }
    ins_ord_tail = &data[idx];
}
SymbolTableEntry& BlockScope::find(string name) {
    int idx = stringhash(name, TABLE_SIZE);
    while (data[idx].type != NONE && data[idx].name != name) idx = (idx+1) % TABLE_SIZE;
    return data[idx].name == name ? data[idx]:nfSentinel;
}
SymbolTableEntry& BlockScope::end() {
    return nfSentinel;
}
SymbolTableEntry& BlockScope::operator[](string name) {
    if (find(name) == end())
        insert(name, SymbolTableEntry(name, n, -1));
    return find(name);
}
BlockScopeIterator BlockScope::iter() {
    return BlockScopeIterator(ins_ord_head);
}
BlockScope* BlockScope::getEnclosing() {
    return enclosingScope;
}

ScopingST::ScopingST(bool noise) {
    currentScope = new BlockScope();
    nfSentinel = currentScope->end();
    noisey = noise;
}


void freeBlockScope(BlockScope* scope, unordered_set<BlockScope*>& seen) {
    if (scope == nullptr)
        return;
    if (seen.find(scope) == seen.end()) {
        seen.insert(scope);
        freeBlockScope(scope->getEnclosing(), seen);
    }
    for (auto it = scope->iter(); !it.done(); it.next()) {
        if (it.get().scope != nullptr && seen.find(it.get().scope) == seen.end()) {
            seen.insert(scope);
            freeBlockScope(it.get().scope, seen);
        }
    }
}

ScopingST::~ScopingST() {
    unordered_set<BlockScope*> seen;
    freeBlockScope(currentScope, seen);
    for (auto m : seen) {
        if (m != nullptr) delete m;
    }
}
void ScopingST::setConstPool(ConstPool* pool) {
    constPool = pool;
}

void ScopingST::openObjectScope(string name) {
    if (currentScope->find(name) != currentScope->end()) {
        if (currentScope->find(name).type == CLASSVAR) {
            BlockScope* ns = currentScope->find(name).scope;
            currentScope = ns;
            if (noisey) debug_log("Rentered Object scope for "+name+"\n");
        }
    } else {
        if (noisey) debug_log("Created object scope for "+name+"\n");
        BlockScope* ns = new BlockScope(currentScope, name);
        ClassObject* obj = new ClassObject(name, ns);
        ns->is_class = true;
        objectDefs.insert(make_pair(name, obj));
        int constIdx = constPool->insert(alloc.alloc(obj));
        int envAddr = nextAddr();
        objectDefs[name]->cpIdx = constIdx;
        currentScope->insert(name, SymbolTableEntry(name, envAddr, constIdx, CLASSVAR, depth(currentScope)));
        currentScope->find(name).scope = ns;
        currentScope = ns;
    }
}

void ScopingST::copyObjectScope(string instanceName, string objName) {
    if (objectDefs.find(objName) == objectDefs.end()) {
        display_err("Attempted to instantiate Unknown class '"+objName+"'\n");
    } else {
        currentScope->insert(instanceName, SymbolTableEntry(instanceName, nextAddr(), objectDefs[objName]->cpIdx, CLASSVAR, depth(currentScope)+1));
    }
}

void ScopingST::openFunctionScope(string name, int L1) {
    if (currentScope->find(name) != currentScope->end()) {
       if (noisey) debug_log("Ropened function scope for "+name+"\n");
        BlockScope* ns = currentScope->find(name).scope;
        constPool->get(currentScope->find(name).constPoolIndex).asObject()->asClosure()->func.start_ip = L1;
        currentScope = ns;
    } else {
        if (noisey) debug_log("Created Function scope for "+name+"\n");
        BlockScope*  ns = new BlockScope(currentScope, name);
        ns->is_class = false;
        bool in_class = currentScope->is_class;
        int constIdx = constPool->insert(alloc.alloc(new Closure(Function(name, L1), nullptr)));
        int envAddr = nextAddr();
        int d = depth(currentScope);
        currentScope->insert(name, SymbolTableEntry(name, envAddr, constIdx, FUNCVAR, d));
        currentScope->find(name).isReady = true;
        currentScope->find(name).scope = ns;
        currentScope = ns;
        if (in_class) {
            currentScope->insert("this", SymbolTableEntry("this", 0, depth(currentScope), true));
        }
    }
}

void ScopingST::closeScope() {
    if (currentScope != nullptr && currentScope->getEnclosing() != nullptr) {
        if (noisey) debug_log("Closed scope.\n");
        currentScope = currentScope->getEnclosing();
    }
}
void ScopingST::insert(string name) {
    if (currentScope->find(name) == currentScope->end()) {
        currentScope->insert(name, SymbolTableEntry(name, nextAddr(), depth(currentScope)));
        if (noisey) debug_log("Inserted: "+name+"\n");
    } else {
        if (noisey) debug_log(name+" already exists in current scope\n");
    }
}
void ScopingST::insert(string name, int cpidx) {
    if (currentScope->find(name) == currentScope->end()) {
        int addr = nextAddr();
        currentScope->insert(name, SymbolTableEntry(name,addr, cpidx, FUNCVAR,depth(currentScope)));
        if (noisey) debug_log("Inserted: "+name+"\n");
    } else {
        if (noisey) debug_log(name+" already exists in current scope\n");
    }
}
bool ScopingST::existsInScope(string name) {
    if (currentScope == nullptr)
        return false;
    return currentScope->find(name) != currentScope->end();
}

void ScopingST::makeReady(string name) {
    BlockScope* x = currentScope;
    while (x != nullptr) {
        auto t = x->find(name);
        if (t != x->end() && t.isReady == false) {    
            x->find(name).isReady = true;        
            if (noisey) debug_log("Marked "+name+" as ready\n");
            return;
        }
        x = x->getEnclosing();
    }
}

SymbolTableEntry ScopingST::lookup(string name) {
    BlockScope* x = currentScope;
    while (x != nullptr) {
        auto t = x->find(name);
        if (t != x->end()) {    
            return t;
        }
        x = x->getEnclosing();
    }
    return nfSentinel;
}

SymbolTableEntry ScopingST::findReady(string name) {
    BlockScope* x = currentScope;
    while (x != nullptr) {
        auto t = x->find(name);
        if (t != x->end() && t.isReady) {    
            return t;
        }
        x = x->getEnclosing();
    }
    return nfSentinel;
}

SymbolTableEntry ScopingST::end() {
    return nfSentinel;
}

BlockScope* ScopingST::scope() {
    return currentScope;
}

ClassObject* ScopingST::lookupClass(string name) {
    if (objectDefs.find(name) != objectDefs.end())
        return objectDefs.at(name);
    return nullptr;
}
int ScopingST::depth() {
    return depth(currentScope);
}
void ScopingST::print() {
    printST(currentScope, 1);
}

int ScopingST::nextAddr() {
    int na = currentScope->find("this") == currentScope->end() ? currentScope->size()+1:currentScope->size();
    return na;
}
int ScopingST::depth(BlockScope* s) {
    if (s == nullptr || s->getEnclosing() == nullptr) {
        return -1;
    }
    auto x = s;
    int d = 0;
    while (x != nullptr) {
        d++;
        x = x->getEnclosing();
    }
    return d;
}
void ScopingST::printST(BlockScope* s, int d) {
    if (s == nullptr)
        return;
    for (auto it = s->iter(); !it.done(); it.next()) {
        auto m = it.get();
        if (m.type != NONE) {
            indent(d);
            debug_log(m.name+":  addr: "+to_string(m.addr)+", depth: "+to_string(m.depth)+"\n");
            if (m.type == 2) {
                printST(m.scope, d+1);
            } else if (m.type == 3) {
                printST(m.scope, d+1);
            }
        }
    }
}

bool ScopingST::currentScopeIsClass() {
    return currentScope->is_class;
}

string ScopingST::scopeName() {
    return currentScope->scope_name;
}

void ScopingST::setDebug(bool dbg) {
     noisey = dbg;
}