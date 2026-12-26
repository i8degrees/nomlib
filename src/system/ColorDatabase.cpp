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
#include "nomlib/system/ColorDatabase.hpp"

#include <algorithm>
#include <cctype>
#include <cerrno>
#include <cstdio>
#include <cstdlib>
#include <fstream>
#include <istream>
#include <ostream>
#include <set>
#include <sstream>

namespace nom {

namespace {

std::string trim_whitespace( const std::string& s )
{
  std::size_t start = 0;
  while( start < s.size() &&
         std::isspace( static_cast<unsigned char>( s[start] ) ) != 0 )
  {
    ++start;
  }

  std::size_t end = s.size();
  while( end > start &&
         std::isspace( static_cast<unsigned char>( s[end - 1] ) ) != 0 )
  {
    --end;
  }

  return s.substr( start, end - start );
}

bool parse_rgb_component( const char*& cursor, int& out_value )
{
  while( *cursor != '\0' &&
         std::isspace( static_cast<unsigned char>( *cursor ) ) != 0 )
  {
    ++cursor;
  }

  if( *cursor == '\0' )
  {
    return false;
  }

  char* end = nullptr;
  errno = 0;
  const long val = std::strtol( cursor, &end, 10 );

  if( errno != 0 || end == cursor || val < 0 || val > 255 )
  {
    return false;
  }

  if( *end != '\0' &&
      std::isspace( static_cast<unsigned char>( *end ) ) == 0 )
  {
    return false;
  }

  out_value = static_cast<int>( val );
  cursor = end;
  return true;
}

std::string escape_json_string( const std::string& s )
{
  std::string out;
  out.reserve( s.size() + 2 );
  out.push_back( '"' );

  for( std::size_t i = 0; i < s.size(); ++i )
  {
    const unsigned char ch = static_cast<unsigned char>( s[i] );
    switch( ch )
    {
      case '"':  out += "\\\""; break;
      case '\\': out += "\\\\"; break;
      case '\b': out += "\\b";  break;
      case '\f': out += "\\f";  break;
      case '\n': out += "\\n";  break;
      case '\r': out += "\\r";  break;
      case '\t': out += "\\t";  break;
      default:
        if( ch < 0x20 )
        {
          char buf[8];
          std::snprintf( buf, sizeof( buf ), "\\u%04x",
                         static_cast<unsigned int>( ch ) );
          out += buf;
        }
        else
        {
          out.push_back( static_cast<char>( ch ) );
        }
        break;
    }
  }

  out.push_back( '"' );
  return out;
}

unsigned int clamp_channel( int16 v )
{
  if( v < 0 ) return 0u;
  if( v > 255 ) return 255u;
  return static_cast<unsigned int>( v );
}

} // anonymous namespace

ColorDatabase::ColorDatabase( void ) :
  columns_( 0 )
{
  // NOM_LOG_TRACE(NOM_LOG_CATEGORY_TRACE_SYSTEM, NOM_LOG_PRIORITY_DEBUG);
}

ColorDatabase::~ColorDatabase( void )
{
  // NOM_LOG_TRACE(NOM_LOG_CATEGORY_TRACE_SYSTEM, NOM_LOG_PRIORITY_DEBUG);
}

const Color4i& ColorDatabase::find_color( const std::string& key ) const
{
  auto res = this->colors_.find( key );

  if( res != this->colors_.end() )
  {
    return res->second;
  }

  return Color4i::null;
}

bool ColorDatabase::append_color( const std::string& key, const Color4i& c )
{
  pair member( key, c );

  auto res = this->colors_.find( key );

  // Err if duplicate member
  if( res != this->colors_.end() )
  {
    NOM_LOG_ERR(NOM_LOG_CATEGORY_SYSTEM, "Could not insert color: the color already exists." );
    return false;
  }

  this->colors_.insert( member );
  this->order_.push_back( key );

  return true;
}

void ColorDatabase::erase_color( const std::string& key )
{
  if( this->colors_.erase( key ) > 0 )
  {
    this->order_.erase(
      std::remove( this->order_.begin(), this->order_.end(), key ),
      this->order_.end() );
  }
}

void ColorDatabase::clear( void )
{
  this->colors_.clear();
  this->order_.clear();
  this->name_.clear();
  this->columns_ = 0;
}

nom::size_type ColorDatabase::size( void ) const
{
  return this->colors_.size();
}

bool ColorDatabase::empty( void ) const
{
  return this->colors_.empty();
}

const ColorDatabase::value_type& ColorDatabase::colors( void ) const
{
  return this->colors_;
}

ColorDatabase::entries_type ColorDatabase::entries( void ) const
{
  entries_type result;
  result.reserve( this->order_.size() );

  for( const auto& key : this->order_ )
  {
    auto it = this->colors_.find( key );
    if( it != this->colors_.end() )
    {
      result.push_back( *it );
    }
  }

  return result;
}

const std::string& ColorDatabase::name( void ) const
{
  return this->name_;
}

int ColorDatabase::columns( void ) const
{
  return this->columns_;
}

std::string ColorDatabase::color_to_hex( const Color4i& c )
{
  char buf[16];
  const unsigned int r = clamp_channel( c.r );
  const unsigned int g = clamp_channel( c.g );
  const unsigned int b = clamp_channel( c.b );
  const unsigned int a = clamp_channel( c.a );

  if( a == static_cast<unsigned int>( Color4i::ALPHA_OPAQUE ) )
  {
    std::snprintf( buf, sizeof( buf ), "#%02x%02x%02x", r, g, b );
  }
  else
  {
    std::snprintf( buf, sizeof( buf ), "#%02x%02x%02x%02x", r, g, b, a );
  }

  return std::string( buf );
}

bool ColorDatabase::load_gpl( const std::string& filename )
{
  std::ifstream in( filename );
  if( !in.is_open() )
  {
    NOM_LOG_ERR( NOM_LOG_CATEGORY_SYSTEM,
                 "Could not open GIMP palette file:", filename );
    return false;
  }

  return this->load_gpl( in );
}

bool ColorDatabase::load_gpl( std::istream& in )
{
  std::string line;
  bool found_header = false;
  while( std::getline( in, line ) )
  {
    const std::string trimmed = trim_whitespace( line );
    if( trimmed.empty() )
    {
      continue;
    }

    if( trimmed == "GIMP Palette" )
    {
      found_header = true;
    }
    break;
  }

  if( !found_header )
  {
    NOM_LOG_ERR( NOM_LOG_CATEGORY_SYSTEM,
                 "Invalid GIMP palette: missing 'GIMP Palette' header." );
    return false;
  }

  std::string parsed_name;
  int parsed_columns = 0;
  entries_type parsed_entries;
  std::set<std::string> seen_keys;

  std::size_t line_num = 1;
  while( std::getline( in, line ) )
  {
    ++line_num;
    const std::string trimmed = trim_whitespace( line );
    if( trimmed.empty() || trimmed[0] == '#' )
    {
      continue;
    }

    if( trimmed.compare( 0, 5, "Name:" ) == 0 )
    {
      parsed_name = trim_whitespace( trimmed.substr( 5 ) );
      continue;
    }

    if( trimmed.compare( 0, 8, "Columns:" ) == 0 )
    {
      const std::string cols_str = trim_whitespace( trimmed.substr( 8 ) );
      if( !cols_str.empty() )
      {
        char* end = nullptr;
        errno = 0;
        const long cols_val = std::strtol( cols_str.c_str(), &end, 10 );
        if( errno == 0 && end != cols_str.c_str() && *end == '\0' &&
            cols_val >= 0 && cols_val <= 1024 )
        {
          parsed_columns = static_cast<int>( cols_val );
        }
        else
        {
          NOM_LOG_WARN( NOM_LOG_CATEGORY_SYSTEM,
                        "Ignoring invalid GIMP palette Columns header:",
                        cols_str );
        }
      }
      continue;
    }

    const char* cursor = trimmed.c_str();
    int r = 0;
    int g = 0;
    int b = 0;

    if( !parse_rgb_component( cursor, r ) ||
        !parse_rgb_component( cursor, g ) ||
        !parse_rgb_component( cursor, b ) )
    {
      NOM_LOG_ERR( NOM_LOG_CATEGORY_SYSTEM,
                   "Invalid GIMP palette entry on line",
                   std::to_string( line_num ), ":", trimmed );
      return false;
    }

    const Color4i color( static_cast<int16>( r ),
                         static_cast<int16>( g ),
                         static_cast<int16>( b ),
                         Color4i::ALPHA_OPAQUE );

    std::string base_name = trim_whitespace( std::string( cursor ) );
    if( base_name.empty() )
    {
      base_name = color_to_hex( color );
    }

    std::string unique_name = base_name;
    std::size_t suffix = 2;
    while( seen_keys.find( unique_name ) != seen_keys.end() )
    {
      unique_name = base_name + "_" + std::to_string( suffix );
      ++suffix;
    }

    seen_keys.insert( unique_name );
    parsed_entries.push_back( pair( unique_name, color ) );
  }

  if( parsed_entries.empty() )
  {
    NOM_LOG_ERR( NOM_LOG_CATEGORY_SYSTEM,
                 "Invalid GIMP palette: no color entries found." );
    return false;
  }

  if( !parsed_name.empty() )
  {
    this->name_ = parsed_name;
  }
  if( parsed_columns > 0 )
  {
    this->columns_ = parsed_columns;
  }

  for( const auto& entry : parsed_entries )
  {
    auto it = this->colors_.find( entry.first );
    if( it == this->colors_.end() )
    {
      this->colors_.insert( entry );
      this->order_.push_back( entry.first );
    }
    else
    {
      it->second = entry.second;
    }
  }

  return true;
}

std::string ColorDatabase::export_json( void ) const
{
  std::ostringstream oss;
  const entries_type ordered = this->entries();

  if( ordered.empty() )
  {
    oss << "{}\n";
    return oss.str();
  }

  oss << "{\n";
  for( std::size_t i = 0; i < ordered.size(); ++i )
  {
    oss << "  "
        << escape_json_string( ordered[i].first )
        << ": "
        << escape_json_string( color_to_hex( ordered[i].second ) );

    if( i + 1 < ordered.size() )
    {
      oss << ',';
    }
    oss << '\n';
  }
  oss << "}\n";

  return oss.str();
}

bool ColorDatabase::export_json( std::ostream& out ) const
{
  out << this->export_json();
  return static_cast<bool>( out );
}

bool ColorDatabase::export_json( const std::string& filename ) const
{
  std::ofstream out( filename );
  if( !out.is_open() )
  {
    NOM_LOG_ERR( NOM_LOG_CATEGORY_SYSTEM,
                 "Could not open palette JSON file for writing:", filename );
    return false;
  }

  if( !this->export_json( out ) )
  {
    NOM_LOG_ERR( NOM_LOG_CATEGORY_SYSTEM,
                 "Failed to write palette JSON file:", filename );
    return false;
  }

  return true;
}

} // namespace nom
