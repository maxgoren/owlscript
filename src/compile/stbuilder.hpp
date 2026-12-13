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
        void installNative(ScopingST* st, string name, int numArgs, NativeFunc func) {
            int cpidx = st->getConstPool()->insert(alloc.alloc(new NativeFN(name, numArgs, func)));
            st->insert(name, cpidx);
            st->makeReady(name);
        }
        void initNativeCalls(ScopingST* st) {
            
            installNative(st, "clock", 0, [](VM& vm, vector<StackItem> args) -> StackItem {
                    return StackItem((double)clock()/CLOCKS_PER_SEC);
            });
            installNative(st, "ord", 1, [](VM& vm, vector<StackItem> args) -> StackItem { 
                if (args.empty()) {
                    cout<<"Error: Invalid arguments"<<endl;
                    return StackItem(-1);                
                }
                StackItem item = args[0];
                if (item.type == OBJECT && item.objval->type == STRING) {
                    string val = item.toString();
                    return StackItem((int)val[0]);
                }
                return StackItem();
            });
            installNative(st, "chr", 1, [](VM& vm, vector<StackItem> args) -> StackItem { 
                if (args.empty()) {
                    cout<<"Error: Invalid arguments"<<endl;
                    return StackItem(-1);                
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
            });
            installNative(st, "openFile", 2, [](VM& vm, vector<StackItem> args) -> StackItem { 
                if (args.size() < 2) {
                    cout<<"Error: Invalid arguments"<<endl;
                    return StackItem(-1);
                }
                auto fnameStr = args[1].toString();
                auto modeStr = args[0].toString();
                std::ios::openmode mode = (modeStr == "w") ? std::ios::out : std::ios::in;
                auto file = std::make_unique<std::fstream>(fnameStr, mode);
                return !file->is_open() ? StackItem():StackItem((double)vm.registerFile(move(file))); 
            });
            
            installNative(st, "closeFile", 1, [](VM& vm, vector<StackItem> args) -> StackItem { 
                if (args.empty()) {
                    cout<<"Error: Invalid arguments"<<endl;
                    return StackItem(-1);
                }
                auto fid = (int)args[0].numval;
                vm.closeFile(fid);
                return StackItem(17); 
            });
            
            installNative(st, "slurpFile", 1, [](VM& vm, vector<StackItem> args) -> StackItem { 
                if (args.empty()) {
                    cout<<"Error: Invalid arguments"<<endl;
                    return StackItem();
                }
                auto fid = (int)args[0].numval;
                fstream* fs = vm.getFile(fid);
                ostringstream ss;
                ss << fs->rdbuf();
                string strout = ss.str();
                return StackItem(alloc.alloc(strout)); 
            });
            
            installNative(st, "readFileLine", 1, [](VM& vm, vector<StackItem> args) -> StackItem { 
                if (args.empty()) {
                    cout<<"Error: Invalid arguments"<<endl;
                    return StackItem();
                }
                auto fid = (int)args[0].numval;
                fstream* fs = vm.getFile(fid);
                string strout;
                getline(*fs, strout);
                return StackItem(alloc.alloc(strout)); 
            });
            
            installNative(st, "writeFile", 2, [](VM& vm, vector<StackItem> args) -> StackItem { 
                if (args.size() < 2) {
                    cout<<"Error: Invalid arguments"<<endl;
                    return StackItem(-1);
                }
                auto fid = (int)args[1].numval;
                auto item = args[0];
                fstream* fs = vm.getFile(fid);
                *fs << item.toString();
                return fid;
            });
            installNative(st, "readLine", 1, [](VM& vm, vector<StackItem> args) -> StackItem {
                if (!args.empty()) {
                    cout<<args[0].toString()<<" ";
                }
                string buff;
                getline(cin, buff);
                return StackItem(alloc.alloc(buff));
            });
            installNative(st, "typeOf", 1, [](VM& vm, vector<StackItem> args) -> StackItem {
                if (args.empty())
                    return StackItem();
                if (args[0].type == OBJECT) {
                    return StackItem(alloc.alloc(gcTypeAsStr[args[0].asObject()->type]));
                }
                return StackItem(alloc.alloc(typeAsStr[args[0].type]));
            });
            installNative(st, "instanceOf", 1, [](VM& vm, vector<StackItem> args) -> StackItem {
                if (args.empty()) {
                    return StackItem();
                }
                if (args[0].type == OBJECT && args[0].asObject()->type == CLASS) {
                    return StackItem(alloc.alloc(args[0].asObject()->asClass()->name));
                }
                cout<<"Error: Expected a class."<<endl;
                return StackItem(-1);
            });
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