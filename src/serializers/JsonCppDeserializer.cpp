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
#include "nomlib/serializers/JsonCppDeserializer.hpp"

#include <algorithm>
#include <vector>

#include "nomlib/core/unique_ptr.hpp"
#include "nomlib/core/strings.hpp"

// Private headers (third-party)
#include "json/json.h"

namespace nom {

JsonCppDeserializer::JsonCppDeserializer( void ) :
  options_{ DeserializerOptions::StrictMode }
{
  // NOM_LOG_TRACE(NOM_LOG_CATEGORY_SYSTEM, NOM_LOG_PRIORITY_DEBUG);
}

JsonCppDeserializer::~JsonCppDeserializer( void )
{
  // NOM_LOG_TRACE(NOM_LOG_CATEGORY_SYSTEM, NOM_LOG_PRIORITY_DEBUG);
}

JsonCppDeserializer::JsonCppDeserializer( uint32 options ) :
  options_{ options }
{
  // NOM_LOG_TRACE(NOM_LOG_CATEGORY_SYSTEM, NOM_LOG_PRIORITY_DEBUG);
}

Value JsonCppDeserializer::deserialize  ( const std::string& source )
{
  bool collect_comments = false;
  Json::Reader parser;
  Json::Value buffer;
  Value output;

  if( this->options_ & DeserializerOptions::StrictMode )
  {
    // Comments are forbidden and top-level node must be an array or object
    parser = Json::Reader( Json::Features::strictMode() );
  }

  else if( this->options_ & DeserializerOptions::ParseComments )
  {
    // Parsing of comments for the writer to serialize (broken / not implemented).
    collect_comments = true;
  }
  else // Non-strict JSON compliance
  {
    Json::Features f;
    f.strictRoot_ = false;
    parser = Json::Reader( f );
  }

  // Attempt to read input file into memory; string to Json::Value
  if ( parser.parse( source, buffer, collect_comments ) == false )
  {
    NOM_LOG_ERR (NOM_LOG_CATEGORY_SYSTEM, "Could not parse the input source object as JSON." );
    return Value::null;
  }

  // Transform Json::Value to nom::Value.
  if( this->read( buffer, output ) == false )
  {
    NOM_LOG_ERR (NOM_LOG_CATEGORY_SYSTEM, "Could not deserialize the input source object." );
    return Value::null;
  }

  return output;
}

bool JsonCppDeserializer::load  ( const std::string& filename, Value& output )
{
  std::ifstream fp;
  std::stringstream buffer;

  fp.open( filename );

  if ( ! fp.is_open() || ! fp.good() )
  {
    NOM_LOG_ERR (NOM_LOG_CATEGORY_SYSTEM, "Could not access file: " + filename );
    return false;
  }

  buffer << fp.rdbuf();

  // File buffer to nom::Value
  output = this->deserialize( buffer.str() );

  fp.close();

  return true;
}

bool JsonCppDeserializer::read( const Json::Value& source, Value& dest ) const
{
  Json::Value::Members members; // Member keys of each object iteration

  // Temporary buffering objects we use to collect input in form of JSON objects;
  // we append individual objects to the overall container as we iterate through
  // the entire underlying container.
  Value object, objects;
  Value array;

  if( source.isObject() )
  {
    objects = Value( Value::ValueType::ObjectValues );
    const std::vector<std::string> object_members = source.getMemberNames();

    for( auto pos = 0; pos != object_members.size(); ++pos )
    {
      const std::string& key = object_members[pos];
      if( this->read_object( source[key], objects[key] ) == false )
      {
        NOM_LOG_ERR( NOM_LOG_CATEGORY_SYSTEM,
                     "Could not deserialize a top-level object member." );
        return false;
      }
    }

    dest = objects;
    return true;
  }

  // Begin iterating through the container's objects to begin transferring to
  // our nom::Value object.
  for( auto idx = 0; idx != source.size(); ++idx )
  {
    // top-level array, i.e.: `[]`
    if( source.isArray() )
    {
      object.clear();

      // [ { ... } ]
      if( source[idx].isObject() )
      {
        // NOM_DUMP( object_members.size() );

        std::vector<std::string> object_members = source[idx].getMemberNames();

        for( auto pos = 0; pos != object_members.size(); ++pos )
        {
          std::string key = object_members[pos];

          // NOM_DUMP( key );
          // NOM_DUMP( value[idx][key] );

          if( this->read_array( source[idx][key], objects[idx][key] ) == false )
          {
            NOM_LOG_ERR(NOM_LOG_CATEGORY_SYSTEM, "Could not un-serialize values; invalid array???" );
            return false;
          }
          else if( this->read_object( source[idx][key], objects[idx][key] ) == false )
          {
            NOM_LOG_ERR(NOM_LOG_CATEGORY_SYSTEM, "Could not un-serialize values; invalid object???" );
            return false;
          }
        } // end for object member pairs loop
      }
    }

  }
  return this->read_value( source, dest );
}

bool JsonCppDeserializer::read_value( const Json::Value& object, Value& dest ) const
{
  if( object.isNull() )
  {
    // NOM_DUMP( "null" );
    dest = Value::null;
  }
  else if( object.isInt() )
  {
    // NOM_DUMP( object.asInt() );
    dest = object.asInt();
  }
  else if( object.isUInt() )
  {
    // NOM_DUMP( object.asUInt() );
    dest = object.asUInt();
  }
  else if( object.isDouble() )
  {
    // NOM_DUMP( object.asDouble() );
    dest = object.asDouble();
  }
  else if( object.isString() )
  {
    // NOM_DUMP( object.asString() );
    dest = object.asCString();
  }
  else if( object.isBool() )
  {
    // NOM_DUMP( object.asBool() );
    dest = object.asBool();
  }
  else // Unknown type -- not handled
  {
    #if defined( NOM_DEBUG_JSONCPP_DESERIALIZER_VALUES )
      NOM_DUMP( object.type() );
      // NOM_DUMP( member.key() );
      NOM_DUMP( object );
    #endif

    // TODO: Err handling
    NOM_STUBBED( NOM );
    return false;
  }

  return true;
}

bool JsonCppDeserializer::read_array( const Json::Value& object, Value& dest ) const
{
  Value( Value::ArrayValues ).swap( dest );
  for( Json::ArrayIndex index = 0; index < object.size(); ++index )
  {
    if( !this->read( object[index], dest[static_cast<ArrayIndex>( index )] ) )
    {
      return false;
    }
  }
  return true;
}

bool JsonCppDeserializer::read_object( const Json::Value& object, Value& dest ) const
{
  Value( Value::ObjectValues ).swap( dest );
  // JsonCpp iterates objects by key. Sort child iterators by source offset
  // so conversion needs neither repeated key lookups nor a second tree walk.
  std::vector<Json::ValueConstIterator> children;
  children.reserve( object.size() );
  for( auto it = object.begin(); it != object.end(); ++it )
  {
    children.push_back( it );
  }
  std::sort( children.begin(), children.end(),
    []( const Json::ValueConstIterator& lhs, const Json::ValueConstIterator& rhs ) {
      return lhs->getOffsetStart() < rhs->getOffsetStart();
    } );
  for( const auto& child : children )
  {
    if( !this->read( *child, dest[child.memberName()] ) )
    {
      return false;
    }
  }
  return true;
}

std::unique_ptr<IValueDeserializer> make_unique_json_deserializer()
{
  std::unique_ptr<IValueDeserializer> deserializer =
    nom::make_unique<JsonCppDeserializer>();

  return std::move(deserializer);
}

} // namespace nom
