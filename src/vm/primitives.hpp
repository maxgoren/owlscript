#ifndef primitives_hpp
#define primitives_hpp
#include "vm.hpp"

void installPrimitive(ScopingST* st, string name, int numArgs, PrimFunc func);
StackItem mathtan(VM& vm, vector<StackItem> args);
StackItem mathsin(VM& vm, vector<StackItem> args);
StackItem mathcos(VM& vm, vector<StackItem> args);
StackItem mathabs(VM& vm, vector<StackItem> args);
StackItem mathlog(VM& vm, vector<StackItem> args);
StackItem instOf(VM& vm, vector<StackItem> args);
StackItem typeOf(VM& vm, vector<StackItem> args);
StackItem ord(VM& vm, vector<StackItem> args);
StackItem chr(VM& vm, vector<StackItem> args);
StackItem openFile(VM& vm, vector<StackItem> args);
StackItem closeFile(VM& vm, vector<StackItem> args);
StackItem slurpFile(VM& vm, vector<StackItem> args);
StackItem isFileOpen(VM& vm, vector<StackItem> args);
StackItem isFileEOF(VM& vm, vector<StackItem> args);
StackItem readLine(VM& vm, vector<StackItem> args);
StackItem readFileLine(VM& vm, vector<StackItem> args);
StackItem writeFile(VM& vm, vector<StackItem> args);
StackItem clock(VM& vm, vector<StackItem> args);
StackItem parseInt(VM& vm, vector<StackItem> args);
StackItem parseReal(VM& vm, vector<StackItem> args);
StackItem toString(VM& vm, vector<StackItem> args);
StackItem hashValue(VM& vm, vector<StackItem> args);
StackItem substr(VM& vm, vector<StackItem> args);
StackItem split(VM& vm, vector<StackItem> args);
StackItem trim(VM& vm, vector<StackItem> args);
StackItem hashTableCreate(VM& vm, vector<StackItem> args);
StackItem hashTableAddItem(VM& vm, vector<StackItem> args);
StackItem hashTableGetItem(VM& vm, vector<StackItem> args);
StackItem hashTableEraseItem(VM& vm, vector<StackItem> args);
StackItem hashTableEntrySet(VM& vm, vector<StackItem> args);
StackItem containerSearch(VM& vm, vector<StackItem> args);

#endif