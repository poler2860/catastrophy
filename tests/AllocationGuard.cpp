#include "AllocationGuard.h"

#include <atomic>
#include <cstdlib>
#include <new>

namespace
{
    thread_local bool guarded = false;
    std::atomic<int>  violations { 0 };

    void note() noexcept
    {
        if (guarded)
            violations.fetch_add (1, std::memory_order_relaxed);
    }

    void* allocate (std::size_t n)
    {
        note();
        if (void* p = std::malloc (n != 0 ? n : 1))
            return p;
        throw std::bad_alloc();
    }

    void* allocateAligned (std::size_t n, std::align_val_t a)
    {
        note();
        const auto align = static_cast<std::size_t> (a);
        const auto size  = ((n != 0 ? n : 1) + align - 1) / align * align;
        if (void* p = std::aligned_alloc (align, size))
            return p;
        throw std::bad_alloc();
    }

    void release (void* p) noexcept
    {
        if (p != nullptr)
            note();
        std::free (p);
    }
}

namespace cp::test
{
    ScopedAllocationGuard::ScopedAllocationGuard()  { guarded = true; }
    ScopedAllocationGuard::~ScopedAllocationGuard() { guarded = false; }

    int  allocationViolations()      { return violations.load(); }
    void resetAllocationViolations() { violations.store (0); }
}

void* operator new (std::size_t n)                         { return allocate (n); }
void* operator new[] (std::size_t n)                       { return allocate (n); }
void* operator new (std::size_t n, std::align_val_t a)     { return allocateAligned (n, a); }
void* operator new[] (std::size_t n, std::align_val_t a)   { return allocateAligned (n, a); }

void operator delete (void* p) noexcept                                       { release (p); }
void operator delete[] (void* p) noexcept                                     { release (p); }
void operator delete (void* p, std::size_t) noexcept                          { release (p); }
void operator delete[] (void* p, std::size_t) noexcept                        { release (p); }
void operator delete (void* p, std::align_val_t) noexcept                     { release (p); }
void operator delete[] (void* p, std::align_val_t) noexcept                   { release (p); }
void operator delete (void* p, std::size_t, std::align_val_t) noexcept        { release (p); }
void operator delete[] (void* p, std::size_t, std::align_val_t) noexcept      { release (p); }
