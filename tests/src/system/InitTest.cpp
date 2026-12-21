#include <chrono>
#include <nomlib/system/init.hpp>

#include <gtest/gtest.h>

#include <sstream>
#include <string>
#include <utility>
#include <vector>

#include <nomlib/core/ConsoleLogger.hpp>
#include <nomlib/system/filesystem.hpp>

namespace {

struct InitCall
{
  nom::InitResult result;
  std::string out;
  std::string err;
};

using InitFunction = nom::InitResult (*)( int, char*[], std::ostream&,
                                         std::ostream& );

InitCall call_options( const std::vector<std::string>& arguments,
                       InitFunction function = nom::parse_command_line )
{
  std::vector<std::string> storage{ "init-test" };
  storage.insert( storage.end(), arguments.begin(), arguments.end() );
  std::vector<char*> argv;
  argv.reserve( storage.size() );
  for( auto& argument : storage ) {
    argv.push_back( &argument[0] );
  }

  std::ostringstream out;
  std::ostringstream err;
  const auto result = function( static_cast<int>( argv.size() ),
                                argv.data(), out, err );
  return { result, out.str(), err.str() };
}

class InitTest: public ::testing::Test
{
  protected:
    void SetUp() override
    {
      nom::ConsoleLogger::reset_priorities();
      nom::ConsoleLogger::set_rate_limit( 3 );
      nom::ConsoleLogger::set_rate_limit_window( std::chrono::minutes( 1 ) );
    }

    void TearDown() override
    {
      nom::ConsoleLogger::reset_priorities();
      nom::ConsoleLogger::set_rate_limit( 3 );
      nom::ConsoleLogger::set_rate_limit_window( std::chrono::minutes( 1 ) );
    }
};

TEST_F(InitTest, HelpAndVersionReturnWithoutChangingDirectoryOrPriorities)
{
  const auto working_directory = nom::filesystem::current_path();
  for( const auto& option : { "--help", "-h", "--version" } ) {
    const auto call = call_options( { "--priority=DEBUG", "--ratelimit=12", option }, nom::init );
    const bool version = std::string( option ) == "--version";
    EXPECT_EQ( version ? nom::InitResult::Version : nom::InitResult::Help,
               call.result );
    EXPECT_NE( std::string::npos,
               call.out.find( version ? "nomlib v" : "Usage:" ) );
    EXPECT_TRUE( call.err.empty() );
    EXPECT_EQ( working_directory.native(), nom::filesystem::current_path().native() );
    EXPECT_EQ( nom::NOM_LOG_PRIORITY_CRITICAL,
               nom::ConsoleLogger::priority( NOM_LOG_CATEGORY_SYSTEM ) );
    EXPECT_EQ( std::chrono::seconds( 60 ), nom::ConsoleLogger::rate_limit_window() );
  }
}

TEST_F(InitTest, HelpHasPriorityOverVersionRegardlessOfOrder)
{
  EXPECT_EQ( nom::InitResult::Help,
             call_options( { "--version", "--help" }, nom::init ).result );
  EXPECT_EQ( nom::InitResult::Help,
             call_options( { "--help", "--version" }, nom::init ).result );
}

TEST_F(InitTest, PriorityOptionsAcceptAllLevelsCaseInsensitively)
{
  const std::vector<std::pair<std::string, nom::LogPriority>> priorities = {
    { "vErBoSe", nom::NOM_LOG_PRIORITY_VERBOSE },
    { "DEBUG", nom::NOM_LOG_PRIORITY_DEBUG },
    { "info", nom::NOM_LOG_PRIORITY_INFO },
    { "WaRn", nom::NOM_LOG_PRIORITY_WARN },
    { "ERROR", nom::NOM_LOG_PRIORITY_ERROR },
    { "critical", nom::NOM_LOG_PRIORITY_CRITICAL }
  };
  for( const auto& value : priorities ) {
    for( const auto& arguments : std::vector<std::vector<std::string>>{
           { "--priority", value.first }, { "--priority=" + value.first } } ) {
      const auto call = call_options( arguments );
      EXPECT_EQ( nom::InitResult::Ready, call.result ) << value.first;
      EXPECT_TRUE( call.err.empty() );
      for( int category = 0; category < NOM_LOG_CATEGORY_COUNT; ++category ) {
        EXPECT_EQ( value.second, nom::ConsoleLogger::priority( category ) );
      }
    }
  }
}

TEST_F(InitTest, ParseErrorsPreserveDirectoryAndEarlierPriority)
{
  const auto working_directory = nom::filesystem::current_path();
  for( const auto& arguments : std::vector<std::vector<std::string>>{
         { "--priority" }, { "--priority", "" }, { "--priority=" },
         { "--priority=bad" }, { "--priority", "--" },
         { "--priority=DEBUG", "--priority=invalid" } } ) {
    const auto call = call_options( arguments, nom::init );
    EXPECT_EQ( nom::InitResult::Error, call.result );
    EXPECT_FALSE( call.err.empty() );
    EXPECT_EQ( working_directory.native(), nom::filesystem::current_path().native() );
    EXPECT_EQ( nom::NOM_LOG_PRIORITY_CRITICAL,
               nom::ConsoleLogger::priority( NOM_LOG_CATEGORY_SYSTEM ) );
  }
}

TEST_F(InitTest, UnknownArgumentsAndEndOfOptionsRemainForApplication)
{
  EXPECT_EQ( nom::InitResult::Ready,
             call_options( { "--application-option", "value" } ).result );
  EXPECT_EQ( nom::InitResult::Help,
             call_options( { "--application-option", "--help" } ).result );
  EXPECT_EQ( nom::InitResult::Ready,
             call_options( { "--", "--help", "--priority=bad", "--ratelimit=bad" } ).result );
}

TEST_F(InitTest, RepeatedPriorityOptionsUseTheLastValue)
{
  const auto call = call_options(
    { "--priority=DEBUG", "--priority", "error" } );
  EXPECT_EQ( nom::InitResult::Ready, call.result );
  EXPECT_EQ( nom::NOM_LOG_PRIORITY_ERROR,
             nom::ConsoleLogger::priority( NOM_LOG_CATEGORY_SYSTEM ) );
}

TEST_F(InitTest, RateLimitAcceptsOneTo999SecondsInBothForms)
{
  for( const auto& value : { std::string( "1" ), std::string( "999" ) } ) {
    for( const auto& arguments : std::vector<std::vector<std::string>>{
           { "--ratelimit", value }, { "--ratelimit=" + value } } ) {
      const auto call = call_options( arguments );
      EXPECT_EQ( nom::InitResult::Ready, call.result ) << value;
      EXPECT_TRUE( call.err.empty() );
      EXPECT_EQ( std::chrono::seconds( std::stoi( value ) ),
                 nom::ConsoleLogger::rate_limit_window() );
    }
  }
}

TEST_F(InitTest, RateLimitRejectsMissingNonIntegerAndOutOfRangeValues)
{
  for( const auto& arguments : std::vector<std::vector<std::string>>{
         { "--ratelimit" }, { "--ratelimit", "" }, { "--ratelimit=" },
         { "--ratelimit", "0" }, { "--ratelimit=1000" },
         { "--ratelimit", "-1" }, { "--ratelimit=1.5" },
         { "--ratelimit=5s" }, { "--ratelimit=+5" }, { "--ratelimit= 5" },
         { "--ratelimit=5 " }, { "--ratelimit=no" },
         { "--ratelimit=999999999999999999999999999" },
         { "--ratelimit", "--" } } ) {
    const auto call = call_options( arguments );
    EXPECT_EQ( nom::InitResult::Error, call.result );
    EXPECT_FALSE( call.err.empty() );
    EXPECT_EQ( std::chrono::minutes( 1 ),
               nom::ConsoleLogger::rate_limit_window() );
  }
}

TEST_F(InitTest, RepeatedRateLimitUsesLastValue)
{
  const auto call = call_options( { "--ratelimit=12", "--ratelimit", "45" } );
  EXPECT_EQ( nom::InitResult::Ready, call.result );
  EXPECT_EQ( std::chrono::seconds( 45 ),
             nom::ConsoleLogger::rate_limit_window() );
}

TEST_F(InitTest, InvalidOptionsPreserveEarlierRateLimitAndPriority)
{
  nom::ConsoleLogger::set_rate_limit_window( std::chrono::seconds( 20 ) );
  for( const auto& arguments : std::vector<std::vector<std::string>>{
         { "--ratelimit=12", "--priority=DEBUG", "--ratelimit=1000" },
         { "--ratelimit=12", "--priority=invalid" } } ) {
    const auto call = call_options( arguments, nom::init );
    EXPECT_EQ( nom::InitResult::Error, call.result );
    EXPECT_EQ( std::chrono::seconds( 20 ), nom::ConsoleLogger::rate_limit_window() );
    EXPECT_EQ( nom::NOM_LOG_PRIORITY_CRITICAL,
               nom::ConsoleLogger::priority( NOM_LOG_CATEGORY_SYSTEM ) );
  }
}

TEST_F(InitTest, InitAppliesRateLimitBeforeSubsystemInitialization)
{
  // A regular source file cannot serve as an executable's parent directory.
  std::string executable = std::string( __FILE__ ) + "/init-test";
  char option[] = "--ratelimit=37";
  char* argv[] = { &executable[0], option };
  std::ostringstream out;
  std::ostringstream err;
  EXPECT_EQ( nom::InitResult::Error, nom::init( 2, argv, out, err ) );
  EXPECT_EQ( std::chrono::seconds( 37 ), nom::ConsoleLogger::rate_limit_window() );
}

TEST_F(InitTest, DebugAndVerbosePriorityDisableRateLimitUnlessExplicitlySet)
{
  for( const auto& level : { std::string( "DEBUG" ), std::string( "VERBOSE" ) } ) {
    nom::ConsoleLogger::set_rate_limit( 3 );
    const auto call = call_options( { "--priority", level } );
    EXPECT_EQ( nom::InitResult::Ready, call.result );
    EXPECT_EQ( 0u, nom::ConsoleLogger::rate_limit() );
  }

  nom::ConsoleLogger::set_rate_limit( 3 );
  const auto explicit_window = call_options( { "--priority=DEBUG", "--ratelimit=10" } );
  EXPECT_EQ( nom::InitResult::Ready, explicit_window.result );
  EXPECT_EQ( 3u, nom::ConsoleLogger::rate_limit() );
  EXPECT_EQ( std::chrono::seconds( 10 ), nom::ConsoleLogger::rate_limit_window() );

  nom::ConsoleLogger::set_rate_limit( 3 );
  const auto info_level = call_options( { "--priority=INFO" } );
  EXPECT_EQ( nom::InitResult::Ready, info_level.result );
  EXPECT_EQ( 3u, nom::ConsoleLogger::rate_limit() );

  const auto no_limit = call_options( { "--priority=INFO", "--no-ratelimit" } );
  EXPECT_EQ( nom::InitResult::Ready, no_limit.result );
  EXPECT_EQ( 0u, nom::ConsoleLogger::rate_limit() );
}



} // namespace

int main( int argc, char** argv )
{
  ::testing::InitGoogleTest( &argc, argv );
  return RUN_ALL_TESTS();
}
