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
#ifndef NOMLIB_CORE_LOG_TYPES_HPP
#define NOMLIB_CORE_LOG_TYPES_HPP

#include <ostream>

/// \brief SDL-independent logging categories and priorities.
///
/// \remarks Legacy category values mirror SDL2's logging enumeration values.
/// nomlib-specific categories are appended after SDL's custom category.
/// SDL2Logger verifies the parity at compile time.
///
/// \note The category enumeration is intentionally outside of the nom
/// namespace, for the sake of preserving legacy code and convenience.
enum
{
  /// \brief Default log category.
  ///
  /// \deprecated Legacy identifier; prefer a category matching your purpose.
  NOM = 19, // SDL_LOG_CATEGORY_CUSTOM

  NOM_LOG_CATEGORY_APPLICATION,
  NOM_LOG_CATEGORY_ERROR,
  NOM_LOG_CATEGORY_ASSERT,
  NOM_LOG_CATEGORY_SYSTEM,
  NOM_LOG_CATEGORY_AUDIO,
  NOM_LOG_CATEGORY_VIDEO,
  NOM_LOG_CATEGORY_RENDER,
  NOM_LOG_CATEGORY_ACTION,
  NOM_LOG_CATEGORY_ACTION_PLAYER,
  NOM_LOG_CATEGORY_ACTION_QUEUE,
  NOM_LOG_CATEGORY_EVENT,
  NOM_LOG_CATEGORY_TEST,
  NOM_LOG_CATEGORY_GUI,
  NOM_LOG_CATEGORY_MEMORY,
  NOM_LOG_CATEGORY_MEMORY_TOTALS,
  NOM_LOG_CATEGORY_STATES,

  NOM_LOG_CATEGORY_TRACE,
  NOM_LOG_CATEGORY_TRACE_AUDIO,
  NOM_LOG_CATEGORY_TRACE_FONTS,
  NOM_LOG_CATEGORY_TRACE_VIDEO,
  NOM_LOG_CATEGORY_TRACE_RENDER,
  NOM_LOG_CATEGORY_TRACE_GUI,
  NOM_LOG_CATEGORY_TRACE_EVENT,
  NOM_LOG_CATEGORY_TRACE_STATES,
  NOM_LOG_CATEGORY_TRACE_SYSTEM,
  NOM_LOG_CATEGORY_TRACE_UNIT_TEST,
  NOM_LOG_CATEGORY_TRACE_ACTION,
  /// \brief Custom logging category reserved for application-level use:
  /// \code
  /// enum { MYAPP_CATEGORY = NOM_LOG_CATEGORY_CUSTOM };
  /// \endcode
  NOM_LOG_CATEGORY_CUSTOM,

  // New categories stay after the legacy custom sentinel.
  NOM_LOG_CATEGORY_GAME,
  NOM_LOG_CATEGORY_TRACE_GRAPHICS,
  NOM_LOG_CATEGORY_GRAPHICS,
  /// \brief Number of category priority slots, one past the last category.
  NOM_LOG_CATEGORY_COUNT
};

namespace nom {

/// \brief Standard logging priorities, matching SDL_LOG_PRIORITY values.
enum LogPriority
{
  NOM_LOG_PRIORITY_VERBOSE = 1,
  NOM_LOG_PRIORITY_DEBUG,
  NOM_LOG_PRIORITY_INFO,
  NOM_LOG_PRIORITY_WARN,
  NOM_LOG_PRIORITY_ERROR,
  NOM_LOG_PRIORITY_CRITICAL,
  NOM_LOG_PRIORITIES
};

/// \brief Human-friendly descriptions of the logging priorities.
extern const char* const log_priority_prefixes[NOM_LOG_PRIORITIES];

/// \brief Write one value to a logging output stream.
template <typename Type>
void write_log_value( std::ostream& out, const Type& f )
{
  out << f;
}

} // namespace nom

#endif // include guard defined
