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
#include "nomlib/core/ConsoleLogger.hpp"
#include "LogRateLimiter.hpp"

#include <iostream>
#include <mutex>


// The base class is used from within the logging path; tracing its
// construction through the logging macros would recurse indefinitely.
#undef NOM_LOG_MESSAGE
#undef NOM_LOG_TRACE

#define NOM_LOG_MESSAGE( cat, prio, ... )
#define NOM_LOG_TRACE( cat, prio )

namespace nom {

namespace priv {

static const int num_log_categories = NOM_LOG_CATEGORY_COUNT;

/// \brief The category priority table, initialized to SDL-like defaults.
struct CategoryPriorities
{
  LogPriority values[num_log_categories];

  CategoryPriorities()
  {
    this->reset();
  }

  void reset()
  {
    for( int idx = 0; idx < num_log_categories; ++idx )
    {
      this->values[idx] = NOM_LOG_PRIORITY_CRITICAL;
    }

    this->values[NOM_LOG_CATEGORY_APPLICATION] = NOM_LOG_PRIORITY_INFO;
    this->values[NOM_LOG_CATEGORY_ASSERT] = NOM_LOG_PRIORITY_WARN;
    this->values[NOM_LOG_CATEGORY_TEST] = NOM_LOG_PRIORITY_VERBOSE;
    this->values[NOM] = NOM_LOG_PRIORITY_VERBOSE;

    #if defined( NOM_DEBUG )
      this->values[NOM_LOG_CATEGORY_RENDER] = NOM_LOG_PRIORITY_WARN;
    #endif
  }
};

static CategoryPriorities& category_priorities()
{
  static CategoryPriorities priorities;
  return priorities;
}

struct ConsoleRateLimit
{
  std::mutex mutex;
  LogRateLimiter limiter;
};

static ConsoleRateLimit& console_rate_limit()
{
  // Global destructors can log after function-local statics are destroyed.
  // Keep the shared limiter alive until the process releases its memory.
  static ConsoleRateLimit* const state = new ConsoleRateLimit;
  return *state;
}

bool allow_console_message( LogPriority priority )
{
  if( priority > NOM_LOG_PRIORITY_WARN ) {
    return true;
  }
  auto& state = console_rate_limit();
  std::lock_guard<std::mutex> lock( state.mutex );
  return state.limiter.allow( LogRateLimiter::Clock::now() );
}

} // namespace priv

// Static
void ConsoleLogger::set_priority( int cat, LogPriority prio )
{
  if( cat >= 0 && cat < priv::num_log_categories )
  {
    priv::category_priorities().values[cat] = prio;
  }
}

// Static
LogPriority ConsoleLogger::priority( int cat )
{
  if( cat >= 0 && cat < priv::num_log_categories )
  {
    return priv::category_priorities().values[cat];
  }

  return NOM_LOG_PRIORITY_CRITICAL;
}

// Static
void ConsoleLogger::set_all_priorities( LogPriority prio )
{
  for( int idx = 0; idx < priv::num_log_categories; ++idx )
  {
    ConsoleLogger::set_priority( idx, prio );
  }
}

// Static
void ConsoleLogger::reset_priorities()
{
  priv::category_priorities().reset();
}

void ConsoleLogger::set_rate_limit( std::size_t messages_per_window )
{
  auto& state = priv::console_rate_limit();
  std::lock_guard<std::mutex> lock( state.mutex );
  state.limiter.set_limit( messages_per_window );
}

std::size_t ConsoleLogger::rate_limit()
{
  auto& state = priv::console_rate_limit();
  std::lock_guard<std::mutex> lock( state.mutex );
  return state.limiter.limit();
}

void ConsoleLogger::set_rate_limit_window( std::chrono::seconds window )
{
  auto& state = priv::console_rate_limit();
  std::lock_guard<std::mutex> lock( state.mutex );
  state.limiter.set_window( window );
}

std::chrono::seconds ConsoleLogger::rate_limit_window()
{
  auto& state = priv::console_rate_limit();
  std::lock_guard<std::mutex> lock( state.mutex );
  return state.limiter.window();
}

// Static
void ConsoleLogger::message( int cat, LogPriority prio, const char* text )
{
  ConsoleLogger logger( cat, prio );
  logger.write( text );
}

ConsoleLogger::ConsoleLogger() :
  ConsoleOutput( std::cout ),
  category_{ NOM },
  priority_{ NOM_LOG_PRIORITY_INFO }
{
}

ConsoleLogger::ConsoleLogger( int cat, LogPriority prio ) :
  ConsoleOutput( std::cout ),
  category_{ cat },
  priority_{ prio }
{
}

ConsoleLogger::ConsoleLogger( std::ostream& os, int cat,
                                    LogPriority prio ) :
  ConsoleOutput( os ),
  category_{ cat },
  priority_{ prio }
{
}

ConsoleLogger::~ConsoleLogger()
{
  this->flush();
}

void ConsoleLogger::write( uint8_t f )
{
  this->os_ << static_cast<int>( f );
}

void ConsoleLogger::write()
{
  // Do not output anything when there are void arguments
}

int ConsoleLogger::category() const
{
  return this->category_;
}

LogPriority ConsoleLogger::priority() const
{
  return this->priority_;
}

std::ostringstream& ConsoleLogger::output_stream()
{
  return this->os_;
}

void ConsoleLogger::flush()
{
  if( this->priority_ < ConsoleLogger::priority( this->category_ ) )
  {
    return;
  }

  const std::string msg = this->os_.str();

  if( msg.empty() == true )
  {
    return;
  }

  if( !priv::allow_console_message( this->priority_ ) )
  {
    return;
  }

  ConsoleOutput::Color prefix_color = ConsoleOutput::Color::FG_WHITE;

  if( this->use_color() == true )
  {
    if( this->priority_ < NOM_LOG_PRIORITY_INFO )
    {
      prefix_color = ConsoleOutput::Color::FG_YELLOW;
    }
    else if( this->priority_ == NOM_LOG_PRIORITY_INFO )
    {
      prefix_color = ConsoleOutput::Color::FG_BLUE;
    }
    else if( this->priority_ == NOM_LOG_PRIORITY_WARN )
    {
      prefix_color = ConsoleOutput::Color::FG_MAGENTA;
    }
    else if( this->priority_ >= NOM_LOG_PRIORITY_ERROR )
    {
      prefix_color = ConsoleOutput::Color::FG_RED;
      this->set_style( ConsoleOutput::STYLE_BOLD |
                       ConsoleOutput::STYLE_UNDERLINED );
    }

    this->set_color( prefix_color );
  }

  this->out_ << nom::log_priority_prefixes[this->priority_]
             << ":";

  this->endl();

  this->out_ << " ";

  if( this->use_color() == true )
  {
    if( prefix_color == ConsoleOutput::Color::FG_RED )
    {
      this->set_color( ConsoleOutput::Color::FG_PURPLE );
    }
    else if( prefix_color == ConsoleOutput::Color::FG_BLUE )
    {
      this->set_color( ConsoleOutput::Color::FG_GREEN );
    }
    else if( prefix_color == ConsoleOutput::Color::FG_MAGENTA )
    {
      this->set_color( ConsoleOutput::Color::FG_YELLOW );
    }
    else if( prefix_color == ConsoleOutput::Color::FG_YELLOW )
    {
      this->set_color( ConsoleOutput::Color::FG_BLUE );
    }
  }

  this->out_ << msg << std::endl;
}

} // namespace nom
