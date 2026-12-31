#include "closure.hpp"

string closureToString(Closure* closure) {
    return "(closure)" + closure->func.name + ", " + to_string(closure->func.start_ip);
}

string nativeFuncToString(Primitive* fn) {
    return "(nativefunc)" + fn->name;
}

string moduleToString(Module* m) {
    string ret = "(module) " + m->name;
    ret += "({";
    for (auto [name, func] : m->methods) {
        ret += name + " ";
    }
    ret += "})";
    return ret;
}

void freeClosure(Closure* cl) {
    if (cl != nullptr) {
        delete cl;
    }   
}

void freeBuiltin(Primitive* fn) {
    if (fn != nullptr) {
        delete fn;
    }
}