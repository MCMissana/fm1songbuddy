// Home: the last song, the firmwares and saving, one tap away; and More: the rest. Every other page starts from one of
// these two, and goes back to it
#include <stdio.h>
#include <string.h>

#include "fm1.h"
#include "hal.h"
#include "jobs.h"
#include "midi.h"
#include "songs.h"
#include "ui_priv.h"

using namespace ui;

// ---------------------------------------------------------------------------------------- the last song ---
// the one saved or loaded last, by its name
static std::string lastSong() {
  char s[SONG_NAME_MAX + 1] = "";
  hal::load("lastsong", s, sizeof s);
  s[SONG_NAME_MAX] = 0;
  return s;
}

void ui::lastSongIs(const std::string& name) {
  char s[SONG_NAME_MAX + 1] = "";
  strncpy(s, name.c_str(), SONG_NAME_MAX);
  if (name != lastSong()) {
    hal::save("lastsong", s, sizeof s);
  }
}

// ---------------------------------------------------------------------------------------------- pieces ---
// a button with an icon: beside its text, or (tall) over it
static lv_obj_t* tile(lv_obj_t* parent, const char* icon, const char* text, const lv_font_t* font, lv_event_cb_t cb,
                      bool tall = false) {
  lv_obj_t* b = lv_button_create(parent);
  lv_obj_set_flex_flow(b, tall ? LV_FLEX_FLOW_COLUMN : LV_FLEX_FLOW_ROW);
  lv_obj_set_flex_align(b, tall ? LV_FLEX_ALIGN_CENTER : LV_FLEX_ALIGN_START, LV_FLEX_ALIGN_CENTER, LV_FLEX_ALIGN_CENTER);
  lv_obj_set_style_pad_hor(b, tall ? 4 : 10, 0);
  lv_obj_set_style_pad_ver(b, 4, 0);
  lv_obj_set_style_pad_gap(b, tall ? 3 : 8, 0);
  lv_obj_t* i = lv_label_create(b);
  lv_label_set_text(i, icon);
  lv_obj_set_style_text_font(i, &lv_font_montserrat_20, 0);
  if (!tall) {  // (the icons' widths differ: the texts start in line)
    lv_obj_set_width(i, 24);
    lv_obj_set_style_text_align(i, LV_TEXT_ALIGN_CENTER, 0);
  }
  lv_obj_t* l = lv_label_create(b);
  lv_label_set_text(l, text);
  lv_obj_set_style_text_font(l, font, 0);
  lv_obj_add_event_cb(b, cb, LV_EVENT_CLICKED, 0);
  return b;
}

// a part of the song button to tap: a shade darker while it's pressed
static lv_obj_t* part(lv_obj_t* parent, lv_flex_flow_t flow, lv_event_cb_t cb) {
  lv_obj_t* o = box(parent, flow);
  lv_obj_set_style_pad_hor(o, 10, 0);
  lv_obj_set_style_bg_color(o, color(theme().bg), LV_STATE_PRESSED);
  lv_obj_set_style_bg_opa(o, LV_OPA_20, LV_STATE_PRESSED);
  lv_obj_add_flag(o, LV_OBJ_FLAG_CLICKABLE);
  lv_obj_add_event_cb(o, cb, LV_EVENT_CLICKED, 0);
  return o;
}

// a sound wave (a drawing: it's the same for every song)
static void wave(lv_obj_t* parent, int h) {
  static const uint8_t BARS[] = {10, 22, 34, 18, 42, 28, 38, 14, 30, 20, 8, 18, 42, 28, 38, 14, 30};  // of 44
  lv_obj_t* w = box(parent, LV_FLEX_FLOW_ROW);
  lv_obj_set_height(w, h);
  lv_obj_set_flex_align(w, LV_FLEX_ALIGN_SPACE_BETWEEN, LV_FLEX_ALIGN_CENTER, LV_FLEX_ALIGN_CENTER);
  int n = hal::portrait ? 17 : 11;
  for (int i = 0; i < n; i++) {
    lv_obj_t* b = box(w);
    lv_obj_set_size(b, hal::portrait ? 8 : 6, BARS[i] * h / 44);
    lv_obj_set_style_bg_color(b, color(theme().bg), 0);
    lv_obj_set_style_bg_opa(b, LV_OPA_COVER, 0);
  }
}

// ------------------------------------------------------------------------------------------------ home ---
static std::string last;  // the last song's name ("": none, or it isn't on the card any more)
static int count;         // the songs on the card
static bool again;        // Home made again as something changed: the card isn't read again

// what Home shows of the box and the FM-1: made again when it changes
struct Seen {
  bool fm1, sd, wifi, battery, charging, busy;
  int percent;
  bool operator==(const Seen& o) const {
    return fm1 == o.fm1 && sd == o.sd && wifi == o.wifi && battery == o.battery && charging == o.charging &&
           busy == o.busy && percent == o.percent;
  }
};
static Seen seen;

static Seen look() {
  Seen s = {};
  s.fm1 = fm1::current() >= 0;
  s.sd = hal::sd();
  s.wifi = hal::wifiOn();
  s.busy = jobs::running;
  s.battery = battery(s.percent, s.charging);
  if (!s.battery) {
    s.percent = 0, s.charging = false;
  }
  return s;
}

static void homeTick() {
  Seen now = look();
  if (now == seen || lv_indev_get_state(lv_indev_get_next(0)) == LV_INDEV_STATE_PRESSED) {
    return;  // (not under a finger: its tap would be lost)
  }
  again = now.sd == seen.sd && now.busy == seen.busy;  // (a job may have saved one)
  go(homePage);
}

// the FM-1 (there or not), and under it what's worth knowing: the battery and Wi-Fi while they're used, a missing card
static void status(lv_obj_t* parent) {
  const Theme& t = theme();
  lv_obj_t* col = box(parent);
  lv_obj_set_flex_grow(col, 1);
  lv_obj_set_height(col, LV_PCT(100));
  lv_obj_set_style_pad_left(col, 4, 0);
  lv_obj_set_flex_align(col, LV_FLEX_ALIGN_CENTER, LV_FLEX_ALIGN_START, LV_FLEX_ALIGN_START);
  lv_obj_set_style_pad_row(col, 2, 0);

  lv_obj_t* r = box(col, LV_FLEX_FLOW_ROW);
  lv_obj_set_flex_align(r, LV_FLEX_ALIGN_START, LV_FLEX_ALIGN_CENTER, LV_FLEX_ALIGN_CENTER);
  lv_obj_set_style_pad_column(r, 7, 0);
  lv_obj_t* dot = box(r);
  lv_obj_set_size(dot, 10, 10);
  lv_obj_set_style_radius(dot, 5, 0);
  if (seen.fm1) {
    lv_obj_set_style_bg_color(dot, color(t.accent), 0);
    lv_obj_set_style_bg_opa(dot, LV_OPA_COVER, 0);
  } else {
    lv_obj_set_style_border_color(dot, color(t.knob[0]), 0);
    lv_obj_set_style_border_width(dot, 2, 0);
  }
  label(r, seen.fm1 ? devText("FM-1 connected").c_str() : "No FM-1", &lv_font_montserrat_14, t.text);

  r = box(col, LV_FLEX_FLOW_ROW);
  lv_obj_set_flex_align(r, LV_FLEX_ALIGN_START, LV_FLEX_ALIGN_CENTER, LV_FLEX_ALIGN_CENTER);
  lv_obj_set_style_pad_column(r, 10, 0);
  if (!seen.sd) {
    label(r, LV_SYMBOL_SD_CARD "  No SD card", &lv_font_montserrat_12, t.knob[0]);
  } else if (!seen.fm1) {
    lv_obj_set_style_pad_column(r, 4, 0);
    if (!hal::portrait) {
      label(r, "Won't start?", &lv_font_montserrat_12, t.dim);
    }
    lv_obj_t* l = label(r, hal::portrait ? "Won't start? Recover" : "Recover it", &lv_font_montserrat_12, t.accent);
    lv_obj_set_style_text_decor(l, LV_TEXT_DECOR_UNDERLINE, 0);
    lv_obj_add_flag(col, LV_OBJ_FLAG_CLICKABLE);
    lv_obj_add_event_cb(col, [](lv_event_t*) { goFrom(recoverStartPage, homePage); }, LV_EVENT_CLICKED, 0);
  }
  if (seen.battery) {
    const char* glyph = seen.percent > 80 ? LV_SYMBOL_BATTERY_FULL : seen.percent > 55 ? LV_SYMBOL_BATTERY_3
                                                                 : seen.percent > 30   ? LV_SYMBOL_BATTERY_2
                                                                 : seen.percent > 10   ? LV_SYMBOL_BATTERY_1
                                                                                       : LV_SYMBOL_BATTERY_EMPTY;
    char s[32];
    if (seen.fm1) {
      snprintf(s, sizeof s, "%s  %d%%%s", glyph, seen.percent, seen.charging ? " " LV_SYMBOL_CHARGE : "");
    } else {  // (beside another text: only the icon)
      snprintf(s, sizeof s, "%s", glyph);
    }
    label(r, s, &lv_font_montserrat_12, seen.percent <= 10 && !seen.charging ? t.knob[0] : t.dim);
  }
  if (seen.wifi && seen.fm1) {
    label(r, LV_SYMBOL_WIFI, &lv_font_montserrat_12, t.dim);
  }
}

// the big button: the last song (a tap: to load it), and all of them
static lv_obj_t* songButton(lv_obj_t* parent) {
  const Theme& t = theme();
  lv_obj_t* card = box(parent);
  lv_obj_set_style_bg_color(card, color(t.accent), 0);
  lv_obj_set_style_bg_opa(card, LV_OPA_COVER, 0);
  lv_obj_set_style_radius(card, 3, 0);
  lv_obj_set_style_clip_corner(card, true, 0);

  lv_obj_t* top = part(card, LV_FLEX_FLOW_COLUMN, [](lv_event_t*) {
    if (last.empty()) {
      go(songsPage);
    } else {
      songOpen(last, homePage);
    }
  });
  lv_obj_set_flex_grow(top, 1);
  lv_obj_set_style_pad_top(top, 8, 0);
  lv_obj_set_style_pad_bottom(top, 8, 0);
  lv_obj_set_style_pad_row(top, 1, 0);
  label(top, last.empty() ? "Songs" : "Last song", &lv_font_montserrat_12, t.bg);
  std::string name = !last.empty() ? last : count ? "Pick a song"
                                                  : "None yet";
  const lv_font_t* font = name.size() > (hal::portrait ? 15 : 14) ? &lv_font_montserrat_16 : &lv_font_montserrat_22;
  lv_obj_t* l = label(top, name.c_str(), font, t.bg);
  lv_label_set_long_mode(l, LV_LABEL_LONG_DOT);
  lv_obj_set_width(l, LV_PCT(100));
  int lines = hal::portrait ? 1 : font == &lv_font_montserrat_16 ? 3
                                                                 : 2;
  lv_obj_set_height(l, lv_font_get_line_height(font) * lines);
  lv_obj_t* gap = box(top);
  lv_obj_set_height(gap, 0);
  lv_obj_set_flex_grow(gap, 1);
  wave(top, 40);

  lv_obj_t* all = part(card, LV_FLEX_FLOW_ROW, [](lv_event_t*) { go(songsPage); });
  lv_obj_set_height(all, hal::portrait ? 40 : 36);
  lv_obj_set_flex_align(all, LV_FLEX_ALIGN_SPACE_BETWEEN, LV_FLEX_ALIGN_CENTER, LV_FLEX_ALIGN_CENTER);
  lv_obj_set_style_border_side(all, LV_BORDER_SIDE_TOP, 0);
  lv_obj_set_style_border_width(all, 1, 0);
  lv_obj_set_style_border_color(all, color(t.bg), 0);
  label(all, "All songs", &lv_font_montserrat_14, t.bg);
  label(all, std::to_string(count).c_str(), &lv_font_montserrat_14, t.bg);
  return card;
}

static void firmwareTapped(lv_event_t*) {
  firmwareSource(false);
  go(firmwarePage);
}

static void hubTapped(lv_event_t*) {
  firmwareSource(true);
  go(firmwarePage);
}

static void saveTapped(lv_event_t*) {
  songSave(homePage);
}

void ui::homePage(lv_obj_t* page) {
  seen = look();
  if (!again) {
    songs::Song s;
    last = lastSong();
    if (!songs::find(last, s)) {
      last.clear();
    }
    count = songs::count();
  }
  again = false;
  lv_obj_set_style_pad_row(page, 8, 0);

  lv_obj_t* head = box(page, LV_FLEX_FLOW_ROW);
  lv_obj_set_height(head, HEAD_H);
  lv_obj_set_style_pad_column(head, 8, 0);
  status(head);
  lv_obj_t* more = button(head, "More", [](lv_event_t*) { go(morePage); });
  lv_obj_set_size(more, hal::portrait ? 60 : 64, HEAD_H);

  const lv_font_t* font = &lv_font_montserrat_16;
  lv_obj_t* save;
  if (hal::portrait) {
    lv_obj_t* card = songButton(page);
    lv_obj_set_flex_grow(card, 1);
    lv_obj_t* row = box(page, LV_FLEX_FLOW_ROW);
    lv_obj_set_height(row, 56);
    lv_obj_set_style_pad_column(row, 8, 0);
    lv_obj_t* two[] = {tile(row, LV_SYMBOL_DOWNLOAD, "Firmware", &lv_font_montserrat_14, firmwareTapped, true),
                       tile(row, LV_SYMBOL_WIFI, "Hub", &lv_font_montserrat_14, hubTapped, true)};
    for (lv_obj_t* b : two) {
      lv_obj_set_flex_grow(b, 1);
      lv_obj_set_height(b, LV_PCT(100));
    }
    save = tile(page, LV_SYMBOL_SAVE, "Save song", font, saveTapped);
    lv_obj_set_size(save, LV_PCT(100), 44);
  } else {
    lv_obj_t* row = box(page, LV_FLEX_FLOW_ROW);
    lv_obj_set_flex_grow(row, 1);
    lv_obj_set_style_pad_column(row, 8, 0);
    lv_obj_t* card = songButton(row);
    lv_obj_set_size(card, (SCREEN_W - 16) * 41 / 100 + 1, LV_PCT(100));
    lv_obj_t* col = box(row);
    lv_obj_set_flex_grow(col, 1);
    lv_obj_set_height(col, LV_PCT(100));
    lv_obj_set_style_pad_row(col, 8, 0);
    lv_obj_t* three[] = {tile(col, LV_SYMBOL_DOWNLOAD, "Firmware", font, firmwareTapped),
                         tile(col, LV_SYMBOL_WIFI, "Firmware hub", font, hubTapped),
                         tile(col, LV_SYMBOL_SAVE, "Save song", font, saveTapped)};
    for (lv_obj_t* b : three) {
      lv_obj_set_width(b, LV_PCT(100));
      lv_obj_set_flex_grow(b, 1);
    }
    save = three[2];
  }
  if (!seen.fm1 || !seen.sd || seen.busy) {
    lv_obj_add_state(save, LV_STATE_DISABLED);
  }
  tick = homeTick;
}

// ------------------------------------------------------------------------------------------------ more ---
void ui::morePage(lv_obj_t* page) {
  static const struct {
    const char *icon, *name;
    Builder to;
  } ITEMS[] = {{LV_SYMBOL_AUDIO, "Record audio", recordPage},
               {LV_SYMBOL_USB, "USB disk", diskStartPage},
               {LV_SYMBOL_DRIVE, "Back up", backupPage},
               {LV_SYMBOL_REFRESH, "Recover", recoverStartPage},
               {LV_SYMBOL_SETTINGS, "Settings", settingsPage}};
  lv_obj_set_style_pad_row(page, 8, 0);
  header(page, "More", homePage);
  lv_obj_t* row = 0;
  for (int i = 0; i < 5; i++) {
    if (!hal::portrait && i % 2 == 0) {  // two to a row, and Settings on its own
      row = box(page, LV_FLEX_FLOW_ROW);
      lv_obj_set_flex_grow(row, 1);
      lv_obj_set_style_pad_column(row, 8, 0);
    }
    lv_obj_t* b = tile(hal::portrait ? page : row, ITEMS[i].icon, ITEMS[i].name,
                       hal::portrait ? &lv_font_montserrat_16 : &lv_font_montserrat_14,
                       [](lv_event_t* e) { goFrom(ITEMS[(intptr_t)lv_obj_get_user_data((lv_obj_t*)lv_event_get_current_target(e))].to, morePage); });
    lv_obj_set_user_data(b, (void*)(intptr_t)i);
    lv_obj_set_flex_grow(b, 1);
    if (hal::portrait) {
      lv_obj_set_width(b, LV_PCT(100));
    } else {
      lv_obj_set_height(b, LV_PCT(100));
    }
  }
}
