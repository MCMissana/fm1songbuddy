// Songs: everything on the FM-1 (all of its flash: its firmware, and what that keeps) under a name, to load back later
// and pick up where it was, firmware and all. NAME.bin in /songs on the SD card is the flash, as a backup's is, and
// NAME.txt what it was, with its sha256 (a song that isn't as it was saved is never loaded). Saved and loaded through
// the boot loader (jobs::saveSong, loadSong)
#pragma once

#include <string.h>
#include <strings.h>

#include <string>
#include <vector>

#define SONGS_DIR "/songs"
#define SONG_NAME_MAX 32

namespace songs {
struct Song {
  std::string name;      // "Night drive"
  std::string firmware;  // what the FM-1 ran ("FM-1_974", "" if it didn't say)
  std::string sha256;    // of the .bin, as it was saved ("" if its .txt is missing)
};
std::vector<Song> list();  // by name
int count();               // how many (without reading what each is)
bool find(const std::string& name, Song& out);
std::string file(const std::string& name);  // "/songs/NAME.bin"
bool isSong(const std::string& file);       // "/songs/..."
// a song's file is whole, and as it was saved: 0 or an error
const char* check(const std::string& file);

// a name as it's typed, as the SD card (FAT, and Windows with the card as a USB disk) takes it: "" if there's nothing
// left of it
inline std::string clean(const std::string& typed) {
  std::string s;
  for (char c : typed) {
    s += c < ' ' || c > '~' || strchr("\\/:*?\"<>|", c) ? '-' : c;
  }
  size_t a = s.find_first_not_of(" .");
  s = a == std::string::npos ? "" : s.substr(a, SONG_NAME_MAX);
  while (!s.empty() && (s.back() == ' ' || s.back() == '.')) {
    s.pop_back();
  }
  // (Windows' own names, whatever comes after a dot: "aux.1" too)
  static const char* const DEVICES[] = {"con", "prn", "aux", "nul"};
  std::string stem = s.substr(0, s.find('.'));
  bool taken = stem.size() == 4 && (!strncasecmp(stem.c_str(), "com", 3) || !strncasecmp(stem.c_str(), "lpt", 3)) &&
               stem[3] >= '0' && stem[3] <= '9';
  for (const char* d : DEVICES) {
    taken |= !strcasecmp(stem.c_str(), d);
  }
  return taken ? "_" + s : s;
}
}  // namespace songs
