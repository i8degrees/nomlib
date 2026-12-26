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
#include <sstream>
#include <string>
#include <vector>

// nom::UnitTest framework
#include "nomlib/tests/UnitTest.hpp"

namespace nom {

class UnitTestFrameworkTest: public UnitTest
{
  public:
    virtual void SetUp( void )
    {
      // NOM_LOG_TRACE(NOM, NOM_LOG_PRIORITY_DEBUG);

      // Ensure that we can use this virtual method without any ill effects.
    }

    virtual void TearDown( void )
    {
      // NOM_LOG_TRACE(NOM, NOM_LOG_PRIORITY_DEBUG);

      // Ensure that we can use this virtual method without any ill effects.
    }

    static void SetUpTestCase( void )
    {
      // NOM_LOG_TRACE(NOM, NOM_LOG_PRIORITY_DEBUG);

      // Ensure that we can use this virtual method without any ill effects.
    }

    static void TearDownTestCase( void )
    {
      // NOM_LOG_TRACE(NOM, NOM_LOG_PRIORITY_DEBUG);

      // Ensure that we can use this virtual method without any ill effects.
    }
};

TEST_F( UnitTestFrameworkTest, GetterMethods )
{
  EXPECT_EQ( true, this->app_state() )
  << "App state should default to boolean TRUE";

  EXPECT_EQ( "UnitTestFrameworkTest", this->test_set() )
  << "Test set name should be the same as the test case name";

  EXPECT_EQ( "GetterMethods", this->test_name() )
  << "Test name should be the same as the test description";
}

TEST_F( UnitTestFrameworkTest, SetterMethods )
{
  EXPECT_EQ( true, this->app_state() )
  << "App state should default to boolean TRUE";

  EXPECT_EQ( "UnitTestFrameworkTest", this->test_set() )
  << "Test set name should be the same as the test case name";

  EXPECT_EQ( "SetterMethods", this->test_name() )
  << "Test name should be the same as the test description";

  // Note that these are private members of the nom::UnitTest interface
  this->set_test_set( "FrameworkTest" );
  this->set_test_name( "TestDescription" );

  EXPECT_EQ( "FrameworkTest", this->test_set() )
  << "Test set name should be the same as the test case name";

  EXPECT_EQ( "TestDescription", this->test_name() )
  << "Test name should be the same as the test description";
}

TEST_F( UnitTestFrameworkTest, AppState )
{
  EXPECT_EQ( true, this->app_state() )
  << "App state should default to boolean TRUE";

  this->set_app_state( false );
  EXPECT_EQ( false, this->app_state() )
  << "App state should be boolean FALSE";
}

TEST_F( UnitTestFrameworkTest, InvalidInit )
{
  nom::init_test( -1, nullptr );
}

TEST_F( UnitTestFrameworkTest, DefaultUnitTestFlags )
{
  nom::init_test( -1, nullptr );

  EXPECT_EQ( false, NOM_TEST_FLAG(interactive) )
  << "Interactive state flag should default to boolean FALSE";

  EXPECT_EQ( false, NOM_TEST_FLAG(reference_screenshot) )
  << "Reference state flag should default to boolean FALSE";

  EXPECT_EQ( "", NOM_TEST_FLAG(test_comment) )
  << "Test comment string should default to boolean FALSE";

  EXPECT_EQ( "Reference", NOM_TEST_FLAG(comparison_dir) )
  << "Comparison directory path string should default to \"Reference\"";

  EXPECT_EQ( false, NOM_TEST_FLAG(disable_comparison) )
  << "Image set comparison should be enabled by default";

  EXPECT_EQ( false, NOM_TEST_FLAG(no_html_output) )
  << "HTML test results should be enabled by default";

  EXPECT_EQ( false, NOM_TEST_FLAG(force_overwrite) )
  << "Force overwrite should default to boolean FALSE";
}

namespace {

struct TestCliCall
{
  InitResult result;
  std::string out;
  std::string err;
};

TestCliCall call_test_cli( const std::vector<std::string>& arguments )
{
  std::vector<std::string> storage{ "unit-test" };
  storage.insert( storage.end(), arguments.begin(), arguments.end() );
  std::vector<char*> argv;
  argv.reserve( storage.size() );
  for( auto& arg : storage ) {
    argv.push_back( &arg[0] );
  }

  std::ostringstream out;
  std::ostringstream err;
  const InitResult result =
    nom::parse_test_command_line( static_cast<int>( argv.size() ),
                                  argv.data(), out, err );
  return { result, out.str(), err.str() };
}

} // namespace

TEST_F( UnitTestFrameworkTest, HelpListsAllTestFlags )
{
  for( const auto& opt : { "--help", "-h" } )
  {
    nom::init_test( -1, nullptr );
    const auto call = call_test_cli( { "-i", "-r", opt } );
    EXPECT_EQ( InitResult::Help, call.result );
    EXPECT_TRUE( call.err.empty() );

    // Every NOM_TEST_FLAG option must appear in the help text
    EXPECT_NE( std::string::npos, call.out.find( "--help" ) );
    EXPECT_NE( std::string::npos, call.out.find( "--version" ) );
    EXPECT_NE( std::string::npos, call.out.find( "--interactive" ) );
    EXPECT_NE( std::string::npos, call.out.find( "--reference" ) );
    EXPECT_NE( std::string::npos, call.out.find( "--disable-comparison" ) );
    EXPECT_NE( std::string::npos, call.out.find( "--no-html" ) );
    EXPECT_NE( std::string::npos, call.out.find( "--compare" ) );
    EXPECT_NE( std::string::npos, call.out.find( "--message" ) );
    EXPECT_NE( std::string::npos, call.out.find( "--force" ) );

    // --help must not mutate NOM_TEST_FLAG state
    EXPECT_FALSE( NOM_TEST_FLAG(interactive) );
    EXPECT_FALSE( NOM_TEST_FLAG(reference_screenshot) );
  }
}

TEST_F( UnitTestFrameworkTest, HelpHasPriorityOverVersion )
{
  EXPECT_EQ( InitResult::Help,
             call_test_cli( { "--version", "--help" } ).result );
  EXPECT_EQ( InitResult::Help,
             call_test_cli( { "--help", "--version" } ).result );
}

TEST_F( UnitTestFrameworkTest, VersionReturnsVersionInfo )
{
  const auto call = call_test_cli( { "--version" } );
  EXPECT_EQ( InitResult::Version, call.result );
  EXPECT_TRUE( call.err.empty() );
  EXPECT_NE( std::string::npos, call.out.find( "nomlib v" ) );
}

TEST_F( UnitTestFrameworkTest, ParsesAllFlagsAndIgnoresEngineFlags )
{
  const auto call = call_test_cli( {
    "--priority", "DEBUG",
    "--ratelimit=15",
    "--no-ratelimit",
    "-i",
    "-r",
    "-d",
    "--no-html",
    "--message=hello world",
    "-f"
  } );

  EXPECT_EQ( InitResult::Ready, call.result );
  EXPECT_TRUE( call.err.empty() );
  EXPECT_TRUE( NOM_TEST_FLAG(interactive) );
  EXPECT_TRUE( NOM_TEST_FLAG(reference_screenshot) );
  EXPECT_TRUE( NOM_TEST_FLAG(disable_comparison) );
  EXPECT_TRUE( NOM_TEST_FLAG(no_html_output) );
  EXPECT_EQ( "hello world", NOM_TEST_FLAG(test_comment) );
  EXPECT_TRUE( NOM_TEST_FLAG(force_overwrite) );
}

TEST_F( UnitTestFrameworkTest, UnimplementedCompareAndUnknownOptionReturnError )
{
  const auto cmp_call = call_test_cli( { "--compare=OtherDir" } );
  EXPECT_EQ( InitResult::Error, cmp_call.result );
  EXPECT_FALSE( cmp_call.err.empty() );

  const auto bad_call = call_test_cli( { "--unknown-option" } );
  EXPECT_EQ( InitResult::Error, bad_call.result );
  EXPECT_FALSE( bad_call.err.empty() );
}

TEST_F( UnitTestFrameworkTest, InitTestEnvOrdersTestHelpBeforeEngineHelp )
{
  std::vector<std::string> storage{ "unit-test", "--help" };
  std::vector<char*> argv{ &storage[0][0], &storage[1][0] };
  std::ostringstream out;
  std::ostringstream err;

  const InitResult result =
    nom::init_test_env( static_cast<int>( argv.size() ),
                        argv.data(), out, err );
  EXPECT_EQ( InitResult::Help, result );
  EXPECT_TRUE( err.str().empty() );

  const std::string text = out.str();
  const std::size_t test_help_pos = text.find( "NOM_TEST_FLAG" );
  const std::size_t engine_help_pos = text.find( "Usage: nomlib" );
  ASSERT_NE( std::string::npos, test_help_pos );
  ASSERT_NE( std::string::npos, engine_help_pos );
  EXPECT_LT( test_help_pos, engine_help_pos );
}

TEST_F( UnitTestFrameworkTest, CustomTestArgsParseAndAppearInHelp )
{
  std::string custom_mode;
  TestArgs extra;
  extra.push_back( CommandLineOption{
    '\0',
    "custom-mode",
    "MODE",
    "Select custom test mode.",
    [&custom_mode]( const char* value, std::ostream& ) {
      custom_mode = value;
      return true;
    }
  } );

  {
    std::vector<std::string> storage{ "unit-test", "--help" };
    std::vector<char*> argv{ &storage[0][0], &storage[1][0] };
    std::ostringstream out;
    std::ostringstream err;
    EXPECT_EQ( InitResult::Help,
               nom::parse_test_command_line( 2, argv.data(), out, err, extra ) );
    EXPECT_NE( std::string::npos, out.str().find( "--custom-mode MODE" ) );
    EXPECT_NE( std::string::npos, out.str().find( "Select custom test mode." ) );
  }

  {
    std::vector<std::string> storage{ "unit-test", "-r", "--custom-mode=fast" };
    std::vector<char*> argv{ &storage[0][0], &storage[1][0], &storage[2][0] };
    std::ostringstream out;
    std::ostringstream err;
    EXPECT_EQ( InitResult::Ready,
               nom::parse_test_command_line( 3, argv.data(), out, err, extra ) );
    EXPECT_TRUE( err.str().empty() );
    EXPECT_TRUE( NOM_TEST_FLAG(reference_screenshot) );
    EXPECT_EQ( "fast", custom_mode );
  }
}

} // namespace nom

int main( int argc, char** argv )
{
  ::testing::InitGoogleTest( &argc, argv );

  // Parse command line options supported by our framework
  const auto test_result = nom::init_test( argc, argv, std::cout, std::cerr );
  if( test_result != nom::InitResult::Ready )
  {
    return test_result == nom::InitResult::Error ? NOM_EXIT_FAILURE : NOM_EXIT_SUCCESS;
  }

  return RUN_ALL_TESTS();
}
