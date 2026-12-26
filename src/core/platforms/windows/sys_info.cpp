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

#ifndef WIN32_LEAN_AND_MEAN
  #define WIN32_LEAN_AND_MEAN
#endif
#ifndef NOMINMAX
  #define NOMINMAX
#endif
#include <windows.h>

#include <cstdio>
#include <cstring>

namespace nom {
namespace priv {

namespace {

using RtlGetVersionPtr = LONG(WINAPI*)(PRTL_OSVERSIONINFOW);

} // namespace

int query_system_info(SystemInfo* info)
{
  std::snprintf(info->os_name, sizeof(info->os_name), "Windows");

  // 1. True OS version via RtlGetVersion (bypasses manifest shims)
  HMODULE hNtdll = GetModuleHandleW(L"ntdll.dll");
  if (hNtdll != nullptr) {
    FARPROC proc = GetProcAddress(hNtdll, "RtlGetVersion");
    if (proc != nullptr) {
      RtlGetVersionPtr fnRtlGetVersion = nullptr;
      static_assert(sizeof(fnRtlGetVersion) == sizeof(proc),
                    "Function pointer size mismatch");
      std::memcpy(&fnRtlGetVersion, &proc, sizeof(fnRtlGetVersion));

      RTL_OSVERSIONINFOW osvi;
      std::memset(&osvi, 0, sizeof(osvi));
      osvi.dwOSVersionInfoSize = sizeof(osvi);
      if (fnRtlGetVersion(&osvi) == 0) {
        // Note: Build >= 22000 indicates Windows 11 (Major is still 10)
        std::snprintf(info->os_version,
                      sizeof(info->os_version),
                      "%lu.%lu.%lu",
                      osvi.dwMajorVersion,
                      osvi.dwMinorVersion,
                      osvi.dwBuildNumber);
      }
    }
  }

  // 2. Native hardware architecture
  SYSTEM_INFO sysInfo;
  GetNativeSystemInfo(&sysInfo);
  switch (sysInfo.wProcessorArchitecture) {
    case PROCESSOR_ARCHITECTURE_AMD64:
      std::snprintf(info->arch, sizeof(info->arch), "x86_64");
      break;
#ifdef PROCESSOR_ARCHITECTURE_ARM64
    case PROCESSOR_ARCHITECTURE_ARM64:
      std::snprintf(info->arch, sizeof(info->arch), "arm64");
      break;
#endif
    case PROCESSOR_ARCHITECTURE_INTEL:
      std::snprintf(info->arch, sizeof(info->arch), "x86");
      break;
    case PROCESSOR_ARCHITECTURE_ARM:
      std::snprintf(info->arch, sizeof(info->arch), "arm");
      break;
    default:
      std::snprintf(info->arch, sizeof(info->arch), "unknown");
      break;
  }

  // 3. Hostname (UTF-8 encoded)
  WCHAR wHostname[256];
  DWORD size = static_cast<DWORD>(sizeof(wHostname) / sizeof(wHostname[0]));
  if (GetComputerNameExW(ComputerNameDnsHostname, wHostname, &size)) {
    WideCharToMultiByte(CP_UTF8,
                        0,
                        wHostname,
                        -1,
                        info->hostname,
                        static_cast<int>(sizeof(info->hostname)),
                        nullptr,
                        nullptr);
    info->hostname[sizeof(info->hostname) - 1] = '\0';
  }

  return 0;
}

} // namespace priv
} // namespace nom
