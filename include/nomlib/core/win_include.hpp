/******************************************************************************

  nomlib - C++14 cross-platform game engine

Copyright (c) 2013, 2014, 2025, 2026
Jeffrey Carpenter <i8degrees@gmail.com>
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
#ifndef NOMLIB_CORE_WIN_INCLUDE_HPP
#define NOMLIB_CORE_WIN_INCLUDE_HPP

// IMPORTANT(JEFF): Replace all instances of <windows.h> used inside nomlib
// with this header file -- <nomlib/core/win_include.h>
//
// Always include this header file *before* any third-party headers that may
// pull in <windows.h> on their own.
#if defined(_WIN32) || defined(_WIN64)

#include <windows.h>

// ============================================================================
// Undefine common global macros that frequently collide with C++ codebases
// ============================================================================

// GDI & Graphics collisions (from <wingdi.h>)
#ifdef RGB
  #undef RGB
#endif

// Logging & Error enum collisions (from <wingdi.h> / <winerror.h>)
#ifdef ERROR
  #undef ERROR
#endif

// Legacy 16-bit pointer keywords (from <minwindef.h>)
#ifdef near
  #undef near
#endif

#ifdef far
  #undef far
#endif

// Common method/enum name collisions
#ifdef DELETE
  #undef DELETE
#endif

#ifdef IN
  #undef IN
#endif

#ifdef OUT
  #undef OUT
#endif

#ifdef GetMessage
  #undef GetMessage
#endif

#ifdef CreateWindow
  #undef CreateWindow
#endif

#ifdef Yield
  #undef Yield
#endif

#endif // _WIN32 || _WIN64
#endif // NOMLIB_CORE_WIN_INCLUDE_HPP

