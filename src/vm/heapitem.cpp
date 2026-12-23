#include "heapitem.hpp"
#include "stackitem.hpp"
#include "ds/IndexedList.hpp"
#include "ds/hashtable.hpp"
#include "../compile/scopingst.hpp"
string listToString(IndexedList* list) {
    string str = "[";
    for (auto m : *list) {
        str += m.toString() + " ";
    }
    return str + "]";
}

string classToString(ClassObject* obj) {
    if (obj == nullptr) {
        return "nil";
    }
    if (obj->instantiated) {
        string str = obj->name + "{ ";
        for (auto m = obj->scope->iter(); !m.done(); m.next()) {
            str += m.get().name + ": " + obj->fields[m.get().addr].toString() +" ";
        }
        str += "} ";
        return str;
    }
    return obj->name;
}


string dictToString(HashTable* dict) {
    string ret = "{\n";
    for (auto m = dict->iter(); !m.done(); m.next()) {
        if (m.get().getKey().type == OBJECT && m.get().getKey().objval->type != HASHMAP) {
            ret += "\t\"" + m.get().getKey().toString() + "\" -> " + m.get().get().toString() + "\n"; 
        }
    }
    ret += "}\n";
    return ret;
}


void freeClass(ClassObject* obj) {
    if (obj != nullptr) {
        delete obj;
    }
}