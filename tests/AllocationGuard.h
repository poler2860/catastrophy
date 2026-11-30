#pragma once

namespace cp::test
{

// While a guard is alive, every operator new/delete on the current thread is counted
// as a violation. Global operator new/delete are replaced in AllocationGuard.cpp.
class ScopedAllocationGuard
{
public:
    ScopedAllocationGuard();
    ~ScopedAllocationGuard();
    ScopedAllocationGuard (const ScopedAllocationGuard&) = delete;
    ScopedAllocationGuard& operator= (const ScopedAllocationGuard&) = delete;
};

int  allocationViolations();
void resetAllocationViolations();

} // namespace cp::test
