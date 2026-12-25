#include "bcgen.hpp"
#include "../vm/alloc.hpp"

int runtimeDepth(int currDepth, int itemDepth) {
    if (itemDepth == -1)
        return -1;
    if (currDepth - itemDepth < -1) {
        display_err("Hmmm. might have a scoping issue, "+to_string(currDepth - itemDepth)+", trying: "+ to_string(abs((currDepth - itemDepth))));
        return -1;
    }
    return (currDepth - itemDepth);
}

void ByteCodeGenerator::emitLoadAddress(SymbolTableEntry& item, astnode* n) {
    emit(Instruction(ldaddr, item.addr), n->token.line());
    if (noisey) debug_log("LDADDR: " + n->token.getString() + ", scopelevel="+to_string(n->token.scopeLevel()) + ", depth=" + to_string((symTable.depth() - item.depth)) + " (raw): " + to_string(item.depth) + "\n");
}

void ByteCodeGenerator::emitLoad(astnode* n, bool needLvalue) {
    if (noisey) debug_log("Compiling ID expression: ");
    SymbolTableEntry item = symTable.findReady(n->token.getString());
    int depth = runtimeDepth(symTable.depth(), item.depth);
    if (!needLvalue) {
        if (depth == GLOBAL_SCOPE) {
            emit(Instruction(ldglobal, item.addr), n->token.line());
            if (noisey) debug_log("LDGLOBAL: " + n->token.getString() + ", scopelevel="+to_string(n->token.scopeLevel()) + ", depth=" + to_string((symTable.depth() - item.depth)) + " (raw): " + to_string(item.depth) + "\n");
        } else if (depth == 0) {
            emit(Instruction(ldlocal, item.addr), n->token.line());
            if (noisey) debug_log("LDLOCAL: " + n->token.getString() + ", scopelevel="+to_string(n->token.scopeLevel()) + ", depth=" + to_string((symTable.depth() - item.depth)) + " (raw): " + to_string(item.depth) + "\n");
        } else {
            switch (depth) {
                case 1: emit(Instruction(ldupval1, item.addr, depth), n->token.line()); break;
                case 2: emit(Instruction(ldupval2, item.addr, depth), n->token.line()); break;
                default:
                    emit(Instruction(ldupval, item.addr, depth), n->token.line()); //break;
            }
            if (noisey) debug_log("LDUPVAL: " + n->token.getString() + ", scopelevel="+to_string(n->token.scopeLevel()) + ", depth=" + to_string((symTable.depth() - item.depth)) + " (raw): " + to_string(item.depth) + "\n");
        }
    }
}

void ByteCodeGenerator::emitStore(astnode* n) {
    SymbolTableEntry item = symTable.findReady(n->left->token.getString());
    int depth = runtimeDepth(symTable.depth(), item.depth);
    if (depth == GLOBAL_SCOPE) {
        emit(Instruction(stglobal, item.addr), n->token.line());
        if (noisey) debug_log("STGLOBAL: " + n->left->token.getString() + ", scopelevel= " + to_string(n->left->token.scopeLevel()) + " depth= " + to_string(item.depth) + "\n");
    } else if (depth == 0) {
        emit(Instruction(stlocal, item.addr), n->token.line());
        if (noisey) debug_log("STLOCAL: " + n->left->token.getString() + ", scopelevel= " + to_string(n->left->token.scopeLevel()) + " depth= " + to_string(item.depth) + "\n");
    } else {
        switch (depth) {
            case 1: emit(Instruction(stupval1, item.addr, depth), n->token.line()); break;
            case 2: emit(Instruction(stupval2, item.addr, depth), n->token.line()); break;
            default:
                emit(Instruction(stupval, item.addr, depth), n->token.line()); //break;
        }
        if (noisey) debug_log("STUPVAL: " + n->left->token.getString() + ", scopelevel= " + to_string(n->left->token.scopeLevel()) + " depth= " + to_string(item.depth) + "\n");
    }

}

void ByteCodeGenerator::emitListAccess(astnode* n, bool isLvalue) {
    genExpression(n->left, false);
    genExpression(n->right, false);
    emit(Instruction(isLvalue ? stidx:ldidx), n->token.line());
}


void ByteCodeGenerator::emitMethodCall(astnode* n) {
    int fieldname = symTable.getConstPool()->insert(alloc.alloc(n->right->left->token.getString()));
    if (n->right->right != nullptr) {
        genCode(n->right->right, false);
    }
    int numArgs = 1;
    for (auto x = n->right->right; x != nullptr; x = x->next) numArgs++;
    emit(Instruction(invoke_method, fieldname, numArgs), n->token.line());
}

void ByteCodeGenerator::emitListMethod(astnode* n) {
    auto listname_node = n->right->left;
    auto operation = n->right->right;
    if (operation == nullptr)
        return;
    int listname = symTable.getConstPool()->insert(alloc.alloc(listname_node->token.getString()));
    emit(Instruction(ldfield, listname), n->token.line());
    if (operation->token.getString() == "append") {
            genExpression(operation->left, false);
            emit(Instruction(list_append), n->token.line());
    } else if (operation->token.getString() == "push") {
            genExpression(operation->left, false);
            emit(Instruction(list_push), n->token.line());
    } else if (operation->token.getString() == "pop") {
            emit(Instruction(list_pop), n->token.line());
    } else if (operation->token.getString() == "size") {
            emit(Instruction(list_len), n->token.line());  
    } else if (operation->token.getString() == "empty") {
            emit(Instruction(list_len), n->token.line());  
            emit(Instruction(ldconst, symTable.getConstPool()->insert(0.0)), n->token.line());
            emit(Instruction(binop, VM_EQU), n->token.line());
    }
}

void ByteCodeGenerator::emitFieldAccess(astnode* n, bool isLvalue) {
    if (noisey) {
        debug_log("Emitting Field access on " + n->left->token.getString() + ".");
        if (n->right->expr == FUNC_EXPR) {
            debug_log(n->right->left->token.getString() + "\n");
        } else {
            debug_log(n->right->token.getString() + "\n");
        }
    }
    if (n->left->expr == CONST_EXPR) {
        emitConstant(n->left);
    } else if (n->left->expr == ID_EXPR) {
        emitLoad(n->left, false);
    } else {
        genExpression(n->left, false);
    }
    if (n->right->expr == ID_EXPR) {   
        int fieldname = symTable.getConstPool()->insert(alloc.alloc(n->right->token.getString()));
        emit(Instruction(isLvalue ? stfield:ldfield, fieldname), n->token.line());
    } else if (n->right->expr == FUNC_EXPR) {
        emitMethodCall(n);
    } else if (n->right->expr == LIST_EXPR) {
        emitListMethod(n);
    } else if (n->right->expr == FIELD_EXPR) {
        auto t = n->right;
        while (t->expr == FIELD_EXPR) {
            int fieldname = symTable.getConstPool()->insert(alloc.alloc(t->left->token.getString()));
            emit(Instruction(ldfield, fieldname), n->token.line());
            if (t->right->expr == FIELD_EXPR) {
                t = t->right;
            } else {
                if (t->right->expr == ID_EXPR) {
                    fieldname = symTable.getConstPool()->insert(alloc.alloc(t->right->token.getString()));
                    emit(Instruction(isLvalue ? stfield:ldfield, fieldname), n->token.line());
                    t = t->left;
                } else if (t->right->expr == FUNC_EXPR) {
                    emitMethodCall(t);
                    break;
                }
            }
        }
    }
}

void ByteCodeGenerator::emitStoreFuncInEnvironment(astnode* n, bool isLambda) {
    string name = n->token.getString();
    SymbolTableEntry fn_info = symTable.lookup(name);
    bool inClass = symTable.currentScopeIsClass();
    emit(Instruction(mkclosure, fn_info.constPoolIndex, fn_info.depth), n->token.line());
    if (inClass) {
        emit(Instruction(ldaddr, fn_info.addr), n->token.line());
        emit(Instruction(stfield, fn_info.addr), n->token.line());
    } else {
        if (isLambda) return;
        int depth = runtimeDepth(symTable.depth(), fn_info.depth);
        if (fn_info.depth == GLOBAL_SCOPE) {
            emit(Instruction(ldaddr, fn_info.addr), n->token.line());
            emit(Instruction(stglobal, fn_info.addr), n->token.line());
        } else {
            emit(Instruction(ldaddr, fn_info.addr), n->token.line());
            emit(Instruction(stlocal, fn_info.addr), n->token.line());
        }
    }
}