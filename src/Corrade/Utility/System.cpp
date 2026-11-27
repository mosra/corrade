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

#include "System.h"

#if defined(CORRADE_TARGET_LINUX) || (defined(CORRADE_TARGET_WINDOWS) && !defined(CORRADE_TARGET_WINDOWS_RT))
#include "Corrade/Containers/Optional.h"
#include "Corrade/Utility/Assert.h"
#endif
#ifdef CORRADE_TARGET_LINUX
#include "Corrade/Containers/Array.h"
#include "Corrade/Containers/String.h"
#include "Corrade/Utility/Path.h"
#include "Corrade/Utility/String.h"
#endif

#ifdef CORRADE_TARGET_APPLE
#include <cstdlib> /* std::getenv() */
#endif
#ifndef CORRADE_TARGET_WINDOWS
#include <unistd.h> /* usleep() */
#else
#include <windows.h> /* Sleep() */
#endif
#if defined(CORRADE_TARGET_WINDOWS) && !defined(CORRADE_TARGET_WINDOWS_RT)
#include <psapi.h> /* GetProcessMemoryInfo() */
#endif

namespace Corrade { namespace Utility { namespace System {

#ifdef CORRADE_TARGET_LINUX
using namespace Containers::Literals;
#endif

bool isSandboxed() {
    #if defined(CORRADE_TARGET_IOS) || defined(CORRADE_TARGET_ANDROID) || defined(CORRADE_TARGET_EMSCRIPTEN) || defined(CORRADE_TARGET_WINDOWS_RT)
    return true;
    #elif defined(CORRADE_TARGET_APPLE)
    return std::getenv("APP_SANDBOX_CONTAINER_ID");
    #else
    return false;
    #endif
}

void sleep(const std::size_t ms) {
    #ifndef CORRADE_TARGET_WINDOWS
    usleep(ms*1000);
    #else
    Sleep(ms);
    #endif
}

#if defined(CORRADE_TARGET_LINUX) || (defined(CORRADE_TARGET_WINDOWS) && !defined(CORRADE_TARGET_WINDOWS_RT))
Containers::Optional<MemoryUsage> memoryUsage() {
    /* Linux. Of course there's no sane API and we're parsing a *text file*.
       Which also means it's bad enough already and we don't really need to
       bother with something like unnecessary allocations or whatever. */
    #ifdef CORRADE_TARGET_LINUX
    constexpr Containers::StringView file = "/proc/self/stat"_s;
    const Containers::Optional<Containers::String> stat = Path::readString(file);
    /* If this fails, /proc/self/stat is inaccessible. This might happen for
       similar reasons as why Path::executableLocation() may fail, see the
       comment there for more info. */
    if(!stat) {
        Error{} << "Utility::System::memoryUsage(): can't read" << file;
        return {};
    }

    /* According to https://man.archlinux.org/man/proc_pid_stat.5.en, virtual
       memory size is column 23 starting from 1, so 0-based index 22. Older
       kernel versions report less columns but there should be at least those,
       and we also expect the number to parse correctly. Can't really verify
       failures, so an assert it is. */
    Containers::Array<Containers::StringView> split = stat->split(' ');
    CORRADE_INTERNAL_ASSERT(split.size() > 22);
    std::size_t size;
    CORRADE_INTERNAL_ASSERT_OUTPUT(String::parseDecimal(split[22], size));
    return MemoryUsage{size};

    /* Windows has an API. It's YELLING AT ME but what can I do. The fields
       also are named weird, according to https://stackoverflow.com/a/64166 the
       one containing virtual memory usage is PrivateUsage that is only in the
       _EX struct, however https://learn.microsoft.com/en-us/windows/win32/api/psapi/ns-psapi-process_memory_counters_ex
       says that on currently relevant Windows versions (i.e., not Win7) this
       is exposed in PagefileUsage as well so I don't need to do any nasty
       casting anymore. */
    #elif defined(CORRADE_TARGET_WINDOWS) && !defined(CORRADE_TARGET_WINDOWS_RT)
    PROCESS_MEMORY_COUNTERS counters;
    /* The handle returned by GetCurrentProcess() doesn't need to be closed
       after: https://learn.microsoft.com/en-us/windows/win32/api/processthreadsapi/nf-processthreadsapi-getcurrentprocess */
    CORRADE_INTERNAL_ASSERT_OUTPUT(GetProcessMemoryInfo(GetCurrentProcess(), &counters, sizeof(PROCESS_MEMORY_COUNTERS)));
    return MemoryUsage{counters.PagefileUsage};
    #else
    #error mosra messed up, typical
    #endif
}
#endif

}}}
