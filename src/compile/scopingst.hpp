#ifndef scopingst_hpp
#define scopingst_hpp
#include <iostream>
#include "../vm/stackitem.hpp"
#include "../vm/constpool.hpp"
#include "../vm/callframe.hpp"
#include "../vm/closure.hpp"
using namespace std;

const int TABLE_SIZE = 211;

class BlockScope;

enum SymTableType {
    NONE = 0,
    LOCALVAR = 1,
    FUNCVAR = 2,
    CLASSVAR = 3
};

struct SymbolTableEntry {
    string name;
    SymTableType type;
    int addr;
    int depth;
    int constPoolIndex;
    int lineNum;
    bool isReady;
    BlockScope* scope;
    SymbolTableEntry* next; //for iterating over hash-table entries in insertion-order
    SymbolTableEntry(string n, int adr, int cpi, SymTableType t, int d) : type(t), addr(adr), name(n), depth(d), constPoolIndex(cpi), lineNum(0), isReady(false), scope(nullptr), next(nullptr) { }
    SymbolTableEntry(string n, int adr, int d) : type(LOCALVAR), name(n), addr(adr), depth(d), constPoolIndex(-1), lineNum(0), isReady(false), scope(nullptr), next(nullptr) { }
    SymbolTableEntry(string n, int adr, int d, bool ready) : type(LOCALVAR), name(n), addr(adr), depth(d), constPoolIndex(-1), lineNum(0), isReady(ready), scope(nullptr), next(nullptr) { }
    SymbolTableEntry() : type(NONE), addr(-1), constPoolIndex(-1), lineNum(0), isReady(false), scope(nullptr), next(nullptr) { }
    SymbolTableEntry(const SymbolTableEntry& e) {
        name = e.name;
        type = e.type;
        addr = e.addr;
        depth = e.depth;
        constPoolIndex = e.constPoolIndex;
        lineNum = e.lineNum;
        isReady = e.isReady;
        scope = e.scope;
        next = e.next;
    }
    SymbolTableEntry& operator=(const SymbolTableEntry& e) {
        if (this != &e) {
            name = e.name;
            type = e.type;
            addr = e.addr;
            depth = e.depth;
            constPoolIndex = e.constPoolIndex;
            lineNum = e.lineNum;
            isReady = e.isReady;
            scope = e.scope;
            next = e.next;
        }
        return *this;
    }
    bool operator==(const SymbolTableEntry& st) const {
        return name == st.name && type == st.type && addr == st.addr;
    }
    bool operator!=(const SymbolTableEntry& st) const {
        return !(*this==st);
    }
    ~SymbolTableEntry() {

    }
};

class BlockScopeIterator {
    private:
        SymbolTableEntry* current;
    public:
        BlockScopeIterator(SymbolTableEntry* s);
        bool done();
        SymbolTableEntry& get();
        void next();
};


class BlockScope {
    private:
        friend class ScopingST;
        SymbolTableEntry data[TABLE_SIZE];
        int n;
        BlockScope* enclosingScope;
        SymbolTableEntry* ins_ord_head;
        SymbolTableEntry* ins_ord_tail;
        SymbolTableEntry nfSentinel;
        bool is_class;
        string scope_name;
    public:
        BlockScope(BlockScope* parent, string name);
        ~BlockScope();
        int size();
        void insert(string name, SymbolTableEntry st);
        SymbolTableEntry& find(string name);
        SymbolTableEntry& end();
        SymbolTableEntry& operator[](string name);
        BlockScopeIterator iter();
        BlockScope* getEnclosing();
};

class ScopingST {
    private:
        BlockScope* currentScope;
        ConstPool* constPool;
        SymbolTableEntry nfSentinel;
        unordered_map<string, ClassObject*> objectDefs;
        int nextAddr();
        int depth(BlockScope* s);
        void printST(BlockScope* s, int d) ;
        bool inClass;
        bool noisey;
    public:
        ScopingST(bool noisey = false);
        ~ScopingST();
        ConstPool* getConstPool() {
            return constPool;
        }
        void setConstPool(ConstPool* constPool);
        void openObjectScope(string name);
        void copyObjectScope(string instanceName, string objName);
        void openFunctionScope(string name, int L1);
        void closeScope() ;
        void insert(string name) ;
        void insert(string name, int cpidx);
        void makeReady(string name);
        bool existsInScope(string name);
        SymbolTableEntry lookup(string name) ;
        SymbolTableEntry findReady(string name) ; 
        SymbolTableEntry end();
        ClassObject* lookupClass(string name);
        BlockScope* scope();
        int depth();
        void print();
        bool currentScopeIsClass();
        string scopeName();
        void setDebug(bool dbg);
};

#endif