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
    if (file->is_open()) { 
        return StackItem((double)vm.registerFile(move(file)));
    } else {
        display_err("Error: Could not open '" + fnameStr + "'");
    }
    return StackItem();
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
    if (fs->is_open()) {
        ostringstream ss;
        ss << fs->rdbuf();
        string strout = ss.str();
        return StackItem(alloc.alloc(strout));
    } else {
        display_err("An error occured trying to read contents of file: File is not open.\n");
    }
    return StackItem();
}

StackItem readFile(VM& vm, vector<StackItem> args) { 
    if (args.empty()) {
        return vm.runtimeError("Invalid Arguments", StackItem());
    }
    auto fid = (int)args[0].numval;
    fstream* fs = vm.getFile(fid);
    string strout;
    if (fs->is_open() && !fs->eof()) {
        getline(*fs, strout);
    } else {
        display_err("An error occurred trying to read file.");
    }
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
    return StackItem(fs->is_open() && fs->eof());
}

StackItem writeFile(VM& vm, vector<StackItem> args) { 
    if (args.size() < 2) {
        return vm.runtimeError("Invalid Arguments", StackItem());
    }
    auto fid = (int)args[1].numval;
    auto item = args[0];
    fstream* fs = vm.getFile(fid);
    if (fs->is_open()) {
        *fs << item.toString();
    } else {
        display_err("Error: can't write to a closed file.");
    }
    return fid;
}
