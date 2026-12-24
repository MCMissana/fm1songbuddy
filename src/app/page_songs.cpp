// Songs (from the Manager page): everything on the FM-1 saved under a name, and a tap to load it back, with the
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
  fullscreen(true);
  header(page, "Name the song", songsPage);
  replacing.clear();
  nameTa = lv_textarea_create(page);
  lv_textarea_set_one_line(nameTa, true);
  lv_textarea_set_max_length(nameTa, SONG_NAME_MAX);
  lv_textarea_set_placeholder_text(nameTa, "song name");
  lv_obj_set_width(nameTa, LV_PCT(100));
  lv_obj_add_state(nameTa, LV_STATE_FOCUSED);
  nameMsg = line(page, devText("Save it on the FM-1 first: unsaved work isn't kept.").c_str(), &lv_font_montserrat_12,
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
  fullscreen(true);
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
      button(buttons, LV_SYMBOL_POWER " Load at power-on", powerTapped);
    }
    button(buttons, LV_SYMBOL_OK " Done", [](lv_event_t*) { go(songsPage); });
    if (!saving && !jobs::saved.empty()) {
      wrapped(body, ("What was on it before: " BACKUPS_DIR "/" + jobs::saved + ".").c_str(), &lv_font_montserrat_12,
              t.dim);
    }
  }
  tick = workTick;
  jobDone = workDone;
}

// ------------------------------------------------------------------------------------------ a song ---
static void loadTapped(lv_event_t* e) {
  lv_obj_t* l = lv_obj_get_child((lv_obj_t*)lv_event_get_target(e), 0);
  static const char* const SURE = "Sure? Tap again";
  if (strcmp(lv_label_get_text(l), SURE)) {
    lv_label_set_text(l, SURE);
    return;
  }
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
  header(page, chosen.c_str(), songsPage);
  lv_obj_t* body = scroller(page);
  lv_obj_set_style_pad_row(body, 6, 0);
  tick = songTick;
  jobDone = [] { go(songPage); };
  if (!songs::find(chosen, s)) {
    wrapped(body, "It isn't on the SD card any more.", &lv_font_montserrat_14, t.knob[0]);
    return;
  }
  wrapped(body, ("Made on " + (s.firmware.empty() ? "a firmware that didn't say its name" : s.firmware) + ".").c_str(),
          &lv_font_montserrat_14, t.text);
  wrapped(body,
          devText("Loading it replaces everything on the FM-1, its firmware too. What's on it now is backed up first.")
              .c_str(),
          &lv_font_montserrat_12, t.dim);
  std::string why = notNow();
  lv_obj_t* b = button(body, LV_SYMBOL_PLAY " Load", loadTapped);
  if (!why.empty()) {
    lv_obj_add_state(b, LV_STATE_DISABLED);
    wrapped(body, why.c_str(), &lv_font_montserrat_12, jobs::running ? t.dim : t.knob[0]);
  }
}

// ----------------------------------------------------------------------------------------- the list ---
static void listTick() {
  if (midi::seq != shownSeq) {
    go(songsPage);
  }
}

static void songTapped(lv_event_t* e) {
  chosen = all[(intptr_t)lv_event_get_user_data(e)].name;
  go(songPage);
}

void ui::songsPage(lv_obj_t* page) {
  const Theme& t = theme();
  shownSeq = midi::seq;
  header(page, "Songs", soundsPage);
  lv_obj_t* body = scroller(page);
  lv_obj_set_style_pad_row(body, 4, 0);
  std::string why = notNow();
  lv_obj_t* b = button(body, devText(LV_SYMBOL_SAVE " Save what's on the FM-1").c_str(),
                       [](lv_event_t*) { go(namePage); });
  if (!why.empty()) {
    lv_obj_add_state(b, LV_STATE_DISABLED);
    wrapped(body, why.c_str(), &lv_font_montserrat_12, jobs::running ? t.dim : t.knob[0]);
  }
  all = songs::list();
  for (size_t i = 0; i < all.size(); i++) {
    lv_obj_t* r = listRow(body, songTapped, (void*)(intptr_t)i);
    lv_obj_t* l = line(r, all[i].name.c_str(), &lv_font_montserrat_16, t.text);
    lv_obj_set_flex_grow(l, 1);
    lv_obj_t* w = line(r, all[i].firmware.c_str(), &lv_font_montserrat_12, t.dim);
    lv_obj_set_width(w, 90);
    lv_obj_set_style_text_align(w, LV_TEXT_ALIGN_RIGHT, 0);
  }
  if (all.empty() && hal::sd()) {
    wrapped(body,
            devText("None yet. A song is everything on the FM-1 (its firmware, and all it has saved), to pick up later "
                    "where you left off.")
                .c_str(),
            &lv_font_montserrat_12, t.dim);
  }
  tick = listTick;
  jobDone = [] { go(songsPage); };
}
