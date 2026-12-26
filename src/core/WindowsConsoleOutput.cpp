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
#include "nomlib/core/WindowsConsoleOutput.hpp"

// FIXME: The disabled logging macros are necessary in order to prevent
// crashing upon attempted usage of said macro.
#undef NOM_LOG_MESSAGE
#undef NOM_LOG_TRACE

#define NOM_LOG_MESSAGE( cat, prio, ... ) do {} while( 0 )
#define NOM_LOG_TRACE( cat, prio ) do {} while( 0 )

#include <iostream>

namespace nom {

WindowsConsoleOutput::WindowsConsoleOutput() :
  WindowsConsoleOutput( std::cerr )
{
}

WindowsConsoleOutput::WindowsConsoleOutput( std::ostream& os ) :
  ConsoleOutput( os, ImplTag{} ),
  console_{ INVALID_HANDLE_VALUE },
  color_attrs_{ 0 }
{
  NOM_LOG_TRACE( NOM_LOG_CATEGORY_TRACE_SYSTEM, NOM_LOG_PRIORITY_VERBOSE );

  if( &this->out_ == &std::cout )
  {
    this->console_ = GetStdHandle( STD_OUTPUT_HANDLE );
  }
  else if( &this->out_ == &std::cerr || &this->out_ == &std::clog )
  {
    this->console_ = GetStdHandle( STD_ERROR_HANDLE );
  }

  if( this->console_ != INVALID_HANDLE_VALUE && this->console_ != nullptr )
  {
    // Save the current text colors in use so we can restore the screen buffer
    // to its original state when we are through with it.
    if( GetConsoleScreenBufferInfo( this->console_, &this->buffer_info_ ) )
    {
      this->color_attrs_ = this->buffer_info_.wAttributes;
    }
    else
    {
      // Stream is redirected (not a console screen buffer).
      this->console_ = INVALID_HANDLE_VALUE;
    }
  }
}

WindowsConsoleOutput::~WindowsConsoleOutput()
{
  NOM_LOG_TRACE( NOM_LOG_CATEGORY_TRACE_SYSTEM, NOM_LOG_PRIORITY_VERBOSE );

  this->endl();
}

void WindowsConsoleOutput::set_color( ConsoleOutput::Color color )
{
  if( this->console_ == INVALID_HANDLE_VALUE || this->console_ == nullptr )
  {
    return;
  }

  WORD attrs = this->color_attrs_;
  if( color == ConsoleOutput::Color::FG_WHITE )
  {
    attrs = this->fg_white_;
  }
  else if( color == ConsoleOutput::Color::FG_RED )
  {
    attrs = this->fg_red_;
  }
  else if( color == ConsoleOutput::Color::FG_GREEN )
  {
    attrs = this->fg_green_;
  }
  else if( color == ConsoleOutput::Color::FG_BLUE )
  {
    attrs = this->fg_blue_;
  }
  else if( color == ConsoleOutput::Color::FG_MAGENTA )
  {
    attrs = this->fg_magenta_;
  }
  else if( color == ConsoleOutput::Color::FG_YELLOW )
  {
    attrs = this->fg_yellow_;
  }
  else if( color == ConsoleOutput::Color::FG_ORANGE )
  {
    attrs = this->fg_orange_;
  }
  else if( color == ConsoleOutput::Color::FG_PURPLE )
  {
    attrs = this->fg_purple_;
  }

  SetConsoleTextAttribute( this->console_, attrs | this->style_attrs_ );
}

void WindowsConsoleOutput::set_style( uint32 style )
{
  if( this->console_ == INVALID_HANDLE_VALUE || this->console_ == nullptr )
  {
    return;
  }

  if( style == ConsoleOutput::STYLE_NONE )
  {
    this->style_attrs_ = 0;
    this->endl();
    return;
  }

  this->style_attrs_ = 0;
  if( style & ConsoleOutput::STYLE_BOLD )
  {
    this->style_attrs_ |= FOREGROUND_INTENSITY;
  }

  if( style & ConsoleOutput::STYLE_UNDERLINED )
  {
    this->style_attrs_ |= COMMON_LVB_UNDERSCORE;
  }

  if( GetConsoleScreenBufferInfo( this->console_, &this->buffer_info_ ) )
  {
    SetConsoleTextAttribute( this->console_,
                             this->buffer_info_.wAttributes | this->style_attrs_ );
  }
}

void WindowsConsoleOutput::endl()
{
  if( this->console_ == INVALID_HANDLE_VALUE || this->console_ == nullptr )
  {
    return;
  }

  this->style_attrs_ = 0;
  SetConsoleTextAttribute( this->console_, this->color_attrs_ );
}

} // namespace nom
