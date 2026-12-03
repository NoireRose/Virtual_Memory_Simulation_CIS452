#include "Clock.h"

Clock::Clock(size_t capacity) {
    this->capacity = capacity;
    hand = 0;
}

bool Clock::access(uint64_t page_num) {

    // Check if the page is already in memory.
    for (size_t i = 0; i < pages.size(); i++) {
        if (pages[i].page_num == page_num) {
            pages[i].referenced = true;
            return false;
        }
    }

    // A page fault occurred.
    if (pages.size() < capacity) {
        pages.push_back({page_num, true});
        return true;
    }

    // Find a page that can be replaced.
    while (pages[hand].referenced) {
        pages[hand].referenced = false;
        hand = (hand + 1) % capacity;
    }

    // Replace the selected page.
    pages[hand].page_num = page_num;
    pages[hand].referenced = true;

    hand = (hand + 1) % capacity;

    return true;
}
