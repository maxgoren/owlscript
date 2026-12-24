#include <cmath>
#include <sstream>
#include "../compile/scopingst.hpp"
#include "primitives.hpp"
#include "ds/IndexedList.hpp"
#include "ds/hashtable.hpp"
#include "../vm/alloc.hpp"

void installPrimitive(ScopingST* st, string name, int numArgs, PrimFunc func) {
    int cpidx = st->getConstPool()->insert(alloc.alloc(new Primitive(name, numArgs, func)));
    st->insert(name, cpidx);
    st->makeReady(name);
}

StackItem clock(VM& vm, vector<StackItem> args) {
    return StackItem((double)clock()/CLOCKS_PER_SEC);
}

StackItem mathcos(VM& vm, vector<StackItem> args) {
    if (args.empty() || !(args[0].type == NUMBER || args[0].type == INTEGER)) {
        cout<<"Error: Expected a number."<<endl;
        return StackItem();
    }
    return StackItem(cos(args[0].asDouble()));
}
StackItem mathsin(VM& vm, vector<StackItem> args) {
    if (args.empty() || !(args[0].type == NUMBER || args[0].type == INTEGER)) {
        cout<<"Error: Expected a number."<<endl;
        return StackItem();
    }
    return StackItem(sin(args[0].asDouble()));
}
StackItem mathtan(VM& vm, vector<StackItem> args) {
    if (args.empty() || !(args[0].type == NUMBER || args[0].type == INTEGER)) {
        cout<<"Error: Expected a number."<<endl;
        return StackItem();
    }
    return StackItem(tan(args[0].asDouble()));
}
StackItem mathabs(VM& vm, vector<StackItem> args) {
    if (args.empty() || !(args[0].type == NUMBER || args[0].type == INTEGER)) {
        cout<<"Error: Expected a number."<<endl;
        return StackItem();
    }
    return StackItem(abs(args[0].asDouble()));
}
StackItem mathlog(VM& vm, vector<StackItem> args) {
    if (args.empty() || !(args[0].type == NUMBER || args[0].type == INTEGER)) {
        cout<<"Error: Expected a number."<<endl;
        return StackItem();
    }
    return StackItem(log(args[0].asDouble()));
}

StackItem substr(VM& vm, vector<StackItem> args) {
    if (args.size() < 3) {
        return StackItem();
    }
    if (args[2].type == OBJECT && args[2].asObject()->type == STRING) {
        string result;
        int spos = (int)args[1].asDouble();
        int len = (int)args[0].asDouble();
        result = args[2].toString().substr(spos, len);
        return StackItem(alloc.alloc(result));
    } else {
        cout<<"Error: Expected a String."<<endl;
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

StackItem parseInt(VM& vm, vector<StackItem> args) {
    if (args.empty()) {
        cout<<"Error: Expected an argument"<<endl;
        return StackItem();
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
        cout<<"Excpected an argument"<<endl;
        return StackItem();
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
        cout<<"Excpected an argument"<<endl;
        return StackItem();
    }
    return StackItem(alloc.alloc(args[0].toString()));
}

StackItem hashValue(VM& vm, vector<StackItem> args) {
    if (args.empty()) {
        return StackItem();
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
        return StackItem();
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
        cout<<"Error: Incorrect arguments."<<endl;
        return StackItem();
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
        cout<<"Error: expected a String."<<endl;
    }
    return StackItem();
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

StackItem isFileOpen(VM& vm, vector<StackItem> args) {
    if (args.empty()) {
        cout<<"Error: Invalid arguments"<<endl;
        return StackItem();
    }
    auto fid = (int)args[0].numval;
    fstream* fs = vm.getFile(fid);
    return StackItem(fs->is_open());
}

StackItem isFileEOF(VM& vm, vector<StackItem> args) {
    if (args.empty()) {
        cout<<"Error: Invalid arguments"<<endl;
        return StackItem();
    }
    auto fid = (int)args[0].numval;
    fstream* fs = vm.getFile(fid);
    return StackItem(fs->eof());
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

StackItem hashTableCreate(VM& vm, vector<StackItem> args) {
    return StackItem(alloc.alloc(new HashTable(3)));
}

StackItem hashTableAddItem(VM& vm, vector<StackItem> args) {
    auto table = args.back(); args.pop_back();
    table.asObject()->asDict()->put(args[args.size()-1], args[args.size()-2]);
    return table;
}

StackItem hashTableGetItem(VM& vm, vector<StackItem> args) {
    return args[1].asObject()->asDict()->get(args[0]).get();
}

StackItem hashTableEraseItem(VM& vm, vector<StackItem> args) {
    args[1].asObject()->asDict()->erase(args[0]);
    return args[1];
}

StackItem hashTableEntrySet(VM& vm, vector<StackItem> args) {
    if (args.empty() || !(args.back().type == OBJECT && args.back().objval->type == HASHMAP)) {
        cout<<"Error: Invalid arguments"<<endl;
        return StackItem(-1);
    }
    auto obj = args.back().asObject();
    auto ht = obj->asDict();
    IndexedList* il = new IndexedList();
    for (auto itr = ht->iter(); !itr.done(); itr.next()) {
        IndexedList* kl = new IndexedList();
        kl->push_back(itr.get().getKey());
        kl->push_back(itr.get().get());
        il->push_back(alloc.alloc(kl));
    }
    return StackItem(alloc.alloc(il));
    
}

StackItem containerSearch(VM& vm, vector<StackItem> args) {
    if (args.size() != 2) {
        cout<<"We're supposed to have two!"<<endl;
    }
    switch (args[1].asObject()->type) {
        case HASHMAP: {
            bool result = args[1].asObject()->asDict()->contains(args[0]);
            return StackItem(result);
        }
        case LIST:
            auto list = args[1].asObject()->asList();
            for (int i = 0; i < list->size(); i++) {
                if (args[0].equals(list->at(i))) {
                    return StackItem(true);
                }
            }
    }
    return StackItem(false);
}

StackItem size(VM& vm, vector<StackItem> args) {
    if (args.empty() || args.back().type != OBJECT) {
        cout<<"Error: Invalid Arguments"<<endl;
        return StackItem(0);
    }
    switch (args.back().objval->type) {
        case STRING:  return StackItem((double)args.back().toString().size());
        case LIST:    return StackItem((double)args.back().asObject()->asList()->size());
        case HASHMAP: return StackItem((double)args.back().asObject()->asDict()->size());
        default: break;
    }
    return StackItem(0.0);
}

StackItem isEmpty(VM& vm, vector<StackItem> args) {
    if (args.empty() || args.back().type != OBJECT) {
        cout<<"Error: Invalid Arguments"<<endl;
        return StackItem(0);
    }
    switch (args.back().objval->type) {
        case STRING:  return StackItem((bool)args.back().toString().empty());
        case LIST:    return StackItem((bool)args.back().asObject()->asList()->empty());
        case HASHMAP: return StackItem((bool)args.back().asObject()->asDict()->empty());
        default: break;
    }
    return StackItem();
}