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
    void SetUp() override { nom::ConsoleLogger::reset_priorities(); }
    void TearDown() override { nom::ConsoleLogger::reset_priorities(); }
};

TEST_F(InitTest, HelpAndVersionReturnWithoutChangingDirectoryOrPriorities)
{
  const auto working_directory = nom::filesystem::current_path();
  for( const auto& option : { "--help", "-h", "--version" } ) {
    const auto call = call_options( { "--priority=DEBUG", option }, nom::init );
    const bool version = std::string( option ) == "--version";
    EXPECT_EQ( version ? nom::InitResult::Version : nom::InitResult::Help,
               call.result );
    EXPECT_NE( std::string::npos,
               call.out.find( version ? "nomlib v" : "Usage:" ) );
    EXPECT_TRUE( call.err.empty() );
    EXPECT_EQ( working_directory.native(), nom::filesystem::current_path().native() );
    EXPECT_EQ( nom::NOM_LOG_PRIORITY_CRITICAL,
               nom::ConsoleLogger::priority( NOM_LOG_CATEGORY_SYSTEM ) );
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
             call_options( { "--", "--help", "--priority=bad" } ).result );
}

TEST_F(InitTest, RepeatedPriorityOptionsUseTheLastValue)
{
  const auto call = call_options(
    { "--priority=DEBUG", "--priority", "error" } );
  EXPECT_EQ( nom::InitResult::Ready, call.result );
  EXPECT_EQ( nom::NOM_LOG_PRIORITY_ERROR,
             nom::ConsoleLogger::priority( NOM_LOG_CATEGORY_SYSTEM ) );
}

} // namespace

int main( int argc, char** argv )
{
  ::testing::InitGoogleTest( &argc, argv );
  return RUN_ALL_TESTS();
}
