#ifndef heapitem_hpp
#define heapitem_hpp
#include <iostream>
#include <unordered_map>
#include "gcobject.hpp"
using namespace std;

enum HeapItemType {
    STRING, FUNCTION, CLOSURE, BUILTIN, LIST, CLASS, NILPTR
};

static string gcTypeAsStr[] = { "string", "function", "closure", "builtin", "list", "class", "nilptr"};

struct StackItem;
struct ClassObject;
struct Closure;
struct Function;
struct Primitive;
class IndexedList;

string closureToString(Closure* cl);
string nativeFuncToString(Primitive* fn);
string listToString(IndexedList* list);
string classToString(ClassObject* obj);
string dictToString(unordered_map<string,StackItem>* dict);
void freeClosure(Closure* cl);
void freeBuiltin(Primitive* fn);
void freeClass(ClassObject* obj);
void freeList(IndexedList* list);

struct GCItem : GCObject {
    HeapItemType type;
    union {
        string* strval;
        Closure* closure;
        IndexedList* list;
        ClassObject* object;
        Primitive* nativefn;
    };
    GCItem(string* s) : GCObject(ITEM), type(STRING), strval(s) { }
    GCItem(Closure* c) : GCObject(ITEM), type(CLOSURE), closure(c) { }
    GCItem(IndexedList* l) : GCObject(ITEM), type(LIST), list(l) { }
    GCItem(ClassObject* o) : GCObject(ITEM), type(CLASS), object(o) { } 
    GCItem(Primitive* fn) : GCObject(ITEM), type(BUILTIN), nativefn(fn) { }
    GCItem() : GCObject(ITEM), type(NILPTR) { }
    ~GCItem() { }
    GCItem(const GCItem& si) {
        switch (si.type) {
            case STRING: strval = si.strval; break;
            case CLOSURE: closure = si.closure; break;
            case LIST: list = si.list; break;
            case CLASS: object = si.object; break;
            case BUILTIN: nativefn = si.nativefn;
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
                case BUILTIN: nativefn = si.nativefn;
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
            case LIST: return listToString(list);
            case CLASS: return "(class)" + classToString(object);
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
    bool equals(GCItem* rhs) {
        if (type != rhs->type)
            return false;
        switch (type) {
            case STRING: return *strval == *rhs->strval;
            case LIST: return listToString(list) == listToString(rhs->list);
            case CLASS: return object == rhs->object;
            case CLOSURE: return closure == rhs->closure;
            case BUILTIN: return nativefn == rhs->nativefn;
         }
        return false;
    }
};

#endif