#include <cmath>
#include "vm.hpp"
#include "../compile/scopingst.hpp"
#include "../vm/alloc.hpp"
#include "../vm/ds/hashtable.hpp"
#include "../util/console_log.hpp"
void VM::init(const vector<Instruction>& cp, int verbosity) {
    codePage = cp;
    if (ip > 0) ip -= 1;
    if (verbosity != verbLev) {
        verbLev = verbosity;
        collector.setLoud(verbosity > 0);
    }
    if (warm == false) {
        for (auto [name, addr] : constPool.builtIns()) {
            auto tmp = constPool.get(addr);
            if (tmp.type == OBJECT) {
                switch (tmp.asObject()->type) {
                    case BUILTIN: 
                    case MODULE:
                        globals->locals[addr] = tmp;
                        globals->num_locals++;
                    default:
                        break;
                }
            }
        }
        warm = true;
        auto addr = constPool.getArgs();
        globals->locals[addr] = constPool.get(addr);
        globals->num_locals++;
    }
    running = true;
}

VM::VM() {
    ip = 0;
    sp = 0;
    next_file_handle = 1;
    haltSent = Instruction(halt);
    globals = alloc.alloc(MAX_LOCAL, GLOBAL_SCOPE,0, nullptr, nullptr);
    callstk = globals;
    warm = false;
    running = false;
    MAX_OP_STACK = 1337;
    opstk = new StackItem[MAX_OP_STACK];
}

VM::~VM() {
    delete [] opstk;
}

ConstPool* VM::getConstPool() {
    return &constPool;
}

void VM::run(const vector<Instruction>& cp, int verbosity) {
    if (cp.size() < 2)
        return;
    init(cp, verbosity);
    while (running) {
        if (sp+1 == MAX_OP_STACK) {
            grow();
        }
        Instruction inst = fetch();
        if (verbosity > 1) {
            printInstruction(inst);
            debug_log("----------------\n");
        }
        execute(inst);
        if (verbosity > 1) {
            debug_log("----------------\n");
            printOperandStack();
        }
        if (verbosity > 2) {
            printCallStack();
        }
        if (verbosity > 1)             
            debug_log("----------------\n");
    }
    collector.run(callstk, opstk, sp, &constPool);
}

ActivationRecord* VM::walkChain(int d) {
    if (d == GLOBAL_SCOPE) return globals;
    if (d == LOCAL_SCOPE) return callstk;
    auto x = callstk;
    while (x != nullptr && d > 0) {
        x = x->access;
        d--;
    }
    return x;
}

void VM::grow() {
    auto tmp = opstk;
    opstk = new StackItem[2*MAX_OP_STACK];
    for (int i = 0; i <= sp; i++) {
        opstk[i] = tmp[i];
    }
    delete [] tmp;
    MAX_OP_STACK *= 2;
}

StackItem& VM::top(int depth) {
    return opstk[sp-depth];
}

void VM::push(const StackItem& item) {
    if (sp+1 == MAX_OP_STACK)
        grow();
    opstk[++sp] = item;
}

StackItem VM::pop() {
    return opstk[sp--];
} 

StackItem VM::runtimeError(string errstr, StackItem retval) {
    display_err(errstr);
    stackTrace();
    return retval;
}


long VM::registerFile(unique_ptr<fstream> file) {
    long id = next_file_handle++;
    filehandles[id] = move(file);
    return id;
}

fstream* VM::getFile(long id) {
    auto it = filehandles.find(id);
    return it != filehandles.end() ? it->second.get():nullptr;
}

void VM::closeFile(long id) {
    filehandles.erase(id);
}

ActivationRecord* VM::mostRecentAR(int func_id) {
    auto x = callstk;
    while (x != nullptr) {
        if (x->cp_index == func_id) {
            break;
        }
        x = x->access;
    }
    return x == nullptr ? callstk:x;
}

void VM::closeOver(const Instruction& inst) {
    int func_id = inst.operand[0].asInt();
    auto funcobj = constPool.get(func_id);
    if (funcobj.type == OBJECT && funcobj.asObject()->type == CLOSURE) {
        auto clsxr = funcobj.asObject()->asClosure();
        auto env = mostRecentAR(func_id);
        for (auto it = env; it != nullptr && !it->escaped; it = it->access)
            it->escaped = true;
        push(alloc.alloc(new Closure(clsxr->func, env)));
        if (collector.ready()) {
            collector.run(callstk, opstk, sp, &constPool);
        }
    } else {
        error("Fatal error: Invalid environment.", false);
        running = false;
    }
}

void VM::openBlock(const Instruction& inst) {
    callstk = alloc.alloc(25, BLOCK_CPIDX, ip, callstk, callstk);
}

void VM::closeBlock() {
    if (callstk != nullptr && callstk->control != nullptr) {
        if (callstk->escaped) {
            callstk = callstk->control;
        } else {
            auto tmp = callstk;
            callstk = callstk->control;
            alloc.recycle(tmp);
        }
    }
    if (collector.ready()) {
        collector.run(callstk, opstk, sp, &constPool);
    }
    if (verbLev > 1) debug_log("Leaving scope.");
}

void VM::tailCall(const Instruction& inst) {
    int numArgs = inst.operand[1].asInt();
    int cpIdx = inst.operand[0].asInt();
    if (opstk[sp].type == OBJECT && opstk[sp].asObject()->type == CLOSURE) {
        Closure* close = pop().asObject()->closure;
        if (close != nullptr) {
            for (int i = numArgs; i > 0; i--) {
                callstk->locals[i] = pop();
            }
            callstk->locals[0] = close;
            ip = close->func.start_ip;
            return;
        }
    }
    error("Fatal error: attempted function application without a function. (" + to_string(cpIdx) + ")", false);
    running = false;
}

void VM::callProcedure(const Instruction& inst) {
    int numArgs = inst.operand[1].asInt();
    int cpIdx = inst.operand[0].asInt();
    if (opstk[sp].type == OBJECT && opstk[sp].asObject()->type == CLOSURE) {
        GCItem* close = pop().asObject(); 
        if (close->asClosure() != nullptr) {
            callstk = alloc.alloc(numArgs+15, cpIdx, ip, callstk, close->asClosure()->env);
            for (int i = numArgs; i > 0; i--) {
                callstk->locals[i] = pop();
            }
            callstk->locals[0] = close;
            ip = close->asClosure()->func.start_ip;
            return;
        }
    } else if (cpIdx > -1 || opstk[sp].type == OBJECT && opstk[sp].asObject()->type == BUILTIN) {
        StackItem item = cpIdx == -1 ? opstk[sp]:constPool.get(cpIdx);
        if (item.type == OBJECT && item.asObject()->type == BUILTIN) {
            pop();
            PrimFunc fn = item.asObject()->asBuiltin()->func;
            vector<StackItem> args;
            for (int i = numArgs; i > 0; i--) {
                args.push_back(pop());
            }
            push(fn(*this, args));
            return;
        }
    }
    error("Fatal error: attempted function application without a function. (" + to_string(cpIdx) + ")", false);
    running = false;
}

void VM::retProcedure() {
    ip = callstk->ret_addr;
    closeBlock();
}

void VM::builtIn(StackItem item, int numArgs) {
    if (item.type == OBJECT && item.asObject()->type == BUILTIN) {
        PrimFunc fn = item.asObject()->asBuiltin()->func;
        vector<StackItem> args;
        for (int i = numArgs; i >= 0; i--) {
            args.push_back(pop());
        }
        push(fn(*this, args));
        return;
    }
}

void VM::invokeMethod(const Instruction& inst) {
    int numArgs = inst.operand[1].asInt()-1;
    int idx = inst.operand[0].asInt();  
    if (numArgs < 0) numArgs = 0;
    if (top(numArgs).type == OBJECT && top(numArgs).asObject()->type == CLASS) {
        string fieldPart = *(constPool.get(idx).asObject()->strval);
        string objName = top(numArgs).asObject()->object->name;
        auto as_this = top(numArgs);
        auto item = constPool.fetchMethod(idx, objName);
        if (item.type == OBJECT && item.asObject()->type == CLOSURE) {
            Closure* close = item.asObject()->closure;
            callstk = alloc.alloc(numArgs, inst.operand[0].asInt(), ip, callstk, close->env);
            if (collector.ready()) {
                collector.run(callstk, opstk, sp, &constPool);
            }
            callstk->locals[0] = as_this;
            for (int i = numArgs; i > 0; i--) {
                callstk->locals[i] = pop();
            }
            pop();
            ip = close->func.start_ip;
        } else {
            error("Could'nt find a method named "+fieldPart, true);
        }
    } else if (top(numArgs).type == OBJECT && top(numArgs).asObject()->type == MODULE) {
        string fieldPart = *(constPool.get(idx).asObject()->strval);
        Module* m = top(numArgs).asObject()->asModule();
        StackItem item = m->methods[fieldPart];   
        builtIn(item, numArgs);
    } else if (top(numArgs).type == OBJECT && top(numArgs).asObject()->type == LIST) {
        string fieldPart = *(constPool.get(idx).asObject()->strval);
        if (fieldPart == "push") {
            pushList();
        } else if (fieldPart == "append") {
            appendList();
        } else if (fieldPart == "pop") {
            popList();
        } else if (fieldPart == "shift") {
            shiftList();
        } else if (fieldPart == "size") {
            collectionLength();
        } else if (fieldPart == "empty") {
            collectionEmpty();
        }
    } else if (top(numArgs).type == OBJECT && top(numArgs).asObject()->type == HASHMAP) {
        string fieldPart = *(constPool.get(idx).asObject()->strval);
        if (fieldPart == "size") {
            collectionLength();
            return;
        } else if (fieldPart == "empty") {
            collectionEmpty();
            return;
        }
        StackItem tmp = constPool.get(constPool.builtIns().at("Collections"));
        Module* m = tmp.asObject()->asModule();
        if (m->methods.find(fieldPart) != m->methods.end()) {
            StackItem item = m->methods[fieldPart];
            builtIn(item, numArgs);
            return;
        }
    } else if (top(numArgs).type == OBJECT && top(numArgs).asObject()->type == STRING) {
        string fieldPart = *(constPool.get(idx).asObject()->strval);
        if (fieldPart == "size") {
            collectionLength();
        } else if (fieldPart == "empty") {
            collectionEmpty();
        }
        StackItem tmp = constPool.get(constPool.builtIns().at("Strings"));
        Module* m = tmp.asObject()->asModule();
        if (m->methods.find(fieldPart) != m->methods.end()) {
            StackItem item = m->methods[fieldPart];
            builtIn(item, numArgs);
            return;
        }
    } else {
        error("Expected Object, but didnt get one.", true);
    }
    StackItem item = constPool.fetchBuiltIn(idx);
    builtIn(item, numArgs);
}

void VM::instantiate(const Instruction& inst) {
    ClassObject* master = constPool.get(inst.operand[0].asInt()).asObject()->object;
    ClassObject* clone = new ClassObject(master->name, master->scope);
    clone->instantiated = true;
    push(alloc.alloc(clone));
    if (collector.ready()) {
        collector.run(callstk, opstk, sp, &constPool);
    }
}

void VM::storeGlobal(const Instruction& inst) {
    StackItem val = pop();
    globals->locals[inst.operand[0].asInt()] =  val;
}

void VM::loadGlobal(const Instruction& inst) {
    if (verbLev > 1)
        debug_log(("Load " + globals->locals[inst.operand[0].asInt()].toString() + " from " + to_string(inst.operand[0].asInt())));
    push(globals->locals[inst.operand[0].asInt()]);
}

void VM::loadLocal(const Instruction& inst) {
    push(callstk->locals[inst.operand[0].asInt()]);
    if (verbLev > 1)
        debug_log("loaded local: " + opstk[sp].toString());
} 

StackItem& VM::getUpValue(int depth, int addr) {
    auto env = walkChain(depth);
    return env == nullptr ? nilSent:env->locals[addr];
}

void VM::loadUpval(const Instruction& inst) {
    push(getUpValue(inst.operand[1].asInt(), inst.operand[0].asInt()));
    if (verbLev > 1)
        debug_log("Loaded upval from " + inst.operand[1].toString() + " in scope " + inst.operand[0].toString());
} 

void VM::storeLocal(const Instruction& inst) {
    int addr = inst.operand[0].asInt();
    StackItem val = pop();
    callstk->locals[addr] = val;
    if (verbLev > 1)
        debug_log("Stored local at "+to_string(addr));
}

void VM::storeUpval(const Instruction& inst) {
    int addr = inst.operand[0].asInt();
    walkChain(inst.operand[1].asInt())->locals[addr] = pop();
    if (verbLev > 1)
        debug_log("Stored upval at " + to_string(addr) + " in scope " + inst.operand[0].toString());
}

void VM::ldfastUpval1(const Instruction& inst) {
    if (callstk->access != nullptr) {
        push(callstk->access->locals[inst.operand[0].asInt()]);
    } else {
        error("Invalid Environment", false);
    }
}
void VM::ldfastUpval2(const Instruction& inst) {
    if (callstk->access != nullptr && callstk->access->access != nullptr) {
        push(callstk->access->access->locals[inst.operand[0].asInt()]);
    } else {
        error("Invalid Environment", false);
    }
}
void VM::stfastUpval1(const Instruction& inst) {
    if (callstk->access != nullptr) {
        callstk->access->locals[inst.operand[0].asInt()] = pop();
    } else {
        error("Invalid Environment", false);
    }
}
void VM::stfastUpval2(const Instruction& inst) {
    if (callstk->access != nullptr && callstk->access->access != nullptr) {
        callstk->access->access->locals[inst.operand[0].asInt()] = pop();
    } else {
        error("Invalid Environment", false);
    }
}

void VM::makeList(const Instruction& inst) {
    push(alloc.alloc(new IndexedList()));
    if (collector.ready()) {
        collector.run(callstk, opstk, sp, &constPool);
    }
}

void VM::makeSet(const Instruction& inst) {
    push(alloc.alloc(new HashTable(4)));
}

void VM::insertSet(const Instruction& inst) {
    top(2).asObject()->asDict()->put(top(1), top(0));
    pop();
    pop();
}

void VM::loadIndexed(const Instruction& inst) {
    if (top(1).type == OBJECT) {
        switch (top(1).asObject()->type) {
            case LIST: {
                int idx = (int)pop().asDouble();
                if (idx > top(0).asObject()->asList()->size()) {
                    error("Index out of range: " + to_string(idx), false);
                    return;   
                }
                top() = (top().asObject()->asList()->at(idx)); 
            } break;
            case STRING: {
                char c = top(1).asObject()->strval->at(top(0).asDouble());
                string str;
                str.push_back(c);
                int idx = -1;
                if (constPool.checkStringPool(str)) {
                    idx = constPool.getStringIndex(str);
                } else {
                    idx = constPool.insert(alloc.alloc(new string(str)));
                }
                top(1) = (constPool.get(idx)); pop(); 
            } break;
            case  HASHMAP: {
                auto key = pop();
                auto dict = pop().asObject()->asDict();
                push(dict->get(key).getValue());
            } break;
        }
    }
}

void VM::storeIndexed(const Instruction& inst) {
    if (top(1).type == OBJECT && top(1).asObject()->type == LIST) {
        top(1).asObject()->asList()->at(top(0).asDouble()) = top(2); 
        pop();
        top(1) = top();
        pop();
    } else if (top(1).type == OBJECT && top(1).asObject()->type == HASHMAP) {
        top(1).asObject()->asDict()->put(top(0), top(2));
        pop();
        top(1) = top();
        pop();
    }
}

void VM::loadField(const Instruction& inst) {
    if (top(0).type == OBJECT && top(0).asObject()->type == CLASS) {
        int idx = inst.operand[0].asInt();    
        string fieldName = *(constPool.get(idx).asObject()->strval);
        auto object = pop().asObject()->object;
        int fidx = object->scope->find(fieldName).addr;
        push(object->fields[fidx]);
    } else if (top(0).type == OBJECT && top(0).asObject()->type == MODULE) {
        int idx = inst.operand[0].asInt();    
        string fieldName = *(constPool.get(idx).asObject()->strval);
        auto object = top(0).asObject()->asModule();
        if (object->methods.find(fieldName) == object->methods.end()) {
            display_err("Package '" + object->name + "' does not contain procedure '" + fieldName);
        } else {
            cout<<object->methods[fieldName].toString()<<endl;
            push(object->methods[fieldName]);
        }
    }
}

void VM::storeField(const Instruction& inst) {
    if (top(0).type == OBJECT && top(0).asObject()->type == CLASS) {
        int idx = inst.operand[0].asInt();    
        string fieldName = *(constPool.get(idx).asObject()->strval);
        int fidx = top(0).asObject()->asClass()->scope->find(fieldName).addr;
        top(0).asObject()->asClass()->fields[fidx] = top(1);
        top(1) = top(0);
        pop();
    }
}
void VM::loadConst(const Instruction& inst) {
    if (inst.operand[0].type == INTEGER) {
        push((constPool.get(inst.operand[0].asInt())));
    } else {
        push((inst.operand[0]));
    }
}

void VM::loadAddress(const Instruction& inst) {
    push((inst.operand[0])); 
}

void VM::randNumber(const Instruction& inst) {
    push(fmod(rand(), inst.operand[0].asDouble())); 
}

void VM::branchOnFalse(const Instruction& inst) {
    bool tmp = pop().asBool();
    if (tmp == false) {
        ip = inst.operand[0].asInt();
    }
}

void VM::uncondBranch(const Instruction& inst) {
    ip = inst.operand[0].asInt();
}

void VM::appendList() {
    if (top(1).type == OBJECT && top(1).asObject()->type == LIST)
        top(1).asObject()->asList()->push_back(top(0));
    pop();
}

void VM::pushList() {
    if (top(1).type == OBJECT && top(1).asObject()->type == LIST)
        top(1).asObject()->asList()->push_front(top(0));
    sp-=2;
}
void VM::popList() {
    if (top().type == OBJECT && top().asObject()->type == LIST) {
        StackItem t = top().asObject()->asList()->front();
        top().asObject()->asList()->pop_front();
        pop();
        push(t);
    }
}
void VM::shiftList() {
    if (top().type == OBJECT && top().asObject()->type == LIST) {
        StackItem t = top().asObject()->asList()->back();
        top().asObject()->asList()->pop_back();
        pop();
        push(t);
    }
}
void VM::collectionEmpty() {
    if (top().type == OBJECT && top().asObject()->type == LIST)
        top() = ((bool)top().asObject()->asList()->empty());
    if (top().type == OBJECT && top().asObject()->type == STRING)
        top() = ((bool)top().asObject()->strval->empty());
    if (top().type == OBJECT && top().asObject()->type == HASHMAP)
        top() = ((bool)top().asObject()->asDict()->empty());
}

void VM::collectionLength() {
    if (top().type == OBJECT && top().asObject()->type == LIST)
        top() = ((double)top().asObject()->asList()->size());
    if (top().type == OBJECT && top().asObject()->type == STRING)
        top() = ((double)top().asObject()->strval->size());
    if (top().type == OBJECT && top().asObject()->type == HASHMAP)
        top() = ((double)top().asObject()->asDict()->size());
}

void VM::makeRange() {
    double hi = pop().asDouble();
    double lo = pop().asDouble();
    if (top(0).type != OBJECT && (top(0).asObject()->type != LIST)) {
        error("Error: ranges require a list context.", false);
        return;
    }
    if (lo < hi) {
        for (int i = lo; i <= hi; i++) {
            top(0).asObject()->asList()->push_back((double)i);
        }
    } else {
        for (int i = lo; i >= hi; i--) {
            top(0).asObject()->asList()->push_back((double)i);
        }
    }
}
void VM::duplicateTop() {
    push(top());
}
void VM::haltvm() {
    running = false;
}
void VM::printTopOfStack() {
    cout<<pop().toString()<<std::flush;
}
void VM::unaryOperation(const Instruction& inst) {
    switch (inst.operand[0].asInt()) {
        case VM_NEG: { 
            switch (top().type) {
                case INTEGER: top().setInt(-top().asInt()); break;
                case NUMBER:  top().setDouble(-top().asDouble()); break;
                case BOOLEAN: top().setBool(!top().asBool()); break;
            }
        } break;
    }
}
void VM::binaryOperation(const Instruction& inst) {
    if (inst.operand[0].asInt() > 6) {
        relationOperation(inst);
    } else {
        arithmeticOperation(inst);
    }
}
void VM::relationOperation(const Instruction& inst) {
    switch (inst.operand[0].asInt()) {
        case VM_LT:   {
            top(1).setBool(top(1).lessThan(top(0)));
        } break;
        case VM_GT:   {
            top(1).setBool(top(0).lessThan(top(1)));
        } break;
        case VM_LTE: {
            top(1).setBool((top(1).lessThan(top(0)) || (top(0).equals(top(1)))));
        } break;
        case VM_GTE: {
            top(1).setBool((top(0).lessThan(top(1)) || (top(0).equals(top(1)))));
        } break;
        case VM_EQU:  {
            top(1).setBool(top(0).equals(top(1))); break;
        } break;
        case VM_NEQ: {
            top(1).setBool(!(top(0).equals(top(1)))); break;
        } break;
        case VM_LOGIC_AND: {
            top(1).setBool(top(1).asBool() && top(0).asBool());
        } break;
        case VM_LOGIC_OR: {
            top(1).setBool(top(1).asBool() || top(0).asBool());
        } break;
        case VM_REGEX: {
            top(1).objval = alloc.alloc(pm.matchString(top(1).toString(), top(0).toString()));
        } break;
    }
    top(1).type = inst.operand[0].asInt() == VM_REGEX ? OBJECT:BOOLEAN;
    sp--;
}
void VM::arithmeticOperation(const Instruction& inst) {
    switch (inst.operand[0].asInt()) {
        case VM_ADD:  {
            if ((top(1).type == OBJECT && top(1).asObject()->type == STRING) || (top(0).type == OBJECT && top(0).asObject()->type == STRING)) {
                string result = top(1).toString()+top(0).toString();
                int idx = constPool.insert(alloc.alloc(result));
                pop(); pop();
                push(constPool.get(idx));
            } else {
                top(1).add(top()); pop();
            }
        } break;
        case VM_SUB:  {
            top(1).sub(top()); pop();
        } break;
        case VM_MUL:  {
            top(1).mul(top()); pop();
        } break;
        case VM_DIV:  {
            top(1).div(top()); pop();
        } break;
        case VM_MOD:  {
            top(1).mod(top()); pop();
        } break;
        default:
            break;
    }
}

void VM::increment(const Instruction& inst) {
    if (inst.op == incr && top(0).type == NUMBER) top(0).numval += 1;
    else {
        int addr = inst.operand[0].asInt();
        switch (inst.op) {
            case incglobal: globals->locals[addr].numval += 1; break;
            case inclocal: callstk->locals[addr].numval += 1; break;
            case incupval: walkChain(inst.operand[1].asInt())->locals[addr].numval += 1; break;
            default:
                break;
        }
    }
}

void VM::decrement(const Instruction& inst) {
    if (inst.op == decr && top(0).type == NUMBER) top(0).numval -= 1;
    else {
        int addr = inst.operand[0].asInt();
        switch (inst.op) {
            case decglobal: globals->locals[addr].numval -= 1; break;
            case declocal: callstk->locals[addr].numval -= 1; break;
            case incupval: walkChain(inst.operand[1].asInt())->locals[addr].numval -= 1; break;
            default:
                break;
        }
    }
}

void VM::floorvalue() {
    if (top(0).type == NUMBER) top(0).numval = floor(top(0).asDouble());
}

void VM::sqrtvalue() {
    if (top(0).type == NUMBER) top(0).numval = sqrtf(top(0).asDouble());
}

void VM::execute(const Instruction& inst) {
    switch (inst.op) {
        case hmap_fast_insert: { insertSet(inst); } break;
        case list_append: { appendList(); } break;
        case list_push:   { pushList(); } break;
        case list_pop:  { popList(); } break;
        case list_len:  { collectionLength(); } break;
        case tcall:     { tailCall(inst); } break;
        case call:      { callProcedure(inst); } break;
        case retval:
        case retfun:    { retProcedure(); } break;
        case entblk:    { openBlock(inst); } break;
        case retblk:    { closeBlock(); } break;
        case jump:      { uncondBranch(inst); } break;
        case brf:       { branchOnFalse(inst); } break;
        case binop:     { binaryOperation(inst); } break;
        case unop:      { unaryOperation(inst); } break;
        case print:     { printTopOfStack(); } break;
        case newline:   { cout<<endl; } break;
        case halt:      { haltvm(); } break;
        case stglobal:  { storeGlobal(inst); } break;
        case stupval:   { storeUpval(inst); } break;
        case stupval1:  { stfastUpval1(inst); } break;
        case stupval2:  { stfastUpval2(inst); } break;
        case stlocal:   { storeLocal(inst); } break;
        case stidx:     { storeIndexed(inst); } break;
        case stfield:   { storeField(inst); } break;
        case ldconst:   { loadConst(inst); } break;
        case ldglobal:  { loadGlobal(inst); } break;
        case ldupval:   { loadUpval(inst); } break;
        case ldupval1:  { ldfastUpval1(inst); } break;
        case ldupval2:  { ldfastUpval2(inst); } break;
        case ldlocal:   { loadLocal(inst); } break;
        case ldfield:   { loadField(inst); } break;
        case ldidx:     { loadIndexed(inst); } break;
        case ldaddr:    { loadAddress(inst); } break;
        case mkclosure: { closeOver(inst); } break;
        case mkstruct:  { instantiate(inst); } break;
        case mkhmap:    { makeSet(inst); } break;
        case mklist:    { makeList(inst); } break;
        case mkrange:   { makeRange(); } break;
        case ldrand:    { randNumber(inst); } break;
        case dup:       { duplicateTop(); } break;
        case popstack:  { pop(); } break; 
        case inclocal:
        case incglobal:
        case incupval:
        case incr:      { increment(inst); } break;
        case declocal:
        case decglobal:
        case decupval:
        case decr:      { decrement(inst); } break;
        case floorval:  { floorvalue(); } break;
        case sqrtval:   { sqrtvalue(); } break;
        case nop: { ip++; } break;
        case invoke_method:   { invokeMethod(inst); } break;
        default:
            break;
    }
}
const Instruction& VM::fetch() {
    return ip < codePage.size() && ip > -1 ? codePage[ip++]:haltSent;
}
void VM::printInstruction(const Instruction& inst) {
    string instrstr = " [0x0"+to_string(inst.op)+"("+instrStr[inst.op]+") ";
    instrstr += (inst.operand[0].type == NIL ? " - ":(inst.operand[0].toString()+ " "));
    instrstr += (inst.operand[1].type == NIL ? " - ":inst.operand[1].toString()) + "]\n";
    debug_log(instrstr);
}
void VM::printOperandStack() {
    debug_log("Operands:  ");
    for (int i = 0; i <= sp; i++) {
        debug_log(to_string(i)+": ["+opstk[i].toString()+"] ");
    }
    debug_log("\n");
}
void VM::printCallStack() {
    debug_log("Callstack: \n");
    auto x = callstk;
    int i = 0;
    while (x != nullptr) {
        debug_log("\t   "+to_string(i++)+": [ ");
        for (int j = 1; j <= 5; j++) {
            cout<<(j)<<": "<<"{"<<x->locals[j].toString()<<"}, ";
        }
        debug_log("]\n");
        x = x->control;
    }            
    
}

void VM::stackTrace() {
    for (auto x = callstk; x; x = x->control) {
        auto t = constPool.get(x->cp_index);
        if (x->control) {
            debug_log("Came from line " + to_string(codePage[x->ret_addr].cpos+1) + ": [" + t.toString() + "] ");
            printInstruction(codePage[x->ret_addr]);
        }
    }
}

void VM::error(string errstr, bool canContinue) {
    running = canContinue;
    display_err(errstr);
    stackTrace();
}