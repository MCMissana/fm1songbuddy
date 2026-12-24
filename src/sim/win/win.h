// The simulator on Windows (env:sim-win): what the app and the simulator use that Windows hasn't, included before
// every file (platformio.ini). The other headers here stand in for the Mac's and SDL's, as much of them as the
// simulator uses, so its own files are the same on both. All of it is in win.cpp
#pragma once
#ifdef __cplusplus
#include <direct.h>
#include <io.h>
#include <string.h>
#include <sys/stat.h>
inline int mkdir(const char* path, int) {
  return _mkdir(path);
}
inline int fsync(int fd) {
  return _commit(fd);
}
inline const char* strcasestr(const char* s, const char* what) {
  for (size_t n = strlen(what); *s; s++) {
    if (!_strnicmp(s, what, n)) {
      return s;
    }
  }
  return 0;
}
#endif
