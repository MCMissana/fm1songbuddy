// A song's name, as the SD card takes it (songs.h clean)
#include "songs.h"

#include <stdio.h>

static int bad;

static void is(const char* typed, const char* want) {
  std::string got = songs::clean(typed);
  if (got != want) {
    printf("clean(\"%s\") is \"%s\", not \"%s\"\n", typed, got.c_str(), want);
    bad++;
  }
}

int main() {
  is("Night drive", "Night drive");
  is("  spaces.. ", "spaces");
  is("", "");
  is(" . ", "");
  is("../../fm1/x", "-..-fm1-x");
  is("what? a/b", "what- a-b");
  is("v1.2", "v1.2");
  is("AUX", "_AUX");
  is("con.1", "_con.1");
  is("lpt1", "_lpt1");
  is("console", "console");
  is("caf\xC3\xA9", "caf--");
  is("123456789012345678901234567890123456", "12345678901234567890123456789012");
  is("1234567890123456789012345678901 3456", "1234567890123456789012345678901");
  printf(bad ? "songs: %d wrong\n" : "songs: ok\n", bad);
  return bad != 0;
}
