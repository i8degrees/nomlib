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
#include "gtest/gtest.h"

#include <sstream>
#include <atomic>
#include <thread>
#include <vector>
#include <cstdlib>

#include "../../../src/core/LogRateLimiter.hpp"

#include "nomlib/core/ConsoleLogger.hpp"

using namespace nom;

static_assert( NOM == 19, "NOM category value is historical" );
static_assert( NOM_LOG_CATEGORY_APPLICATION == 20, "APPLICATION category value is historical" );
static_assert( NOM_LOG_CATEGORY_ERROR == 21, "ERROR category value is historical" );
static_assert( NOM_LOG_CATEGORY_ASSERT == 22, "ASSERT category value is historical" );
static_assert( NOM_LOG_CATEGORY_SYSTEM == 23, "SYSTEM category value is historical" );
static_assert( NOM_LOG_CATEGORY_AUDIO == 24, "AUDIO category value is historical" );
static_assert( NOM_LOG_CATEGORY_VIDEO == 25, "VIDEO category value is historical" );
static_assert( NOM_LOG_CATEGORY_RENDER == 26, "RENDER category value is historical" );
static_assert( NOM_LOG_CATEGORY_ACTION == 27, "ACTION category value is historical" );
static_assert( NOM_LOG_CATEGORY_ACTION_PLAYER == 28, "ACTION_PLAYER category value is historical" );
static_assert( NOM_LOG_CATEGORY_ACTION_QUEUE == 29, "ACTION_QUEUE category value is historical" );
static_assert( NOM_LOG_CATEGORY_EVENT == 30, "EVENT category value is historical" );
static_assert( NOM_LOG_CATEGORY_TEST == 31, "TEST category value is historical" );
static_assert( NOM_LOG_CATEGORY_GUI == 32, "GUI category value is historical" );
static_assert( NOM_LOG_CATEGORY_MEMORY == 33, "MEMORY category value is historical" );
static_assert( NOM_LOG_CATEGORY_MEMORY_TOTALS == 34, "MEMORY_TOTALS category value is historical" );
static_assert( NOM_LOG_CATEGORY_STATES == 35, "STATES category value is historical" );
static_assert( NOM_LOG_CATEGORY_TRACE == 36, "TRACE category value is historical" );
static_assert( NOM_LOG_CATEGORY_TRACE_AUDIO == 37, "TRACE_AUDIO category value is historical" );
static_assert( NOM_LOG_CATEGORY_TRACE_FONTS == 38, "TRACE_FONTS category value is historical" );
static_assert( NOM_LOG_CATEGORY_TRACE_VIDEO == 39, "TRACE_VIDEO category value is historical" );
static_assert( NOM_LOG_CATEGORY_TRACE_RENDER == 40, "TRACE_RENDER category value is historical" );
static_assert( NOM_LOG_CATEGORY_TRACE_GUI == 41, "TRACE_GUI category value is historical" );
static_assert( NOM_LOG_CATEGORY_TRACE_EVENT == 42, "TRACE_EVENT category value is historical" );
static_assert( NOM_LOG_CATEGORY_TRACE_STATES == 43, "TRACE_STATES category value is historical" );
static_assert( NOM_LOG_CATEGORY_TRACE_SYSTEM == 44, "TRACE_SYSTEM category value is historical" );
static_assert( NOM_LOG_CATEGORY_TRACE_UNIT_TEST == 45, "TRACE_UNIT_TEST category value is historical" );
static_assert( NOM_LOG_CATEGORY_TRACE_ACTION == 46, "TRACE_ACTION category value is historical" );
static_assert( NOM_LOG_CATEGORY_CUSTOM == 47, "CUSTOM category value is historical" );
static_assert( NOM_LOG_CATEGORY_GAME == 48, "GAME category follows the historical categories" );
static_assert( NOM_LOG_CATEGORY_TRACE_GRAPHICS == 49, "TRACE_GRAPHICS category follows GAME" );
static_assert( NOM_LOG_CATEGORY_GRAPHICS == 50, "GRAPHICS is the final built-in category" );
static_assert( NOM_LOG_CATEGORY_COUNT == 51, "category count bounds all built-in categories" );

struct ShutdownLogger
{
  ~ShutdownLogger()
  {
    ConsoleLogger::set_rate_limit( 1 );
    std::ostringstream buffer;
    {
      ConsoleLogger logger( buffer, NOM, NOM_LOG_PRIORITY_INFO );
      logger.write( "shutdown message" );
    }
    if( buffer.str() != "INFO: shutdown message\n" ) {
      std::abort();
    }
  }
};

ShutdownLogger shutdown_logger;

TEST( ConsoleLoggerShutdownDeathTest, LoggingOutlivesStaticDestruction )
{
  ::testing::FLAGS_gtest_death_test_style = "threadsafe";
  EXPECT_EXIT( {
    ConsoleLogger::set_rate_limit( 3 );
    ConsoleLogger::set_priority( NOM, NOM_LOG_PRIORITY_INFO );
    std::exit( 0 );
  }, ::testing::ExitedWithCode( 0 ), "" );
}

class ConsoleLoggerTest: public ::testing::Test
{
  protected:
    void SetUp() override
    {
      ConsoleLogger::reset_priorities();
      ConsoleLogger::set_rate_limit( 3 );
    }

    void TearDown() override
    {
      ConsoleLogger::reset_priorities();
      ConsoleLogger::set_rate_limit( 3 );
    }
};

TEST_F( ConsoleLoggerTest, AppendedCategoriesHaveIndependentPrioritiesAndFiltering )
{
  const int categories[] = {
    NOM_LOG_CATEGORY_GAME,
    NOM_LOG_CATEGORY_TRACE_GRAPHICS,
    NOM_LOG_CATEGORY_GRAPHICS
  };

  ConsoleLogger::reset_priorities();

  for( const int category : categories )
  {
    ConsoleLogger::set_priority( category, NOM_LOG_PRIORITY_WARN );
    EXPECT_EQ( ConsoleLogger::priority( category ), NOM_LOG_PRIORITY_WARN );

    std::ostringstream filtered;
    {
      ConsoleLogger logger( filtered, category, NOM_LOG_PRIORITY_INFO );
      logger.write( "suppressed" );
    }
    EXPECT_TRUE( filtered.str().empty() );

    std::ostringstream accepted;
    {
      ConsoleLogger logger( accepted, category, NOM_LOG_PRIORITY_WARN );
      logger.write( "visible" );
    }
    EXPECT_EQ( accepted.str(), "WARN: visible\n" );
  }

  ConsoleLogger::set_priority( NOM_LOG_CATEGORY_COUNT, NOM_LOG_PRIORITY_VERBOSE );
  EXPECT_EQ( ConsoleLogger::priority( NOM_LOG_CATEGORY_COUNT ),
             NOM_LOG_PRIORITY_CRITICAL );
  ConsoleLogger::reset_priorities();
}

TEST_F( ConsoleLoggerTest, DefaultPriorities )
{
  EXPECT_EQ( ConsoleLogger::priority( NOM_LOG_CATEGORY_APPLICATION ),
             NOM_LOG_PRIORITY_INFO );
  EXPECT_EQ( ConsoleLogger::priority( NOM_LOG_CATEGORY_ASSERT ),
             NOM_LOG_PRIORITY_WARN );
  EXPECT_EQ( ConsoleLogger::priority( NOM_LOG_CATEGORY_TEST ),
             NOM_LOG_PRIORITY_VERBOSE );
  EXPECT_EQ( ConsoleLogger::priority( NOM ), NOM_LOG_PRIORITY_VERBOSE );
  EXPECT_EQ( ConsoleLogger::priority( NOM_LOG_CATEGORY_SYSTEM ),
             NOM_LOG_PRIORITY_CRITICAL );
}

TEST_F( ConsoleLoggerTest, SetPriorityAndReset )
{
  ConsoleLogger::set_priority( NOM_LOG_CATEGORY_SYSTEM,
                                  NOM_LOG_PRIORITY_DEBUG );
  EXPECT_EQ( ConsoleLogger::priority( NOM_LOG_CATEGORY_SYSTEM ),
             NOM_LOG_PRIORITY_DEBUG );

  ConsoleLogger::reset_priorities();
  EXPECT_EQ( ConsoleLogger::priority( NOM_LOG_CATEGORY_SYSTEM ),
             NOM_LOG_PRIORITY_CRITICAL );
}

TEST_F( ConsoleLoggerTest, SetAllPriorities )
{
  ConsoleLogger::set_all_priorities( NOM_LOG_PRIORITY_VERBOSE );
  EXPECT_EQ( ConsoleLogger::priority( NOM_LOG_CATEGORY_SYSTEM ),
             NOM_LOG_PRIORITY_VERBOSE );
  EXPECT_EQ( ConsoleLogger::priority( NOM ), NOM_LOG_PRIORITY_VERBOSE );

  ConsoleLogger::reset_priorities();
}

TEST_F( ConsoleLoggerTest, PrefixedMessage )
{
  std::ostringstream buffer;

  {
    ConsoleLogger logger( buffer, NOM_LOG_CATEGORY_APPLICATION,
                             NOM_LOG_PRIORITY_INFO );
    logger.write( "hello", "world" );
  }

  EXPECT_EQ( buffer.str(), "INFO: hello world\n" );
}

TEST_F( ConsoleLoggerTest, FilteredPriority )
{
  std::ostringstream buffer;

  ConsoleLogger::set_priority( NOM_LOG_CATEGORY_APPLICATION,
                                  NOM_LOG_PRIORITY_CRITICAL );

  {
    ConsoleLogger logger( buffer, NOM_LOG_CATEGORY_APPLICATION,
                             NOM_LOG_PRIORITY_INFO );
    logger.write( "suppressed" );
  }

  EXPECT_TRUE( buffer.str().empty() );

  ConsoleLogger::reset_priorities();
}

TEST_F( ConsoleLoggerTest, Uint8Write )
{
  std::ostringstream buffer;

  {
    ConsoleLogger logger( buffer, NOM_LOG_CATEGORY_APPLICATION,
                             NOM_LOG_PRIORITY_INFO );
    logger.write( static_cast<uint8_t>( 42 ) );
  }

  EXPECT_EQ( buffer.str(), "INFO: 42\n" );
}

TEST_F( ConsoleLoggerTest, CapIsSharedAcrossCategoriesAndStreams )
{
  ConsoleLogger::set_all_priorities( NOM_LOG_PRIORITY_VERBOSE );
  std::ostringstream first;
  std::ostringstream second;
  for( int idx = 0; idx < 6; ++idx ) {
    ConsoleLogger logger( idx % 2 ? first : second,
                          idx % 2 ? NOM_LOG_CATEGORY_SYSTEM : NOM,
                          NOM_LOG_PRIORITY_WARN );
    logger.write( idx );
  }
  EXPECT_EQ( first.str(), "WARN: 1\n" );
  EXPECT_EQ( second.str(), "WARN: 0\nWARN: 2\n" );
}

TEST_F( ConsoleLoggerTest, ErrorsAndCriticalBypassWithoutConsumingAllowance )
{
  ConsoleLogger::set_all_priorities( NOM_LOG_PRIORITY_VERBOSE );
  std::ostringstream buffer;
  const LogPriority priorities[] = {
    NOM_LOG_PRIORITY_ERROR, NOM_LOG_PRIORITY_CRITICAL,
    NOM_LOG_PRIORITY_VERBOSE, NOM_LOG_PRIORITY_DEBUG, NOM_LOG_PRIORITY_INFO,
    NOM_LOG_PRIORITY_WARN, NOM_LOG_PRIORITY_ERROR, NOM_LOG_PRIORITY_CRITICAL
  };
  for( auto priority : priorities ) {
    ConsoleLogger logger( buffer, NOM, priority );
    logger.write( "message" );
  }
  EXPECT_EQ( buffer.str(),
             "ERROR: message\nCRITICAL: message\nVERBOSE: message\n"
             "DEBUG: message\nINFO: message\nERROR: message\nCRITICAL: message\n" );
}

TEST_F( ConsoleLoggerTest, EmptyAndFilteredMessagesDoNotConsumeAllowance )
{
  std::ostringstream buffer;
  for( int idx = 0; idx < 4; ++idx ) {
    ConsoleLogger empty( buffer, NOM, NOM_LOG_PRIORITY_INFO );
    ConsoleLogger filtered( buffer, NOM_LOG_CATEGORY_SYSTEM, NOM_LOG_PRIORITY_INFO );
    filtered.write( "filtered" );
  }
  for( int idx = 0; idx < 4; ++idx ) {
    ConsoleLogger logger( buffer, NOM, NOM_LOG_PRIORITY_INFO );
    logger.write( idx );
  }
  EXPECT_EQ( buffer.str(), "INFO: 0\nINFO: 1\nINFO: 2\n" );
}

TEST_F( ConsoleLoggerTest, ConfigurableCapAndDisablingResetHistory )
{
  std::ostringstream buffer;
  for( std::size_t cap : { 1u, 5u, 0u, 2u } ) {
    ConsoleLogger::set_rate_limit( cap );
    EXPECT_EQ( ConsoleLogger::rate_limit(), cap );
    buffer.str( "" );
    for( int idx = 0; idx < 7; ++idx ) {
      ConsoleLogger logger( buffer, NOM, NOM_LOG_PRIORITY_INFO );
      logger.write( "message" );
    }
    std::string expected;
    for( std::size_t idx = 0; idx < ( cap ? cap : 7 ); ++idx ) {
      expected += "INFO: message\n";
    }
    EXPECT_EQ( buffer.str(), expected );
  }
}


TEST_F( ConsoleLoggerTest, ConcurrentMessagesShareOneCap )
{
  ConsoleLogger::set_rate_limit( 3 );
  std::atomic<int> emitted{ 0 };
  std::vector<std::thread> threads;
  for( int idx = 0; idx < 12; ++idx ) {
    threads.emplace_back( [&emitted] {
      std::ostringstream buffer;
      {
        ConsoleLogger logger( buffer, NOM, NOM_LOG_PRIORITY_INFO );
        logger.write( "message" );
      }
      if( !buffer.str().empty() ) {
        ++emitted;
      }
    } );
  }
  for( auto& thread : threads ) {
    thread.join();
  }
  EXPECT_EQ( emitted.load(), 3 );
}

TEST( LogRateLimiterTest, RollingMinuteExpiresMessagesIndividually )
{
  priv::LogRateLimiter limiter;
  const priv::LogRateLimiter::Clock::time_point start{};
  using namespace std::chrono;
  EXPECT_TRUE( limiter.allow( start ) );
  EXPECT_TRUE( limiter.allow( start + seconds( 10 ) ) );
  EXPECT_TRUE( limiter.allow( start + seconds( 20 ) ) );
  EXPECT_FALSE( limiter.allow( start + seconds( 59 ) + milliseconds( 999 ) ) );
  EXPECT_TRUE( limiter.allow( start + seconds( 60 ) ) );
  EXPECT_FALSE( limiter.allow( start + seconds( 60 ) ) );
  EXPECT_FALSE( limiter.allow( start + seconds( 69 ) + milliseconds( 999 ) ) );
  EXPECT_TRUE( limiter.allow( start + seconds( 70 ) ) );
  EXPECT_TRUE( limiter.allow( start + seconds( 80 ) ) );
  EXPECT_FALSE( limiter.allow( start + seconds( 80 ) ) );
  EXPECT_TRUE( limiter.allow( start + minutes( 5 ) ) );
  EXPECT_TRUE( limiter.allow( start + minutes( 5 ) ) );
  EXPECT_TRUE( limiter.allow( start + minutes( 5 ) ) );
  EXPECT_FALSE( limiter.allow( start + minutes( 5 ) ) );
}

TEST( LogRateLimiterTest, ConfigurableRollingWindow )
{
  using namespace std::chrono;
  priv::LogRateLimiter limiter( 1, seconds( 10 ) );
  const priv::LogRateLimiter::Clock::time_point start{};
  EXPECT_EQ( seconds( 10 ), limiter.window() );
  EXPECT_TRUE( limiter.allow( start ) );
  EXPECT_FALSE( limiter.allow( start + seconds( 9 ) ) );
  EXPECT_TRUE( limiter.allow( start + seconds( 10 ) ) );

  limiter.set_window( seconds( 1 ) );
  EXPECT_EQ( seconds( 1 ), limiter.window() );
  EXPECT_TRUE( limiter.allow( start + seconds( 10 ) ) );
  EXPECT_FALSE( limiter.allow( start + seconds( 10 ) + milliseconds( 999 ) ) );
  EXPECT_TRUE( limiter.allow( start + seconds( 11 ) ) );

  limiter.set_window( seconds( 999 ) );
  EXPECT_TRUE( limiter.allow( start ) );
  EXPECT_FALSE( limiter.allow( start + seconds( 998 ) + milliseconds( 999 ) ) );
  EXPECT_TRUE( limiter.allow( start + seconds( 999 ) ) );

  // Non-positive windows must be ignored to preserve the positive-window contract.
  limiter.set_window( seconds( 0 ) );
  EXPECT_EQ( seconds( 999 ), limiter.window() );
  limiter.set_window( seconds( -10 ) );
  EXPECT_EQ( seconds( 999 ), limiter.window() );
}

TEST_F( ConsoleLoggerTest, ErrorsAndCriticalRouteToStderr )
{
  ConsoleLogger::set_all_priorities( NOM_LOG_PRIORITY_VERBOSE );
  ConsoleLogger::set_rate_limit( 0 );

  ::testing::internal::CaptureStdout();
  ::testing::internal::CaptureStderr();
  ConsoleLogger::message( NOM, NOM_LOG_PRIORITY_VERBOSE, "v_msg" );
  ConsoleLogger::message( NOM, NOM_LOG_PRIORITY_DEBUG, "d_msg" );
  ConsoleLogger::message( NOM, NOM_LOG_PRIORITY_INFO, "i_msg" );
  ConsoleLogger::message( NOM, NOM_LOG_PRIORITY_WARN, "w_msg" );
  ConsoleLogger::message( NOM, NOM_LOG_PRIORITY_ERROR, "e_msg" );
  ConsoleLogger::message( NOM, NOM_LOG_PRIORITY_CRITICAL, "c_msg" );
  const auto out = ::testing::internal::GetCapturedStdout();
  const auto err = ::testing::internal::GetCapturedStderr();

  EXPECT_NE( out.find( "VERBOSE: v_msg\n" ), std::string::npos );
  EXPECT_NE( out.find( "DEBUG: d_msg\n" ), std::string::npos );
  EXPECT_NE( out.find( "INFO: i_msg\n" ), std::string::npos );
  EXPECT_NE( out.find( "WARN: w_msg\n" ), std::string::npos );
  EXPECT_EQ( out.find( "e_msg" ), std::string::npos );
  EXPECT_EQ( out.find( "c_msg" ), std::string::npos );

  EXPECT_NE( err.find( "ERROR: e_msg\n" ), std::string::npos );
  EXPECT_NE( err.find( "CRITICAL: c_msg\n" ), std::string::npos );
  EXPECT_EQ( err.find( "v_msg" ), std::string::npos );
  EXPECT_EQ( err.find( "w_msg" ), std::string::npos );
}

TEST_F( ConsoleLoggerTest, NullMessageAndOutOfRangePriorityAreSafe )
{
  ConsoleLogger::set_all_priorities( NOM_LOG_PRIORITY_VERBOSE );
  ConsoleLogger::message( NOM, NOM_LOG_PRIORITY_INFO, nullptr );

  std::ostringstream buffer;
  {
    ConsoleLogger logger( buffer, NOM, static_cast<LogPriority>( 999 ) );
    logger.write( "oob" );
  }
  EXPECT_EQ( buffer.str(), "NULL: oob\n" );
}

int main( int argc, char** argv )
{
  ::testing::InitGoogleTest( &argc, argv );

  return RUN_ALL_TESTS();
}
