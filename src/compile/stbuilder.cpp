#include "stbuilder.hpp"

string STBuilder::nameBlock() {
    static int bnum = 0;
    return "Block" + to_string(bnum++);
}
string STBuilder::nameLambda() {
    static int n = 0;
    return "lambdafunc" + to_string(n++);
}
astnode* STBuilder::renameFunction(astnode* t) {
    string scopename, funcname;
    if (t->token.getString() == "lambda") {
        funcname = nameLambda();
    } else {
        funcname = t->token.getString();
    } 
    if (symTable->currentScopeIsClass()) {
        scopename = symTable->scopeName();
        funcname = scopename+"_"+funcname;
    }
    t->token.setString(funcname);
    return t;
}
bool STBuilder::existsAsMethod(string name) {
    return (symTable->currentScopeIsClass() && symTable->existsInScope(symTable->scopeName()+"_" + name));
}
bool STBuilder::shouldInsert(string name) {
    return !symTable->existsInScope(name) && !existsAsMethod(name);
}
void STBuilder::buildStatementST(astnode* t) {
    if (t == nullptr)
        return;
    switch (t->stmt) {
        case DEF_CLASS_STMT: {
            symTable->openObjectScope(t->left->token.getString());
            buildSymbolTable(t->left);
            buildSymbolTable(t->right);
            symTable->closeScope();
        } break;
        case BLOCK_STMT: {
            t->token.setString(nameBlock());
            symTable->openFunctionScope(t->token.getString(), -1);
            buildSymbolTable(t->left);
            symTable->closeScope();
        } break;
        case LET_STMT: {
            switch (t->left->expr) {
                case ID_EXPR: {
                    buildExpressionST(t->left, true); 
                } break;
                case BIN_EXPR: {
                    auto binexpr = t->left;
                    if (binexpr->right->expr == BLESS_EXPR) {
                        symTable->copyObjectScope(binexpr->left->token.getString(), binexpr->right->left->token.getString());
                    } else {
                        buildExpressionST(binexpr->right, false);
                        buildExpressionST(binexpr->left, true);
                        buildExpressionST(binexpr->next, true);
                    }
                } break;          
            }
        } break;
        case PRINT_STMT: {
            buildSymbolTable(t->left);
            buildSymbolTable(t->right);
        } break;
        case IF_STMT: {
            buildSymbolTable(t->left);
            buildSymbolTable(t->right);
        } break;
        case ELSE_STMT: {
            buildSymbolTable(t->left);
            buildSymbolTable(t->right);
        } break;
        case WHILE_STMT: {
            buildSymbolTable(t->left);
            buildSymbolTable(t->right);
        } break;
        case EXPR_STMT: {
            buildSymbolTable(t->left);
        } break;
        case RETURN_STMT: {
            buildSymbolTable(t->left);
        } break;
        case STMT_LIST: {
            buildStatementST(t->left);
        } break;
        case FOREACH_STMT: {
            t->token.setString(nameBlock());
            symTable->openFunctionScope(t->token.getString(), -1);
            buildSymbolTable(t->left);
            buildSymbolTable(t->right);
            symTable->closeScope();
        } break;
        default: 
        break;
    }
    buildSymbolTable(t->next);
} 
void STBuilder::buildExpressionST(astnode* t, bool fromLet) {
    if (t == nullptr)
        return;
    switch (t->expr) {
        case ID_EXPR: {
            if (fromLet) {
                if (shouldInsert(t->token.getString())) {
                    symTable->insert(t->token.getString());
                }
            } else if (symTable->lookup(t->token.getString()).addr == -1) {    
                display_err("Error: Unknown variable name: "+t->token.getString());
            }
        } break;
        case FUNC_EXPR: {
            buildSymbolTable(t->left);
            buildSymbolTable(t->right);
        } break;
        case LAMBDA_EXPR: {
            t = renameFunction(t);
            symTable->openFunctionScope(t->token.getString(), -1);
            buildSymbolTable(t->left);
            buildSymbolTable(t->right);
            symTable->closeScope();
        } break;
        case BLESS_EXPR: {
            buildSymbolTable(t->left);
            buildSymbolTable(t->right);
        } break;
        case SUBSCRIPT_EXPR: {
            buildSymbolTable(t->left);
            buildSymbolTable(t->right);
        } break;
        case FIELD_EXPR: {
            buildSymbolTable(t->left);
        } break;
        case RANGE_EXPR: {
            buildSymbolTable(t->left);
            buildSymbolTable(t->right);
        } break;
        case SETCOMP_EXPR: {
            symTable->insert("scitr");
            symTable->insert("scclti");
            symTable->insert("sctrl");
            symTable->insert("scaccum");
            buildExpressionST(t->left, true);
            buildExpressionST(t->right, false);
        } break;
        case ITERATOR_EXPR: {
            symTable->insert("itr");
            symTable->insert("clti");
            buildExpressionST(t->left, true);
            buildExpressionST(t->right, false);
        } break;
        default: 
            buildExpressionST(t->left, fromLet);
            buildExpressionST(t->right, fromLet);
            if (fromLet) buildExpressionST(t->next, true);
            break;
    }
    buildSymbolTable(t->next);
}
void STBuilder::buildSymbolTable(astnode* t) {
    if (t != nullptr) {
        switch (t->kind) {
            case STMTNODE: {
                buildStatementST(t);
            } break;
            case EXPRNODE: {
                buildExpressionST(t, false);
            } break;
        }
    }
}
STBuilder::STBuilder() { 

}

void STBuilder::initializePrimitives(ScopingST* st, vector<string> args) {

    installModule(st, "Files", {
        {"open", 2, &openFile},
        {"close", 1, &closeFile},
        {"isOpen", 1, &isFileOpen},
        {"isEOF", 1, &isFileEOF},
        {"slurp", 1, &slurpFile},
        {"read", 1, &readFile},
        {"write", 2, &writeFile}
    });

    installModule(st, "Strings", {
        { "split", 2, &split },
        { "hash", 1, &hashValue },
        { "match", 2, &matchRE },
        { "toString", 1, &toString },
        { "parseInt", 1, &parseInt },
        { "parseReal", 1, &parseReal },
        { "replace", 3, &matchRE },
        { "trim", 2, &trim },
        { "substr", 3, &substr }
    });
    
    installModule(st, "System", {
        { "readInput", 1, &readInput },
        { "clock", 0, &clock }
    });
    
    installModule(st, "Types", {
        { "typeOf", 1, &typeOf },
        { "instanceOf", 1, &instOf },
        { "ord", 1, &ord },
        { "chr", 1, &chr }
    });
    
    installModule(st, "Math", {
        { "cos", 1, &mathcos },
        { "sin", 1, &mathsin },
        { "tan", 1, &mathtan },
        { "log", 1, &mathlog },
        { "abs", 1, &mathabs }
    });

    installModule(st, "Collections", {
        {"add", 4, &hashTableAddItem},
        {"getAt", 3, &hashTableGetItem},
        {"erase", 3, &hashTableEraseItem},
        {"contains", 3, &containerSearch},
        {"entrySet", 1, &hashTableEntrySet}
    });
    
    IndexedList* nargs = new IndexedList();
    for (string arg : args) {
        nargs->push_back(alloc.alloc(arg));
    }
    int idx = st->getConstPool()->setArgs(StackItem(alloc.alloc(nargs)));
    st->insert("args", idx);
    st->makeReady("args");
    st->openObjectScope("KVPair");
    st->insert("key");
    st->insert("value");
    st->makeReady("key");
    st->makeReady("value");
    st->closeScope();
    st->makeReady("KVPair");
}
void STBuilder::buildSymbolTable(astnode* ast, ScopingST* st) {
    symTable = st;
    buildSymbolTable(ast);
}