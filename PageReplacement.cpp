#include "PageReplacement.h"
#include "FIFO.h"
#include "LRU.h"
#include "Clock.h"

std::unique_ptr<PageReplacement> createPolicy(
    const std::string& policy,
    size_t capacity
) {
    if (policy == "fifo") {
        return std::unique_ptr<PageReplacement>(new FIFO(capacity));
    }

    if (policy == "lru") {
        return std::unique_ptr<PageReplacement>(new LRU(capacity));
    }

    if (policy == "clock") {
        return std::unique_ptr<PageReplacement>(new Clock(capacity));
    }
    return nullptr;
}
