/*
    This file is part of Corrade.

    Copyright © 2007, 2008, 2009, 2010, 2011, 2012, 2013, 2014, 2015, 2016,
                2017, 2018, 2019, 2020, 2021, 2022, 2023, 2024, 2025, 2026
              Vladimír Vondruš <mosra@centrum.cz>

    Permission is hereby granted, free of charge, to any person obtaining a
    copy of this software and associated documentation files (the "Software"),
    to deal in the Software without restriction, including without limitation
    the rights to use, copy, modify, merge, publish, distribute, sublicense,
    and/or sell copies of the Software, and to permit persons to whom the
    Software is furnished to do so, subject to the following conditions:

    The above copyright notice and this permission notice shall be included
    in all copies or substantial portions of the Software.

    THE SOFTWARE IS PROVIDED "AS IS", WITHOUT WARRANTY OF ANY KIND, EXPRESS OR
    IMPLIED, INCLUDING BUT NOT LIMITED TO THE WARRANTIES OF MERCHANTABILITY,
    FITNESS FOR A PARTICULAR PURPOSE AND NONINFRINGEMENT. IN NO EVENT SHALL
    THE AUTHORS OR COPYRIGHT HOLDERS BE LIABLE FOR ANY CLAIM, DAMAGES OR OTHER
    LIABILITY, WHETHER IN AN ACTION OF CONTRACT, TORT OR OTHERWISE, ARISING
    FROM, OUT OF OR IN CONNECTION WITH THE SOFTWARE OR THE USE OR OTHER
    DEALINGS IN THE SOFTWARE.
*/

#include "Corrade/TestSuite/Tester.h"
#include "Corrade/Utility/System.h"

#if defined(CORRADE_TARGET_LINUX) || (defined(CORRADE_TARGET_WINDOWS) && !defined(CORRADE_TARGET_WINDOWS_RT))
#include "Corrade/Containers/Array.h"
#include "Corrade/Containers/Optional.h"
#include "Corrade/Containers/ScopeGuard.h"
#include "Corrade/Containers/String.h"
#include "Corrade/TestSuite/Compare/Numeric.h"
#include "Corrade/Utility/Path.h"
#include "Corrade/Utility/String.h"
/** @todo clean this up once the never-reallocating growable allocator exists
    that would do virtual memory reserving internally without having to include
    nasty headers */
#ifdef CORRADE_TARGET_LINUX
#include <sys/mman.h> /* mmap() */
#endif
#ifdef CORRADE_TARGET_WINDOWS
#include <windows.h> /* VirtualAlloc() */
#endif

#include "configure.h"
#endif

/* No __has_feature on GCC: https://gcc.gnu.org/bugzilla/show_bug.cgi?id=60512
   Using a dedicated macro instead: https://stackoverflow.com/a/34814667 */
#ifdef __has_feature
#if __has_feature(address_sanitizer)
#define _CORRADE_UTILITY_SANITIZER_ENABLED
#endif
#endif
#ifdef __SANITIZE_ADDRESS__
#define _CORRADE_UTILITY_SANITIZER_ENABLED
#endif

namespace Corrade { namespace Utility { namespace Test { namespace {

struct SystemTest: TestSuite::Tester {
    explicit SystemTest();

    void isSandboxed();
    void sleep();
    #if defined(CORRADE_TARGET_LINUX) || (defined(CORRADE_TARGET_WINDOWS) && !defined(CORRADE_TARGET_WINDOWS_RT))
    void memoryUsage();
    void memoryUsageMapped();
    void memoryUsageReserved();
    #endif
};

SystemTest::SystemTest() {
    addTests({&SystemTest::isSandboxed,
              &SystemTest::sleep,
              #if defined(CORRADE_TARGET_LINUX) || (defined(CORRADE_TARGET_WINDOWS) && !defined(CORRADE_TARGET_WINDOWS_RT))
              &SystemTest::memoryUsage,
              &SystemTest::memoryUsageMapped,
              &SystemTest::memoryUsageReserved,
              #endif
              });
}

void SystemTest::isSandboxed() {
    #if defined(CORRADE_TARGET_ANDROID) || defined(CORRADE_TARGET_IOS) || defined(CORRADE_TARGET_EMSCRIPTEN) || defined(CORRADE_TARGET_WINDOWS_RT) || defined(CORRADE_TESTSUITE_TARGET_XCTEST)
    CORRADE_VERIFY(System::isSandboxed());
    #else
    CORRADE_VERIFY(!System::isSandboxed());
    #endif
}

void SystemTest::sleep() {
    System::sleep(5);

    /* Just test that it doesn't crash, can't test much else */
    CORRADE_VERIFY(true);
}

#if defined(CORRADE_TARGET_LINUX) || (defined(CORRADE_TARGET_WINDOWS) && !defined(CORRADE_TARGET_WINDOWS_RT))
void SystemTest::memoryUsage() {
    Containers::Optional<System::MemoryUsage> before = System::memoryUsage();
    CORRADE_VERIFY(before);
    CORRADE_VERIFY(before->virtualSize());

    /* On Linux this is picking an arbitrary column from a text file,
       cross-check with the human-readable file */
    #ifdef CORRADE_TARGET_LINUX
    {
        const Containers::Optional<Containers::String> status = Path::readString("/proc/self/status");
        CORRADE_VERIFY(status);
        std::size_t found = 0;
        for(Containers::StringView line: status->split('\n')) {
            if(!line.hasPrefix("VmSize:"))
                continue;
            line = line.exceptPrefix("VmSize:").trimmedPrefix();
            CORRADE_VERIFY(String::parseDecimal(line.prefix(line.find(' ').begin()), found));
            break;
        }
        CORRADE_VERIFY(found);

        /* Allow for some minor difference as the query itself allocated and
           thus could change the result, and for rounding errors */
        CORRADE_COMPARE_WITH(found,
            before->virtualSize()/1024,
            TestSuite::Compare::around(4));
    }
    #endif

    /* Allocate an 8 MB string to verify the usage increases appropriately.
       Since, unlike e.g. Array<char>, this is a deinlined call, the optimizer
       shouldn't do anything stupid like reordering it after the
       System::memoryUsage() call below and ruining the result. */
    Containers::String string{NoInit, 8*1024*1024 - 1};

    Containers::Optional<System::MemoryUsage> after = System::memoryUsage();
    CORRADE_VERIFY(after);
    CORRADE_VERIFY(after->virtualSize());

    CORRADE_INFO("Memory usage:" << before->virtualSize()/1024 << "kB before," << after->virtualSize()/1024 << "kB after");

    /* The reported size should increase roughly as much. Give it a 32 kB
       slack, should be enough headroom even on systems with larger default
       pages. On Android (the emulator at least) it increases the usage by
       whole 10 MB instead of 8, so have a larger delta, on Windows it's also
       slightly coarser as there it additionally depends on debug heap being
       present or not, etc. */
    #ifdef CORRADE_TARGET_ANDROID
    std::size_t delta = 3*1024*1024;
    #elif defined(CORRADE_TARGET_WINDOWS)
    std::size_t delta = 80*1024;
    #else
    std::size_t delta = 32*1024;
    #endif
    CORRADE_COMPARE_WITH(after->virtualSize(),
        before->virtualSize() + string.size(),
        TestSuite::Compare::around(delta));

    /* Freeing the array to verify the current usage is reported, and not
       peak */
    string = {};
    Containers::Optional<System::MemoryUsage> finally = System::memoryUsage();
    CORRADE_VERIFY(finally);
    CORRADE_VERIFY(finally->virtualSize());

    /* We should go roughly back to the original size. If we're running under
       ASan, it likely won't free anything. */
    #ifdef CORRADE_TARGET_ANDROID
    CORRADE_EXPECT_FAIL("On Android the freed memory seems to be kept around.");
    #endif
    #ifdef _CORRADE_UTILITY_SANITIZER_ENABLED
    CORRADE_EXPECT_FAIL("Running under AddressSanitizer, freed memory is kept around for use-after-free detection.");
    #endif
    CORRADE_COMPARE_WITH(finally->virtualSize(),
        before->virtualSize(),
        TestSuite::Compare::around(32*1024));
}

void SystemTest::memoryUsageMapped() {
    CORRADE_VERIFY(Path::make(SYSTEM_WRITE_TEST_DIR));
    const Containers::String filename = Path::join(SYSTEM_WRITE_TEST_DIR, "mappedFile");
    if(Path::exists(filename))
        CORRADE_VERIFY(Path::remove(filename));

    Containers::Optional<System::MemoryUsage> before = System::memoryUsage();
    CORRADE_VERIFY(before);
    CORRADE_VERIFY(before->virtualSize());

    Containers::Optional<Containers::Array<char, Path::MapDeleter>> mappedFile = Path::mapWrite(Path::join(SYSTEM_WRITE_TEST_DIR, "mappedFile"), 8*1024*1024);
    CORRADE_VERIFY(mappedFile);

    /* The virtual size should include also the memory-mapped file, not just
       regular allocations */
    Containers::Optional<System::MemoryUsage> after = System::memoryUsage();
    CORRADE_VERIFY(after);
    CORRADE_COMPARE_WITH(after->virtualSize(),
        before->virtualSize() + 8*1024*1024,
        TestSuite::Compare::around(32*1024));
}

void SystemTest::memoryUsageReserved() {
    Containers::Optional<System::MemoryUsage> before = System::memoryUsage();
    CORRADE_VERIFY(before);
    CORRADE_VERIFY(before->virtualSize());

    /** @todo clean this up once the never-reallocating growable allocator
        exists that would do this internally without having to include nasty
        headers */
    #ifdef CORRADE_TARGET_LINUX
    void* memory = mmap(nullptr, 8*1024*1024, PROT_NONE, MAP_PRIVATE|MAP_ANONYMOUS, -1, 0);
    CORRADE_VERIFY(memory != MAP_FAILED);
    Containers::ScopeGuard unmap{memory, [](void* memory) {
        CORRADE_INTERNAL_ASSERT_OUTPUT(munmap(memory, 8*1024*1024) == 0);
    }};
    #elif defined(CORRADE_TARGET_WINDOWS)
    void* memory = VirtualAlloc(nullptr, 8*1024*1024, MEM_RESERVE, PAGE_NOACCESS);
    CORRADE_VERIFY(memory);
    Containers::ScopeGuard unmap{memory, [](void* memory) {
        CORRADE_INTERNAL_ASSERT_OUTPUT(VirtualFree(memory, 0, MEM_RELEASE));
    }};
    #else
    #error mosra messed up
    #endif

    /* The virtual size should include also the reserved but unused memory, not
       just regular allocations */
    Containers::Optional<System::MemoryUsage> after = System::memoryUsage();
    CORRADE_VERIFY(after);
    CORRADE_COMPARE_WITH(after->virtualSize(),
        before->virtualSize() + 8*1024*1024,
        TestSuite::Compare::around(32*1024));
}
#endif

}}}}

CORRADE_TEST_MAIN(Corrade::Utility::Test::SystemTest)
