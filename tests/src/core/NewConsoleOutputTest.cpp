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

#include "nomlib/core/NewConsoleOutput.hpp"

using namespace nom;

TEST( NewConsoleOutputTest, DefaultPriorities )
{
  EXPECT_EQ( NewConsoleOutput::priority( NOM_LOG_CATEGORY_APPLICATION ),
             NOM_LOG_PRIORITY_INFO );
  EXPECT_EQ( NewConsoleOutput::priority( NOM_LOG_CATEGORY_ASSERT ),
             NOM_LOG_PRIORITY_WARN );
  EXPECT_EQ( NewConsoleOutput::priority( NOM_LOG_CATEGORY_TEST ),
             NOM_LOG_PRIORITY_VERBOSE );
  EXPECT_EQ( NewConsoleOutput::priority( NOM ), NOM_LOG_PRIORITY_VERBOSE );
  EXPECT_EQ( NewConsoleOutput::priority( NOM_LOG_CATEGORY_SYSTEM ),
             NOM_LOG_PRIORITY_CRITICAL );
}

TEST( NewConsoleOutputTest, SetPriorityAndReset )
{
  NewConsoleOutput::set_priority( NOM_LOG_CATEGORY_SYSTEM,
                                  NOM_LOG_PRIORITY_DEBUG );
  EXPECT_EQ( NewConsoleOutput::priority( NOM_LOG_CATEGORY_SYSTEM ),
             NOM_LOG_PRIORITY_DEBUG );

  NewConsoleOutput::reset_priorities();
  EXPECT_EQ( NewConsoleOutput::priority( NOM_LOG_CATEGORY_SYSTEM ),
             NOM_LOG_PRIORITY_CRITICAL );
}

TEST( NewConsoleOutputTest, SetAllPriorities )
{
  NewConsoleOutput::set_all_priorities( NOM_LOG_PRIORITY_VERBOSE );
  EXPECT_EQ( NewConsoleOutput::priority( NOM_LOG_CATEGORY_SYSTEM ),
             NOM_LOG_PRIORITY_VERBOSE );
  EXPECT_EQ( NewConsoleOutput::priority( NOM ), NOM_LOG_PRIORITY_VERBOSE );

  NewConsoleOutput::reset_priorities();
}

TEST( NewConsoleOutputTest, PrefixedMessage )
{
  std::ostringstream buffer;

  {
    NewConsoleOutput logger( buffer, NOM_LOG_CATEGORY_APPLICATION,
                             NOM_LOG_PRIORITY_INFO );
    logger.write( "hello", "world" );
  }

  EXPECT_EQ( buffer.str(), "INFO: hello world\n" );
}

TEST( NewConsoleOutputTest, FilteredPriority )
{
  std::ostringstream buffer;

  NewConsoleOutput::set_priority( NOM_LOG_CATEGORY_APPLICATION,
                                  NOM_LOG_PRIORITY_CRITICAL );

  {
    NewConsoleOutput logger( buffer, NOM_LOG_CATEGORY_APPLICATION,
                             NOM_LOG_PRIORITY_INFO );
    logger.write( "suppressed" );
  }

  EXPECT_TRUE( buffer.str().empty() );

  NewConsoleOutput::reset_priorities();
}

TEST( NewConsoleOutputTest, Uint8Write )
{
  std::ostringstream buffer;

  {
    NewConsoleOutput logger( buffer, NOM_LOG_CATEGORY_APPLICATION,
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
