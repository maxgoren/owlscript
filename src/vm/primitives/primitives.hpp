#ifndef primitives_hpp
#define primitives_hpp
#include "../../compile/scopingst.hpp"
#include "../vm.hpp"

void installPrimitive(ScopingST* st, string name, int numArgs, PrimFunc func);
void installModule(ScopingST* st, string pkgName, const vector<tuple<string,int,PrimFunc>>& methods);
//System functions
StackItem clock(VM& vm, vector<StackItem> args);
StackItem readInput(VM& vm, vector<StackItem> args);


//math functions
StackItem mathtan(VM& vm, vector<StackItem> args);
StackItem mathsin(VM& vm, vector<StackItem> args);
StackItem mathcos(VM& vm, vector<StackItem> args);
StackItem mathabs(VM& vm, vector<StackItem> args);
StackItem mathlog(VM& vm, vector<StackItem> args);

//type info
StackItem instOf(VM& vm, vector<StackItem> args);
StackItem typeOf(VM& vm, vector<StackItem> args);
StackItem ord(VM& vm, vector<StackItem> args);
StackItem chr(VM& vm, vector<StackItem> args);

//file I/O
StackItem openFile(VM& vm, vector<StackItem> args);
StackItem closeFile(VM& vm, vector<StackItem> args);
StackItem slurpFile(VM& vm, vector<StackItem> args);
StackItem isFileOpen(VM& vm, vector<StackItem> args);
StackItem isFileEOF(VM& vm, vector<StackItem> args);
StackItem readFile(VM& vm, vector<StackItem> args);
StackItem writeFile(VM& vm, vector<StackItem> args);

//String utils
StackItem parseInt(VM& vm, vector<StackItem> args);
StackItem parseReal(VM& vm, vector<StackItem> args);
StackItem toString(VM& vm, vector<StackItem> args);
StackItem hashValue(VM& vm, vector<StackItem> args);
StackItem substr(VM& vm, vector<StackItem> args);
StackItem split(VM& vm, vector<StackItem> args);
StackItem trim(VM& vm, vector<StackItem> args);
StackItem matchRE(VM& vm, vector<StackItem> args);
StackItem findReplace(VM& vm, vector<StackItem> args);

//Data Structures
StackItem hashTableCreate(VM& vm, vector<StackItem> args);
StackItem hashTableAddItem(VM& vm, vector<StackItem> args);
StackItem hashTableGetItem(VM& vm, vector<StackItem> args);
StackItem hashTableEraseItem(VM& vm, vector<StackItem> args);
StackItem hashTableEntrySet(VM& vm, vector<StackItem> args);
StackItem containerSearch(VM& vm, vector<StackItem> args);

#endif