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

TEST( ConsoleLoggerTest, AppendedCategoriesHaveIndependentPrioritiesAndFiltering )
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

TEST( ConsoleLoggerTest, DefaultPriorities )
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

TEST( ConsoleLoggerTest, SetPriorityAndReset )
{
  ConsoleLogger::set_priority( NOM_LOG_CATEGORY_SYSTEM,
                                  NOM_LOG_PRIORITY_DEBUG );
  EXPECT_EQ( ConsoleLogger::priority( NOM_LOG_CATEGORY_SYSTEM ),
             NOM_LOG_PRIORITY_DEBUG );

  ConsoleLogger::reset_priorities();
  EXPECT_EQ( ConsoleLogger::priority( NOM_LOG_CATEGORY_SYSTEM ),
             NOM_LOG_PRIORITY_CRITICAL );
}

TEST( ConsoleLoggerTest, SetAllPriorities )
{
  ConsoleLogger::set_all_priorities( NOM_LOG_PRIORITY_VERBOSE );
  EXPECT_EQ( ConsoleLogger::priority( NOM_LOG_CATEGORY_SYSTEM ),
             NOM_LOG_PRIORITY_VERBOSE );
  EXPECT_EQ( ConsoleLogger::priority( NOM ), NOM_LOG_PRIORITY_VERBOSE );

  ConsoleLogger::reset_priorities();
}

TEST( ConsoleLoggerTest, PrefixedMessage )
{
  std::ostringstream buffer;

  {
    ConsoleLogger logger( buffer, NOM_LOG_CATEGORY_APPLICATION,
                             NOM_LOG_PRIORITY_INFO );
    logger.write( "hello", "world" );
  }

  EXPECT_EQ( buffer.str(), "INFO: hello world\n" );
}

TEST( ConsoleLoggerTest, FilteredPriority )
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

TEST( ConsoleLoggerTest, Uint8Write )
{
  std::ostringstream buffer;

  {
    ConsoleLogger logger( buffer, NOM_LOG_CATEGORY_APPLICATION,
                             NOM_LOG_PRIORITY_INFO );
    logger.write( static_cast<uint8_t>( 42 ) );
  }

  EXPECT_EQ( buffer.str(), "INFO: 42\n" );
}

int main( int argc, char** argv )
{
  ::testing::InitGoogleTest( &argc, argv );

  return RUN_ALL_TESTS();
}
