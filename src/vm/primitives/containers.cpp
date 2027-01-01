#include "primitives.hpp"
#include "../ds/IndexedList.hpp"
#include "../ds/hashtable.hpp"
#include "../alloc.hpp"


StackItem hashTableAddItem(VM& vm, vector<StackItem> args) {
    auto table = args.back(); args.pop_back();
    table.asObject()->asDict()->put(args[args.size()-1], args[args.size()-2]);
    return table;
}

StackItem hashTableGetItem(VM& vm, vector<StackItem> args) {
    return args[1].asObject()->asDict()->get(args[0]).getValue();
}

StackItem hashTableEraseItem(VM& vm, vector<StackItem> args) {
    args[1].asObject()->asDict()->erase(args[0]);
    return args[1];
}

StackItem hashTableEntrySet(VM& vm, vector<StackItem> args) {
    if (args.empty() || !(args.back().type == OBJECT && args.back().objval->type == HASHMAP)) {
        return vm.runtimeError("Invalid Arguments", StackItem());
    }
    auto obj = args.back().asObject();
    auto ht = obj->asDict();
    IndexedList* il = new IndexedList();
    for (auto itr = ht->iter(); !itr.done(); itr.next()) {
        //IndexedList* kl = new IndexedList();
        BlockScope* bs = new BlockScope(nullptr, "KVPair");
        bs->insert("key", SymbolTableEntry("key", 1, 0, true));
        bs->insert("value", SymbolTableEntry("value", 2, 0, true));
        ClassObject* kvp = new ClassObject("KVPair", bs);
        kvp->instantiated = true;
        kvp->fields[1] = itr.get().getKey();
        kvp->fields[2] = itr.get().getValue();
        //kl->push_back(itr.get().getKey());
        //kl->push_back(itr.get().getValue());
        il->push_back(alloc.alloc(kvp));
    }
    return StackItem(alloc.alloc(il));
    
}

StackItem containerSearch(VM& vm, vector<StackItem> args) {
    if (args.size() != 2) {
        return vm.runtimeError("Invalid Arguments", StackItem());
    }
    switch (args[1].asObject()->type) {
        case HASHMAP: {
            bool result = args[1].asObject()->asDict()->contains(args[0]);
            return StackItem(result);
        }
        case LIST:
            auto list = args[1].asObject()->asList();
            for (int i = 0; i < list->size(); i++) {
                if (args[0].equals(list->at(i))) {
                    return StackItem(true);
                }
            }
    }
    return StackItem(false);
}

StackItem size(VM& vm, vector<StackItem> args) {
    if (args.empty() || args.back().type != OBJECT) {
        return vm.runtimeError("Invalid Arguments", StackItem());
    }
    switch (args.back().objval->type) {
        case STRING:  return StackItem((double)args.back().toString().size());
        case LIST:    return StackItem((double)args.back().asObject()->asList()->size());
        case HASHMAP: return StackItem((double)args.back().asObject()->asDict()->size());
        default: break;
    }
    return StackItem(0.0);
}

StackItem isEmpty(VM& vm, vector<StackItem> args) {
    if (args.empty() || args.back().type != OBJECT) {
        return vm.runtimeError("Invalid Arguments", StackItem());
    }
    switch (args.back().objval->type) {
        case STRING:  return StackItem((bool)args.back().toString().empty());
        case LIST:    return StackItem((bool)args.back().asObject()->asList()->empty());
        case HASHMAP: return StackItem((bool)args.back().asObject()->asDict()->empty());
        default: break;
    }
    return StackItem();
}