#include <cmath>
#include <sstream>
#include "../compile/scopingst.hpp"
#include "primitives.hpp"
#include "../vm/alloc.hpp"

void installPrimitive(ScopingST* st, string name, int numArgs, NativeFunc func) {
    int cpidx = st->getConstPool()->insert(alloc.alloc(new NativeFN(name, numArgs, func)));
    st->insert(name, cpidx);
    st->makeReady(name);
}

StackItem clock(VM& vm, vector<StackItem> args) {
    return StackItem((double)clock()/CLOCKS_PER_SEC);
}

StackItem mathFuncs(VM& vm, vector<StackItem> args) {
    switch (args.back().intval) {
        case 1: return StackItem(cos(args[0].asDouble()));
        case 2: return StackItem(sin(args[0].asDouble()));
        case 3: return StackItem(tan(args[0].asDouble()));
        default:
            break;
    }
    return StackItem();
}

StackItem instOf(VM& vm, vector<StackItem> args) {
    if (args.empty()) {
        return StackItem();
    }
    if (args[0].type == OBJECT && args[0].asObject()->type == CLASS) {
        return StackItem(alloc.alloc(args[0].asObject()->asClass()->name));
    }
    cout<<"Error: Expected a class."<<endl;
    return StackItem(-1);
}

StackItem typeOf(VM& vm, vector<StackItem> args) {
    if (args.empty())
        return StackItem();
    if (args[0].type == OBJECT) {
        return StackItem(alloc.alloc(gcTypeAsStr[args[0].asObject()->type]));
    }
    return StackItem(alloc.alloc(typeAsStr[args[0].type]));
}

StackItem ord(VM& vm, vector<StackItem> args) { 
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
}

StackItem chr(VM& vm, vector<StackItem> args) { 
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
}

StackItem readLine(VM& vm, vector<StackItem> args) {
    if (!args.empty()) {
        cout<<args[0].toString()<<" ";
    }
    string buff;
    getline(cin, buff);
    return StackItem(alloc.alloc(buff));
}

StackItem openFile(VM& vm, vector<StackItem> args) { 
    if (args.size() < 2) {
        cout<<"Error: Invalid arguments"<<endl;
        return StackItem(-1);
    }
    auto fnameStr = args[1].toString();
    auto modeStr = args[0].toString();
    std::ios::openmode mode = (modeStr == "w") ? std::ios::out : std::ios::in;
    auto file = std::make_unique<std::fstream>(fnameStr, mode);
    return !file->is_open() ? StackItem():StackItem((double)vm.registerFile(move(file))); 
}

StackItem closeFile(VM& vm, vector<StackItem> args) { 
    if (args.empty()) {
        cout<<"Error: Invalid arguments"<<endl;
        return StackItem(-1);
    }
    auto fid = (int)args[0].numval;
    vm.closeFile(fid);
    return StackItem(17); 
}

StackItem slurpFile(VM& vm, vector<StackItem> args) { 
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
}

StackItem readFileLine(VM& vm, vector<StackItem> args) { 
    if (args.empty()) {
        cout<<"Error: Invalid arguments"<<endl;
        return StackItem();
    }
    auto fid = (int)args[0].numval;
    fstream* fs = vm.getFile(fid);
    string strout;
    getline(*fs, strout);
    return StackItem(alloc.alloc(strout)); 
}

StackItem writeFile(VM& vm, vector<StackItem> args) { 
    if (args.size() < 2) {
        cout<<"Error: Invalid arguments"<<endl;
        return StackItem(-1);
    }
    auto fid = (int)args[1].numval;
    auto item = args[0];
    fstream* fs = vm.getFile(fid);
    *fs << item.toString();
    return fid;
}