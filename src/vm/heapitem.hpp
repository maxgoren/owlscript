#ifndef heapitem_hpp
#define heapitem_hpp
#include <iostream>
#include "../util/stringhash.hpp"
#include "gcobject.hpp"
#include <unordered_set>
using namespace std;

enum HeapItemType {
    STRING, FUNCTION, CLOSURE, BUILTIN, LIST, HASHMAP, CLASS, MODULE, NILPTR
};

static string gcTypeAsStr[] = { "string", "function", "closure", "builtin", "list", "hashmap", "class", "module", "nilptr"};

struct StackItem;
struct ClassObject;
struct Module;
struct HashTable;
struct Closure;
struct Function;
struct Primitive;
class IndexedList;
struct GCItem;


bool listsEqual(IndexedList* lhs, IndexedList* rhs);
bool modulesEqual(Module* lhs, Module* rhs);
string closureToString(Closure* cl);
string nativeFuncToString(Primitive* fn);
string moduleToString(Module* m);
string objectToString(GCItem* item, unordered_set<GCItem*>& seen);
void freeClosure(Closure* cl);
void freeBuiltin(Primitive* fn);
void freeClass(ClassObject* obj);
void freeModule(Module* m);
void freeList(IndexedList* list);


struct GCItem : GCObject {
    HeapItemType type;
    union {
        string* strval;
        IndexedList* list;
        HashTable* dict;
        ClassObject* object;
        Closure* closure;
        Module* module;
        Primitive* nativefn;
    };
    GCItem(string* s) : GCObject(ITEM), type(STRING), strval(s) { }
    GCItem(IndexedList* l) : GCObject(ITEM), type(LIST), list(l) { }
    GCItem(HashTable* ht) : GCObject(ITEM), type(HASHMAP), dict(ht) { }
    GCItem(Closure* c) : GCObject(ITEM), type(CLOSURE), closure(c) { }
    GCItem(ClassObject* o) : GCObject(ITEM), type(CLASS), object(o) { } 
    GCItem(Module* m) : GCObject(ITEM), type(MODULE), module(m) { }
    GCItem(Primitive* fn) : GCObject(ITEM), type(BUILTIN), nativefn(fn) { }
    GCItem() : GCObject(ITEM), type(NILPTR) { }
    ~GCItem() { }
    GCItem(const GCItem& si) {
        switch (si.type) {
            case STRING: strval = si.strval; break;
            case CLOSURE: closure = si.closure; break;
            case LIST: list = si.list; break;
            case CLASS: object = si.object; break;
            case BUILTIN: nativefn = si.nativefn; break;
            case HASHMAP: dict = si.dict; break;
            case MODULE: module = si.module; break;
        }
        type = si.type;
        kind = si.kind;
        marked = si.marked;
    }
    GCItem& operator=(const GCItem& si) {
        if (this != &si) {
            switch (si.type) {
                case STRING: strval = si.strval; break;
                case CLOSURE: closure = si.closure; break;
                case LIST: list = si.list; break;
                case CLASS: object = si.object; break;
                case BUILTIN: nativefn = si.nativefn; break;
                case HASHMAP: dict = si.dict; break;
                case MODULE: module = si.module; break;
            }
            type = si.type;
            kind = si.kind;
            marked = si.marked;
        }
        return *this;
    }
    string toString() {
        switch (type) {
            case STRING: return *(strval);
            case CLOSURE: return closureToString(closure);
            case BUILTIN: return nativeFuncToString(nativefn);
            case MODULE:  return moduleToString(module);
            case LIST:
            case CLASS: 
            case HASHMAP: {
                unordered_set<GCItem*> seen;
                return objectToString(this, seen);
            }
            default:
                break;
        }
        return "(nil)";
    }
    Closure* asClosure() {
        return closure;
    }
    Primitive* asBuiltin() {
        return nativefn;
    }
    IndexedList* asList() {
        return list;
    }
    ClassObject* asClass() {
        return object;
    }
    HashTable* asDict() {
        return dict;
    }
    Module* asModule() {
        return module;
    }
    bool equals(GCItem* rhs) {
        if (type != rhs->type)
            return false;
        switch (type) {
            case STRING: return *strval == *rhs->strval;
            case LIST: return listsEqual(list, rhs->list);
            case CLASS: return object == rhs->object;
            case CLOSURE: return closure == rhs->closure;
            case BUILTIN: return nativefn == rhs->nativefn;
            case HASHMAP: return dict == rhs->dict;
            case MODULE: return modulesEqual(module,rhs->module);
         }
        return false;
    }
    unsigned int hashCode(int M) {
        return stringhash(toString(), M);
    }
};

#endif