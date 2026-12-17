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
#ifndef NOMLIB_CORE_CONSOLE_LOGGER_HPP
#define NOMLIB_CORE_CONSOLE_LOGGER_HPP

#include "export.hpp"

#include "nomlib/core/ConsoleOutput.hpp"
#include "nomlib/core/LogTypes.hpp"

#include <chrono>
#include <cstddef>
#include <sstream>
#include <string>

namespace nom {

/// \brief Category & priority based logging to a console stream.
///
/// \brief SDL-independent category and priority based console logger.
///
/// \remarks This is the SDL-independent counterpart of nom::SDL2Logger: it
/// derives from nom::ConsoleOutput for colored output and uses the SDL-free
/// category and priority enumerations in LogTypes.hpp. Unlike
/// SDL2's logger, the category priority table is owned here, so nomlib's
/// custom categories are not constrained by SDL's fixed-size table.
///
/// \see [SDL2 Logging API](https://wiki.libsdl.org/SDL2/CategoryLog)
class NOM_EXPORT ConsoleLogger: public ConsoleOutput
{
  public:
    typedef ConsoleLogger self_type;

    /// \brief Set the logging priority of a log category.
    ///
    /// \param cat A NOM_LOG_CATEGORY_* enumeration value.
    /// \param prio A LogPriority enumeration value.
    static void set_priority( int cat, LogPriority prio );

    /// \brief Get the logging priority of a log category.
    static LogPriority priority( int cat );

    /// \brief Set the logging priority of every log category.
    static void set_all_priorities( LogPriority prio );

    /// \brief Restore the default logging priorities of all categories.
    static void reset_priorities();

    /// \brief Set the shared console message cap per rolling window (default 3).
    ///
    /// \remarks Applies across categories, streams, and both console backends,
    /// including traces at WARN or lower. ERROR and CRITICAL bypass the cap.
    /// Zero disables limiting. Setting the cap clears the recent history.
    /// Configuration and message admission are thread-safe.
    static void set_rate_limit( std::size_t messages_per_window );

    /// \brief Get the shared console cap per window, or zero when disabled.
    static std::size_t rate_limit();

    /// \brief Set the shared rolling rate-limit window (default 60 seconds).
    /// The window must be positive. Changing it clears recent message history.
    static void set_rate_limit_window( std::chrono::seconds window );

    /// \brief Get the shared rolling rate-limit window.
    static std::chrono::seconds rate_limit_window();

    /// \brief Log one message with a category and priority.
    static void message( int cat, LogPriority prio, const char* text );

    /// \brief Default constructor; NOM category at INFO priority.
    ConsoleLogger();

    /// \brief Construct a logging object.
    ///
    /// \param cat A NOM_LOG_CATEGORY_* enumeration value.
    /// \param prio A LogPriority enumeration value.
    ConsoleLogger( int cat, LogPriority prio );

    /// \brief Construct a logging object with a custom output stream.
    ///
    /// \param os std::cerr, std::cout, std::ofstream, etc.
    ConsoleLogger( std::ostream& os, int cat, LogPriority prio );

    ~ConsoleLogger() override;

    /// \brief Write one or more log messages to the output stream.
    template <typename Type, typename ... Args>
    void write( const Type& f, const Args& ... rest )
    {
      this->write( f );
      this->write( " " );
      this->write( rest... );
    }

    /// \brief Write a log message to the output stream.
    template <typename Type>
    void write( const Type& f )
    {
      nom::write_log_value( this->os_, f );
    }

    void write( uint8_t f );

    /// \brief Write nothing.
    void write();

    /// \brief Get the logging category.
    int category() const;

    /// \brief Get the logging priority level.
    LogPriority priority() const;

    /// \brief Get the log message stream.
    std::ostringstream& output_stream();

  public:
    ConsoleLogger( const self_type& rhs ) = delete;
    self_type& operator =( const self_type& rhs ) = delete;

  private:
    /// \brief Write the priority prefix and buffered message to out_.
    void flush();

    int category_;
    LogPriority priority_;
    std::ostringstream os_;

    ConsoleLogger( ConsoleLogger&& rhs ) = delete;
    ConsoleLogger& operator =( ConsoleLogger&& rhs ) = delete;
};

} // namespace nom

#endif // include guard defined
