#include "common/mempool/MemPool.hpp"
#include "common/mempool/MemChunk.hpp"
#include <storm/Error.hpp>
#include <storm/Memory.hpp>

MemPool::MemPool() {
}

MemPool::~MemPool() {
    for (uint32_t i = this->m_memchunks.Count(); i > 0; i--) {
        delete this->m_memchunks[i - 1];
    }
}

size_t MemPool::BlockSize() {
    return this->m_blockSize;
}

int32_t MemPool::Contains(void* ptr) {
    auto count = this->m_memchunks.Count();

    for (uint32_t i = 0; i < count; i++) {
        if (this->m_memchunks[i]->Contains(ptr)) {
            return true;
        }
    }

    return false;
}

void MemPool::Init(size_t blockSize, size_t chunkSize) {
    STORM_ASSERT(this->m_memchunks.Count() == 0);

    this->m_numBlocks = chunkSize / blockSize;
    this->m_blockSize = blockSize;
    this->m_chunkSize = this->m_numBlocks * this->m_blockSize;
}

void* MemPool::MemAlloc() {
    auto count = this->m_memchunks.Count();

    // If chunks already exist, try to allocate off of one of them
    for (uint32_t i = 0; i < count; i++) {
        auto mem = this->m_memchunks[i]->MemAlloc();

        if (mem) {
            return mem;
        }
    }

    // No chunks exist, or all existing chunks are full
    // Create a new chunk and allocate off of it
    this->m_memchunks.SetCount(count + 1);

    auto chunk = STORM_NEW(MemChunk)(this->m_blockSize, this->m_chunkSize);
    this->m_memchunks[count] = chunk;

    return chunk->MemAlloc();
}

int32_t MemPool::MemFree(void* ptr) {
    auto count = this->m_memchunks.Count();

    for (uint32_t i = 0; i < count; i++) {
        auto chunk = this->m_memchunks[i];

        if (chunk->Contains(ptr)) {
            chunk->MemFree(ptr);
            return true;
        }
    }

    STORM_ASSERT(!"This should never happen!");
    return false;
}

size_t MemPool::NumBlocks() {
    size_t total = 0;

    for (uint32_t i = this->m_memchunks.Count(); i > 0; i--) {
        total += this->m_memchunks[i - 1]->NumBlocks();
    }

    return total;
}
