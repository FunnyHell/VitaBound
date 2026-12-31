// PS Vita (newlib) ships <stdio.h> declarations for these POSIX functions but
// no implementation, while Lua's liolib.c is compiled with LUA_USE_POSIX and
// calls all of them.  Provide the minimal possible behaviour:
//   - file locking is a no-op (single process, newlib stdio already locks
//     internally where it matters),
//   - popen has no process spawning on the Vita, so it fails and Lua raises
//     the usual "'popen' not supported" style error instead of crashing.

#include <cstdio>

#ifdef __vita__

extern "C" {

void flockfile(FILE*) {
}

void funlockfile(FILE*) {
}

FILE* popen(const char*, const char*) {
  return nullptr;
}

int pclose(FILE*) {
  return -1;
}

}

#endif
