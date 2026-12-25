#include "stackitem.hpp"
#include "../util/stringhash.hpp"
#include <cmath>
#include <cstring>

StackItem::StackItem(int value) { intval = value; type = INTEGER; }
StackItem::StackItem(double value) { numval = value; type = NUMBER; }
StackItem::StackItem(bool balue) { boolval = balue; type = BOOLEAN; }
StackItem::StackItem(GCItem* i) { objval = i; type = OBJECT; }
StackItem::StackItem() { type = NIL; intval = -66; }
StackItem::StackItem(const StackItem& si) {
    type = si.type;
    switch (si.type) {
        case INTEGER: intval = si.intval; break;
        case NUMBER: numval = si.numval; break;
        case BOOLEAN: boolval = si.boolval; break;
        case OBJECT: objval = si.objval; break;
    }
}
StackItem& StackItem::operator=(const StackItem& si) {
    if (this == &si)
        return *this;
    type = si.type;
    switch (si.type) {
        case INTEGER: intval = si.intval; break;
        case NUMBER: numval = si.numval; break;
        case BOOLEAN: boolval = si.boolval; break;
        case OBJECT: objval = si.objval; break;
    }
    return *this;
}

const string StackItem::toString() const {
    switch (type) {
        case INTEGER: {
            return to_string(intval);
        } break;
        case NUMBER: {
            if (fmod(numval,1) == 0)
                return to_string((int)numval);
            return to_string(numval);
        } break;
        case OBJECT: return objval->toString();
        case BOOLEAN: return boolval ? "true":"false";
        case NIL: return "(nil)";
    }
    return "(nil)";
}

bool StackItem::lessThan(StackItem& si) {
    switch (si.type) {
        case INTEGER: {
            switch (type) {
                case INTEGER: return intval < si.intval;
                case NUMBER: return  numval < si.intval;
                case BOOLEAN: return boolval < si.intval;
                case OBJECT: return false;
            }
        } break;
        case BOOLEAN: {
            switch (type) {
                case INTEGER: return intval < si.boolval;
                case NUMBER: return  numval < si.boolval;
                case BOOLEAN: return boolval < si.boolval;
                case OBJECT: false;
            }
        } break;
        case NUMBER: {
            switch (type) {
                case INTEGER: return intval < si.numval;
                case NUMBER:  return  numval < si.numval;
                case BOOLEAN: return boolval < si.numval;
                case OBJECT: false;
            }
        } break;
        case OBJECT: {
        switch (type) {
                case INTEGER: return false;
                case NUMBER: return  false;
                case BOOLEAN: return false;
                case OBJECT: {
                    if (objval->type == STRING && si.objval->type == STRING)
                        return strcmp(objval->strval->data(), si.objval->strval->data()) < 0;
                }
            }
        } break;
    }
    return false;
}
bool StackItem::equals(StackItem& rhs) {
    if (type != rhs.type)
        return false;
    switch (type) {
        case INTEGER: return intval == rhs.intval;
        case NUMBER:  return numval == rhs.numval;
        case BOOLEAN: return boolval == rhs.boolval;
        case NIL:     return true;
        case OBJECT:  return objval->equals(rhs.objval);
    }
    return false;
}
StackItem& StackItem::add(StackItem& rhs) {
    double v = rhs.type == INTEGER ? rhs.intval:rhs.numval;
    switch (type) {
        case INTEGER: {
            intval += v;
        } break;
        case NUMBER: {
            numval += v;
        } break;
        case BOOLEAN: {
            boolval += v;
        } break;
    }
    return *this;
}
StackItem& StackItem::sub(StackItem& rhs) {
    if (rhs.type == STRING) {
        return *this;
    } else {
        double v = rhs.type == INTEGER ? rhs.intval:rhs.numval;
        switch (type) {
            case INTEGER: {
                intval -= v;
            } break;
            case NUMBER: {
                numval -= v;
            } break;
            case BOOLEAN: {
                boolval -= v;
            } break;
        }
    }
    return *this;
}
StackItem& StackItem::mul(StackItem& rhs) {
    if (rhs.type == STRING) {
        return *this;
    } else if (type == STRING && rhs.type == INTEGER) {
        string* ns = new string(*objval->strval);
        for (int i = 1; i < rhs.numval; i++) {
            *ns += (*objval->strval);
        }
        objval->strval = ns;
        return *this;
    } else {
        double v = rhs.type == INTEGER ? rhs.intval:rhs.numval;
        switch (type) {
            case INTEGER: {
                intval *= v;
            } break;
            case NUMBER: {
                numval *= v;
            } break;
            case BOOLEAN: {
                boolval *= v;
            } break;
        }
    }
    return *this;
}
StackItem& StackItem::div(StackItem& rhs) {
    if (rhs.type == STRING) {
        return *this;
    } else {
        double v = rhs.type == INTEGER ? rhs.intval:rhs.numval;
        switch (type) {
            case INTEGER: {
                intval /= v;
            } break;
            case NUMBER: {
                numval /= v;
            } break;
            case BOOLEAN: {
                boolval /= v;
            } break;
        }
    }
    return *this;
}
StackItem& StackItem::mod(StackItem& rhs) {
    if (rhs.type == STRING) {
        return *this;
    } else {
        numval = fmod(numval,rhs.numval); 
    }
    return *this;
}

StackItem& StackItem::setInt(int val) {
    intval = val;
    return *this;
}

StackItem& StackItem::setDouble(double val) {
    numval = val;
    return *this;
}

StackItem& StackItem::setBool(bool val) {
    boolval = val;
    return *this;
}
unsigned  int StackItem::hashCode(int M) const {
    switch (type) {
        case INTEGER: return intval % M;
        case NUMBER:  return fmod(numval, M);
        case OBJECT: {
            return objval->hashCode(M);
        }
        default:
            break;
    }
    return 1337 % M;
}
const int StackItem::asInt() const {
    if (type == NUMBER)
        return (int)numval;
    return intval;
}
const double StackItem::asDouble() const {
    if (type == INTEGER) 
        return (double)intval;
    return numval;
}
const bool StackItem::asBool() const {
    return boolval;
}
GCItem* StackItem::asObject() {
    return objval;
}
