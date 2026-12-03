
#ifndef PAGE_REPLACEMENT_H
#define PAGE_REPLACEMENT_H

#include <cstdint>
#include <cstddef>
#include <memory>
#include <string>

class PageReplacement {
public:
    virtual ~PageReplacement() {}

    // Returns true if the page caused a page fault.
    virtual bool access(uint64_t page_num) = 0;
};

std::unique_ptr<PageReplacement> createPolicy(
    const std::string& policy,
    size_t capacity
);

#endif

