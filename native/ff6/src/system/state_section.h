/* state_section.h: put before every file of a kept group by the build (state.h): its variables go into two sections of
   the group's own, those that begin as zeros and those that do not. STATE_GROUP is one of state.h's groups. */
#ifdef __APPLE__
#if STATE_GROUP == 0
#pragma clang section bss = "__DATA,ff6_zeros,zerofill" data = "__DATA,ff6_values"
#elif STATE_GROUP == 1
#pragma clang section bss = "__DATA,ff6_run_zeros,zerofill" data = "__DATA,ff6_run_values"
#else
#pragma clang section bss = "__DATA,ff6_snd_zeros,zerofill" data = "__DATA,ff6_snd_values"
#endif
#else
#if STATE_GROUP == 0
#pragma clang section bss = "ff6_zeros" data = "ff6_values"
#elif STATE_GROUP == 1
#pragma clang section bss = "ff6_run_zeros" data = "ff6_run_values"
#else
#pragma clang section bss = "ff6_snd_zeros" data = "ff6_snd_values"
#endif
#endif
