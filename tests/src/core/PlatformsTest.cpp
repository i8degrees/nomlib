/******************************************************************************

  nomlib - C++11 cross-platform game engine

Copyright (c) 2013, 2014, 2015 Jeffrey Carpenter <i8degrees@gmail.com>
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
#include <cstring>
#include <string>

#include "gtest/gtest.h"

#include "nomlib/core/platforms.hpp"

#if defined(NOM_PLATFORM_POSIX)
  #include <sys/utsname.h>
#endif

namespace {

TEST(PlatformsTest, GetSystemInfoRejectsNullPointer)
{
  EXPECT_EQ(-1, nom::get_system_info(nullptr));
}

TEST(PlatformsTest, GetSystemInfoPopulatesFields)
{
  nom::SystemInfo info;
  ASSERT_EQ(0, nom::get_system_info(&info));

  EXPECT_STRNE("", info.os_name);
  EXPECT_STRNE("", info.os_version);
  EXPECT_STRNE("", info.arch);
  EXPECT_STRNE("", info.hostname);

#if defined(NOM_PLATFORM_WINDOWS)
  EXPECT_STREQ("Windows", info.os_name);
#elif defined(NOM_PLATFORM_OSX)
  EXPECT_STREQ("macOS", info.os_name);
#elif defined(NOM_PLATFORM_LINUX)
  EXPECT_STREQ("Linux", info.os_name);
#endif

#if defined(NOM_PLATFORM_POSIX)
  struct utsname uts;
  ASSERT_EQ(0, uname(&uts));
  EXPECT_STREQ(uts.machine, info.arch);
  EXPECT_STREQ(uts.nodename, info.hostname);
  #if !defined(NOM_PLATFORM_OSX)
  EXPECT_STREQ(uts.sysname, info.os_name);
  EXPECT_STREQ(uts.release, info.os_version);
  #endif
#endif
}

TEST(PlatformsTest, GetSystemInfoClearsExistingContents)
{
  nom::SystemInfo info;
  std::memset(&info, 'X', sizeof(info));

  ASSERT_EQ(0, nom::get_system_info(&info));

  const std::size_t name_len = std::strlen(info.os_name);
  ASSERT_LT(name_len, sizeof(info.os_name));
  for (std::size_t i = name_len; i < sizeof(info.os_name); ++i) {
    EXPECT_EQ('\0', info.os_name[i]);
  }
}

TEST(PlatformsTest, PlatformInfoMatchesDetectedEnvironment)
{
  const nom::PlatformSpec spec = nom::platform_info();
  EXPECT_NE(nullptr, spec.name);
  EXPECT_STRNE("Unknown", spec.name);
  EXPECT_GT(spec.num_cpus, 0);

#if defined(NOM_PLATFORM_WINDOWS)
  EXPECT_EQ(nom::PLATFORM_WINDOWS, spec.env);
#elif defined(NOM_PLATFORM_OSX)
  EXPECT_EQ(nom::PLATFORM_OSX, spec.env);
#elif defined(NOM_PLATFORM_LINUX)
  EXPECT_EQ(nom::PLATFORM_LINUX, spec.env);
#elif defined(NOM_PLATFORM_BSD)
  EXPECT_EQ(nom::PLATFORM_BSD, spec.env);
#endif
}

} // namespace

int main(int argc, char** argv)
{
  ::testing::InitGoogleTest(&argc, argv);
  return RUN_ALL_TESTS();
}
