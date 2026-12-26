#include "heapitem.hpp"
#include "stackitem.hpp"
#include "ds/IndexedList.hpp"
#include "ds/hashtable.hpp"
#include "../compile/scopingst.hpp"
#include <unordered_set>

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

string objectToString(GCItem* object, unordered_set<GCItem*>& seen) {
    if (object != nullptr) {
        seen.insert(object);
        if (object->type == STRING) {
            return *(object->strval);
        } else if (object->type == LIST) {
            string retval = "[";
            for (auto m : *object->asList()) {
                if (m.type != OBJECT) {
                    retval += m.toString() + " ";
                } else {
                    if (seen.find(m.asObject()) == seen.end()) {
                        retval += objectToString(m.asObject(), seen) + " ";
                    }
                }
            }
            retval += "]";
            return retval;
        } else if (object->type == HASHMAP) {
            string ret = "(hashmap) {\n";
            auto m = object->asDict()->iter(); 
            while (!m.done()) {
                if (m.get().getKey().type == OBJECT && m.get().getKey().objval->type != HASHMAP) {
                    ret += "\t\"" + m.get().getKey().toString();
                    if (seen.find(m.get().get().asObject()) == seen.end()) {
                        ret += "\" -> " + objectToString(m.get().get().asObject(), seen) + "\n";
                    }
                }
                m.next();
                if (!m.done()) ret += ", ";
                else ret += " ";
            }
            ret += "}\n";
        } else if (object->type == CLASS) {
            ClassObject* obj = object->asClass();
            string str = "(class) " + obj->name + " { ";
            if (object->asClass()->instantiated) {
                auto m = obj->scope->iter(); 
                while (!m.done()) {
                    str += m.get().name + ": ";
                    auto tmp = obj->fields[m.get().addr];
                    if (tmp.type != OBJECT) {
                        str += tmp.toString();
                    } else {
                        if (seen.find(tmp.asObject()) == seen.end()) {
                            str += objectToString(tmp.asObject(), seen);
                        } else {
                            str += "object(0x"+to_string(m.get().addr)+")";
                        }
                    }
                    m.next();
                    if (!m.done()) str+= ", ";
                    else str += " ";
                }
            }
            str += "} ";
            return str;
        }
    }
    return "";
}


void freeClass(ClassObject* obj) {
    if (obj != nullptr) {
        delete obj;
    }
}