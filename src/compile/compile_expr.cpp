#include "bcgen.hpp"
#include "../vm/alloc.hpp"
void ByteCodeGenerator::emitBinaryOperator(astnode* n) {
    if (n->token.getSymbol() == TK_ASSIGN) {
        genCode(n->right, false);
        if (n->left->token.getSymbol() == TK_LB) {
            emitListAccess(n->left, true);
        } else if (n->left->token.getSymbol() == TK_PERIOD) {
            emitFieldAccess(n->left, true);
        } else {
            emitLoad(n->left, true);
            if (noisey) debug_log("Step three: emit appropriate store instructioin\n");
            emitStore(n);
        }
    } else if (n->token.getSymbol() == TK_ASSIGN_SUM || n->token.getSymbol() == TK_ASSIGN_DIFF) {
        genCode(n->left, false);
        genCode(n->right, false);
        emit(Instruction(binop, n->token.getSymbol() == TK_ASSIGN_DIFF ? VM_SUB:VM_ADD), n->token.line());
        genCode(n->left, true);
        emitStore(n);
    } else {
        if (noisey) debug_log("Compiling BinOp: "+n->token.getString()+"\n");
        genCode(n->left,  false);
        genCode(n->right, false);
        switch (n->token.getSymbol()) {
            case TK_ADD:  emit(Instruction(binop, VM_ADD), n->token.line()); break;
            case TK_SUB:  emit(Instruction(binop, VM_SUB), n->token.line()); break;
            case TK_MUL:  emit(Instruction(binop, VM_MUL), n->token.line()); break;
            case TK_DIV:  emit(Instruction(binop, VM_DIV), n->token.line()); break;
            case TK_MOD:  emit(Instruction(binop, VM_MOD), n->token.line()); break;
            case TK_LT:   emit(Instruction(binop, VM_LT), n->token.line()); break;
            case TK_GT:   emit(Instruction(binop, VM_GT), n->token.line()); break;
            case TK_LTE:  emit(Instruction(binop, VM_LTE), n->token.line()); break;
            case TK_GTE:  emit(Instruction(binop, VM_GTE), n->token.line()); break;
            case TK_EQU:  emit(Instruction(binop, VM_EQU), n->token.line()); break;
            case TK_NEQ:  emit(Instruction(binop, VM_NEQ), n->token.line()); break;
            case TK_LOGIC_AND:  emit(Instruction(binop, VM_LOGIC_AND), n->token.line()); break;
            case TK_LOGIC_OR:   emit(Instruction(binop, VM_LOGIC_OR), n->token.line()); break;
            case TK_MATCHRE:    emit(Instruction(binop, VM_REGEX), n->token.line()); break;
        }
    }
}
void ByteCodeGenerator::emitUnaryOperator(astnode* n) {
    switch (n->token.getSymbol()) {
        case TK_INCREMENT: { 
            genCode(n->left, false);
            emit(Instruction(incr), n->token.line()); 
            genCode(n->left, true);
            emitStore(n);
        } break;
        case TK_DECREMENT: { 
            genCode(n->left, false);
            emit(Instruction(decr), n->token.line()); 
            genCode(n->left, true);
            emitStore(n);
        } break;
        default:
            genCode(n->left, false);
            emit(Instruction(unop, VM_NEG), n->token.line());
    }
}

void ByteCodeGenerator::emitTernaryExpr(astnode* n) {
    astnode* lrc = n->right;
    genCode(n->left, false);
    int L1 = skipEmit(0);
    skipEmit(1);
    genCode(lrc->left, false);
    int L2 = skipEmit(0);
    skipEmit(1);
    genCode(lrc->right, false);
    int L3 = skipEmit(0);
    skipTo(L1);
    emit(Instruction(brf, L2+1), n->token.line());
    skipTo(L2);
    emit(Instruction(jump, L3), n->token.line());
    restore();
}

void ByteCodeGenerator::emitBuiltInExpr(astnode* n) {
    switch (n->token.getSymbol()) {
        case TK_FLOOR: {
            genCode(n->left, false);
            emit(Instruction(floorval), n->token.line());
        } break;
        case TK_SQRT: {
            genCode(n->left, false);
            emit(Instruction(sqrtval), n->token.line());
        } break;
    }
}

void ByteCodeGenerator::emitRangeExpr(astnode* n) {
    genExpression(n->left, false);
    genExpression(n->right, false);
    emit(Instruction(mkrange), n->token.line());
}

void ByteCodeGenerator::emitConstant(astnode* n) {
    if (noisey) debug_log("Compiling Constant: "+n->token.getString()+"\n");
    switch (n->token.getSymbol()) {
        case TK_NUM:    {
            int idx = symTable.getConstPool()->insert(StackItem(stod(n->token.getString())));
            emit(Instruction(ldconst, StackItem(stod(n->token.getString()))), n->token.line());  
        } break;
        case TK_STRING: {
            int idx = symTable.getConstPool()->insert(StackItem(alloc.alloc(n->token.getString())));
            emit(Instruction(ldconst, idx), n->token.line());  
        } break;
        case TK_RANDOM: {
            double val = n->left == nullptr ? RAND_MAX:stod(n->left->token.getString());
            emit(Instruction(ldrand, val), n->token.line());  
        } break;
        case TK_TRUE:   emit(Instruction(ldconst, true), n->token.line()); break;
        case TK_FALSE:  emit(Instruction(ldconst, false), n->token.line()); break;
        case TK_NIL:    emit(Instruction(ldconst), n->token.line());
        default: break;
    } 
}

void ByteCodeGenerator::emitListOperation(astnode* listExpr) {
    auto listname = listExpr->left;
    auto operation = listExpr->right;
    if (operation == nullptr)
        return;
    if (operation->token.getString() == "append") {
            genExpression(listname, false);
            genExpression(operation->left, false);
            emit(Instruction(list_append), operation->token.line());
    } else if (operation->token.getString() == "push") {
            genExpression(listname, false);
            genExpression(operation->left, false);
            emit(Instruction(list_push), operation->token.line());
    } else if (operation->token.getString() == "pop") {
            genExpression(listname, false);
            emit(Instruction(list_pop), operation->token.line());
    } else if (operation->token.getString() == "size") {
            genExpression(listname, false);
            emit(Instruction(list_len), operation->token.line());  
    } else if (operation->token.getString() == "empty") {
            genExpression(listname, false);
            emit(Instruction(list_len), operation->token.line());  
            emit(Instruction(ldconst, symTable.getConstPool()->insert(0.0)), operation->token.line());
            emit(Instruction(binop, VM_EQU), operation->token.line());
    }
}

void ByteCodeGenerator::emitComprehension(astnode* n) {
    bool is_filtered = n->right && n->right->next;
    int IDX = symTable.lookup("scitr").addr; //Index into list    
    int SEQ = symTable.lookup("scclti").addr; // list to iterate over
    int RET = symTable.lookup("sctrl").addr; //result list
    //Create & store result list
    emit(Instruction(mklist), n->token.line());
    //emit(Instruction(ldaddr, RET));
    emit(Instruction(stlocal, RET), n->token.line());
    //generate code for the input list expression
    genExpression(n->left, false);
    // set up Iterator object:
    // -store the list-to-iterate at SEQ
    // -set IDX to 0
    //emit(Instruction(ldaddr, SEQ));
    emit(Instruction(stlocal, SEQ), n->token.line());
    emit(Instruction(ldconst, StackItem(0.0)), n->token.line());
    emit(Instruction(stlocal,IDX), n->token.line());

    // loop test expr: index < list.length (IDX < length(SEQ))
    int P1 = skipEmit(0); //jump target
    emit(Instruction(ldlocal, IDX), n->token.line()); //current index into list
    emit(Instruction(ldlocal, SEQ), n->token.line()); //current list to iterate
    emit(Instruction(list_len), n->token.line());      // obtain its length
    emit(Instruction(binop, VM_LT), n->token.line());  //more to go?
    //Because we dont yet know the address for the fail branch, 
    //we reserve a space to back patch it into (L1)
    int L1 = skipEmit(0); 
    skipEmit(1);
    //start of loop body, at the beginning of each iteration
    //we push the value at the current index of the list being iterated on to the stack
    //to be used as input to lambda which is called, storing the result at current idx
    emit(Instruction(ldlocal, RET), n->token.line()); //result list
    emit(Instruction(ldlocal, SEQ), n->token.line()); //current list were iterating
    emit(Instruction(ldlocal, IDX), n->token.line());  // index of current position
    emit(Instruction(ldidx), n->token.line());         // get data at that index
    //We have regular application and filtered application.
    //filtered application appends result to new list _iff input value matches a predicate_
    if (is_filtered) {
        genCode(n->right->next, false); //get predicate expression
        emit(Instruction(call, -1, 1), n->token.line()); //execute it
        int IL1 = skipEmit(0); //will backpatch branch on false once we know jump point.
        skipEmit(1);
        emit(Instruction(ldlocal, SEQ), n->token.line()); //current list were iterating
        emit(Instruction(ldlocal, IDX), n->token.line());  // index of current position
        emit(Instruction(ldidx), n->token.line());         // get data at that index
        genExpression(n->right, false);  //get 'as' lambda
        emit(Instruction(call, -1, 1), n->token.line()); // execute it
        emit(Instruction(list_append), n->token.line()); // save result
        int L2 = skipEmit(0);//jump to here if result of predicate is false.
        emit(Instruction(popstack), n->token.line());
        skipTo(IL1);
        emit(Instruction(brf, L2), n->token.line()); //backpatch branch on false to L2 to the space reserved at L1.
        restore();
    } else {
        genExpression(n->right, false);
        emit(Instruction(call, -1, 1), n->token.line());
        emit(Instruction(list_append), n->token.line()); //result list
        emit(Instruction(popstack), n->token.line());
    }
    //get us ready for next run through
    emit(Instruction(ldlocal, IDX), n->token.line()); //get value of current index
    emit(Instruction(incr), n->token.line());        //increment it by 1
    emit(Instruction(stlocal, IDX), n->token.line());
    emit(Instruction(jump, P1), n->token.line());  //jump back up to test expression
    int L2 = skipEmit(0); //target for loop escape.
    //now that we know where the loop body ends (L2),
    //we backpatch the test-expression failure branch
    skipTo(L1);                 //at end of test if expression
    emit(Instruction(brf, L2), n->token.line()); // if result is false, jump to L2
    restore();
    emit(Instruction(ldlocal, RET), n->token.line());
}

void ByteCodeGenerator::markVariablesAsReadyToUse(astnode* n) {
    if (n != nullptr) {
        if (n->kind == EXPRNODE && n->expr == ID_EXPR) {
            symTable.makeReady(n->token.getString());
        } else {
            markVariablesAsReadyToUse(n->left);
            markVariablesAsReadyToUse(n->right);
        }
    }
}

void ByteCodeGenerator::emitLambda(astnode* n) {
    int numArgs = 0;
    for (astnode* x = n; x != nullptr; x = x->next)
        numArgs++;
    int L1 = skipEmit(0);
    skipEmit(1);
    string name = n->token.getString();
    emit(Instruction(defun, 0, numArgs, 0), n->token.line());
    symTable.openFunctionScope(name, L1+1);
    for (auto tmp = n->left; tmp != nullptr; tmp = tmp->next) {
        markVariablesAsReadyToUse(tmp);
    }
    genCode(n->right, false);
    int cp = skipEmit(0);
    if (code[cp-1].op != retfun) {
        emit(Instruction(retfun), n->token.line());
    }
    int cpos = skipEmit(0);
    symTable.closeScope();
    skipTo(L1);
    emit(Instruction(jump, cpos), n->token.line());
    restore();
    emitStoreFuncInEnvironment(n, true);
}

void ByteCodeGenerator::emitBlessExpr(astnode* n) {
    string name = n->left->token.getString();
    int cpIdx = symTable.lookupClass(name) == nullptr ? -1:symTable.lookupClass(name)->cpIdx;
    if (cpIdx == -1) {
        return;
    }
    ClassObject* klass = symTable.lookupClass(name);

    auto it = klass->scope->iter();
    for (auto x = n->right; x != nullptr && !it.done(); x = x->next) {
        genExpression(x, false);
        it.next();
    }

    emit(Instruction(mkstruct, cpIdx, klass->scope->size()), n->token.line());

    it = klass->scope->iter();
    vector<int> idxs(klass->scope->size()+1, -1);
    for (auto x = n->right; x != nullptr && !it.done(); ) {
        if (it.get().constPoolIndex == -1)
            it.get().constPoolIndex = symTable.getConstPool()->insert(alloc.alloc(it.get().name));
        if (it.get().name == "this") {
            it.next();
        } else {
            idxs[it.get().addr] = it.get().constPoolIndex;
            it.next();
            x = x->next;
        }
    }
    while (!idxs.empty()) {
        if (idxs.back() != -1)
            emit(Instruction(stfield, idxs.back()), n->token.line());
        idxs.pop_back();
    }
    /*
        todo: replace implicit constructor expressions
        with explicit constructor methods for better state
        management. will get rid of ugly things like 'let stack := new Stack([])'
    */
}

void ByteCodeGenerator::emitFunctionCall(astnode* n) {
    if (noisey) debug_log("Compiling Function Call.");
    if (n->left->expr == FIELD_EXPR) {
        astnode* receiver = n->left->left;
        astnode* method   = n->left->right;
        std::string methodName = method->token.getString();

        // Push receiver onto stack first (matches your old emitFieldAccess order!)
        genExpression(receiver, false);
        int fieldname = symTable.getConstPool()->insert(alloc.alloc(methodName));
        if (n->right != nullptr) {
            genCode(n->right, false);
        }
        int numArgs = 1; // +1 for receiver already on stack
        for (auto x = n->right; x != nullptr; x = x->next) numArgs++;
        emit(Instruction(invoke_method, fieldname, numArgs), n->token.line());
        return;
    }
    SymbolTableEntry fn_info = symTable.findReady(n->left->token.getString());
    int argsCount = 0;
    for (auto x = n->right; x != nullptr; x = x->next)
        argsCount++;
    genCode(n->right, false);
    genExpression(n->left, false);
    emit(Instruction(call, fn_info.constPoolIndex, argsCount, n->left->token.scopeLevel()), n->token.line());
}

void ByteCodeGenerator::emitListConstructor(astnode* n) {
    emit(Instruction(mklist), n->token.line());
    if (n->left != nullptr) {
        if (n->left->expr == SETCOMP_EXPR) {
            genExpression(n->left, false);
        } else {
            for (astnode* it = n->left; it != nullptr; it = it->next) {
                genExpression(it, false);
                if (it->expr != RANGE_EXPR)
                    emit(Instruction(list_append), it->token.line());
            }
        }
    }
}

void ByteCodeGenerator::emitHashTableConstructor(astnode* n) {
    emit(Instruction(mkhmap), n->token.line());
    if (n->left != nullptr) {
        for (astnode* it = n->left; it != nullptr; it = it->next) {
            genExpression(it, false);
            emit(Instruction(hmap_fast_insert), it->token.line());
        }
    }
}