#ifndef semanticrecord_hpp
#define semanticrecord_hpp

template <class T>
class SemanticRecord {
    private:
        T* node;
    public: 
        explicit SemanticRecord(T* item = nullptr) noexcept : node(item) { } 
        SemanticRecord(const SemanticRecord& item) = delete;
        SemanticRecord& operator=(const SemanticRecord& item) = delete;
        SemanticRecord(SemanticRecord&& other) noexcept {
            node = other.node;
            other.node = nullptr;
        }    
        SemanticRecord& operator=(SemanticRecord&& other) noexcept {
            if (this != &other) {
                if (node != nullptr) {
                    cleanUp(node);
                }
                node = other.node;
                other.node = nullptr;
            }
            return *this;
        }
        ~SemanticRecord() {
            if (node != nullptr) {
                cleanUp(node);
            }
        }
        T* release() noexcept {
            T* tmp = node;
            node = nullptr;
            return tmp;
        }
        T* get() const noexcept { return node; }
        T* operator->() const noexcept { return node; }
        T& operator*() const noexcept { return *node; }
};


#endif