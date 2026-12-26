#include "primitives.hpp"
#include "../alloc.hpp"

StackItem openFile(VM& vm, vector<StackItem> args) { 
    if (args.size() < 2) {
        return vm.runtimeError("Invalid Arguments", StackItem());
    }
    auto fnameStr = args[1].toString();
    auto modeStr = args[0].toString();
    std::ios::openmode mode = (modeStr == "w") ? std::ios::out : std::ios::in;
    auto file = std::make_unique<std::fstream>(fnameStr, mode);
    return !file->is_open() ? StackItem():StackItem((double)vm.registerFile(move(file))); 
}

StackItem closeFile(VM& vm, vector<StackItem> args) { 
    if (args.empty()) {
        return vm.runtimeError("Invalid Arguments", StackItem());
    }
    auto fid = (int)args[0].numval;
    vm.closeFile(fid);
    return StackItem(17); 
}

StackItem slurpFile(VM& vm, vector<StackItem> args) { 
    if (args.empty()) {
        return vm.runtimeError("Invalid Arguments", StackItem());
    }
    auto fid = args[0].asInt();
    fstream* fs = vm.getFile(fid);
    ostringstream ss;
    ss << fs->rdbuf();
    string strout = ss.str();
    return StackItem(alloc.alloc(strout)); 
}

StackItem readFile(VM& vm, vector<StackItem> args) { 
    if (args.empty()) {
        return vm.runtimeError("Invalid Arguments", StackItem());
    }
    auto fid = (int)args[0].numval;
    fstream* fs = vm.getFile(fid);
    string strout;
    getline(*fs, strout);
    return StackItem(alloc.alloc(strout)); 
}

StackItem isFileOpen(VM& vm, vector<StackItem> args) {
    if (args.empty()) {
        return vm.runtimeError("Invalid Arguments", StackItem());
    }
    auto fid = (int)args[0].numval;
    fstream* fs = vm.getFile(fid);
    return StackItem(fs->is_open());
}

StackItem isFileEOF(VM& vm, vector<StackItem> args) {
    if (args.empty()) {
        return vm.runtimeError("Invalid Arguments", StackItem());
    }
    auto fid = (int)args[0].numval;
    fstream* fs = vm.getFile(fid);
    return StackItem(fs->eof());
}

StackItem writeFile(VM& vm, vector<StackItem> args) { 
    if (args.size() < 2) {
        return vm.runtimeError("Invalid Arguments", StackItem());
    }
    auto fid = (int)args[1].numval;
    auto item = args[0];
    fstream* fs = vm.getFile(fid);
    *fs << item.toString();
    return fid;
}
