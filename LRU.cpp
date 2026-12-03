#include "LRU.h"
#include <algorithm>

LRU::LRU(size_t capacity) {
    this->capacity = capacity;
}

bool LRU::access(uint64_t page_num) {

    // Check if the page is already in memory.
    auto it = std::find(pages.begin(), pages.end(), page_num);

    if (it != pages.end()) {

        // Move the recently used page to the front.
        pages.erase(it);
        pages.push_front(page_num);

        return false;
    }

    // A page fault occurred.
    if (pages.size() == capacity) {
        pages.pop_back();
    }

    // Add the new page to the front.
    pages.push_front(page_num);

    return true;
}
