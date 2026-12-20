#include "common/MemPool.hpp"
#include "test/Test.hpp"
#include <cstdint>
#include <cstring>

TEST_CASE("MemPool::MemPool", "[mempool]") {
    SECTION("constructs new mem pool with zero available blocks") {
        MemPool pool;
        CHECK(pool.NumBlocks() == 0);
    }
}

TEST_CASE("MemPool::Init", "[mempool]") {
    SECTION("inits mem pool") {
        MemPool pool;
        pool.Init(16, 16 << 10);
        CHECK(pool.BlockSize() == 16);
        CHECK(pool.NumBlocks() == 0);

        auto ptr = pool.MemAlloc();
        REQUIRE(ptr != nullptr);
        CHECK(pool.NumBlocks() == 1023);
    }

    SECTION("truncates chunk size to a multiple of block size") {
        MemPool pool;
        pool.Init(16, 40);
        CHECK(pool.BlockSize() == 16);
        CHECK(pool.NumBlocks() == 0);

        auto ptr1 = pool.MemAlloc();
        REQUIRE(ptr1 != nullptr);
        CHECK(pool.NumBlocks() == 1);

        auto ptr2 = pool.MemAlloc();
        REQUIRE(ptr2 != nullptr);
        CHECK(pool.NumBlocks() == 0);

        auto ptr3 = pool.MemAlloc();
        REQUIRE(ptr3 != nullptr);
        CHECK(pool.NumBlocks() == 1);
    }
}

TEST_CASE("MemPool::BlockSize", "[mempool]") {
    SECTION("returns configured block size") {
        MemPool pool;
        pool.Init(64, 256);
        CHECK(pool.BlockSize() == 64);
    }
}

TEST_CASE("MemPool::NumBlocks", "[mempool]") {
    SECTION("tracks free blocks across multiple chunks") {
        MemPool pool;
        pool.Init(16, 32);
        CHECK(pool.NumBlocks() == 0);

        auto ptr1 = pool.MemAlloc();
        CHECK(pool.NumBlocks() == 1);

        auto ptr2 = pool.MemAlloc();
        CHECK(pool.NumBlocks() == 0);

        auto ptr3 = pool.MemAlloc();
        CHECK(pool.NumBlocks() == 1);

        CHECK(pool.MemFree(ptr1) == 1);
        CHECK(pool.NumBlocks() == 2);

        CHECK(pool.MemFree(ptr2) == 1);
        CHECK(pool.NumBlocks() == 3);

        CHECK(pool.MemFree(ptr3) == 1);
        CHECK(pool.NumBlocks() == 4);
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

        REQUIRE(pool.NumBlocks() == 1);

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
        CHECK(pool.NumBlocks() == 1023);
    }

    SECTION("allocates distinct blocks and grows new chunks when exhausted") {
        MemPool pool;
        pool.Init(16, 32);

        auto ptr1 = pool.MemAlloc();
        auto ptr2 = pool.MemAlloc();
        REQUIRE(ptr1 != nullptr);
        REQUIRE(ptr2 != nullptr);
        REQUIRE(ptr1 != ptr2);
        CHECK(pool.NumBlocks() == 0);

        auto ptr3 = pool.MemAlloc();
        REQUIRE(ptr3 != nullptr);
        REQUIRE(ptr3 != ptr1);
        REQUIRE(ptr3 != ptr2);
        CHECK(pool.NumBlocks() == 1);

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
        REQUIRE(pool.NumBlocks() == 0);

        CHECK(pool.MemFree(ptr1) == 1);
        CHECK(pool.NumBlocks() == 1);

        auto reused = pool.MemAlloc();
        CHECK(reused == ptr1);
        CHECK(pool.NumBlocks() == 0);

        CHECK(pool.MemFree(ptr2) == 1);
        CHECK(pool.MemFree(reused) == 1);
        CHECK(pool.NumBlocks() == 2);
    }

    SECTION("frees pointers belonging to multiple chunks") {
        MemPool pool;
        pool.Init(16, 32);

        auto ptr1 = pool.MemAlloc();
        auto ptr2 = pool.MemAlloc();
        auto ptr3 = pool.MemAlloc();
        auto ptr4 = pool.MemAlloc();
        REQUIRE(pool.NumBlocks() == 0);

        CHECK(pool.MemFree(ptr3) == 1);
        CHECK(pool.MemFree(ptr1) == 1);
        CHECK(pool.NumBlocks() == 2);

        auto reuseFirstChunk = pool.MemAlloc();
        auto reuseSecondChunk = pool.MemAlloc();
        CHECK(reuseFirstChunk == ptr1);
        CHECK(reuseSecondChunk == ptr3);
        CHECK(pool.NumBlocks() == 0);

        CHECK(pool.MemFree(ptr2) == 1);
        CHECK(pool.MemFree(ptr4) == 1);
        CHECK(pool.MemFree(reuseFirstChunk) == 1);
        CHECK(pool.MemFree(reuseSecondChunk) == 1);
        CHECK(pool.NumBlocks() == 4);
    }
}
