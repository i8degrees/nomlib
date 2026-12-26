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
#include "../sys_info_internal.hpp"

#include <cstddef>
#include <cstdio>
#include <sys/sysctl.h>
#include <sys/utsname.h>

namespace nom {
namespace priv {

int query_system_info(SystemInfo* info)
{
  struct utsname uts;
  if (uname(&uts) != 0) {
    return -1;
  }

  std::snprintf(info->os_name, sizeof(info->os_name), "macOS");
  std::snprintf(info->arch, sizeof(info->arch), "%s", uts.machine);
  std::snprintf(info->hostname, sizeof(info->hostname), "%s", uts.nodename);

  std::size_t len = sizeof(info->os_version);
  // Fetch marketing version (e.g., "15.2") instead of Darwin kernel version
  if (sysctlbyname("kern.osproductversion", info->os_version, &len, nullptr, 0) != 0) {
    std::snprintf(info->os_version, sizeof(info->os_version), "%s", uts.release);
  } else {
    info->os_version[sizeof(info->os_version) - 1] = '\0';
  }

  return 0;
}

} // namespace priv
} // namespace nom
