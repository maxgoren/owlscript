#ifndef st_resolver_hpp
#define st_resolver_hpp
#include <iostream>
#include <fstream>
#include <sstream>
#include "../parse/ast.hpp"
#include "scopingst.hpp"
#include "../vm/vm.hpp"
#include "../vm/primitives/primitives.hpp"
#include "../vm/alloc.hpp"
using namespace std;

static const int GLOBAL_SCOPE = -1;
static const int LOCAL_SCOPE = 0;

class STBuilder {
    private:
        ScopingST* symTable;
        string nameBlock();
        string nameLambda();
        astnode* renameFunction(astnode* t) ;
        bool existsAsMethod(string name);
        bool shouldInsert(string name);
        void buildStatementST(astnode* t);
        void buildExpressionST(astnode* t, bool fromLet);
        void buildSymbolTable(astnode* t);
    public:
        STBuilder();
        void initializePrimitives(ScopingST* st, vector<string> args);
        void buildSymbolTable(astnode* ast, ScopingST* st);
};


#endif