#ifndef FIFO_H
#define FIFO_H

#include "PageReplacement.h"
#include <deque>

class FIFO : public PageReplacement {
private:
    size_t capacity;
    std::deque<uint64_t> pages;

public:
    FIFO(size_t capacity);

    bool access(uint64_t page_num) override;
};

#endif
