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
#include <cstdio>
#include <fstream>
#include <iostream>
#include <sstream>
#include <string>

#include "gtest/gtest.h"

#include <nomlib/system.hpp>
#include <nomlib/system/filesystem.hpp>

namespace nom {

class ColorDatabaseTest: public ::testing::Test
{
  public:
    ColorDatabaseTest( void )
    {
      // Enable function call tracing of engine initialization
      nom::ConsoleLogger::set_priority( NOM_LOG_CATEGORY_TRACE_SYSTEM, nom::LogPriority::NOM_LOG_PRIORITY_VERBOSE );

      // Enable initialization status logging
      nom::ConsoleLogger::set_priority( NOM_LOG_CATEGORY_SYSTEM, nom::LogPriority::NOM_LOG_PRIORITY_INFO );
    }

    ~ColorDatabaseTest( void )
    {
      // ...
    }

  protected:
    ColorDatabase colors;
};

TEST_F( ColorDatabaseTest, CoreAPI )
{
  this->colors.append_color( "Black", Color4i( 0, 0, 0, 255 ) );
  this->colors.append_color( "White", Color4i( 255, 255, 255, 255 ) );
  this->colors.append_color( "Red", Color4i( 255, 0, 0, 255 ) );
  this->colors.append_color( "Green", Color4i( 0, 255, 0, 255 ) );
  this->colors.append_color( "Blue", Color4i( 0, 0, 255, 255 ) );
  this->colors.append_color( "Yellow", Color4i( 255, 255, 0 ) );
  this->colors.append_color( "Magenta", Color4i( 255, 0, 255 ) );
  this->colors.append_color( "Cyan", Color4i( 0, 255, 255, 255 ) );
  this->colors.append_color( "Silver", Color4i( 192, 192, 192, 255 ) );
  this->colors.append_color( "Purple", Color4i( 128, 0, 128, 255 ) );
  this->colors.append_color( "Orange", Color4i( 255, 165, 0, 255 ) );
  this->colors.append_color( "LightGray", Color4i( 99, 99, 99, 255 ) );
  this->colors.append_color( "Gray", Color4i( 67, 67, 67, 255 ) );
  this->colors.append_color( "SkyBlue", Color4i( 110, 144, 190, 255 ) );

  ASSERT_TRUE( this->colors.find_color( "Black" ) == Color4i( 0, 0, 0, 255 ) );
  ASSERT_TRUE( this->colors.find_color( "White" ) == Color4i( 255, 255, 255, 255 ) );
  ASSERT_TRUE( this->colors.find_color( "SkyBlue" ) == Color4i( 110, 144, 190, 255 ) );

  this->colors.erase_color( "Black" );
  this->colors.erase_color( "White" );
  this->colors.erase_color( "SkyBlue" );

  ASSERT_FALSE( this->colors.find_color( "Black" ) == Color4i( 0, 0, 0, 255 ) );
  ASSERT_FALSE( this->colors.find_color( "White" ) == Color4i( 255, 255, 255, 255 ) );
  ASSERT_FALSE( this->colors.find_color( "SkyBlue" ) == Color4i( 110, 144, 190, 255 ) );
}

TEST_F( ColorDatabaseTest, SystemColorsAPI )
{
  // SystemColors::initialize();

  ASSERT_TRUE( SystemColors::colors().find_color( "Black" ) == Color4i( 0, 0, 0, 255 ) );
  ASSERT_TRUE( SystemColors::colors().find_color( "White" ) == Color4i( 255, 255, 255, 255 ) );
  ASSERT_TRUE( SystemColors::colors().find_color( "Red" ) == Color4i( 255, 0, 0, 255 ) );
  ASSERT_TRUE( SystemColors::colors().find_color( "Green" ) == Color4i( 0, 255, 0, 255 ) );
  ASSERT_TRUE( SystemColors::colors().find_color( "Blue" ) == Color4i( 0, 0, 255, 255 ) );
  ASSERT_TRUE( SystemColors::colors().find_color( "Yellow" ) == Color4i( 255, 255, 0 ) );
  ASSERT_TRUE( SystemColors::colors().find_color( "Magenta" ) == Color4i( 255, 0, 255 ) );
  ASSERT_TRUE( SystemColors::colors().find_color( "Cyan" ) == Color4i( 0, 255, 255, 255 ) );
  ASSERT_TRUE( SystemColors::colors().find_color( "Silver" ) == Color4i( 192, 192, 192, 255 ) );
  ASSERT_TRUE( SystemColors::colors().find_color( "Purple" ) == Color4i( 128, 0, 128, 255 ) );
  ASSERT_TRUE( SystemColors::colors().find_color( "Orange" ) == Color4i( 255, 165, 0, 255 ) );
  ASSERT_TRUE( SystemColors::colors().find_color( "LightGray" ) == Color4i( 99, 99, 99, 255 ) );
  ASSERT_TRUE( SystemColors::colors().find_color( "Gray" ) == Color4i( 67, 67, 67, 255 ) );
  ASSERT_TRUE( SystemColors::colors().find_color( "SkyBlue" ) == Color4i( 110, 144, 190, 255 ) );

  SystemColors::colors().erase_color( "Black" );
  SystemColors::colors().erase_color( "White" );
  SystemColors::colors().erase_color( "SkyBlue" );

  ASSERT_TRUE( SystemColors::colors().find_color( "Black" ) == Color4i::null );
  ASSERT_TRUE( SystemColors::colors().find_color( "White" ) == Color4i::null );
  ASSERT_TRUE( SystemColors::colors().find_color( "SkyBlue" ) == Color4i::null );

  SystemColors::shutdown();
}

TEST_F( ColorDatabaseTest, ImportGimpPaletteStream )
{
  std::istringstream gpl(
    "GIMP Palette\r\n"
    "Name: Ravenous Sample\r\n"
    "Columns: 4\r\n"
    "# Comment line\r\n"
    "\r\n"
    " 25  34  39\tLynx\r\n"
    " 43  66  81   Dark Wolf  \r\n"
    "255   0 128\r\n"
    "  0 128 255 Duplicate\r\n"
    " 10  20  30 Duplicate\r\n"
  );

  ASSERT_TRUE( this->colors.load_gpl( gpl ) );
  EXPECT_EQ( "Ravenous Sample", this->colors.name() );
  EXPECT_EQ( 4, this->colors.columns() );
  ASSERT_EQ( 5u, this->colors.size() );

  EXPECT_EQ( Color4i( 25, 34, 39, 255 ), this->colors.find_color( "Lynx" ) );
  EXPECT_EQ( Color4i( 43, 66, 81, 255 ), this->colors.find_color( "Dark Wolf" ) );
  EXPECT_EQ( Color4i( 255, 0, 128, 255 ), this->colors.find_color( "#ff0080" ) );
  EXPECT_EQ( Color4i( 0, 128, 255, 255 ), this->colors.find_color( "Duplicate" ) );
  EXPECT_EQ( Color4i( 10, 20, 30, 255 ), this->colors.find_color( "Duplicate_2" ) );

  const auto ordered = this->colors.entries();
  ASSERT_EQ( 5u, ordered.size() );
  EXPECT_EQ( "Lynx", ordered[0].first );
  EXPECT_EQ( "Dark Wolf", ordered[1].first );
  EXPECT_EQ( "#ff0080", ordered[2].first );
  EXPECT_EQ( "Duplicate", ordered[3].first );
  EXPECT_EQ( "Duplicate_2", ordered[4].first );
}

TEST_F( ColorDatabaseTest, ImportGimpPaletteFile )
{
  const filesystem::path tmp_path =
    filesystem::path( ::testing::TempDir() ) / "nomlib_color_db_test.gpl";

  {
    std::ofstream out( tmp_path.native() );
    ASSERT_TRUE( out.is_open() );
    out << "GIMP Palette\n"
           "# Ravenous by Chris Burnell\n"
           "# Colors: 16\n"
           " 25  34  39 Lynx\n"
           " 43  66  81 Wolf\n"
           " 68 101 122 Bowhead\n"
           " 95 138 166 Raven\n"
           "140 175 198 Highland\n"
           "186 213 231 Coyote\n"
           "236 251 255 Bear\n"
           " 11  11  11 Thunder\n"
           " 42  42  42 Mineshaft\n"
           " 79  79  79 Kaiser\n"
           "114 114 114 Nickel\n"
           "221 221 221 Yeti\n"
           "249 249 249 Snowy\n"
           "234 181  56 Aspen\n"
           " 61 129  55 Conifer\n"
           "224  22  27 Maple\n";
  }

  ASSERT_TRUE( this->colors.load_gpl( tmp_path.native() ) );
  EXPECT_EQ( 16u, this->colors.size() );
  EXPECT_EQ( Color4i( 25, 34, 39, 255 ), this->colors.find_color( "Lynx" ) );
  EXPECT_EQ( Color4i( 249, 249, 249, 255 ), this->colors.find_color( "Snowy" ) );
  EXPECT_EQ( Color4i( 224, 22, 27, 255 ), this->colors.find_color( "Maple" ) );

  std::remove( tmp_path.native().c_str() );
}

TEST_F( ColorDatabaseTest, ImportGimpPaletteInvalid )
{
  ASSERT_TRUE( this->colors.append_color( "Existing", Color4i( 1, 2, 3, 255 ) ) );

  EXPECT_FALSE( this->colors.load_gpl( "/nonexistent/path/palette.gpl" ) );

  {
    std::istringstream bad_header( "Not A Palette\n255 0 0 Red\n" );
    EXPECT_FALSE( this->colors.load_gpl( bad_header ) );
  }
  {
    std::istringstream out_of_range( "GIMP Palette\n256 0 0 TooBright\n" );
    EXPECT_FALSE( this->colors.load_gpl( out_of_range ) );
  }
  {
    std::istringstream negative_val( "GIMP Palette\n-1 0 0 Neg\n" );
    EXPECT_FALSE( this->colors.load_gpl( negative_val ) );
  }
  {
    std::istringstream malformed( "GIMP Palette\n12 abc 34 Broken\n" );
    EXPECT_FALSE( this->colors.load_gpl( malformed ) );
  }
  {
    std::istringstream empty_entries( "GIMP Palette\n# only comments\n" );
    EXPECT_FALSE( this->colors.load_gpl( empty_entries ) );
  }

  // Database must remain unmodified after failed imports.
  EXPECT_EQ( 1u, this->colors.size() );
  EXPECT_EQ( Color4i( 1, 2, 3, 255 ), this->colors.find_color( "Existing" ) );
}

TEST_F( ColorDatabaseTest, ExportJson )
{
  ASSERT_TRUE( this->colors.append_color( "Lynx", Color4i( 25, 34, 39, 255 ) ) );
  ASSERT_TRUE( this->colors.append_color( "Quoted \"Name\"\\1", Color4i( 224, 22, 27, 255 ) ) );
  ASSERT_TRUE( this->colors.append_color( "Translucent", Color4i( 16, 32, 48, 128 ) ) );

  const std::string expected =
    "{\n"
    "  \"Lynx\": \"#192227\",\n"
    "  \"Quoted \\\"Name\\\"\\\\1\": \"#e0161b\",\n"
    "  \"Translucent\": \"#10203080\"\n"
    "}\n";

  EXPECT_EQ( expected, this->colors.export_json() );

  // Verify opaque hex output round-trips with make_color_from_hex_string.
  EXPECT_EQ( Color4i( 25, 34, 39, 255 ),
             make_color_from_hex_string( ColorDatabase::color_to_hex( Color4i( 25, 34, 39, 255 ) ) ) );

  const filesystem::path tmp_json =
    filesystem::path( ::testing::TempDir() ) / "nomlib_color_db_test.json";
  ASSERT_TRUE( this->colors.export_json( tmp_json.native() ) );

  std::ifstream in( tmp_json.native() );
  ASSERT_TRUE( in.is_open() );
  std::ostringstream contents;
  contents << in.rdbuf();
  EXPECT_EQ( expected, contents.str() );

  std::remove( tmp_json.native().c_str() );
}

TEST_F( ColorDatabaseTest, SystemColorsLoadGplAndExportJson )
{
  SystemColors::shutdown();

  const filesystem::path tmp_gpl =
    filesystem::path( ::testing::TempDir() ) / "nomlib_syscolors_test.gpl";
  const filesystem::path tmp_json =
    filesystem::path( ::testing::TempDir() ) / "nomlib_syscolors_test.json";

  {
    std::ofstream out( tmp_gpl.native() );
    ASSERT_TRUE( out.is_open() );
    out << "GIMP Palette\n"
           " 25  34  39 Lynx\n"
           "224  22  27 Maple\n";
  }

  ASSERT_TRUE( SystemColors::colors().load_gpl( tmp_gpl.native() ) );
  EXPECT_EQ( Color4i( 25, 34, 39, 255 ), SystemColors::colors().find_color( "Lynx" ) );
  EXPECT_EQ( Color4i( 224, 22, 27, 255 ), SystemColors::colors().find_color( "Maple" ) );
  // Built-in colors remain available.
  EXPECT_EQ( Color4i( 0, 0, 0, 255 ), SystemColors::colors().find_color( "Black" ) );

  ASSERT_TRUE( SystemColors::colors().export_json( tmp_json.native() ) );
  std::ifstream in( tmp_json.native() );
  ASSERT_TRUE( in.is_open() );
  std::ostringstream contents;
  contents << in.rdbuf();
  EXPECT_NE( std::string::npos, contents.str().find( "\"Lynx\": \"#192227\"" ) );
  EXPECT_NE( std::string::npos, contents.str().find( "\"Maple\": \"#e0161b\"" ) );

  std::remove( tmp_gpl.native().c_str() );
  std::remove( tmp_json.native().c_str() );
  SystemColors::shutdown();
}

} // namespace nom

int main( int argc, char** argv )
{
  ::testing::InitGoogleTest( &argc, argv );

  return RUN_ALL_TESTS();
}
