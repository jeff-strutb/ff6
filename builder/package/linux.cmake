# package/linux.cmake: clang aimed at 64-bit Linux from a Mac, linked with LLVM's ld.lld. For x86-64 it is against a sysroot
# of the Steam Runtime 3 ("sniper", Debian 11, glibc 2.31): what it builds runs on the Steam Deck and on any x86-64 Linux
# with glibc 2.31 or later. For ARM it is against Ubuntu 22.04's C library, glibc 2.35. build.sh gives LINUX_CPU (x86_64 or
# aarch64), LINUX_SYSROOT and LLVM_BIN in the environment, which cmake's own trials of the compiler see as well.
set(CMAKE_SYSTEM_NAME Linux)
set(CMAKE_SYSTEM_PROCESSOR $ENV{LINUX_CPU})
set(CMAKE_SYSROOT $ENV{LINUX_SYSROOT})
set(CMAKE_C_COMPILER clang)
set(CMAKE_C_COMPILER_TARGET $ENV{LINUX_CPU}-linux-gnu)
set(CMAKE_C_FLAGS_INIT "-fno-math-errno -Wno-unused-command-line-argument")
if(CMAKE_SYSTEM_PROCESSOR STREQUAL "x86_64")
  string(PREPEND CMAKE_C_FLAGS_INIT "-march=x86-64-v2 ")
endif()
find_program(LINUX_LLD ld.lld REQUIRED)
set(CMAKE_EXE_LINKER_FLAGS_INIT "--ld-path=${LINUX_LLD}")
set(CMAKE_AR $ENV{LLVM_BIN}/llvm-ar CACHE FILEPATH "")
set(CMAKE_RANLIB $ENV{LLVM_BIN}/llvm-ranlib CACHE FILEPATH "")
set(CMAKE_FIND_ROOT_PATH_MODE_PROGRAM NEVER)
set(CMAKE_FIND_ROOT_PATH_MODE_LIBRARY ONLY)
set(CMAKE_FIND_ROOT_PATH_MODE_INCLUDE ONLY)
