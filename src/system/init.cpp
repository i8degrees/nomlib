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
#include "nomlib/system/init.hpp"

#include <algorithm>
#include <cerrno>
#include <cctype>
#include <chrono>
#include <cstdlib>
#include <cstring>
#include <string>
// Private headers (third-party)
#include <SDL.h>
#include <SDL_image.h>
#include <SDL_ttf.h>

// Private headers
#include "nomlib/core/IObject.hpp"
#include "nomlib/system/File.hpp"
#include "nomlib/version.hpp"

// Private headers (SystemColors)
#include "nomlib/core/unique_ptr.hpp"

// Forward declarations (SystemColors)
#include "nomlib/system/ColorDatabase.hpp"

namespace nom {

// Static initialization
std::unique_ptr<ColorDatabase> SystemColors::colors_ = std::unique_ptr<ColorDatabase>( nullptr );
bool SystemColors::initialized_ = false;

bool SystemColors::initialized( void )
{
  return SystemColors::initialized_;
}

void SystemColors::initialize( void )
{
  // Ensure one-time only initialization
  if( SystemColors::initialized() == false )
  {
    SystemColors::colors_ = nom::make_unique<ColorDatabase>( ColorDatabase() );

    SystemColors::colors_->append_color( "Black", Color4i( 0, 0, 0, 255 ) );
    SystemColors::colors_->append_color( "White", Color4i( 255, 255, 255, 255 ) );
    SystemColors::colors_->append_color( "Red", Color4i( 255, 0, 0, 255 ) );
    SystemColors::colors_->append_color( "Green", Color4i( 0, 255, 0, 255 ) );
    SystemColors::colors_->append_color( "Blue", Color4i( 0, 0, 255, 255 ) );
    SystemColors::colors_->append_color( "Yellow", Color4i( 255, 255, 0, 255 ) );
    SystemColors::colors_->append_color( "Magenta", Color4i( 255, 0, 255, 255 ) );
    SystemColors::colors_->append_color( "Cyan", Color4i( 0, 255, 255, 255 ) );
    SystemColors::colors_->append_color( "Silver", Color4i( 192, 192, 192, 255 ) );
    SystemColors::colors_->append_color( "Purple", Color4i( 128, 0, 128, 255 ) );
    SystemColors::colors_->append_color( "Orange", Color4i( 255, 165, 0, 255 ) );
    SystemColors::colors_->append_color( "LightGray", Color4i( 99, 99, 99, 255 ) );
    SystemColors::colors_->append_color( "Gray", Color4i( 67, 67, 67, 255 ) );
    SystemColors::colors_->append_color( "SkyBlue", Color4i( 110, 144, 190, 255 ) );

    // The default wxWidgets theme colors used on Mac OS X
    SystemColors::colors_->append_color( "WindowBackground", Color4i( 237, 237, 237, 255 ) );
    SystemColors::colors_->append_color( "FocusedWindowTitleBackground", Color4i( 213, 213, 213, 255 ) );

    SystemColors::colors_->append_color( "Tooltip", Color4i( 245, 245, 195, 255 ) );
    SystemColors::colors_->append_color( "TooltipBorder", Color4i( 202, 202, 202, 255 ) );

    SystemColors::colors_->append_color( "ListControlBackground", Color4i( 255, 255, 255, 255 ) );
    SystemColors::colors_->append_color( "ListControlTextSelection", Color4i( 212, 212, 212, 255 ) );
    SystemColors::colors_->append_color( "ListControlRowBackground", Color4i( 255, 255, 255, 255 ) );
    SystemColors::colors_->append_color( "ListControlRowAlternativeBackground", Color4i( 243, 245, 250, 255 ) );

    SystemColors::colors_->append_color( "ScrollBarBackground", Color4i( 194, 194, 194, 255 ) );

    // OS X Aqua color scheme
    SystemColors::colors_->append_color( "WidgetFocusForeground", Color4i( 128, 189, 245, 255 ) );
    SystemColors::colors_->append_color( "WidgetFocusBackground", Color4i( 88, 94, 175, 255 ) );

    // Final Fantasy VIII "TTcards" theme style
    SystemColors::colors_->append_color( "FinalFantasyOuterBorder", Color4i( 41, 41, 41, 255 ) );
    SystemColors::colors_->append_color( "FinalFantasyInnerBorder", Color4i( 133, 133, 133, 255 ) );

    SystemColors::initialized_ = true;
  }
}

ColorDatabase& SystemColors::colors( void )
{
  if( SystemColors::initialized() == false )
  {
    NOM_LOG_INFO( NOM_LOG_CATEGORY_SYSTEM, "Color database was not yet initialized. Initializing..." );
    SystemColors::initialize();
  }

  return *SystemColors::colors_;
}

void SystemColors::shutdown( void )
{
  SystemColors::colors_.reset();  // NULL

  SystemColors::initialized_ = false;
}

bool init_third_party( uint32 flags )
{
  NOM_LOG_TRACE(NOM_LOG_CATEGORY_TRACE_SYSTEM, NOM_LOG_PRIORITY_DEBUG);

  flags &= ~InitHints::NO_CHDIR;
  if( flags == InitHints::DefaultInit )
  {
    flags = InitHints::SDL2_IMAGE | InitHints::SDL2 | InitHints::SDL2_TTF;
  }

  if( flags & InitHints::SDL2_IMAGE )
  {
    if ( IMG_Init ( IMG_INIT_PNG ) != IMG_INIT_PNG )
    {
      NOM_LOG_ERR (NOM_LOG_CATEGORY_SYSTEM, IMG_GetError() );
      return false;
    }
  }

  if( flags & InitHints::SDL2 )
  {
    if ( SDL_Init ( SDL_INIT_VIDEO ) != 0 )
    {
      NOM_LOG_ERR (NOM_LOG_CATEGORY_SYSTEM, SDL_GetError() );
      return false;
    }
  }

  if( flags & InitHints::SDL2_TTF )
  {
    // We must initialize SDL2_ttf on every instance in order to shutdown properly
    // without crashing when ran within nom::GameStates
    if ( TTF_Init () != 0 )
    {
      NOM_LOG_ERR(NOM_LOG_CATEGORY_SYSTEM, TTF_GetError() );
      return false;
    }
  }

  return true;
}

namespace {

bool parse_priority( const char* value, LogPriority& priority )
{
  std::string level( value == nullptr ? "" : value );
  std::transform( level.begin(), level.end(), level.begin(),
                  []( unsigned char c ) {
                    return static_cast<char>( std::toupper( c ) );
                  } );

  if( level == "VERBOSE" ) {
    priority = NOM_LOG_PRIORITY_VERBOSE;
  } else if( level == "DEBUG" ) {
    priority = NOM_LOG_PRIORITY_DEBUG;
  } else if( level == "INFO" ) {
    priority = NOM_LOG_PRIORITY_INFO;
  } else if( level == "WARN" ) {
    priority = NOM_LOG_PRIORITY_WARN;
  } else if( level == "ERROR" ) {
    priority = NOM_LOG_PRIORITY_ERROR;
  } else if( level == "CRITICAL" ) {
    priority = NOM_LOG_PRIORITY_CRITICAL;
  } else {
    return false;
  }

  return true;
}

bool parse_rate_limit( const char* value, std::chrono::seconds& window )
{
  if( value == nullptr || *value == '\0' ||
      !std::all_of( value, value + std::strlen( value ),
                    []( unsigned char c ) { return std::isdigit( c ); } ) ) {
    return false;
  }

  char* end = nullptr;
  errno = 0;
  const long seconds = std::strtol( value, &end, 10 );
  if( errno != 0 || end == value || *end != '\0' || seconds < 1 ||
      seconds > 999 ) {
    return false;
  }

  window = std::chrono::seconds( seconds );
  return true;
}

void print_help( std::ostream& out )
{
  out << "Usage: nomlib [options] [application arguments...]\n"
         "Options:\n"
         "  -h, --help                 Show this help and exit successfully.\n"
         "      --version              Show version information and exit successfully.\n"
         "      --priority LEVEL       Set all logging categories to LEVEL.\n"
         "      --priority=LEVEL       Set all logging categories to LEVEL.\n"
         "                             LEVEL: VERBOSE, DEBUG, INFO, WARN, ERROR, CRITICAL.\n"
         "                             (VERBOSE and DEBUG disable rate limiting unless\n"
         "                             --ratelimit is also specified.)\n"
         "\n"
         "      --ratelimit SECONDS    Set the logging window to 1-999 seconds.\n"
         "      --ratelimit=SECONDS    Set the logging window to 1-999 seconds.\n"
         "      --no-ratelimit         Disable console log rate limiting.\n"
         "\n"
         "(Unknown arguments are left to the application.)\n";
}

struct ParsedCommandLine
{
  InitResult result;
  bool has_priority;
  LogPriority priority;
  bool has_rate_limit;
  std::chrono::seconds rate_limit;
  bool disable_rate_limit;
};

ParsedCommandLine parse_command_line_impl( int argc, char* argv[],
                                            std::ostream& out,
                                            std::ostream& err )
{
  if( argc < 0 || ( argc > 0 && argv == nullptr ) ) {
    err << "Invalid command-line arguments.\n";
    return { InitResult::Error, false, NOM_LOG_PRIORITY_INFO, false,
             std::chrono::seconds( 60 ), false };
  }

  bool wants_help = false;
  bool wants_version = false;
  bool has_priority = false;
  LogPriority priority = NOM_LOG_PRIORITY_INFO;
  bool has_rate_limit = false;
  std::chrono::seconds rate_limit( 60 );
  bool disable_rate_limit = false;

  for( int idx = 1; idx < argc; ++idx ) {
    const char* argument = argv[idx];
    if( argument == nullptr ) {
      continue;
    }
    if( std::strcmp( argument, "--" ) == 0 ) {
      break;
    }

    const char* value = nullptr;
    bool rate_limit_argument = false;
    if( std::strcmp( argument, "-h" ) == 0 ||
        std::strcmp( argument, "--help" ) == 0 ) {
      wants_help = true;
      continue;
    }
    if( std::strcmp( argument, "--version" ) == 0 ) {
      wants_version = true;
      continue;
    }
    if( std::strcmp( argument, "--no-ratelimit" ) == 0 ) {
      disable_rate_limit = true;
      continue;
    }
    if( std::strcmp( argument, "--priority" ) == 0 ) {
      if( idx + 1 >= argc || argv[idx + 1] == nullptr ||
          std::strcmp( argv[idx + 1], "--" ) == 0 ) {
        err << "--priority requires VERBOSE, DEBUG, INFO, WARN, ERROR, or "
               "CRITICAL\n";
        return { InitResult::Error, false, priority, has_rate_limit,
                 rate_limit, disable_rate_limit };
      }
      value = argv[++idx];
    } else if( std::strncmp( argument, "--priority=", 11 ) == 0 ) {
      value = argument + 11;
    } else if( std::strcmp( argument, "--ratelimit" ) == 0 ) {
      rate_limit_argument = true;
      if( idx + 1 >= argc || argv[idx + 1] == nullptr ||
          std::strcmp( argv[idx + 1], "--" ) == 0 ) {
        err << "--ratelimit requires an integer from 1 to 999 seconds\n";
        return { InitResult::Error, has_priority, priority, false,
                 rate_limit, disable_rate_limit };
      }
      value = argv[++idx];
    } else if( std::strncmp( argument, "--ratelimit=", 12 ) == 0 ) {
      rate_limit_argument = true;
      value = argument + 12;
    } else {
      continue;
    }

    if( rate_limit_argument ) {
      if( parse_rate_limit( value, rate_limit ) == false ) {
        err << "Invalid --ratelimit value: " << value
            << ". Expected an integer from 1 to 999 seconds\n";
        return { InitResult::Error, has_priority, priority, false,
                 rate_limit, disable_rate_limit };
      }
      has_rate_limit = true;
      disable_rate_limit = false;
    } else {
      if( parse_priority( value, priority ) == false ) {
        err << "Invalid --priority value: " << value << '\n';
        return { InitResult::Error, false, priority, has_rate_limit,
                 rate_limit, disable_rate_limit };
      }
      has_priority = true;
    }
  }

  if( wants_help ) {
    print_help( out );
    return { InitResult::Help, false, priority, false, rate_limit, false };
  }

  if( wants_version ) {
    std::string build_version = nom::NOM_VERSION.version_string();
    std::string build_vcs = nom::revision();
    std::string build_type = "DYNAMIC";
    std::string postfix = "RELEASE";
#if !defined(NDEBUG)
    postfix = "DEBUG";
#endif
#if defined(NOM_STATIC_DEFINE)
    build_type = "STATIC";
#endif
    out << "nomlib v" << build_version << " git #" << build_vcs << ' '
        << postfix << '|' << build_type << "\n";
    return { InitResult::Version, false, priority, false, rate_limit, false };
  }

  return { InitResult::Ready, has_priority, priority, has_rate_limit,
           rate_limit, disable_rate_limit };
}

void apply_command_line( const ParsedCommandLine& parsed )
{
  if( parsed.has_priority ) {
    ConsoleLogger::set_all_priorities( parsed.priority );
#if defined( NOM_USE_SDL2_LOGGER )
    SDL2Logger::set_logging_priorities( parsed.priority );
#endif
  }
  if( parsed.has_rate_limit ) {
    ConsoleLogger::set_rate_limit_window( parsed.rate_limit );
  }
  if( parsed.disable_rate_limit ||
      ( parsed.has_priority &&
        parsed.priority <= NOM_LOG_PRIORITY_DEBUG &&
        !parsed.has_rate_limit ) ) {
    ConsoleLogger::set_rate_limit( 0 );
  }
}

} // namespace

InitResult parse_command_line( int argc, char* argv[], std::ostream& out,
                               std::ostream& err )
{
  const ParsedCommandLine parsed =
    parse_command_line_impl( argc, argv, out, err );
  if( parsed.result == InitResult::Ready ) {
    apply_command_line( parsed );
  }
  return parsed.result;
}

InitResult init ( int argc, char* argv[], std::ostream& out,
                  std::ostream& err )
{
  return init( argc, argv, out, err, InitHints::DefaultInit );
}

InitResult init( int argc, char* argv[], std::ostream& out,
                 std::ostream& err, uint32 flags )
{
  if( argc < 0 || argv == nullptr || ( argc > 0 && argv[0] == nullptr ) ) {
    err << "Invalid command-line arguments.\n";
    return InitResult::Error;
  }

  const ParsedCommandLine parsed =
    parse_command_line_impl( argc, argv, out, err );
  if( parsed.result != InitResult::Ready ) {
    return parsed.result;
  }

  apply_command_line( parsed );
  NOM_LOG_TRACE(NOM_LOG_CATEGORY_TRACE_SYSTEM, NOM_LOG_PRIORITY_DEBUG);

  if( argc < 1 || argv == nullptr || argv[0] == nullptr ) {
    err << "Could not get program's executable working path.\n";
    return InitResult::Error;
  }

  if( ( flags & InitHints::NO_CHDIR ) == 0 ) {
    nom::File dir;

    // Note that this will always be a POSIX path -- Unix path delimiters -- even
    // on Windows
    const std::string pwd = dir.path( argv[0] );

    if( pwd.length() < 1 )
    {
      NOM_LOG_ERR(NOM_LOG_CATEGORY_SYSTEM, "Could not get program's executable working path (pwd is NULL)." );
      err << "Could not get program's executable working path.\n";
      return InitResult::Error;
    }

    if( dir.set_path ( pwd ) == false )
    {
      NOM_LOG_ERR(NOM_LOG_CATEGORY_SYSTEM, "Could not set working directory path to: " + pwd );
      err << "Could not set working directory path to: " << pwd << '\n';
      return InitResult::Error;
    }
  }

  if( init_third_party( flags ) == false )
  {
    NOM_LOG_ERR(NOM_LOG_CATEGORY_SYSTEM, "Could not initialize third party libraries." );
    err << "Could not initialize third party libraries.\n";
    return InitResult::Error;
  }

  return InitResult::Ready;
}

bool init( int argc, char* argv[] )
{
  return init( argc, argv, InitHints::DefaultInit );
}

bool init( int argc, char* argv[], uint32 flags )
{
  return init( argc, argv, std::cout, std::cerr, flags ) == InitResult::Ready;
}


void quit( void )
{
  NOM_LOG_TRACE(NOM_LOG_CATEGORY_TRACE_SYSTEM, NOM_LOG_PRIORITY_DEBUG);

  TTF_Quit();
  IMG_Quit();

  SDL_Quit();

  NOM_LOG_DEBUG( NOM_LOG_CATEGORY_MEMORY_TOTALS, "Total memory allocation (in bytes): ", IObject::total_alloc_bytes );
  NOM_LOG_DEBUG( NOM_LOG_CATEGORY_MEMORY_TOTALS, "Total memory deallocation (in bytes): ", IObject::total_dealloc_bytes );
}

} // namespace nom
