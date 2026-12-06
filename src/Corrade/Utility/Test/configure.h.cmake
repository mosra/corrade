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

#define CONTAINERS_STRING_TEST_DIR "${CONTAINERS_STRING_TEST_DIR}"
#define CONFIGURATION_TEST_DIR "${UTILITY_TEST_DIR}/ConfigurationTestFiles/"
#define CONFIGURATION_WRITE_TEST_DIR "${UTILITY_BINARY_TEST_DIR}/ConfigurationTestFiles/"

#define JSON_TEST_DIR "${UTILITY_TEST_DIR}/JsonTestFiles"
#define JSONWRITER_TEST_DIR "${UTILITY_BINARY_TEST_DIR}/JsonWriterTestFiles"

#define PATH_TEST_DIR "${UTILITY_TEST_DIR}/PathTestFiles"
#define PATH_TEST_DIR_SYMLINK "${UTILITY_TEST_DIR}/PathTestFilesSymlink"
#define PATH_TEST_DIR_UTF8 "${UTILITY_TEST_DIR}/PathTestFilesUtf8"
#define PATH_WRITE_TEST_DIR "${UTILITY_BINARY_TEST_DIR}/PathTestFiles"
/* To avoid DirectoryTest and PathTest corrupting each other's written files */
#define DIRECTORY_WRITE_TEST_DIR "${UTILITY_BINARY_TEST_DIR}/DirectoryTestFiles"

#define FORMAT_WRITE_TEST_DIR "${UTILITY_BINARY_TEST_DIR}"
#define RESOURCE_TEST_DIR "${UTILITY_TEST_DIR}/ResourceTestFiles/"

#define FILEWATCHER_WRITE_TEST_DIR "${UTILITY_BINARY_TEST_DIR}/FileWatcherTestFiles"

#define SYSTEM_WRITE_TEST_DIR "${UTILITY_BINARY_TEST_DIR}"

#define TWEAKABLE_TEST_DIR "${UTILITY_TEST_DIR}"
#define TWEAKABLE_WRITE_TEST_DIR "${UTILITY_BINARY_TEST_DIR}/TweakableTestFiles"
