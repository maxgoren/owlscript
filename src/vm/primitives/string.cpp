#include "primitives.hpp"
#include "../alloc.hpp"

StackItem substr(VM& vm, vector<StackItem> args) {
    if (args.size() < 3) {
        return vm.runtimeError("Invalid Arguments", StackItem());
    }
    if (args[2].type == OBJECT && args[2].asObject()->type == STRING) {
        string result;
        int spos = (int)args[1].asDouble();
        int len = (int)args[0].asDouble();
        result = args[2].toString().substr(spos, len);
        return StackItem(alloc.alloc(result));
    } else {
        return vm.runtimeError("Invalid Arguments", StackItem());
    }
}

StackItem parseInt(VM& vm, vector<StackItem> args) {
    if (args.empty()) {
        return vm.runtimeError("Invalid Arguments", StackItem());
    }
    string asStr = args[0].toString();
    int i = 0;
    while (i < asStr.length() && isdigit(asStr[i])) {
        i++;
    }
    return StackItem(stod(asStr.substr(0, i))); 
}

StackItem parseReal(VM& vm, vector<StackItem> args) {
    if (args.empty()) {
        return vm.runtimeError("Invalid Arguments", StackItem());
    }
    string asStr = args[0].toString();
    int i = 0;
    while (i < asStr.size() && isdigit(asStr[i])) {
        i++;
    }
    if (i < asStr.size()-1 && (asStr[i] == '.' && isdigit(asStr[i+1]))) {
        i++;
        while (i < asStr.size() && isdigit(asStr[i])) {
            i++;
        }
    }
    return StackItem(stod(asStr.substr(0, i))); 
}

StackItem toString(VM& vm, vector<StackItem> args) {
    if (args.empty()) {
        return vm.runtimeError("Invalid Arguments", StackItem());
    }
    return StackItem(alloc.alloc(args[0].toString()));
}

StackItem hashValue(VM& vm, vector<StackItem> args) {
    if (args.empty()) {
        return vm.runtimeError("Invalid Arguments", StackItem());
    }
    return StackItem((int)args[0].hashCode(1337));
}

bool shouldSkip(char ch) {
    switch (ch) {
        case ' ':
        case '\t':
        case '\n':
        case '\r':
            return true;
        default: break;
    }
    return ispunct(ch);
}

StackItem trim(VM& vm, vector<StackItem> args) {
    if (args.empty()) {
        return vm.runtimeError("Invalid Arguments", StackItem());
    }
    string instr = args.back().toString();
    string outstr;
    int i = 0;
    while (i < instr.length() && shouldSkip(instr[i])) i++;
    while (i < instr.length() && !shouldSkip(instr[i])) outstr.push_back(instr[i++]);
    return StackItem(alloc.alloc(outstr));
}

StackItem split(VM& vm, vector<StackItem> args) {
    if (args.size() < 2) {
        return vm.runtimeError("Invalid Arguments", StackItem());
    }
    if (args[1].type == OBJECT && args[1].asObject()->type == STRING) {
        IndexedList *result = new IndexedList();
        string tosplit = args[1].toString();
        char delim = args[0].toString()[0];
        int i = 0;
        int start = 0;
        while (i < tosplit.size()) {
            if (tosplit[i] == delim && i - start > 0) {
                result->push_back(alloc.alloc(tosplit.substr(start, i-start)));
                start = i+1;
            }
            i++;
        }
        if (start < tosplit.size()) {
            result->push_back(alloc.alloc(tosplit.substr(start)));
        }
        return StackItem(alloc.alloc(result));
    } else {
        return vm.runtimeError("Invalid Arguments", StackItem());
    }
}

StackItem matchRE(VM& vm, vector<StackItem> args) {
    StackItem pattern;
    StackItem text;
    PatternMatcher pm;
    return alloc.alloc(pm.matchString(pattern.toString(), text.toString()));
}
StackItem findReplace(VM& vm, vector<StackItem> args) {
    return StackItem();
}