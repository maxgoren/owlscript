#ifndef stackitem_hpp
#define stackitem_hpp
#include <iostream>
#include <unordered_map>
#include <cmath>
#include <cstring>
#include <deque>
#include "alloc.hpp"
#include "heapitem.hpp"
using namespace std;


enum SIType {
    NIL, INTEGER, NUMBER, BOOLEAN, OBJECT
};

static string typeAsStr[] = { "nil", "integer", "real", "boolean", "object"};

struct StackItem {
    int type;
    union {
        int intval;
        bool boolval;
        double numval;
        GCItem* objval;
    };
    string toString();
    StackItem(int value);
    StackItem(double value);
    StackItem(bool balue);
    StackItem(GCItem* i);
    StackItem();
    StackItem(const StackItem& si);
    StackItem& operator=(const StackItem& si);
    ~StackItem() { }
    bool lessThan(StackItem& si);
    bool equals(StackItem& rhs);
    StackItem& add(StackItem& rhs);
    StackItem& sub(StackItem& rhs);
    StackItem& mul(StackItem& rhs);
    StackItem& div(StackItem& rhs);
    StackItem& mod(StackItem& rhs);
    int asInt();
    StackItem& setInt(int val);
    double asDouble();
    StackItem& setDouble(double val);
    bool asBool();
    StackItem& setBool(bool val);
    GCItem* asObject();
};

struct BlockScope;

struct ClassObject  {
    string name;
    int cpIdx;
    int start_ip;
    unordered_map<string, StackItem> fields;
    bool instantiated;
    BlockScope* scope;
    bool hasConstructor;
    int constructorIndex;
    ClassObject(string n = "",  BlockScope* s = nullptr) {
        name = n;
        scope = s;
        hasConstructor = false;
        constructorIndex = 0;
        start_ip = 0;
    }
};

string classToString(ClassObject* obj);
void freeClass(ClassObject* obj);
string listToString(deque<StackItem>* list);


#endif