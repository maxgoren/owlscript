#include "primitives.hpp"
#include "../../vm/alloc.hpp"

void installPrimitive(ScopingST* st, string name, int numArgs, PrimFunc func) {
    int cpidx = st->getConstPool()->insert(alloc.alloc(new Primitive(name, numArgs, func)));
    st->insert(name, cpidx);
    st->makeReady(name);
}

void installModule(ScopingST* st, string pkgName, const vector<tuple<string,int,PrimFunc>>& methods) {
    Module* m = new Module(pkgName);
    for (auto [name, numArgs, fn] : methods) {
        m->methods.emplace(name, StackItem(alloc.alloc(new Primitive(name, numArgs, fn))));
    }
    int cpidx = st->getConstPool()->insert(alloc.alloc(m));
    st->insert(pkgName, cpidx);
    st->makeReady(pkgName);
}

StackItem clock(VM& vm, vector<StackItem> args) {
    return StackItem((double)clock()/CLOCKS_PER_SEC);
}

StackItem instOf(VM& vm, vector<StackItem> args) {
    if (args.empty()) {
        return vm.runtimeError("Invalid Arguments", StackItem());
    }
    if (args[0].type == OBJECT && args[0].asObject()->type == CLASS) {
        return StackItem(alloc.alloc(args[0].asObject()->asClass()->name));
    }
    return vm.runtimeError("Error: Expected a class.", StackItem(-1));
}

StackItem typeOf(VM& vm, vector<StackItem> args) {
    if (args.empty())
        return vm.runtimeError("Invalid Arguments", StackItem());
    if (args[0].type == OBJECT) {
        return StackItem(alloc.alloc(gcTypeAsStr[args[0].asObject()->type]));
    }
    return StackItem(alloc.alloc(typeAsStr[args[0].type]));
}

StackItem ord(VM& vm, vector<StackItem> args) { 
    if (args.empty()) {
        return vm.runtimeError("Invalid Arguments", StackItem());           
    }
    StackItem item = args[0];
    if (item.type == OBJECT && item.objval->type == STRING) {
        string val = item.toString();
        return StackItem((int)val[0]);
    }
    return StackItem();
}

StackItem chr(VM& vm, vector<StackItem> args) { 
    if (args.empty()) {
        return vm.runtimeError("Invalid Arguments", StackItem());               
    }
    StackItem item = args[0];
    if (item.type == NUMBER) {
        string val;
        val.push_back((char)item.asDouble());
        return StackItem(alloc.alloc(val));
    } else if (item.type == INTEGER) {
        string val;
        val.push_back((char)item.asInt());
        return StackItem(alloc.alloc(val));
    }
    return StackItem();
}

StackItem readInput(VM& vm, vector<StackItem> args) {
    if (!args.empty()) {
        cout<<args[0].toString()<<" ";
    }
    string buff;
    getline(cin, buff);
    return StackItem(alloc.alloc(buff));
}