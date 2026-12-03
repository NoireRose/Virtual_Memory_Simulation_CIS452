#include "FIFO.h"
#include <algorithm>

FIFO::FIFO(size_t capacity) {
    this->capacity = capacity;
}

bool FIFO::access(uint64_t page_num) {

    // Check if the page is already in memory.
    if (std::find(pages.begin(), pages.end(), page_num) != pages.end()) {
        return false;
    }

    // A page fault occurred.
    if (pages.size() == capacity) {
        pages.pop_front();
    }

    // Add the new page.
    pages.push_back(page_num);

    return true;
}
