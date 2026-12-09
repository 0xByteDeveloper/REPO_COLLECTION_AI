// vmd — platform.h
// DEV (REPO_COLLECTION_AI/virtualmachine_detect/DEV) — platform tespiti ve ortak tanımlar.
// Hedef platformlar: Windows 7/10/11 x64 (birincil), Linux x64 (geliştirme doğrulaması).
// Tüm Windows'a özgü API kullanımı VMD_OS_WINDOWS ile korunur; diğer platformlarda
// ilgili metrik "UNAVAILABLE" döner (uygulanabilirlik alanları types.h'de tanımlı).
#pragma once

#if defined(_WIN32) || defined(_WIN64)
  #define VMD_OS_WINDOWS 1
#elif defined(__linux__)
  #define VMD_OS_LINUX 1
#endif

#if defined(__x86_64__) || defined(_M_X64) || defined(__i386__) || defined(_M_IX86)
  #define VMD_ARCH_X86 1
#endif

#include <cstdint>
#include <cstddef>
#include <string>
#include <vector>

#if defined(VMD_OS_WINDOWS)
  #define WIN32_LEAN_AND_MEAN
  #define NOMINMAX
  #include <windows.h>
#elif defined(VMD_OS_LINUX)
  #include <unistd.h>
#endif
