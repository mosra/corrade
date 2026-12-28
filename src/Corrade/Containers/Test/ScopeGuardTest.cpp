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

#include "Corrade/Containers/ScopeGuard.h"
#include "Corrade/TestSuite/Tester.h"

namespace Corrade { namespace Containers { namespace Test { namespace {

struct ScopeGuardTest: TestSuite::Tester {
    explicit ScopeGuardTest();

    void constructNoCreate();
    void constructMove();

    void function();
    void lambda();
    void capturingLambda();
    void handlePointer();
    void handleValue();
    void handleLambda();
    void handleReturningLambda();

    void release();
};

ScopeGuardTest::ScopeGuardTest() {
    addTests({&ScopeGuardTest::constructNoCreate,
              &ScopeGuardTest::constructMove,

              &ScopeGuardTest::function,
              &ScopeGuardTest::lambda,
              &ScopeGuardTest::capturingLambda,
              &ScopeGuardTest::handlePointer,
              &ScopeGuardTest::handleValue,
              &ScopeGuardTest::handleLambda,
              &ScopeGuardTest::handleReturningLambda,

              &ScopeGuardTest::release});
}

void ScopeGuardTest::constructNoCreate() {
    {
        ScopeGuard e{Corrade::NoCreate};
    }

    /* Implicit construction from NoCreateT is not allowed, neither should be
       default construction (because such instance is too easy to create by
       accident but makes no sense, so prevent that) */
    CORRADE_VERIFY(!std::is_convertible<Corrade::NoCreateT, ScopeGuard>::value);
    CORRADE_VERIFY(!std::is_default_constructible<ScopeGuard>::value);
}

void increment(int* value) { ++*value; }

void ScopeGuardTest::constructMove() {
    int v = 0;

    {
        ScopeGuard a{&v, increment};
        CORRADE_COMPARE(v, 0);

        ScopeGuard b = Utility::move(a);
        CORRADE_COMPARE(v, 0);

        ScopeGuard c{Corrade::NoCreate};
        CORRADE_COMPARE(v, 0);

        c = Utility::move(b);
        CORRADE_COMPARE(v, 0);
    }

    /* The deleter should be only called once */
    CORRADE_COMPARE(v, 1);
}

int globalThingy;

void foobar() {
    globalThingy = 1337;
}

void ScopeGuardTest::function() {
    /* On MSVC 2015 this needs a special constructor taking a void(*)() */

    globalThingy = 42;
    {
        ScopeGuard e{foobar};
    }
    CORRADE_COMPARE(globalThingy, 1337);
}

void ScopeGuardTest::lambda() {
    /* On MSVC 2015 the special constructor taking a void(*)() needs to be
       restricted to not take lambdas in order to not be ambiguous */

    globalThingy = 42;
    {
        ScopeGuard e{[]{
            globalThingy = 1337;
        }};
    }
    CORRADE_COMPARE(globalThingy, 1337);
}

void ScopeGuardTest::capturingLambda() {
    int capturedThingy = 42;
    {
        ScopeGuard e{[&capturedThingy] {
            capturedThingy = 1337;
        }};
    }
    CORRADE_COMPARE(capturedThingy, 1337);
}

int fd;
void close(float* value) { *value = 3.14f; }
int closeInt(int) { fd = 42; return 5; }

void ScopeGuardTest::handlePointer() {
    float v = 0.0f;
    {
        ScopeGuard e{&v, close};
    }
    CORRADE_COMPARE(v, 3.14f);
}

void ScopeGuardTest::handleValue() {
    {
        fd = 1337;
        ScopeGuard e{fd, closeInt};
    }
    CORRADE_COMPARE(fd, 42);
}

void ScopeGuardTest::handleLambda() {
    {
        fd = 0;
        ScopeGuard{&fd, [](int* handle) {
            *handle = 7;
        }};
    }
    CORRADE_COMPARE(fd, 7);
}

void ScopeGuardTest::handleReturningLambda() {
    /* This used to not work on MSVC 2015, now it does. Keeping the test for
       catching regressions. */

    {
        fd = 0;
        ScopeGuard{&fd, [](int* handle) {
            *handle = 7;
            return true;
        }};
    }
    CORRADE_COMPARE(fd, 7);
}

void ScopeGuardTest::release() {
    float v = 1.234f;
    {
        ScopeGuard e{&v, close};
        e.release();
    }
    CORRADE_COMPARE(v, 1.234f);
}

}}}}

CORRADE_TEST_MAIN(Corrade::Containers::Test::ScopeGuardTest)
