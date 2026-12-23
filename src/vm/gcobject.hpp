#ifndef gcobject_hpp
#define gcobject_hpp

static const int MAX_LOCAL = 128;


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
    GCObject* prev; // only used by Activation records to allow O(1) unlinking & recycling of non-escaping closure ARs
    GCObject(CollectType t = ITEM) {
        kind = t;
        marked = WHITE;
        next = nullptr;
        prev = nullptr;
    }
    virtual ~GCObject() { }
};


#endif