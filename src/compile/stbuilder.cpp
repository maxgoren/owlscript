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
    installPrimitive(st, "openFile", 2, &openFile);
    installPrimitive(st, "closeFile", 1, &closeFile);
    installPrimitive(st, "isOpen",1, &isFileOpen);
    installPrimitive(st, "isEOF", 1, &isFileEOF);
    installPrimitive(st, "slurpFile", 1, &slurpFile);
    installPrimitive(st, "readFile", 1, &readFile);
    installPrimitive(st, "writeFile", 2, &writeFile);

    installPrimitive(st, "readInput", 1, &readInput);
    installPrimitive(st, "parseInt", 1, &parseInt);
    installPrimitive(st, "parseReal", 1, &parseReal);
    installPrimitive(st, "toString", 1, &toString);
    installPrimitive(st, "match", 2, &matchRE);
    installPrimitive(st, "replace", 3, &matchRE);
    installPrimitive(st, "trim", 2, &trim);
    installPrimitive(st, "substr", 3, &substr);
    installPrimitive(st, "hash", 1, &hashValue);
    installPrimitive(st, "split", 2, &split);

    installPrimitive(st, "typeOf", 1, &typeOf);
    installPrimitive(st, "instanceOf", 1, &instOf);
    installPrimitive(st, "clock", 0, &clock);
    installPrimitive(st, "ord", 1, &ord);
    installPrimitive(st, "chr", 1, &chr);
    installPrimitive(st, "cos", 1, &mathcos);
    installPrimitive(st, "sin", 1, &mathsin);
    installPrimitive(st, "tan", 1, &mathtan);
    installPrimitive(st, "log", 1, &mathlog);
    installPrimitive(st, "abs", 1, &mathabs);
    installPrimitive(st, "Dict", 1, &hashTableCreate);
    installPrimitive(st, "add", 4, &hashTableAddItem);
    installPrimitive(st, "getAt", 3, &hashTableGetItem);
    installPrimitive(st, "erase", 3, &hashTableEraseItem);
    installPrimitive(st, "contains", 3, &containerSearch);
    installPrimitive(st, "entrySet", 1, &hashTableEntrySet);
    IndexedList* nargs = new IndexedList();
    for (string arg : args) {
        nargs->push_back(alloc.alloc(arg));
    }
    int idx = st->getConstPool()->setArgs(StackItem(alloc.alloc(nargs)));
    st->insert("args", idx);
    st->makeReady("args");
}
void STBuilder::buildSymbolTable(astnode* ast, ScopingST* st) {
    symTable = st;
    buildSymbolTable(ast);
}