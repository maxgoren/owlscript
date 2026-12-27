#ifndef actions_hpp
#define actions_hpp
#include "ast.hpp"
#include <vector>
#include "semanticrecord.hpp"
using namespace std;

astnode*    mkBlock(vector<SemanticRecord>& reducing);
astnode*    mkBuiltin(vector<SemanticRecord>& reducing);
astnode*    mkCall(vector<SemanticRecord>& reducing);
astnode*    mkConst(vector<SemanticRecord>& reducing);
astnode*    mkDotted(vector<SemanticRecord>& reducing);
astnode*    mkElse(vector<SemanticRecord>& reducing);
astnode*     mkExprStmt(vector<SemanticRecord>& reducing);
astnode* 	 mkFor(vector<SemanticRecord>& reducing);
astnode* 	 mkFunc(vector<SemanticRecord>& reducing);
astnode* 	 mkId(vector<SemanticRecord>& reducing);
astnode* 	 mkIf(vector<SemanticRecord>& reducing);
astnode* 	 mkImport(vector<SemanticRecord>& reducing);
astnode* 	 mkInstance(vector<SemanticRecord>& reducing);
astnode* 	 mkLambda(vector<SemanticRecord>& reducing);
astnode* 	 mkLet(vector<SemanticRecord>& reducing);
astnode* 	 mkList(vector<SemanticRecord>& reducing);
astnode* 	 mkListCon(vector<SemanticRecord>& reducing);
astnode* 	 mkHashCon(vector<SemanticRecord>& reducing);
astnode*     mkKVPair(vector<SemanticRecord>& reducing);
astnode* 	 mkNum(vector<SemanticRecord>& reducing);
astnode* 	 mkOf(vector<SemanticRecord>& reducing); 
astnode* 	 mkPrint(vector<SemanticRecord>& reducing);
astnode* 	 mkProg(vector<SemanticRecord>& reducing);
astnode* 	 mkRandom(vector<SemanticRecord>& reducing);
astnode* 	 mkRet(vector<SemanticRecord>& reducing); 
astnode* 	 mkSetComp(vector<SemanticRecord>& reducing);
astnode* 	 mkString(vector<SemanticRecord>& reducing);
astnode* 	 mkStruct(vector<SemanticRecord>& reducing);
astnode* 	 mkSubscript(vector<SemanticRecord>& reducing);
astnode* 	 mkTern(vector<SemanticRecord>& reducing);
astnode* 	 mkWhile(vector<SemanticRecord>& reducing);
astnode* 	 mkbinop(vector<SemanticRecord>& reducing);
astnode* 	 pass(vector<SemanticRecord>& reducing);
astnode* 	 unary(vector<SemanticRecord>& reducing);
#endif