/* state_section.h: put before every file of the game's state by the build (state.h): its variables go into two sections
   of their own, those that begin as zeros and those that do not. */
#ifdef __APPLE__
#pragma clang section bss = "__DATA,ff6_zeros,zerofill" data = "__DATA,ff6_values"
#else
#pragma clang section bss = "ff6_zeros" data = "ff6_values"
#endif
