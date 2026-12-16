#ifndef gcobject_hpp
#define gcobject_hpp


enum CollectType {
    AR, FUNC, ITEM
};

enum GCMarkPhase {
    WHITE, GREY, BLACK
};

struct GCObject {
    GCMarkPhase marked;
    CollectType kind;
    GCObject* next;
    GCObject(CollectType t = ITEM) {
        kind = t;
        marked = WHITE;
        next = nullptr;
    }
    virtual ~GCObject() { }
};


#endif