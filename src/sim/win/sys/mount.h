// (win.h)
#pragma once
#include <stdint.h>
struct statfs {
  uint64_t f_blocks, f_bavail, f_bsize;
};
int statfs(const char* path, struct statfs* s);
