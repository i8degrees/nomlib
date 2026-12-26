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
#include "nomlib/tests/VisualUnitTest/ImageTestSet.hpp"

// Forward declarations
#include "nomlib/ptree/Value.hpp"
#include "nomlib/serializers/IValueDeserializer.hpp"
#include "nomlib/serializers/IValueSerializer.hpp"

// Private headers
#include "nomlib/core/platforms.hpp" // nom::SystemInfo, nom::get_system_info
#include "nomlib/version.hpp"        // nom::GIT_REVISION
#include "nomlib/system/Path.hpp"
#include "nomlib/system/File.hpp"

namespace nom {

namespace {

PlatformStamp current_platform_stamp()
{
  PlatformStamp stamp;
  SystemInfo sys_info;
  if( nom::get_system_info( &sys_info ) == 0 ) {
    stamp.os_name = sys_info.os_name;
    stamp.os_version = sys_info.os_version;
    stamp.architecture = sys_info.arch;
    stamp.hostname = sys_info.hostname;
  }

  return stamp;
}

} // namespace

bool PlatformStamp::empty() const
{
  return this->os_name.empty() &&
         this->os_version.empty() &&
         this->architecture.empty() &&
         this->hostname.empty();
}

bool PlatformStamp::operator ==( const PlatformStamp& rhs ) const
{
  return this->os_name == rhs.os_name &&
         this->os_version == rhs.os_version &&
         this->architecture == rhs.architecture &&
         this->hostname == rhs.hostname;
}

bool PlatformStamp::operator !=( const PlatformStamp& rhs ) const
{
  return !( *this == rhs );
}

ImageTestSet::ImageTestSet( void )
{
  // NOM_LOG_TRACE(NOM, NOM_LOG_PRIORITY_DEBUG);

  this->set_version( NOM_VERSION.version_string() + "-" + nom::revision() );
  this->set_platform_stamp( current_platform_stamp() );

  // Should not be used; see documentation notes for why
  // this->set_timestamp( nom::timestamp() );
}

ImageTestSet::~ImageTestSet( void )
{
  // NOM_LOG_TRACE(NOM, NOM_LOG_PRIORITY_DEBUG);
}

ImageTestSet::ImageTestSet  (
                                const std::string& set,
                                const std::string& name,
                                const std::string& ts,
                                const Size2i& res,
                                const std::string& dir_path
                              )
{
  // NOM_LOG_TRACE(NOM, NOM_LOG_PRIORITY_DEBUG);

  this->set_test_set( set );
  this->set_test_name( name );
  this->set_timestamp( ts );
  this->set_resolution( res );
  this->set_directory( dir_path );

  // Auto-initialized variables
  this->set_version( NOM_VERSION.version_string() + "-" + nom::revision() );
  this->set_platform_stamp( current_platform_stamp() );
}

bool ImageTestSet::operator ==( const self_type& rhs )
{
  if( this->resolution() != rhs.resolution() )
  {
    return false;
  }

  if( this->images_.size() != rhs.images_.size() )
  {
    return false;
  }

  for( auto idx = 0; idx != this->images_.size(); ++idx )
  {
    if( this->images_[idx] != rhs.images_[idx] )
    {
      return false;
    }
  }

  return true;
}

bool ImageTestSet::operator !=( const self_type& rhs )
{
  return ! ( *this == rhs );
}

bool ImageTestSet::operator >( const self_type& rhs )
{
  return( this->timestamp() > rhs.timestamp() );
}

bool ImageTestSet::operator <( const self_type& rhs )
{
  return( rhs.timestamp() > this->timestamp() );
}

const std::vector<std::string>& ImageTestSet::images( void ) const
{
  return this->images_;
}

std::string ImageTestSet::image( int pos ) const
{
  NOM_ASSERT( pos < this->images().size() );

  return this->images()[ pos ];
}

const std::string& ImageTestSet::test_set( void ) const
{
  return this->test_set_;
}

const std::string& ImageTestSet::test_name( void ) const
{
  return this->test_name_;
}

const std::string& ImageTestSet::version( void ) const
{
  return this->version_;
}

const std::string& ImageTestSet::timestamp( void ) const
{
  return this->timestamp_;
}

const std::string& ImageTestSet::comment( void ) const
{
  return this->comment_;
}

const Size2i& ImageTestSet::resolution( void ) const
{
  return this->resolution_;
}

const std::string& ImageTestSet::directory( void ) const
{
  return this->directory_;
}

const PlatformStamp& ImageTestSet::platform_stamp( void ) const
{
  return this->platform_stamp_;
}

void ImageTestSet::set_test_set( const std::string& set )
{
  this->test_set_ = set;
}

void ImageTestSet::set_test_name( const std::string& name )
{
  this->test_name_ = name;
}

void ImageTestSet::set_version( const std::string& ver )
{
  this->version_ = ver;
}

void ImageTestSet::set_timestamp( const std::string& ts )
{
  this->timestamp_ = ts;
}

void ImageTestSet::set_comment( const std::string& comment )
{
  this->comment_ = comment;
}

void ImageTestSet::set_resolution( const Size2i& res )
{
  this->resolution_ = res;
}

void ImageTestSet::set_directory( const std::string& path )
{
  this->directory_ = path;
}

void ImageTestSet::set_platform_stamp( const PlatformStamp& stamp )
{
  this->platform_stamp_ = stamp;
}

void ImageTestSet::append_image( const std::string& filename )
{
  this->images_.push_back( filename );
}

bool ImageTestSet::save_file( IValueSerializer* cfg )
{
  Path p;
  Value os;

  os["batch"]["test_set"] = this->test_set();
  os["batch"]["test_name"] = this->test_name();
  os["batch"]["version"] = this->version();
  os["batch"]["timestamp"] = this->timestamp();
  os["batch"]["comment"] = this->comment();
  os["batch"]["resolution"]["width"] = this->resolution().w;
  os["batch"]["resolution"]["height"] = this->resolution().h;
  os["batch"]["platform_stamp"]["os_name"] = this->platform_stamp().os_name;
  os["batch"]["platform_stamp"]["os_version"] = this->platform_stamp().os_version;
  os["batch"]["platform_stamp"]["architecture"] = this->platform_stamp().architecture;
  os["batch"]["platform_stamp"]["hostname"] = this->platform_stamp().hostname;

  for( auto idx = 0; idx != this->images().size(); ++idx )
  {
    os["batch"]["images"][idx] = this->image( idx );
  }

  return cfg->save( os, this->directory() + p.native() + "info.json" );
}

bool ImageTestSet::load_file( IValueDeserializer* cfg )
{
  Path p;
  Value info;

  if( cfg->load( this->directory() + p.native() + "info.json", info ) == false )
  {
    return false;
  }

  this->set_test_set( info["batch"]["test_set"].get_string() );
  this->set_test_name( info["batch"]["test_name"].get_string() );
  this->set_version( info["batch"]["version"].get_string() );
  this->set_timestamp( info["batch"]["timestamp"].get_string() );
  this->set_comment( info["batch"]["comment"].get_string() );
  this->set_resolution( Size2i( info["batch"]["resolution"]["width"].get_int(), info["batch"]["resolution"]["height"].get_int() ) );

  PlatformStamp stamp;
  const Value& batch = info["batch"];
  if( batch.object_type() )
  {
    const Value& stamp_val = batch.find( "platform_stamp" );
    if( stamp_val.object_type() )
    {
      const Value& os_name = stamp_val.find( "os_name" );
      const Value& os_version = stamp_val.find( "os_version" );
      const Value& arch = stamp_val.find( "architecture" );
      const Value& hostname = stamp_val.find( "hostname" );

      if( os_name.string_type() ) {
        stamp.os_name = os_name.get_string();
      }
      if( os_version.string_type() ) {
        stamp.os_version = os_version.get_string();
      }
      if( arch.string_type() ) {
        stamp.architecture = arch.get_string();
      }
      if( hostname.string_type() ) {
        stamp.hostname = hostname.get_string();
      }
    }
  }
  this->set_platform_stamp( stamp );

  for( auto idx = 0; idx != info["batch"]["images"].size(); ++idx )
  {
    this->append_image( info["batch"]["images"][idx].get_string() );
  }

  return true;
}

} // namespace nom
