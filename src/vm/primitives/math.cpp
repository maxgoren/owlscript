#include <cmath>
#include <vector>
#include "primitives.hpp"

StackItem mathcos(VM& vm, vector<StackItem> args) {
    if (args.empty() || !(args[0].type == NUMBER || args[0].type == INTEGER)) {
        return vm.runtimeError("Invalid Arguments", StackItem());
    }
    return StackItem(cos(args[0].asDouble()));
}
StackItem mathsin(VM& vm, vector<StackItem> args) {
    if (args.empty() || !(args[0].type == NUMBER || args[0].type == INTEGER)) {
        return vm.runtimeError("Invalid Arguments", StackItem());
    }
    return StackItem(sin(args[0].asDouble()));
}
StackItem mathtan(VM& vm, vector<StackItem> args) {
    if (args.empty() || !(args[0].type == NUMBER || args[0].type == INTEGER)) {
        return vm.runtimeError("Invalid Arguments", StackItem());
    }
    return StackItem(tan(args[0].asDouble()));
}
StackItem mathabs(VM& vm, vector<StackItem> args) {
    if (args.empty() || !(args[0].type == NUMBER || args[0].type == INTEGER)) {
        return vm.runtimeError("Invalid Arguments", StackItem());;
    }
    return StackItem(abs(args[0].asDouble()));
}
StackItem mathlog(VM& vm, vector<StackItem> args) {
    if (args.empty() || !(args[0].type == NUMBER || args[0].type == INTEGER)) {
        return vm.runtimeError("Invalid Arguments", StackItem());
    }
    return StackItem(log(args[0].asDouble()));
}