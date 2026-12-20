#include "common/mempool/MemChunk.hpp"
#include <cstdint>
#include <storm/Memory.hpp>

struct MemBlock {
    void* next;
};

MemChunk::MemChunk(size_t blockSize, size_t chunkSize) {
    this->m_blockSize = blockSize;
    this->m_numBlocks = chunkSize / blockSize;
    this->m_chunkSize = this->m_blockSize * this->m_numBlocks;

    void* data = STORM_ALLOC(this->m_chunkSize);
    this->m_memblocks = data;
    this->m_free = data;

    auto bytes = static_cast<char*>(data);
    auto last = bytes + this->m_chunkSize - this->m_blockSize;

    while (bytes < last) {
        auto block = reinterpret_cast<MemBlock*>(bytes);

        // Drop a pointer to the next block
        block->next = bytes + this->m_blockSize;

        // Move to the next block
        bytes += this->m_blockSize;
    }

    // Drop null pointer in last block
    auto lastBlock = reinterpret_cast<MemBlock*>(bytes);
    lastBlock->next = nullptr;
}

MemChunk::~MemChunk() {
    STORM_FREE(this->m_memblocks);
}

bool MemChunk::Contains(void* ptr) {
    auto addr = reinterpret_cast<uintptr_t>(ptr);
    auto base = reinterpret_cast<uintptr_t>(this->m_memblocks);

    return addr >= base && addr < base + this->m_chunkSize;
}

void* MemChunk::MemAlloc() {
    auto block = reinterpret_cast<MemBlock*>(this->m_free);

    if (block) {
        this->m_free = block->next;
        this->m_numBlocks--;
        return static_cast<void*>(block);
    }

    return nullptr;
}

void MemChunk::MemFree(void* ptr) {
    auto block = reinterpret_cast<MemBlock*>(ptr);

    block->next = this->m_free;
    this->m_free = block;

    this->m_numBlocks++;
}

size_t MemChunk::NumBlocks() {
    return this->m_numBlocks;
}
