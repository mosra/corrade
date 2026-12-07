#ifndef Corrade_Utility_System_h
#define Corrade_Utility_System_h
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

/** @file
 * @brief Namespace @ref Corrade::Utility::System
 */

#include <cstddef>

#include "Corrade/Containers/Containers.h"
#include "Corrade/Utility/visibility.h"

namespace Corrade { namespace Utility {

/**
@brief System utilities

This library is built if `CORRADE_WITH_UTILITY` is enabled when building
Corrade. To use this library with CMake, request the `Utility` component of the
`Corrade` package and link to the `Corrade::Utility` target.

@code{.cmake}
find_package(Corrade REQUIRED Utility)

# ...
target_link_libraries(your-app PRIVATE Corrade::Utility)
@endcode

See also @ref building-corrade and @ref corrade-cmake for more information.
*/
namespace System {

/**
@brief Whether the application runs in a sandboxed environment
@m_since_latest

Returns @cpp true @ce if running on @ref CORRADE_TARGET_IOS "iOS",
@ref CORRADE_TARGET_ANDROID "Android", as a
@ref CORRADE_TARGET_APPLE "macOS" app bundle,
@ref CORRADE_TARGET_WINDOWS_RT "Windows Phone/Store" application or in a
browser through @ref CORRADE_TARGET_EMSCRIPTEN "Emscripten", @cpp false @ce
otherwise.
*/
CORRADE_UTILITY_EXPORT bool isSandboxed();

/** @brief Sleep for given time */
CORRADE_UTILITY_EXPORT void sleep(std::size_t ms);

#if defined(CORRADE_TARGET_LINUX) || (defined(CORRADE_TARGET_WINDOWS) && !defined(CORRADE_TARGET_WINDOWS_RT)) || defined(DOXYGEN_GENERATING_OUTPUT)
/**
@brief Memory usage query result
@m_since_latest

Returned by @ref memoryUsage().
@partialsupport Available only on @ref CORRADE_TARGET_LINUX "Linux" and non-RT
    @ref CORRADE_TARGET_WINDOWS "Windows" platforms.
@experimental
*/
class MemoryUsage {
    public:
        /**
         * @brief Size of virtual memory used, in bytes
         *
         * The size includes also all mapped and reserved memory.
         */
        std::size_t virtualSize() { return _virtualSize; }

    private:
        /* Doxygen, who asked you to put the memoryUsage() function into the
           class docs?! */
        #ifndef DOXYGEN_GENERATING_OUTPUT
        /* MSVC needs the export macro here as well */
        friend CORRADE_UTILITY_EXPORT Containers::Optional<MemoryUsage> memoryUsage();
        #endif

        /* The constructor is private and there are getter functions instead of
           this being a plain struct to make it easier to rename and add or
           remove fields -- not sure what all should be exposed here yet */
        explicit MemoryUsage(std::size_t virtualSize): _virtualSize{virtualSize} {}

        std::size_t _virtualSize;
};

/**
@brief Query current process memory usage
@m_since_latest

Note that accuracy of the returned values depends on the system, page size used
by the process and other factors. Similarly, the query itself may potentially
affect the memory usage report due to overhead from text parsing or iterating
through virtual memory regions. As such the query is meant mainly for
informational purposes, not for tracking the exact size of used memory.

If an error occurs, which can happen on Linux if `/proc/self/stat` is
inaccessible due to overly restrictive VMs for example, prints a message to
@ref Error and returns @ref Containers::NullOpt.
@partialsupport Available only on @ref CORRADE_TARGET_LINUX "Linux" and non-RT
    @ref CORRADE_TARGET_WINDOWS "Windows" platforms.
@experimental
*/
CORRADE_UTILITY_EXPORT Containers::Optional<MemoryUsage> memoryUsage();
#endif

}}}

#endif
