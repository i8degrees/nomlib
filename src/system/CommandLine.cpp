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
#include "nomlib/system/CommandLine.hpp"

#include <cstring>
#include <utility>

namespace nom {

namespace {

const CommandLineOption* find_long_option(
  const std::vector<CommandLineOption>& options,
  const char* name,
  std::size_t name_len )
{
  for( const auto& opt : options )
  {
    if( !opt.long_name.empty() &&
        opt.long_name.size() == name_len &&
        std::strncmp( opt.long_name.c_str(), name, name_len ) == 0 )
    {
      return &opt;
    }
  }
  return nullptr;
}

const CommandLineOption* find_short_option(
  const std::vector<CommandLineOption>& options,
  char flag )
{
  if( flag == '\0' )
  {
    return nullptr;
  }
  for( const auto& opt : options )
  {
    if( opt.short_name == flag )
    {
      return &opt;
    }
  }
  return nullptr;
}

void write_wrapped_description( std::ostream& out,
                                const std::string& label,
                                const std::string& description )
{
  static const std::size_t kDescColumn = 35;

  out << label;
  if( description.empty() )
  {
    out << '\n';
    return;
  }

  if( label.size() + 1 < kDescColumn )
  {
    out << std::string( kDescColumn - label.size(), ' ' );
  }
  else
  {
    out << '\n' << std::string( kDescColumn, ' ' );
  }

  std::size_t start = 0;
  while( start < description.size() )
  {
    const std::size_t nl = description.find( '\n', start );
    if( nl == std::string::npos )
    {
      out << description.substr( start ) << '\n';
      break;
    }
    out << description.substr( start, nl - start ) << '\n';
    start = nl + 1;
    if( start < description.size() )
    {
      out << std::string( kDescColumn, ' ' );
    }
  }
}

} // namespace

bool skip_init_option( int argc, char* argv[], int& idx )
{
  if( idx < 0 || idx >= argc || argv == nullptr || argv[idx] == nullptr )
  {
    return false;
  }

  const char* arg = argv[idx];
  if( std::strcmp( arg, "--no-ratelimit" ) == 0 ||
      std::strncmp( arg, "--priority=", 11 ) == 0 ||
      std::strncmp( arg, "--ratelimit=", 12 ) == 0 )
  {
    return true;
  }

  if( std::strcmp( arg, "--priority" ) == 0 ||
      std::strcmp( arg, "--ratelimit" ) == 0 )
  {
    if( idx + 1 < argc && argv[idx + 1] != nullptr &&
        std::strcmp( argv[idx + 1], "--" ) != 0 )
    {
      ++idx;
    }
    return true;
  }

  return false;
}

void print_options_help( std::ostream& out,
                         const std::vector<CommandLineOption>& options )
{
  for( const auto& opt : options )
  {
    std::string label = "  ";
    if( opt.short_name != '\0' )
    {
      label += '-';
      label += opt.short_name;
      if( !opt.long_name.empty() )
      {
        label += ", ";
      }
    }
    else
    {
      label += "    ";
    }

    if( !opt.long_name.empty() )
    {
      label += "--";
      label += opt.long_name;
    }

    if( opt.takes_value() )
    {
      label += ' ';
      label += opt.value_name;
    }

    write_wrapped_description( out, label, opt.description );
  }
}

InitResult parse_command_line_options(
  int argc,
  char* argv[],
  const std::vector<CommandLineOption>& options,
  std::vector<std::string>* positionals,
  std::ostream& err,
  bool ignore_unknown )
{
  if( argc < 0 || ( argc > 0 && argv == nullptr ) )
  {
    err << "Invalid command-line arguments.\n";
    return InitResult::Error;
  }

  bool wants_help = false;
  bool wants_version = false;
  bool positional_only = false;

  struct PendingInvocation
  {
    const CommandLineOption* option;
    const char* value;
  };

  std::vector<PendingInvocation> invocations;
  std::vector<std::string> parsed_positionals;
  std::string syntax_error;

  for( int idx = 1; idx < argc; ++idx )
  {
    const char* arg = argv[idx];
    if( arg == nullptr )
    {
      continue;
    }

    if( positional_only )
    {
      parsed_positionals.emplace_back( arg );
      continue;
    }

    if( std::strcmp( arg, "--" ) == 0 )
    {
      positional_only = true;
      continue;
    }

    if( std::strcmp( arg, "-h" ) == 0 || std::strcmp( arg, "--help" ) == 0 )
    {
      wants_help = true;
      continue;
    }

    if( std::strcmp( arg, "--version" ) == 0 )
    {
      wants_version = true;
      continue;
    }

    if( skip_init_option( argc, argv, idx ) )
    {
      continue;
    }

    // Long option: --name or --name=value
    if( std::strncmp( arg, "--", 2 ) == 0 )
    {
      const char* name_start = arg + 2;
      const char* eq = std::strchr( name_start, '=' );
      const std::size_t name_len =
        eq != nullptr ? static_cast<std::size_t>( eq - name_start )
                      : std::strlen( name_start );

      const CommandLineOption* opt =
        find_long_option( options, name_start, name_len );
      if( opt == nullptr )
      {
        if( !ignore_unknown && syntax_error.empty() )
        {
          syntax_error = std::string( "Unknown option: " ) + arg;
        }
        continue;
      }

      if( opt->takes_value() )
      {
        const char* value = nullptr;
        if( eq != nullptr )
        {
          value = eq + 1;
        }
        else if( idx + 1 < argc && argv[idx + 1] != nullptr &&
                 std::strcmp( argv[idx + 1], "--" ) != 0 )
        {
          value = argv[++idx];
        }
        else
        {
          if( syntax_error.empty() )
          {
            syntax_error = "Option --" + opt->long_name + " requires a value";
          }
          continue;
        }

        invocations.push_back( { opt, value } );
      }
      else
      {
        if( eq != nullptr )
        {
          if( syntax_error.empty() )
          {
            syntax_error =
              "Option --" + opt->long_name + " does not accept a value";
          }
          continue;
        }
        invocations.push_back( { opt, nullptr } );
      }
      continue;
    }

    // Short option(s): -x, -xyz, -x VALUE, -xVALUE
    if( arg[0] == '-' && arg[1] != '\0' )
    {
      const std::size_t len = std::strlen( arg );
      for( std::size_t j = 1; j < len; ++j )
      {
        const char flag = arg[j];
        if( flag == 'h' )
        {
          wants_help = true;
          continue;
        }

        const CommandLineOption* opt = find_short_option( options, flag );
        if( opt == nullptr )
        {
          if( !ignore_unknown && syntax_error.empty() )
          {
            syntax_error = std::string( "Unknown option: -" ) + flag;
          }
          break;
        }

        if( opt->takes_value() )
        {
          const char* value = nullptr;
          if( j + 1 < len )
          {
            value = arg + j + 1;
          }
          else if( idx + 1 < argc && argv[idx + 1] != nullptr &&
                   std::strcmp( argv[idx + 1], "--" ) != 0 )
          {
            value = argv[++idx];
          }
          else
          {
            if( syntax_error.empty() )
            {
              syntax_error =
                std::string( "Option -" ) + flag + " requires a value";
            }
            break;
          }

          invocations.push_back( { opt, value } );
          break;
        }
        else
        {
          invocations.push_back( { opt, nullptr } );
        }
      }
      continue;
    }

    // Positional argument
    parsed_positionals.emplace_back( arg );
  }

  if( wants_help )
  {
    return InitResult::Help;
  }

  if( wants_version )
  {
    return InitResult::Version;
  }

  if( !syntax_error.empty() )
  {
    err << syntax_error << '\n';
    return InitResult::Error;
  }

  if( positionals == nullptr && !ignore_unknown && !parsed_positionals.empty() )
  {
    err << "Unexpected argument: " << parsed_positionals.front() << '\n';
    return InitResult::Error;
  }

  for( const auto& item : invocations )
  {
    if( item.option->handler &&
        item.option->handler( item.value, err ) == false )
    {
      return InitResult::Error;
    }
  }

  if( positionals != nullptr )
  {
    *positionals = std::move( parsed_positionals );
  }

  return InitResult::Ready;
}

} // namespace nom
