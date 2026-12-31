#include "heapitem.hpp"
#include "stackitem.hpp"
#include "ds/IndexedList.hpp"
#include "ds/hashtable.hpp"
#include "../compile/scopingst.hpp"
#include <unordered_set>

string objectToString(GCItem* object, unordered_set<GCItem*>& seen) {
    if (object != nullptr) {
        if (object->type == STRING) {
            return *(object->strval);
        } else if (object->type == LIST) {
            seen.insert(object);
            string retval = "[";
            for (auto m : *object->asList()) {
                if (m.type != OBJECT) {
                    retval += m.toString() + " ";
                } else {
                    if (seen.find(m.asObject()) == seen.end() || m.asObject()->type == STRING) {
                        retval += objectToString(m.asObject(), seen) + " ";
                    }
                }
            }
            retval += "]";
            return retval;
        } else if (object->type == HASHMAP) {
            seen.insert(object);
            string ret = "(hashmap) {\n";
            auto m = object->asDict()->iter(); 
            while (!m.done()) {
                if (m.get().getKey().type == OBJECT && m.get().getKey().objval->type != HASHMAP) {
                    ret += "\t\"" + m.get().getKey().toString();
                    if (seen.find(m.get().getValue().asObject()) == seen.end() || m.get().getValue().asObject()->type == STRING) {
                        ret += "\" -> " + objectToString(m.get().getValue().asObject(), seen) + "\n";
                    }
                }
                m.next();
                if (!m.done()) ret += ", ";
                else ret += " ";
            }
            ret += "}\n";
            return ret;
        } else if (object->type == CLASS) {
            seen.insert(object);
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
                        if (seen.find(tmp.asObject()) == seen.end() || tmp.asObject()->type == STRING) {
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
    } else if (object->type == MODULE) {
        return "(Module) " + object->asModule()->name;
    }
    return "";
}


bool listsEqual(IndexedList* lhs, IndexedList* rhs) {
    if (lhs == nullptr || rhs == nullptr)
        return false;
    auto lit = lhs->begin(), rit = rhs->begin();
    while (lit != lhs->end() && rit != rhs->end()) {
        if (!(*lit).equals(*rit)) {
            return false;
        }
        lit++; rit++;
    }
    return lit == lhs->end() && rit == rhs->end();
}

bool modulesEqual(Module* lhs, Module* rhs) {
    if (lhs == nullptr || rhs == nullptr)
        return false;
    if (lhs->name == rhs->name) {
        return true;
    }
    return false;
}

void freeClass(ClassObject* obj) {
    if (obj != nullptr) {
        delete obj;
    }
}

void freeModule(Module* m) {
    if (m != nullptr) {
        delete m;
    }
}