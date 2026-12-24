#include "songs.h"

#include <dirent.h>
#include <stdio.h>
#include <sys/stat.h>

#include <algorithm>

#include "catalog.h"
#include "hal.h"

std::string songs::file(const std::string& name) {
  return SONGS_DIR "/" + name + ".bin";
}

bool songs::isSong(const std::string& file) {
  return !file.compare(0, sizeof SONGS_DIR, SONGS_DIR "/");
}

// what NAME.txt says (jobs.cpp flashText writes it)
static void readText(songs::Song& s) {
  std::string p = catalog::path(SONGS_DIR "/" + s.name + ".txt");
  FILE* f = fopen(p.c_str(), "r");
  if (!f) {
    return;
  }
  char line[128];
  while (fgets(line, sizeof line, f)) {
    line[strcspn(line, "\r\n")] = 0;
    if (!strncmp(line, "firmware ", 9)) {
      s.firmware = strcmp(line + 9, "?") ? line + 9 : "";
    } else if (!strncmp(line, "sha256   ", 9)) {
      s.sha256 = line + 9;
    }
  }
  fclose(f);
}

// their names, as the card has them
static std::vector<songs::Song> names() {
  std::vector<songs::Song> out;
  std::string dir = catalog::path(SONGS_DIR);
  if (DIR* d = dir.empty() ? 0 : opendir(dir.c_str())) {
    while (dirent* e = readdir(d)) {
      size_t n = strlen(e->d_name);
      if (n > 4 && e->d_name[0] != '.' && !strcasecmp(e->d_name + n - 4, ".bin")) {
        out.push_back({std::string(e->d_name, n - 4), "", ""});
      }
    }
    closedir(d);
  }
  return out;
}

int songs::count() {
  return (int)names().size();
}

std::vector<songs::Song> songs::list() {
  std::vector<Song> out = names();
  std::sort(out.begin(), out.end(),
            [](const Song& a, const Song& b) { return strcasecmp(a.name.c_str(), b.name.c_str()) < 0; });
  for (Song& s : out) {
    readText(s);
  }
  return out;
}

bool songs::find(const std::string& name, Song& out) {
  struct stat st;
  std::string p = catalog::path(file(name));
  if (name.empty() || p.empty() || stat(p.c_str(), &st)) {
    return false;
  }
  out = {name, "", ""};
  readText(out);
  return true;
}

const char* songs::check(const std::string& from) {
  size_t head = sizeof SONGS_DIR;  // ("/songs/")
  Song s;
  if (from.size() <= head + 4 || !find(from.substr(head, from.size() - head - 4), s)) {
    return "That song isn't on the SD card.";
  }
  if (s.sha256.size() != 64) {
    return "Its .txt is missing on the SD card, so the song can't be checked.";
  }
  char sha[65] = "";
  if (!hal::sha256(catalog::path(from).c_str(), sha) || strcasecmp(sha, s.sha256.c_str())) {
    return "The song's file is damaged: it isn't as it was saved.";
  }
  return 0;
}
