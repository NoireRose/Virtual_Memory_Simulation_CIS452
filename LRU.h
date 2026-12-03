#ifndef LRU_H
#define LRU_H

#include "PageReplacement.h"
#include <list>

class LRU : public PageReplacement {
private:
    size_t capacity;
    std::list<uint64_t> pages;

public:
    LRU(size_t capacity);

    bool access(uint64_t page_num) override;
};

#endif
