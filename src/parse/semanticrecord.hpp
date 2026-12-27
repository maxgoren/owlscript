#ifndef semanticrecord_hpp
#define semanticrecord_hpp

struct astnode;
void cleanUpAST(astnode* n);

class SemanticRecord {
    private:
        astnode* node;
    public: 
        explicit SemanticRecord(astnode* item = nullptr) noexcept : node(item) { } 
        SemanticRecord(const SemanticRecord& item) = delete;
        SemanticRecord& operator=(const SemanticRecord& item) = delete;
        SemanticRecord(SemanticRecord&& other) noexcept {
            node = other.node;
            other.node = nullptr;
        }    
        SemanticRecord& operator=(SemanticRecord&& other) noexcept {
            if (this != &other) {
                if (node != nullptr) {
                    cleanUpAST(node);
                }
                node = other.node;
                other.node = nullptr;
            }
            return *this;
        }
        ~SemanticRecord() {
            if (node != nullptr) {
                cleanUpAST(node);
            }
        }
        astnode* release() noexcept {
            astnode* tmp = node;
            node = nullptr;
            return tmp;
        }
        astnode* get() const noexcept { return node; }
        astnode* operator->() const noexcept { return node; }
};


#endif