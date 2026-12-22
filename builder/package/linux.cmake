# package/linux.cmake: clang aimed at 64-bit Linux (x86-64) from a Mac, against a sysroot of the Steam Runtime 3
# ("sniper", Debian 11, glibc 2.31), linked with LLVM's ld.lld. What it builds runs on the Steam Deck and on any x86-64
# Linux with glibc 2.31 or later. build.sh gives LINUX_SYSROOT and LLVM_BIN in the environment, which cmake's own trials
# of the compiler see as well.
set(CMAKE_SYSTEM_NAME Linux)
set(CMAKE_SYSTEM_PROCESSOR x86_64)
set(CMAKE_SYSROOT $ENV{LINUX_SYSROOT})
set(CMAKE_C_COMPILER clang)
set(CMAKE_C_COMPILER_TARGET x86_64-linux-gnu)
set(CMAKE_C_FLAGS_INIT "-march=x86-64-v2 -fno-math-errno -Wno-unused-command-line-argument")
find_program(LINUX_LLD ld.lld REQUIRED)
set(CMAKE_EXE_LINKER_FLAGS_INIT "--ld-path=${LINUX_LLD}")
set(CMAKE_AR $ENV{LLVM_BIN}/llvm-ar CACHE FILEPATH "")
set(CMAKE_RANLIB $ENV{LLVM_BIN}/llvm-ranlib CACHE FILEPATH "")
set(CMAKE_FIND_ROOT_PATH_MODE_PROGRAM NEVER)
set(CMAKE_FIND_ROOT_PATH_MODE_LIBRARY ONLY)
set(CMAKE_FIND_ROOT_PATH_MODE_INCLUDE ONLY)
