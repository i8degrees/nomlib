/******************************************************************************

  nomlib - C++11 cross-platform game engine

Copyright (c) 2013, 2014 Jeffrey Carpenter <i8degrees@gmail.com>
All rights reserved.

Redistribution and use in source and binary forms, with or without
modification, are permitted provided that the following conditions are met:

1. Redistributions of source code must retain the above copyright notice, this
   list of conditions and the following disclaimer.
2. Redistributions in binary form must reproduce the above copyright notice,
   this list of conditions and the following disclaimer in the documentation
   and/or other materials provided with the distribution.

THIS SOFTWARE IS PROVIDED BY THE COPYRIGHT HOLDERS AND CONTRIBUTORS "AS IS" AND
ANY EXPRESS OR IMPLIED WARRANTIES, INCLUDING, BUT NOT LIMITED TO, THE IMPLIED
WARRANTIES OF MERCHANTABILITY AND FITNESS FOR A PARTICULAR PURPOSE ARE
DISCLAIMED. IN NO EVENT SHALL THE COPYRIGHT OWNER OR CONTRIBUTORS BE LIABLE FOR
ANY DIRECT, INDIRECT, INCIDENTAL, SPECIAL, EXEMPLARY, OR CONSEQUENTIAL DAMAGES
(INCLUDING, BUT NOT LIMITED TO, PROCUREMENT OF SUBSTITUTE GOODS OR SERVICES;
LOSS OF USE, DATA, OR PROFITS; OR BUSINESS INTERRUPTION) HOWEVER CAUSED AND
ON ANY THEORY OF LIABILITY, WHETHER IN CONTRACT, STRICT LIABILITY, OR TORT
(INCLUDING NEGLIGENCE OR OTHERWISE) ARISING IN ANY WAY OUT OF THE USE OF THIS
SOFTWARE, EVEN IF ADVISED OF THE POSSIBILITY OF SUCH DAMAGE.

******************************************************************************/
#ifndef NOMLIB_CORE_MACROS_HPP
#define NOMLIB_CORE_MACROS_HPP

#include <memory>

#include "nomlib/config.hpp"

// Note that the following are just the general-purpose (engine-wide) macros.
// Other major sources of macro definitions: nomlib/config.hpp, nomlib/types.hpp,
// nomlib/core/platforms.hpp.

#define NOM_DYN_SHARED_PTR_CAST(type, expr) \
  ( std::dynamic_pointer_cast<type>(expr) )

#define NOM_DYN_PTR_CAST(type, expr) \
  ( dynamic_cast<type>(expr) )

#define NOM_SCAST(type, expression) static_cast<type>(expression)
#define NOM_CCAST(type, expression) const_cast<type>(expression)

#define NOM_ENDL(reserved) ( std::cout << std::endl )
#define NOM_DASHED_ENDL(reserved) ( std::cout << "---" << std::endl )

#define NOM_DELETE_PTR(var) \
  if(var != nullptr) { \
    delete var; \
    var = nullptr; \
  }

#define NOM_DELETE_SMART_PTR(var) \
  if(var != nullptr) var.reset();

#define NOM_DELETE_VOID_PTR(var) \
  if(var != nullptr) { \
    free(var); \
    var = nullptr; \
  }

// A macro declaration from gtest_prod.h for allowing internal access into
// private parts of a class. (I prefer not to include the framework's header
// files path into our main project namespace).
#define NOM_GTEST_FRIEND(test_case_name, test_name)\
friend class test_case_name##_##test_name##_Test

#define NOM_ARRAY_COUNT(arr) \
  ( sizeof(arr) / sizeof((arr)[0]) )

// This allows us to set explicit breakpoints in our code, for use with
// debuggers, such as gdb. This should be sparingly used, and should never
// be left in the code base once we are finished debugging.
#if defined(NOM_DEBUG)
  #if defined(_MSC_VER)
    // Microsoft Visual C++
    #define DEBUG_BREAK() __debugbreak()
  #elif defined(__clang__)
    // Clang (Check this before GCC because Clang also defines __GNUC__)
    #if __has_builtin(__builtin_debugtrap)
      #define DEBUG_BREAK() __builtin_debugtrap()
    #else
      #define DEBUG_BREAK() __builtin_trap()
    #endif
  #elif defined(__GNUC__) || defined(__GNUG__)
    // GNU Compiler Collection (GCC)
    #if defined(__i386__) || defined(__x86_64__)
        #define DEBUG_BREAK() __asm__ volatile("int3")
    #elif defined(__arm__) || defined(__aarch64__)
        #define DEBUG_BREAK() __asm__ volatile("brk #0")
    #else
        #define DEBUG_BREAK() __builtin_trap()
    #endif
  #else
    // Fallback for unknown compilers
    #include <signal.h>
    #if defined(SIGTRAP)
        #define DEBUG_BREAK() raise(SIGTRAP)
    #else
        #define DEBUG_BREAK() raise(SIGABRT)
    #endif
#endif
#endif // NOM_DEBUG

// A macro declaration from gtest_prod.h for allowing internal access into
// private parts of a class. (I prefer not to include the framework's header
// files path into our main project namespace).
#define NOM_GTEST_FRIEND(test_case_name, test_name)\
friend class test_case_name##_##test_name##_Test

#endif // include guard defined
