#include "common/MemPool.hpp"
#include "test/Test.hpp"
#include <cstdint>
#include <cstring>

TEST_CASE("MemPool::MemPool", "[mempool]") {
    SECTION("constructs new mem pool") {
        MemPool pool;
        CHECK(pool.m_memchunks.Count() == 0);
    }
}

TEST_CASE("MemPool::Init", "[mempool]") {
    SECTION("inits mem pool") {
        MemPool pool;
        pool.Init(16, 16 << 10);
        CHECK(pool.m_blockSize == 16);
        CHECK(pool.m_numBlocks == 1024);
        CHECK(pool.m_chunkSize == 16 << 10);
    }

    SECTION("truncates chunk size to a multiple of block size") {
        MemPool pool;
        pool.Init(16, 40);
        CHECK(pool.m_blockSize == 16);
        CHECK(pool.m_numBlocks == 2);
        CHECK(pool.m_chunkSize == 32);
    }
}

TEST_CASE("MemPool::Contains", "[mempool]") {
    SECTION("returns 0 for an empty pool") {
        MemPool pool;
        pool.Init(16, 32);

        int stackVar = 0;
        CHECK(pool.Contains(nullptr) == 0);
        CHECK(pool.Contains(&stackVar) == 0);
    }

    SECTION("identifies pointers across multiple chunks") {
        MemPool pool;
        pool.Init(16, 32);

        auto ptr1 = pool.MemAlloc();
        auto ptr2 = pool.MemAlloc();
        auto ptr3 = pool.MemAlloc();

        REQUIRE(pool.m_memchunks.Count() == 2);

        int32_t stackVar = 0;
        CHECK(pool.Contains(ptr1) == 1);
        CHECK(pool.Contains(ptr2) == 1);
        CHECK(pool.Contains(ptr3) == 1);
        CHECK(pool.Contains(&stackVar) == 0);
        CHECK(pool.Contains(nullptr) == 0);
    }
}

TEST_CASE("MemPool::MemAlloc", "[mempool]") {
    SECTION("allocates pointer to new free memory") {
        MemPool pool;
        pool.Init(16, 16 << 10);

        auto ptr = pool.MemAlloc();
        REQUIRE(ptr != nullptr);
        CHECK(pool.m_memchunks.Count() == 1);
    }

    SECTION("allocates distinct blocks and grows new chunks when exhausted") {
        MemPool pool;
        pool.Init(16, 32);

        auto ptr1 = pool.MemAlloc();
        auto ptr2 = pool.MemAlloc();
        REQUIRE(ptr1 != nullptr);
        REQUIRE(ptr2 != nullptr);
        REQUIRE(ptr1 != ptr2);
        CHECK(pool.m_memchunks.Count() == 1);

        auto ptr3 = pool.MemAlloc();
        REQUIRE(ptr3 != nullptr);
        REQUIRE(ptr3 != ptr1);
        REQUIRE(ptr3 != ptr2);
        CHECK(pool.m_memchunks.Count() == 2);

        std::memset(ptr1, 0x11, 16);
        std::memset(ptr2, 0x22, 16);
        std::memset(ptr3, 0x33, 16);
        CHECK(static_cast<uint8_t*>(ptr1)[0] == 0x11);
        CHECK(static_cast<uint8_t*>(ptr1)[15] == 0x11);
        CHECK(static_cast<uint8_t*>(ptr2)[0] == 0x22);
        CHECK(static_cast<uint8_t*>(ptr2)[15] == 0x22);
        CHECK(static_cast<uint8_t*>(ptr3)[0] == 0x33);
        CHECK(static_cast<uint8_t*>(ptr3)[15] == 0x33);
    }
}

TEST_CASE("MemPool::MemFree", "[mempool]") {
    SECTION("frees allocated pointer and reuses it without growing chunks") {
        MemPool pool;
        pool.Init(16, 32);

        auto ptr1 = pool.MemAlloc();
        auto ptr2 = pool.MemAlloc();
        REQUIRE(pool.m_memchunks.Count() == 1);

        CHECK(pool.MemFree(ptr1) == 1);

        auto reused = pool.MemAlloc();
        CHECK(reused == ptr1);
        CHECK(pool.m_memchunks.Count() == 1);

        CHECK(pool.MemFree(ptr2) == 1);
        CHECK(pool.MemFree(reused) == 1);
    }

    SECTION("frees pointers belonging to multiple chunks") {
        MemPool pool;
        pool.Init(16, 32);

        auto ptr1 = pool.MemAlloc();
        auto ptr2 = pool.MemAlloc();
        auto ptr3 = pool.MemAlloc();
        auto ptr4 = pool.MemAlloc();
        REQUIRE(pool.m_memchunks.Count() == 2);

        CHECK(pool.MemFree(ptr3) == 1);
        CHECK(pool.MemFree(ptr1) == 1);

        auto reuseFirstChunk = pool.MemAlloc();
        auto reuseSecondChunk = pool.MemAlloc();
        CHECK(reuseFirstChunk == ptr1);
        CHECK(reuseSecondChunk == ptr3);
        CHECK(pool.m_memchunks.Count() == 2);

        CHECK(pool.MemFree(ptr2) == 1);
        CHECK(pool.MemFree(ptr4) == 1);
        CHECK(pool.MemFree(reuseFirstChunk) == 1);
        CHECK(pool.MemFree(reuseSecondChunk) == 1);
    }
}
