#ifndef CLOCK_H
#define CLOCK_H

#include "PageReplacement.h"
#include <vector>

class Clock : public PageReplacement {
private:
    struct Frame {
        uint64_t page_num;
        bool referenced;
    };

    size_t capacity;
    size_t hand;
    std::vector<Frame> pages;

public:
    Clock(size_t capacity);

    bool access(uint64_t page_num) override;
};

#endif
