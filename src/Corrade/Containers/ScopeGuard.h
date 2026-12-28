#ifndef Corrade_Containers_ScopeGuard_h
#define Corrade_Containers_ScopeGuard_h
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
 * @brief Class @ref Corrade::Containers::ScopeGuard
 */

#include "Corrade/Tags.h"
#include "Corrade/Containers/Function.h"

namespace Corrade { namespace Containers {

/**
@brief Scope guard

Use it to call arbitrary close/destroy/exit functions at the end of scope.
Useful when you have many early returns and want to ensure the exit function
gets called every time. Example:

@snippet Containers.cpp ScopeGuard-usage

For convenience with simple C APIs that operate with a pointer-like or integer
handle such as @ref std::fclose() or the POSIX
@m_class{m-doc-external} [close()](https://man.archlinux.org/man/close.3p),
there is a overload taking a handle and a function directly so you don't need
to wrap it in a lambda:

@snippet Containers.cpp ScopeGuard-usage-handle

@section Containers-ScopeGuard-deferred Deferred guard creation

Using the @relativeref{Corrade,NoCreate} tag it's possible to create an empty
instance that's populated later by moving another object over it, for example
to have a conditional guard:

@snippet Containers.cpp ScopeGuard-deferred

<b></b>

@m_class{m-block m-success}

@par Single-header version
    This class is also available as a single-header, dependency-less
    [CorradeScopeGuard.h](https://github.com/mosra/magnum-singles/tree/master/CorradeScopeGuard.h)
    library in the Magnum Singles repository for easier integration into your
    projects. See @ref corrade-singles for more information.
*/
class ScopeGuard {
    public:
        /** @brief Constructor */
        explicit ScopeGuard(Containers::Function<void()>&& deleter) noexcept: _deleter{Utility::move(deleter)} {}

        #ifdef CORRADE_MSVC2015_COMPATIBILITY
        /* Without this, free functions cannot be passed. Having just
           ScopeGuard(void(*deleter)()) would be ambiguous for non-capturing
           lambdas. So have to enable the overload only for function pointers
           but not lambdas. See ScopeGuardTest::function() and lambda() for a
           repro case.  */
        template<class Deleter, typename std::enable_if<std::is_convertible<Deleter, void(*)()>::value && !std::is_empty<Deleter>::value, int>::type = 0> explicit ScopeGuard(Deleter deleter) noexcept: _deleter{static_cast<void(*)()>(deleter)} {}
        #endif

        /** @brief Construct with an explicit handle and deleter function */
        template<class T, class Deleter> explicit ScopeGuard(T handle, Deleter deleter): _deleter{[handle, deleter]{
            deleter(handle);
        }} {}

        /**
         * @brief Construct without creating a guard
         * @m_since_latest
         *
         * The constructed instance is equivalent to a moved-from state. Move
         * another object over it to make it useful.
         * @see @ref Containers-ScopeGuard-deferred
         */
        explicit ScopeGuard(Corrade::NoCreateT) noexcept: _deleter{} {}

        /** @brief Copying is not allowed */
        ScopeGuard(const ScopeGuard&) = delete;

        /**
         * @brief Move constructor
         * @m_since_latest
         */
        ScopeGuard(ScopeGuard&& other) noexcept: _deleter{Utility::move(other._deleter)} {
            /* The Function move constructor doesn't guarantee that the other
               instance becomes empty if it's trivially copyable so we have to
               ensure that here instead */
            other._deleter = {};
        }

        /** @brief Copying is not allowed */
        ScopeGuard& operator=(const ScopeGuard&) = delete;

        /**
         * @brief Move assignment
         * @m_since_latest
         */
        ScopeGuard& operator=(ScopeGuard&& other) noexcept {
            Utility::swap(_deleter, other._deleter);
            return *this;
        }

        /**
         * @brief Release the deleter ownership
         *
         * Causes the deleter passed in constructor to not get called on
         * destruction. The instance is then equivalent to a moved-out state.
         */
        void release() { _deleter = nullptr; }

        /**
         * @brief Destructor
         *
         * Executes the deleter passed in constructor. Does nothing if
         * @ref release() has been called.
         */
        ~ScopeGuard() {
            if(_deleter)
                _deleter();
        }

    private:
        Containers::Function<void()> _deleter;
};

}}

#endif
