#include "closure.hpp"

string closureToString(Closure* closure) {
    return "(closure)" + closure->func.name + ", " + to_string(closure->func.start_ip);
}

string nativeFuncToString(Primitive* fn) {
    return "(nativefunc)" + fn->name;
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