#ifndef COMMON_MEMPOOL_MEM_POOL_HPP
#define COMMON_MEMPOOL_MEM_POOL_HPP

#include <cstdint>
#include <cstdlib>
#include <storm/Array.hpp>

class MemChunk;

class MemPool {
    public:
    // Member variables
    TSFixedArray<MemChunk*> m_memchunks;
    size_t m_chunkSize;
    size_t m_blockSize;
    size_t m_numBlocks;

    // Member functions
    MemPool();
    ~MemPool();
    int32_t Contains(void* ptr);
    void Init(size_t blockSize, size_t chunkSize);
    void* MemAlloc();
    int32_t MemFree(void* ptr);
};

#endif
