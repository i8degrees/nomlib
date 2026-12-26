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
#ifndef NOMLIB_SYSTEM_INIT_HPP
#define NOMLIB_SYSTEM_INIT_HPP

#include <iostream>

#include "export.hpp"
#include "nomlib/config.hpp"

namespace nom {

// Forward declarations
class ColorDatabase;

/// \brief Class interface for accessing global color resources
///
/// \see  nom::ColorDatabase.
/// \see Inspired by http://docs.wxwidgets.org/trunk/classwx_system_settings.html
class NOM_EXPORT SystemColors
{
  public:
    /// \brief Get the status of the global color database.
    static bool initialized( void );

    /// \brief Create the global color database.
    static void initialize( void );

    /// \brief Get an object reference to the global color database.
    ///
    /// \returns The object reference to the global color database.
    ///
    /// \remarks This method call will automatically initialize the color
    /// database if it is not yet initialized.
    static ColorDatabase& colors( void );

    /// \brief Destructor.
    static void shutdown( void );

  private:
    /// \brief The global color database for use by the engine and end-user.
    static std::unique_ptr<ColorDatabase> colors_;

    /// \brief Track object's state in order to ensure one-time initialization.
    static bool initialized_;
};

/// \brief An enumeration of initialization options for explicitly specifying
/// which subsystems to start upon a call to nom::init or
/// nom::init_third_party(flags).
enum InitHints: nom::uint32
{
  SDL2 = 0x1,
  SDL2_IMAGE = 0x2,
  SDL2_TTF = 0x4,

  /// \brief Initialize all third-party libraries: SDL2_IMAGE, SDL2, SDL2_TTF
  DefaultInit = 0,
  /// Keep the caller's working directory rather than switching to the executable's directory.
  NO_CHDIR = 0x8
};

/// \brief Initialize third party libraries.
///
/// \remarks This method is called within nom::init with the value of
/// nom::InitHints::DefaultInit.
///
/// \note The order in which the SDL libraries are initialized is, as-follows:
/// SDL2_IMAGE, SDL2, SDL2_TTF. Failure of any one of these libraries will halt
/// the execution.
///
/// \todo Rename method to init_engine?
NOM_EXPORT bool init_third_party( uint32 flags );

/// \brief An enumeration of initialization outcomes.
enum class InitResult
{
  Ready,
  Help,
  Version,
  Error
};

/// \brief Parse nomlib command-line options without initializing subsystems.
///
/// Help, version, and parsing errors return before the working directory is
/// changed or third-party libraries are initialized. Unknown arguments are
/// ignored so the application can parse them itself.
NOM_EXPORT InitResult parse_command_line( int argc, char* argv[],
                                          std::ostream& out,
                                          std::ostream& err );

/// \brief Initialize the engine and report command-line status.
///
/// `--priority LEVEL` and `--priority=LEVEL` set every logging category to
/// LEVEL. Accepted values are VERBOSE, DEBUG, INFO, WARN, ERROR, and
/// CRITICAL, case-insensitively. Selecting VERBOSE or DEBUG disables console
/// rate limiting unless `--ratelimit` is also given. `--ratelimit SECONDS`
/// and `--ratelimit=SECONDS` set the shared console rate-limit window to
/// 1-999 seconds. `--no-ratelimit` disables console rate limiting for any
/// priority. Invalid or missing values return Error.
NOM_EXPORT InitResult init( int argc, char* argv[], std::ostream& out,
                            std::ostream& err );

/// \brief Initialize selected subsystems with optional NO_CHDIR behavior.
NOM_EXPORT InitResult init( int argc, char* argv[], std::ostream& out,
                            std::ostream& err, uint32 flags );

/// \brief Initialize the engine using standard output and error streams.
///
/// Returns true only for `InitResult::Ready`; it never exits the process.
/// Help, version, and error results therefore return false after writing
/// status output.
NOM_EXPORT bool init( int argc, char* argv[] );
NOM_EXPORT bool init( int argc, char* argv[], uint32 flags );

/// \brief Shutdown the engine.
///
/// \remarks The order of shutdown starts with freeing global (static) engine
/// caches (such as the system fonts cache) and ends with shutting down
/// third-party libraries in their respective order (SDL2_ttf, SDL2_image, SDL2).
///
/// \fixme If we use objects that utilize SDL2_ttf (nom::TrueTypeFont), we crash
/// with a segfault (11) if we do not use atexit with this function call, because
/// ResourceCache<Font> needs to be destructed *last*. I *think* if we
/// implemented some sort of reference counting, as is done in SFML's sf::Font
/// class, we may resolve the issue all together, since we could check the
/// actual ref count within our custom deleter (see nom::priv::TTF_FreeFont).
///
/// \todo Rename to nom_quit.
NOM_EXPORT void quit( void );

} // namespace nom

#endif // include guard defined
