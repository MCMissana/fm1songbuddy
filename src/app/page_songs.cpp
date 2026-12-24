// Songs (from Home): everything on the FM-1 saved under a name, and a tap to load it back, with the
// firmware it was made on (songs.h). What's on the FM-1 is backed up before anything is loaded
#include <stdio.h>
#include <string.h>

#include "fm1.h"
#include "hal.h"
#include "jobs.h"
#include "midi.h"
#include "songs.h"
#include "uboot.h"
#include "ui_priv.h"

using namespace ui;

static void songPage(lv_obj_t* page);
static void workPage(lv_obj_t* page);

static std::vector<songs::Song> all;
static std::string chosen;  // the song shown, or being saved or loaded
static uint32_t shownSeq;

static lv_obj_t* wrapped(lv_obj_t* body, const char* text, const lv_font_t* font, uint32_t c) {
  lv_obj_t* l = label(body, text, font, c);
  lv_label_set_long_mode(l, LV_LABEL_LONG_WRAP);
  lv_obj_set_width(l, LV_PCT(100));
  return l;
}

// why nothing can be saved or loaded now ("": it can)
static std::string notNow() {
  int d = fm1::current();
  if (!hal::sd()) {
    return "No SD card: songs are kept on it.";
  }
  if (d < 0) {
    return devText("Plug in the FM-1, and switch it on.");
  }
  for (int o = 0; o < MIDI_USB; o++) {
    midi::Dev v;
    if (o != d && midi::dev(o, v)) {
      return devText("Unplug the other USB devices: the FM-1 has to be alone on the hub.");
    }
  }
  return jobs::running ? "Busy: wait a moment." : "";
}

// ------------------------------------------------------------------------------------- the name ---
static lv_obj_t *nameTa, *nameMsg;
static std::string replacing;  // a name that's taken, and OK was tapped on once

static void nameTyped(lv_event_t*) {
  std::string name = songs::clean(lv_textarea_get_text(nameTa));
  songs::Song had;
  const char* say = 0;
  if (name.empty()) {
    say = "Type a name for it first.";
  } else if (replacing != name && songs::find(name, had)) {
    replacing = name;
    say = "That name is taken: tap OK again to replace it.";
  }
  if (say) {
    lv_label_set_text(nameMsg, say);
    lv_obj_set_style_text_color(nameMsg, color(theme().knob[0]), 0);
    return;
  }
  std::string why = notNow();  // (it may have gone meanwhile)
  if (!why.empty()) {
    toast(why.c_str(), true);
    return;
  }
  if (!jobs::saveSong(fm1::current(), name)) {
    toast("Busy: try again in a moment.", true);
    return;
  }
  chosen = name;
  go(workPage);
}

static void namePage(lv_obj_t* page) {
  const Theme& t = theme();
  header(page, "Name the song", backOf(namePage, songsPage));
  replacing.clear();
  nameTa = lv_textarea_create(page);
  lv_textarea_set_one_line(nameTa, true);
  lv_textarea_set_max_length(nameTa, SONG_NAME_MAX);
  lv_textarea_set_placeholder_text(nameTa, "song name");
  lv_obj_set_width(nameTa, LV_PCT(100));
  lv_obj_add_state(nameTa, LV_STATE_FOCUSED);
  nameMsg = line(page, devText(hal::portrait ? "Save it on the FM-1 first." : "Save it on the FM-1 first: unsaved work isn't kept.").c_str(), &lv_font_montserrat_12,
                 t.dim);
  lv_obj_set_width(nameMsg, LV_PCT(100));
  keyboard(page, nameTa, nameTyped);
}

// ------------------------------------------------------------------------------ saving and loading ---
static lv_obj_t* status;

static void workTick() {
  if (status && jobs::running) {
    lv_label_set_text(status, devText(jobs::status()).c_str());
  }
}

static void workDone() {
  if ((jobs::kind == jobs::SONG_SAVE || jobs::kind == jobs::SONG_LOAD) && jobs::ok) {
    lastSongIs(chosen);
  }
  if (jobs::kind == jobs::PREPARE) {
    if (!jobs::ok) {
      toast(devText(jobs::error).c_str(), true);
    } else if (hal::recoveryMode()) {  // (the board restarts into it: the simulator doesn't)
      go(recoverPage);
      return;
    }
  }
  go(workPage);
}

static void powerTapped(lv_event_t*) {
  if (!jobs::prepare(songs::file(chosen))) {
    toast("Busy: try again in a moment.", true);
  }
}

static void workPage(lv_obj_t* page) {
  const Theme& t = theme();
  static bool saving, byPower;
  static std::string result;
  static bool good;
  // (kept: starting the load at power-on is a job of its own)
  if (jobs::kind == jobs::SONG_SAVE || jobs::kind == jobs::SONG_LOAD) {
    saving = jobs::kind == jobs::SONG_SAVE;
    good = jobs::ok;
    byPower = !saving && !good && jobs::byPower;
    result = !good                 ? jobs::error
             : saving              ? "Saved."
             : jobs::error.empty() ? "Loaded. If the FM-1 doesn't start by itself, switch it off and on."
                                   : jobs::error;
  }
  bool running = jobs::running;
  header(page, ((!running ? "" : saving ? "Saving "
                                        : "Loading ") +
                chosen)
                   .c_str());
  lv_obj_t* body = scroller(page);
  lv_obj_set_style_pad_row(body, 6, 0);
  status = 0;
  if (running) {
    status = wrapped(body, devText(jobs::status()).c_str(), &lv_font_montserrat_14, t.accent);
    wrapped(body, devText("Leave the FM-1 plugged in and on.").c_str(), &lv_font_montserrat_12, t.dim);
    flashMap(body, 8, !saving);
  } else {
    wrapped(body, devText(result).c_str(), &lv_font_montserrat_14, good ? t.accent : t.knob[0]);
    lv_obj_t* buttons = box(body, LV_FLEX_FLOW_ROW_WRAP);
    lv_obj_set_style_pad_column(buttons, 8, 0);
    if (byPower) {
      lv_obj_set_height(button(buttons, LV_SYMBOL_POWER " Load at power-on", powerTapped), 44);
    }
    lv_obj_set_height(mainButton(buttons, LV_SYMBOL_OK "  Done", [](lv_event_t*) { go(homePage); }), 44);
    if (!saving && !jobs::saved.empty()) {
      wrapped(body, ("What was on it before: " BACKUPS_DIR "/" + jobs::saved + ".").c_str(), &lv_font_montserrat_12,
              t.dim);
    }
  }
  tick = workTick;
  jobDone = workDone;
}

// ------------------------------------------------------------------------------------------ a song ---
static void loadTapped(lv_event_t*) {
  std::string why = notNow();
  if (!why.empty()) {
    toast(why.c_str(), true);
    return;
  }
  if (!jobs::loadSong(fm1::current(), chosen)) {
    toast("Busy: try again in a moment.", true);
    return;
  }
  go(workPage);
}

static void songTick() {
  if (midi::seq != shownSeq) {
    go(songPage);  // a device came or went
  }
}

static void songPage(lv_obj_t* page) {
  const Theme& t = theme();
  songs::Song s;
  shownSeq = midi::seq;
  header(page, chosen.c_str(), backOf(songPage, songsPage));
  lv_obj_t* body = scroller(page);
  lv_obj_set_style_pad_top(body, 8, 0);
  lv_obj_set_style_pad_hor(body, 6, 0);
  lv_obj_set_style_pad_row(body, 8, 0);
  tick = songTick;
  jobDone = [] { go(songPage); };
  if (!songs::find(chosen, s)) {
    wrapped(body, "It isn't on the SD card any more.", &lv_font_montserrat_14, t.knob[0]);
    return;
  }
  wrapped(body, ("Firmware: " + (s.firmware.empty() ? "it didn't say" : s.firmware)).c_str(), &lv_font_montserrat_16,
          t.text);
  wrapped(body, devText("Loading replaces everything on the FM-1. What's on it now is backed up first.").c_str(),
          &lv_font_montserrat_14, t.dim);
  std::string why = notNow();
  if (!why.empty()) {
    wrapped(body, why.c_str(), &lv_font_montserrat_12, jobs::running ? t.dim : t.knob[0]);
  }
  lv_obj_t* row = box(page, LV_FLEX_FLOW_ROW);
  lv_obj_set_height(row, 52);
  lv_obj_set_style_pad_column(row, 8, 0);
  lv_obj_t* two[] = {button(row, "Cancel", [](lv_event_t*) { go(backOf(songPage, songsPage)); }),
                     why.empty() ? mainButton(row, "Load", loadTapped) : button(row, "Load", 0)};
  for (lv_obj_t* b : two) {
    lv_obj_set_flex_grow(b, 1);
    lv_obj_set_height(b, LV_PCT(100));
    lv_obj_set_style_text_font(b, &lv_font_montserrat_16, 0);
  }
  if (!why.empty()) {
    lv_obj_add_state(two[1], LV_STATE_DISABLED);
  }
}

void ui::songOpen(const std::string& name, Builder back) {
  chosen = name;
  goFrom(songPage, back);
}

void ui::songSave(Builder back) {
  goFrom(namePage, back);
}

// ----------------------------------------------------------------------------------------- the list ---
static void listTick() {
  if (midi::seq != shownSeq) {
    go(songsPage);
  }
}

static void songTapped(lv_event_t* e) {
  songOpen(all[(intptr_t)lv_event_get_user_data(e)].name, songsPage);
}

void ui::songsPage(lv_obj_t* page) {
  const Theme& t = theme();
  shownSeq = midi::seq;
  lv_obj_t* head = header(page, "Songs", homePage);
  std::string why = notNow();
  auto save = [](lv_event_t*) { songSave(songsPage); };
  lv_obj_t* b = why.empty() ? mainButton(head, "Save new", save) : button(head, "Save new", 0);
  lv_obj_set_size(b, hal::portrait ? 84 : 96, HEAD_H);
  lv_obj_set_style_pad_hor(b, 4, 0);
  if (!why.empty()) {
    lv_obj_add_state(b, LV_STATE_DISABLED);
  }
  lv_obj_t* body = scroller(page);
  all = songs::list();
  for (size_t i = 0; i < all.size(); i++) {
    lv_obj_t* r = listRow(body, songTapped, (void*)(intptr_t)i);
    lv_obj_t* l = line(r, all[i].name.c_str(), &lv_font_montserrat_16, t.text);
    lv_obj_set_flex_grow(l, 1);
    label(r, LV_SYMBOL_RIGHT, &lv_font_montserrat_14, t.dim);
  }
  if (all.empty()) {
    lv_obj_set_style_pad_all(body, 6, 0);
    lv_obj_set_style_pad_row(body, 8, 0);
    wrapped(body,
            hal::sd() ? devText("None yet. A song is everything on the FM-1 (its firmware, and all it has saved), to pick "
                                "up later where you left off.")
                            .c_str()
                      : "No SD card: songs are kept on it.",
            &lv_font_montserrat_14, hal::sd() ? t.dim : t.knob[0]);
    if (hal::sd() && !why.empty()) {
      wrapped(body, why.c_str(), &lv_font_montserrat_12, t.dim);
    }
  }
  tick = listTick;
  jobDone = [] { go(songsPage); };
}
