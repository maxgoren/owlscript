#ifndef primitives_hpp
#define primitives_hpp
#include "vm.hpp"

void installPrimitive(ScopingST* st, string name, int numArgs, NativeFunc func);
StackItem mathFuncs(VM& vm, vector<StackItem> args);
StackItem instOf(VM& vm, vector<StackItem> args);
StackItem typeOf(VM& vm, vector<StackItem> args);
StackItem ord(VM& vm, vector<StackItem> args);
StackItem chr(VM& vm, vector<StackItem> args);
StackItem openFile(VM& vm, vector<StackItem> args);
StackItem closeFile(VM& vm, vector<StackItem> args);
StackItem slurpFile(VM& vm, vector<StackItem> args);
StackItem readLine(VM& vm, vector<StackItem> args);
StackItem readFileLine(VM& vm, vector<StackItem> args);
StackItem writeFile(VM& vm, vector<StackItem> args);
StackItem clock(VM& vm, vector<StackItem> args);

#endif