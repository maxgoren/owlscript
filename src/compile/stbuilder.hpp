#ifndef st_resolver_hpp
#define st_resolver_hpp
#include <iostream>
#include <fstream>
#include <sstream>
#include <memory>
#include "../parse/ast.hpp"
#include "scopingst.hpp"
#include <unordered_map>
#include "../vm/vm.hpp"
using namespace std;

static const int GLOBAL_SCOPE = -1;
static const int LOCAL_SCOPE = 0;

class STBuilder {
    private:
        ScopingST* symTable;
        string nameBlock() {
            static int bnum = 0;
            return "Block" + to_string(bnum++);
        }
        string nameLambda() {
            static int n = 0;
            return "lambdafunc" + to_string(n++);
        }
        astnode* renameFunction(astnode* t) {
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
        bool existsAsMethod(string name) {
            return (symTable->currentScopeIsClass() && symTable->existsInScope(symTable->scopeName()+"_" + name));
        }
        bool shouldInsert(string name) {
            return !symTable->existsInScope(name) && !existsAsMethod(name);
        }
        void buildStatementST(astnode* t) {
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
        void buildExpressionST(astnode* t, bool fromLet) {
            if (t == nullptr)
                return;
            switch (t->expr) {
                case ID_EXPR: {
                    if (fromLet) {
                       if (shouldInsert(t->token.getString())) {
                            symTable->insert(t->token.getString());
                        }
                    } else if (symTable->lookup(t->token.getString()).addr == -1) {    
                        cout<<"Error: Unknown variable name: "<<t->token.getString()<<endl;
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
                    break;
            }
            buildSymbolTable(t->next);
        }
        void buildSymbolTable(astnode* t) {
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

        void initNativeCalls(ScopingST* st) {
            
            int cpidx = st->getConstPool()->insert(alloc.alloc(new NativeFN("clock", 0, [](VM& vm, vector<StackItem> args) -> StackItem {
                    return StackItem((double)clock()/CLOCKS_PER_SEC);
            })));
            st->insert("clock", cpidx);
            
            cpidx = st->getConstPool()->insert(alloc.alloc(new NativeFN("file_open", 2, [](VM& vm, vector<StackItem> args) -> StackItem { 
                auto fnameStr = args[1].toString();
                auto modeStr = args[0].toString();
                std::ios::openmode mode = (modeStr == "w") ? std::ios::out : std::ios::in;
                auto file = std::make_unique<std::fstream>(fnameStr, mode);
                return !file->is_open() ? StackItem():StackItem((double)vm.registerFile(move(file))); 
            })));
            st->insert("file_open", cpidx);
            
            cpidx = st->getConstPool()->insert(alloc.alloc(new NativeFN("file_close", 1, [](VM& vm, vector<StackItem> args) -> StackItem { 
                auto fid = (int)args[0].numval;
                vm.closeFile(fid);
                return StackItem(17); 
            })));
            st->insert("file_close", cpidx);
            
            cpidx = st->getConstPool()->insert(alloc.alloc(new NativeFN("file_read_all", 1, [](VM& vm, vector<StackItem> args) -> StackItem { 
                auto fid = (int)args[0].numval;
                fstream* fs = vm.getFile(fid);
                ostringstream ss;
                ss << fs->rdbuf();
                string strout = ss.str();
                return StackItem(alloc.alloc(strout)); 
            })));
            st->insert("file_read_all", cpidx);
            
            cpidx = st->getConstPool()->insert(alloc.alloc(new NativeFN("file_read_line", 1, [](VM& vm, vector<StackItem> args) -> StackItem { 
                auto fid = (int)args[0].numval;
                fstream* fs = vm.getFile(fid);
                string strout;
                getline(*fs, strout);
                return StackItem(alloc.alloc(strout)); 
            })));
            st->insert("file_read_line", cpidx);
            
            cpidx = st->getConstPool()->insert(alloc.alloc(new NativeFN("file_write", 2, [](VM& vm, vector<StackItem> args) -> StackItem { 
                auto fid = (int)args[1].numval;
                auto item = args[0];
                fstream* fs = vm.getFile(fid);
                *fs << item.toString();
                return fid;
            })));
            st->insert("file_write", cpidx);

            cpidx = st->getConstPool()->insert(alloc.alloc(new NativeFN("type_is", 1, [](VM& vm, vector<StackItem> args) -> StackItem {
                if (args[0].type == OBJECT) {
                    return StackItem(alloc.alloc(gcTypeAsStr[args[0].asObject()->type]));
                }
                return StackItem(alloc.alloc(typeAsStr[args[0].type]));
            })));
            st->insert("type_is", cpidx);


            st->makeReady("clock");
            st->makeReady("file_open");
            st->makeReady("file_close");
            st->makeReady("file_read_line");
            st->makeReady("file_read_all");
            st->makeReady("file_write");
            st->makeReady("type_is");
        }
    public:
        STBuilder() { }
        void initializeBuiltIns(ScopingST* st) {
            initNativeCalls(st);
        }
        void buildSymbolTable(astnode* ast, ScopingST* st) {
            symTable = st;
            buildSymbolTable(ast);
        }
};


#endif