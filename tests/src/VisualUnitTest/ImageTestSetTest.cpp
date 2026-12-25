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
#include <iostream>
#include <string>

#include "gtest/gtest.h"

#include "nomlib/tests/VisualUnitTest/ImageTestSet.hpp"
#include "nomlib/tests/VisualUnitTest/HTMLTestResultWriter.hpp"

#include "nomlib/core/platforms.hpp"
#include "nomlib/version.hpp"
#include "nomlib/math.hpp"
#include "nomlib/system.hpp"
#include "nomlib/serializers.hpp"

namespace nom {

namespace {

PlatformStamp expected_platform_stamp()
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

TEST( ImageTestSetTest, DefaultConstructor )
{
  ImageTestSet obj;

  EXPECT_EQ( "", obj.test_set() )
  << "Test set name should be a null-terminated string";

  EXPECT_EQ( "", obj.test_name() )
  << "Test name should be a null-terminated string";

  EXPECT_EQ( NOM_VERSION.version_string() + "-" + nom::revision(), obj.version() )
  << "Version string should match the constructor's recorded engine version";

  EXPECT_EQ( "", obj.timestamp() )
  << "Timestamp string should be a null-terminated string";

  EXPECT_EQ( "", obj.comment() )
  << "Test comment should be a null-terminated string";

  EXPECT_EQ( Size2i::null, obj.resolution() )
  << "Resolution should be Size2i::null";

  EXPECT_EQ( 0, obj.images().size() )
  << "Image file list size should be zero";

  EXPECT_EQ( "", obj.directory() )
  << "Image file directory should be a null-terminated string";

  EXPECT_EQ( expected_platform_stamp(), obj.platform_stamp() )
  << "Platform stamp should match the current host system info";
}

TEST( ImageTestSetTest, InitializeConstructor )
{
  File fp;
  Size2i resolution( 640, 480 );
  std::string ts = nom::file_timestamp();

  ImageTestSet obj (
                      "ImageTestSetTest",
                      "InitializeTestSetConstructor",
                      ts,
                      resolution,
                      fp.currentPath()
                    );

  EXPECT_EQ( "ImageTestSetTest", obj.test_set() )
  << "Test set name should match";

  EXPECT_EQ( "InitializeTestSetConstructor", obj.test_name() )
  << "Test name should match";

  EXPECT_EQ( NOM_VERSION.version_string() + "-" + nom::revision(), obj.version() )
  << "Version string should match";

  EXPECT_EQ( ts, obj.timestamp() )
  << "Timestamp string should match";

  EXPECT_EQ( "", obj.comment() )
  << "Test comment should be a null-terminated string";

  EXPECT_EQ( resolution, obj.resolution() )
  << "Resolution should match";

  EXPECT_EQ( 0, obj.images().size() )
  << "Image file list size should be zero";

  EXPECT_EQ( fp.currentPath(), obj.directory() )
  << "Image file directory should be the current path";

  EXPECT_EQ( expected_platform_stamp(), obj.platform_stamp() )
  << "Platform stamp should match the current host system info";
}

TEST( ImageTestSetTest, EqualityComparison )
{
  File fp;
  Size2i resolution( 640, 480 );
  std::string ts = nom::file_timestamp();

  ImageTestSet eq1  (
                        "ImageTestSetTest",
                        "InitializeTestSetConstructor",
                        ts,
                        resolution,
                        fp.currentPath()
                      );

  ImageTestSet eq2 (
                        "ImageTestSetTest",
                        "InitializeTestSetConstructor",
                        ts,
                        resolution,
                        fp.currentPath()
                      );

  ImageTestSet eq3 (
                        "",
                        "",
                        ts,
                        resolution,
                        ""
                      );

  ImageTestSet ineq1 (
                        "",
                        "",
                        ts,
                        Size2i( 320, 240 ),
                        fp.currentPath()
                      );

  ineq1.append_image( "Image0.png" );
  ineq1.append_image( "Image1.png" );
  ineq1.append_image( "Image2.png" );
  ineq1.append_image( "Image3.png" );

  ImageTestSet ineq2 (
                        "",
                        "",
                        ts,
                        Size2i( 320, 240 ),
                        fp.currentPath()
                      );

  ineq2.append_image( "Image0.png" );
  ineq2.append_image( "Image1.png" );
  ineq2.append_image( "Image2.png" );
  ineq2.append_image( "Image3.png" );

  ImageTestSet ineq3 (
                        "",
                        "",
                        ts,
                        Size2i( 320, 240 ),
                        fp.currentPath()
                      );

  ineq3.append_image( "Image0.png" );
  ineq3.append_image( "Image1.png" );
  ineq3.append_image( "Image2.png" );

  EXPECT_TRUE( eq1 == eq1 )
  << "Object's resolution and image list should match";

  EXPECT_TRUE( eq1 == eq2 )
  << "Object's resolution and image list should match";

  EXPECT_TRUE( eq1 == eq3 )
  << "Object's resolution and image list should match";

  EXPECT_TRUE( ineq1 == ineq2 )
  << "Object's resolution and image list should match";

  EXPECT_TRUE( ineq3 == ineq3 )
  << "Object's resolution and image list should match";

  EXPECT_FALSE( eq1 == ineq1 )
  << "Object's resolution and image list should not match";

  EXPECT_FALSE( eq1 == ineq2 )
  << "Object's resolution and image list should not match";

  EXPECT_FALSE( eq1 != eq1 )
  << "Object's resolution and image list should not match";

  EXPECT_FALSE( eq1 != eq2 )
  << "Object's resolution and image list should not match";

  EXPECT_FALSE( eq1 != eq3 )
  << "Object's resolution and image list should not match";

  EXPECT_TRUE( eq1 != ineq1 )
  << "Object's resolution and image list should not match";

  EXPECT_FALSE( ineq2 == ineq3 )
  << "Object's resolution and image list should not match";
}

TEST( ImageTestSetTest, TimestampComparison )
{
  std::string ts = nom::file_timestamp();
  ImageTestSet ts1;
  ts1.set_timestamp( ts );

  ImageTestSet ts2;
  ts2.set_timestamp( ts );

  // Note that these tests should fail if we delay less than 1,000ms (1s)
  nom::sleep( 1000 );

  ts = nom::file_timestamp();
  ImageTestSet ts3;
  ts3.set_timestamp( ts );

  EXPECT_FALSE( ts1 > ts2 )
  << "Timestamps should match to the accuracy of a second";

  EXPECT_FALSE( ts1 < ts2 )
  << "Timestamps should match to the accuracy of a second";

  EXPECT_TRUE( ts3 > ts1 )
  << "Timestamps should NOT match to the accuracy of a second";

  EXPECT_TRUE( ts3 > ts2 )
  << "Timestamps should NOT match to the accuracy of a second";

  EXPECT_TRUE( ts1 < ts3 )
  << "Timestamps should NOT match to the accuracy of a second";

  EXPECT_TRUE( ts2 < ts3 )
  << "Timestamps should NOT match to the accuracy of a second";
}

TEST( ImageTestSetTest, SaveFile )
{
  Path p;
  File fp;
  std::string ts = nom::file_timestamp();
  IValueSerializer* serializer = new JsonCppSerializer();
  Size2i resolution( 640, 480 );

  ImageTestSet obj (
                      "ImageTestSetTest",
                      "SaveImageTestSet",
                      ts,
                      resolution,
                      fp.currentPath()
                    );

  obj.set_comment( "Output file sanity test" );

  obj.append_image( "FakeImageFile1_0.png" );
  obj.append_image( "FakeImageFile2_0.png" );
  obj.append_image( "FakeImageFile3_0.png" );
  obj.append_image( "FakeImageFile4_0.png" );

  EXPECT_TRUE( obj.save_file( serializer ) );
}

/// \note This test depends on SaveFile
TEST( ImageTestSetTest, LoadFile )
{
  Path p;
  File fp;
  std::string ts = nom::file_timestamp();
  IValueDeserializer* serializer = new JsonCppDeserializer();
  Size2i resolution( 640, 480 );

  ImageTestSet obj;
  obj.set_platform_stamp( PlatformStamp{ "stale", "stale", "stale", "stale" } );
  obj.set_directory( fp.currentPath() );
  EXPECT_TRUE( obj.load_file( serializer ) );

  EXPECT_EQ( "ImageTestSetTest", obj.test_set() )
  << "Test set name should match";

  EXPECT_EQ( "SaveImageTestSet", obj.test_name() )
  << "Test name should match";

  EXPECT_EQ( NOM_VERSION.version_string() + "-" + nom::revision(), obj.version() )
  << "Version string should match";

  EXPECT_EQ( ts, obj.timestamp() )
  << "Timestamp string should match";

  EXPECT_EQ( "Output file sanity test", obj.comment() )
  << "Test comment should match";

  EXPECT_EQ( resolution, obj.resolution() )
  << "Resolution should match";

  const PlatformStamp expected_stamp = expected_platform_stamp();
  EXPECT_EQ( expected_stamp, obj.platform_stamp() )
  << "Platform stamp should match the saved host system info";
  EXPECT_FALSE( obj.platform_stamp().os_name.empty() );
  EXPECT_FALSE( obj.platform_stamp().os_version.empty() );
  EXPECT_FALSE( obj.platform_stamp().architecture.empty() );
  EXPECT_FALSE( obj.platform_stamp().hostname.empty() );

  EXPECT_EQ( 4, obj.images().size() )
  << "Unexpected image file list size";

  EXPECT_EQ( fp.currentPath(), obj.directory() )
  << "Image file directory should be the current path";

  EXPECT_EQ( "FakeImageFile1_0.png", obj.image(0) )
  << "Unexpected image file path";

  EXPECT_EQ( "FakeImageFile2_0.png", obj.image(1) )
  << "Unexpected image file path";

  EXPECT_EQ( "FakeImageFile3_0.png", obj.image(2) )
  << "Unexpected image file path";

  EXPECT_EQ( "FakeImageFile4_0.png", obj.image(3) )
  << "Unexpected image file path";
}

TEST( ImageTestSetTest, PlatformStampJsonSchemaAndLegacyLoad )
{
  Path p;
  File fp;
  const std::string info_path = fp.currentPath() + p.native() + "info.json";

  JsonCppDeserializer deserializer;
  Value raw;
  ASSERT_TRUE( deserializer.load( info_path, raw ) );

  const Value& stamp_val = raw["batch"].find( "platform_stamp" );
  ASSERT_TRUE( stamp_val.object_type() );

  const PlatformStamp expected = expected_platform_stamp();
  EXPECT_EQ( expected.os_name, stamp_val.find( "os_name" ).get_string() );
  EXPECT_EQ( expected.os_version, stamp_val.find( "os_version" ).get_string() );
  EXPECT_EQ( expected.architecture, stamp_val.find( "architecture" ).get_string() );
  EXPECT_EQ( expected.hostname, stamp_val.find( "hostname" ).get_string() );

  // Verify loading an info.json without platform_stamp clears the stamp cleanly.
  Value legacy;
  legacy["batch"]["test_set"] = "LegacySet";
  legacy["batch"]["test_name"] = "LegacyTest";
  legacy["batch"]["version"] = "0.0.0";
  legacy["batch"]["timestamp"] = "2020_01_01_00_00_00";
  legacy["batch"]["comment"] = "";
  legacy["batch"]["resolution"]["width"] = 320;
  legacy["batch"]["resolution"]["height"] = 240;

  JsonCppSerializer serializer;
  ASSERT_TRUE( serializer.save( legacy, info_path ) );

  ImageTestSet loaded;
  loaded.set_directory( fp.currentPath() );
  ASSERT_TRUE( loaded.load_file( &deserializer ) );
  EXPECT_EQ( PlatformStamp(), loaded.platform_stamp() );
  EXPECT_TRUE( loaded.platform_stamp().empty() );
}

TEST( ImageTestSetTest, HTMLInfoTableIncludesPlatformStampWhenFound )
{
  ImageTestSet ref_set;
  ref_set.set_comment( "Legacy reference" );
  ref_set.set_platform_stamp( PlatformStamp() );

  ImageTestSet test_set;
  test_set.set_comment( "Current run" );
  test_set.set_platform_stamp( PlatformStamp{
    "Linux",
    "6.18.0-test",
    "x86_64",
    "build-host"
  } );

  ImageDiffResultBatch empty_results;
  HTMLTestResultWriter writer( ref_set, test_set, empty_results );
  const std::string html = writer.output();

  const std::size_t ref_pos = html.find( "Reference Set:" );
  const std::size_t test_pos = html.find( "Test Set:" );
  ASSERT_NE( std::string::npos, ref_pos );
  ASSERT_NE( std::string::npos, test_pos );

  const std::string ref_section = html.substr( ref_pos, test_pos - ref_pos );
  const std::string test_section = html.substr( test_pos );

  // Legacy reference without platform_stamp omits the platform rows
  EXPECT_EQ( std::string::npos, ref_section.find( "OS Name:" ) );
  EXPECT_EQ( std::string::npos, ref_section.find( "OS Version:" ) );
  EXPECT_EQ( std::string::npos, ref_section.find( "Architecture:" ) );
  EXPECT_EQ( std::string::npos, ref_section.find( "Hostname:" ) );

  // Test set with platform_stamp renders all four rows below Comment:
  const std::size_t comment_pos = test_section.find( "Comment:" );
  const std::size_t os_name_pos = test_section.find( "OS Name:" );
  const std::size_t os_ver_pos = test_section.find( "OS Version:" );
  const std::size_t arch_pos = test_section.find( "Architecture:" );
  const std::size_t host_pos = test_section.find( "Hostname:" );

  ASSERT_NE( std::string::npos, comment_pos );
  ASSERT_NE( std::string::npos, os_name_pos );
  ASSERT_NE( std::string::npos, os_ver_pos );
  ASSERT_NE( std::string::npos, arch_pos );
  ASSERT_NE( std::string::npos, host_pos );

  EXPECT_LT( comment_pos, os_name_pos );
  EXPECT_LT( os_name_pos, os_ver_pos );
  EXPECT_LT( os_ver_pos, arch_pos );
  EXPECT_LT( arch_pos, host_pos );

  EXPECT_NE( std::string::npos, test_section.find( "<td>Linux</td>" ) );
  EXPECT_NE( std::string::npos, test_section.find( "<td>6.18.0-test</td>" ) );
  EXPECT_NE( std::string::npos, test_section.find( "<td>x86_64</td>" ) );
  EXPECT_NE( std::string::npos, test_section.find( "<td>build-host</td>" ) );
}

} // namespace nom

int main( int argc, char** argv )
{
  ::testing::InitGoogleTest( &argc, argv );

  return RUN_ALL_TESTS();
}
