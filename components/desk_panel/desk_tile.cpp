#include "desk_tile.h"
#include "logo.h"
#include "parts.h"
#include "esphome/core/hal.h"
#include <algorithm>
#include <cstdio>
#include <cstring>
#include <string>

namespace esphome::desk_panel {

using tessera::Font;
namespace ui = tessera::ui;

// How long a tapped source stays chosen before Home Assistant has said so, in milliseconds.
static constexpr uint32_t PENDING_MS = 15000;
// Icons of Tessera's set.
static constexpr uint32_t ICON_EYE = 0xF0208;
static constexpr uint32_t ICON_POWER = 0xF0425;
static constexpr uint32_t ICON_AUTO = 0xF18F2;
static constexpr uint32_t ICON_MONITOR = 0xF0379;

// "status_1" ... "auto_6": the id of an option, and of its entity in on_state's data.
struct OptionId {
  char text[12];
  OptionId(const char *stem, int i) { snprintf(text, sizeof(text), "%s_%d", stem, i + 1); }
};

static tessera::Text option(const tessera::TileContext &c, const char *id) {
  return roomy::text(std::string(c.options[id] | ""));
}

void DeskTile::create(const tessera::TileContext &c) {
  width_ = c.width;
  height_ = c.height;
  tile_ = c.tile;
  rows_ = c.rows;
  entity_ = roomy::text(std::string(c.entity ? c.entity : ""));
  script_ = option(c, "script");
  picture_ = option(c, "picture");
  power_ = option(c, "power");
  primary_.entity = option(c, "device");
  primary_.source = option(c, "device_source");
  start_script_ = option(c, "mac_start");
  shutdown_script_ = option(c, "mac_shutdown");
  sleeper_.entity = option(c, "sleep_device");
  sleeper_.source = option(c, "sleep_source");
  for (int i = 0; i < WITH_OPTIONS; ++i) {
    status_[i] = option(c, OptionId("status", i).text);
    auto_[i] = option(c, OptionId("auto", i).text);
  }

  for (int i = 0; i < MAX_SOURCES; ++i) {
    sblock_[i] = key_block(c.parent);
    // The logo, the word, the dot and the Auto mark lie in their key's block, so they move and colour with it.
    // The border is always there, in the block's own colour: the frame of the chosen source moves nothing.
    lv_obj_set_style_border_width(sblock_[i], ui::px(2), 0);
    lv_obj_set_style_border_opa(sblock_[i], LV_OPA_COVER, 0);
    slogo_[i] = lv_image_create(sblock_[i]);
    lv_obj_set_style_image_recolor_opa(slogo_[i], LV_OPA_COVER, 0);
    lv_obj_remove_flag(slogo_[i], LV_OBJ_FLAG_CLICKABLE);
    sword_[i] = ui::label(sblock_[i], Font::BODY, theme::INK_SOFT);
    lv_obj_set_style_text_align(sword_[i], LV_TEXT_ALIGN_CENTER, 0);
    if (i < 4) {
      subtitle_[i] = ui::label(sblock_[i], Font::BODY, theme::INK_SOFT);
      show(subtitle_[i], false);
    }
    sdot_[i] = ui::block(sblock_[i], theme::ACCENT);
    lv_obj_set_style_radius(sdot_[i], LV_RADIUS_CIRCLE, 0);
    lv_obj_set_size(sdot_[i], ui::mm(2), ui::mm(2));
    if (i < WITH_OPTIONS) {
      sauto_[i] = ui::label(sblock_[i], Font::ICON_SMALL, theme::INK_SOFT);
      ui::set_text(sauto_[i], ui::icon(ICON_AUTO));
    }
    show(sblock_[i], false);
  }
  for (int k = 0; k < C_COUNT; ++k) {
    cblock_[k] = key_block(c.parent);
    cicon_[k] = ui::label(cblock_[k], Font::ICON_SMALL, theme::INK);
    cword_[k] = ui::label(cblock_[k], Font::BODY, theme::INK_SOFT);
    lv_obj_set_style_text_align(cword_[k], LV_TEXT_ALIGN_CENTER, 0);
    ui::marquee(cword_[k]);
    show(cblock_[k], false);
  }
  rows_enabled_ = c.options["state_rows"] | false;
  has_sleep_state_ = !option(c, "sleep_status").empty();
  for (int k = 0; k < C_COUNT; ++k) {
    if (!rows_enabled_ && !(k == C_DEVICE && has_sleep_state_)) continue;
    detail_[k] = ui::label(cblock_[k], Font::BODY, theme::INK_SOFT);
    lv_obj_set_style_text_align(detail_[k], LV_TEXT_ALIGN_CENTER, 0);
    ui::marquee(detail_[k]);
    show(detail_[k], false);
  }
  cdot_ = ui::block(cblock_[C_DEVICE], theme::ACCENT);
  lv_obj_set_style_radius(cdot_, LV_RADIUS_CIRCLE, 0);
  lv_obj_set_size(cdot_, ui::mm(2), ui::mm(2));
  note_ = ui::label(c.parent, Font::BODY, theme::MUTED);
  lv_obj_set_width(note_, width_);
  lv_obj_set_style_text_align(note_, LV_TEXT_ALIGN_CENTER, 0);
  lv_obj_set_pos(note_, 0, (height_ - ui::line_height(Font::BODY)) / 2);
  menu_enabled_ = menu_available(c.options["power_menu"] | false, rows_, primary_.entity.c_str(), sleeper_.entity.c_str());
  if (menu_enabled_) create_menu(c.parent);
  build();
}

void DeskTile::on_state(JsonObjectConst data) {
  const char *options[MAX_SOURCES]{};
  int n = 0;
  for (JsonVariantConst v : data["attributes"]["options"].as<JsonArrayConst>()) {
    if (n == MAX_SOURCES) break;
    options[n++] = v.as<const char *>();
  }
  if (sources_.update(options, data["state"] | "")) {
    // A cached key index may now refer to another device, even with the same number of keys.
    pending_ = starting_src_ = failed_source_ = -1;
    built_ = false;
  }
  if (failed_source_ == sources_.chosen) failed_source_ = -1;
  if (pending_ == sources_.chosen) pending_ = -1;
  JsonObjectConst e = data["entities"];
  const auto known = [&e](const char *id) {
    const char *state = e[id]["state"] | "";
    return !strcmp(state, "on") || !strcmp(state, "off");
  };
  picture_known_ = known("picture");
  power_known_ = known("power");
  const auto is_on = [&e](const char *id) { return strcmp(e[id]["state"] | "", "on") == 0; };
  for (int i = 0; i < WITH_OPTIONS; ++i) {
    const char *status = e[OptionId("status", i).text]["state"] | "";
    status_known_[i] = *status && strcmp(status, "unknown") && strcmp(status, "unavailable");
    status_on_[i] = is_running(e[OptionId("status", i).text]["state"] | "");
    auto_known_[i] = known(OptionId("auto", i).text);
    auto_on_[i] = is_on(OptionId("auto", i).text);
  }
  picture_on_ = is_on("picture");
  power_on_ = is_on("power");
  const auto read_device = [&e](Device &device, const char *id) {
    const char *state = e[id]["state"] | "";
    device.name = roomy::text(std::string(e[id]["name"] | ""));
    device.update(state);
    device.starting.active(esphome::millis(), device.on);
  };
  shutdown_ready_ = shutdown_available(shutdown_script_.c_str(), script_.c_str(), e["mac_shutdown"]["state"] | "");
  read_device(primary_, "device");
  read_device(sleeper_, "sleep_device");
  if (has_sleep_state_) {
    const char *state = e["sleep_status"]["state"] | "";
    sleep_status_ = roomy::text(!*state || !strcmp(state, "unknown") || !strcmp(state, "unavailable") ||
                              strlen(state) > 64 ? plugin_->text("offline") : std::string(state));
  }
  const char *start_state = e["mac_start"]["state"] | "";
  const bool distinct = start_script_ != shutdown_script_;
  const bool start_ready = distinct && shutdown_available(start_script_.c_str(), script_.c_str(), start_state);
  shutdown_ready_ &= distinct || start_script_.empty();
  const bool busy = !strcmp(start_state, "on") || !strcmp(e["mac_shutdown"]["state"] | "", "on");
  mac_route_ = mac_route(!start_script_.empty(), sleeper_.known, sleeper_.on, sleep_status_.c_str(), start_ready, busy);
  update_source_start(esphome::millis());

  bool has_status[WITH_OPTIONS]{};
  for (int i = 0; i < sources_.count; ++i) {
    const int option = sources_.keys[i].option;
    has_status[option] = !status_[option].empty();
  }
  view_ = choose_view(!power_.empty(), power_on_, status_on_, has_status);
  refresh();
}

void DeskTile::select_device() {
  const char *source = sources_.chosen < 0 ? "" : sources_.keys[sources_.chosen].value;
  const bool paired = !sleeper_.entity.empty();
  current_ = nullptr;
  pulsing_ = pulse_lit_ = false;
  if (paired && sleeper_.entity == primary_.entity) return;
  switch (computer_for(source, pending_ >= 0, paired, primary_.source.c_str(), sleeper_.source.c_str())) {
    case Computer::PRIMARY: current_ = &primary_; break;
    case Computer::SLEEP: current_ = &sleeper_; break;
    case Computer::NONE: break;
  }
  if (current_ && current_->entity.empty()) current_ = nullptr;
  const uint32_t now = esphome::millis();
  pulsing_ = current_ && current_->starting.active(now, current_->on);
  pulse_lit_ = pulsing_ && current_->starting.lit(now);
}

void DeskTile::refresh() {
  select_device();
  if (!built_ || needs_relayout(laid_, laid_view_, have(), view_)) build();
  else paint();
}

void DeskTile::on_tick(uint32_t) {
  const uint32_t now = esphome::millis();
  if (wide_ != use_wide()) {
    if (menu_open_) show_menu(false);
    else build();
  }
  if (wide_ && ports_->state.compare(0, 2, port_pair_) != 0) paint();
  bool redraw = source_error_.expired(now);
  for (auto &error : switch_error_) redraw |= error.expired(now);
  if (redraw) paint();
  if (pending_ >= 0 && now - pending_at_ >= PENDING_MS) {
    failed_source_ = pending_;
    source_error_.begin(now);
    starting_src_ = -1;
    pending_ = -1;
    refresh();   // the chosen source is the select's again: its Auto key may come or go
  }
  tick_menu(now);
  if (!pulsing_ && starting_src_ < 0) return;
  // "Starting ...": the dot of what starts blinks once a second, painted here (no animation of its own). Counted
  // from the tap, so it blinks on a screen whose clock is not set too.
  if (pulsing_) {
    if (current_->starting.active(now, current_->on)) {
      pulse_lit_ = current_->starting.lit(now);
    } else {
      pulsing_ = false;   // the device is there, or it took too long: the key shows its state again
      paint();
    }
  }
  update_source_start(now);
  paint_dots();
}

void DeskTile::update_source_start(uint32_t now) {
  if (starting_src_ < 0) return;
  const int option = sources_.keys[starting_src_].option;
  if (!src_starting_.active(now, status_on_[option])) {
    if (src_starting_.timeout.shown) {
      failed_source_ = starting_src_;
      source_error_.begin(now);
    }
    starting_src_ = -1;
    if (built_) paint();
  }
}

void DeskTile::on_tap() {
  const tessera::Point p = tessera::tap_point();
  if (p.x < 0 || entity_.empty()) return;
  if (menu_open_) return tap_menu(p.x, p.y);
  const Key k = hit(layout_, p.x, p.y);
  const int ki = int(k);
  if (ki >= int(Key::SOURCE0) && ki < int(Key::SOURCE0) + MAX_SOURCES) return tap_source(ki);
  switch (k) {
    case Key::PICTURE:
      if ((power_.empty() || (power_known_ && power_on_)) && picture_known_) tap_switch(C_PICTURE, picture_, picture_on_);
      return;
    case Key::POWER:
      if (power_known_) tap_switch(C_POWER, power_, power_on_);
      return;
    case Key::AUTO: {
      const int a = auto_index();
      if (a >= 0 && auto_known_[a]) tap_switch(C_AUTO, auto_[a], auto_on_[a]);
      return;
    }
    case Key::DEVICE: return menu_enabled_ ? show_menu(true) : tap_device();
    default: return;
  }
}

int DeskTile::auto_index() const {
  const int i = sources_.chosen;
  if (pending_ >= 0 || i < 0) return -1;
  const int option = sources_.keys[i].option;
  return auto_[option].empty() ? -1 : option;
}

Have DeskTile::have() const {
  bool reserve_auto = pending_ >= 0 && laid_.autokey;
  if (rows_enabled_) {
    for (const auto &item : auto_) reserve_auto |= !item.empty();
  }
  return Have{sources_.count, !picture_.empty(), !power_.empty(), reserve_auto || auto_index() >= 0, !sleeper_.entity.empty() || current_ != nullptr, rows_};
}

DeskTile::Ctl DeskTile::ctl_of(Key k) {
  switch (k) {
    case Key::PICTURE: return C_PICTURE;
    case Key::POWER: return C_POWER;
    case Key::AUTO: return C_AUTO;
    default: return C_DEVICE;
  }
}

bool DeskTile::use_wide() const {
  // Retain the old layout on short screens and incomplete configurations.
  return wide_switch_->state && rows_enabled_ && menu_enabled_ && sources_.count == 4 &&
         !picture_.empty() && !power_.empty() && width_ >= ui::px(388) &&
         height_ >= ui::px(218) && rows_ >= 2;
}

void DeskTile::build() {
  wide_ = use_wide();
  built_ = true;
  const Have h = have();
  laid_ = h;
  laid_view_ = view_;
  const int gap = ui::px(8);
  layout_ = wide_ ? layout_wide(width_, height_, ui::px(7)) :
            view_ == View::REST ? layout_rest(width_, height_, h, gap) : layout_work(width_, height_, h, gap);
  for (bool &s : shown_src_) s = false;
  for (bool &s : shown_ctl_) s = false;
  if (!entity_.empty() && sources_.count > 0) {
    for (int i = 0; i < layout_.count; ++i) {
      const Slot &s = layout_.slots[i];
      const int k = int(s.key);
      if (k >= int(Key::SOURCE0) && k < int(Key::SOURCE0) + MAX_SOURCES) {
        place_source(k, s.r);
        shown_src_[k] = true;
      } else {
        place_ctl(ctl_of(s.key), s.r);
        shown_ctl_[ctl_of(s.key)] = true;
      }
    }
  }
  for (int i = 0; i < MAX_SOURCES; ++i) show(sblock_[i], !menu_open_ && shown_src_[i]);
  for (int k = 0; k < C_COUNT; ++k) show(cblock_[k], !menu_open_ && shown_ctl_[k]);
  paint();
}

void DeskTile::place_source(int i, const Rect &r) {
  lv_obj_set_pos(sblock_[i], r.x, r.y);
  lv_obj_set_size(sblock_[i], r.w, r.h);
  const bool rest = view_ == View::REST;
  const int pad = ui::px(8);
  const int lh = ui::line_height(Font::BODY);
  // REST: a large logo, 45 % of the key's shorter side. WORK: as large as the key leaves beside its word. Never
  // more than LOGO_MOST, which bounds its mask.
  const int room = wide_ ? std::min(r.h - pad, ui::px(38)) : rest ? std::min(r.w, r.h) * 45 / 100 : std::min(r.w - 2 * pad, r.h - lh - 3 * pad);
  const int side = std::max(0, std::min(room, LOGO_MOST));
  const uint8_t *alpha = side > 0 ? logo_alpha(guess_logo(sources_.keys[i].value).c_str()) : nullptr;
  const int b = ui::px(2);   // the block's border: its children sit inside it
  const int top = (r.h - (alpha ? side + pad : 0) - lh) / 2 - b;
  if (alpha) {
    // The mask at the key's size, made again only when the size or the logo changed.
    if (made_side_[i] != side || made_logo_[i] != alpha) {
      // The image lets go of the old mask before it is made again; set anew below, it reads the new size.
      lv_image_set_src(slogo_[i], nullptr);
      mask_[i].assign(size_t(side) * side, 0);
      resample(alpha, side, mask_[i].data());
      lv_image_dsc_t &d = image_[i];
      d = lv_image_dsc_t{};
      d.header.magic = LV_IMAGE_HEADER_MAGIC;
      d.header.cf = LV_COLOR_FORMAT_A8;
      d.header.w = side;
      d.header.h = side;
      d.header.stride = side;
      d.data = mask_[i].data();
      d.data_size = mask_[i].size();
      made_side_[i] = side;
      made_logo_[i] = alpha;
      lv_image_set_src(slogo_[i], &image_[i]);
      lv_obj_invalidate(slogo_[i]);
    }
    lv_obj_set_pos(slogo_[i], (r.w - side) / 2 - b, top);
    lv_obj_set_size(slogo_[i], side, side);
  }
  show(slogo_[i], alpha != nullptr);
  if (i < 4) show(subtitle_[i], wide_);
  lv_obj_set_style_text_align(sword_[i], wide_ ? LV_TEXT_ALIGN_LEFT : LV_TEXT_ALIGN_CENTER, 0);
  ui::set_text(sauto_[i], ui::icon(wide_ ? 0xF012C : ICON_AUTO));
  if (wide_) {
    const int mid = r.h / 2 - b, x = alpha ? side + 2 * pad : pad;
    const int check = ui::line_height(Font::ICON_SMALL);
    if (alpha) lv_obj_set_pos(slogo_[i], pad, mid - side / 2);
    lv_obj_set_pos(sword_[i], x, mid - lh);
    lv_obj_set_pos(subtitle_[i], x, mid);
    lv_obj_set_width(sword_[i], r.w - x - check - pad);
    lv_obj_set_width(subtitle_[i], r.w - x - check - pad);
    lv_obj_set_pos(sauto_[i], r.w - check - pad, mid - check / 2);
    ui::set_text(sword_[i], sources_.keys[i].value);
    show(sdot_[i], false);
    return;
  }
  lv_obj_set_pos(sword_[i], 0, alpha ? top + side + pad : top);
  lv_obj_set_width(sword_[i], r.w - 2 * b);
  ui::set_text(sword_[i], sources_.keys[i].value);
  const int inset = ui::px(8), dot = ui::mm(2);
  lv_obj_set_pos(sdot_[i], r.w - inset - dot - b, inset - b);
  if (sauto_[i]) lv_obj_set_pos(sauto_[i], inset - b, inset - b);   // top left; the dot is top right
  // The mark shows only where it touches neither the logo nor the word, nor the dot of a source with a state (a narrow
  // key of six on a standing screen): a small key goes without.
  const int mark_end = inset - b + ui::line_height(Font::ICON_SMALL);
  const bool has_dot = !status_[sources_.keys[i].option].empty();
  const bool clear_of_dot = !has_dot || mark_end + ui::px(4) <= r.w - inset - dot - b;
  mark_fits_[i] = clear_of_dot && (mark_end <= top || (alpha && mark_end <= (r.w - side) / 2 - b));
}

void DeskTile::place_ctl(Ctl k, const Rect &r) {
  lv_obj_set_pos(cblock_[k], r.x, r.y);
  lv_obj_set_size(cblock_[k], r.w, r.h);
  const int ih = ui::line_height(Font::ICON_SMALL), wh = ui::line_height(Font::BODY), pad = ui::px(4);
  // The device's dot is top right, as a source's; its icon and word keep clear of it on both sides.
  const int m = k == C_DEVICE ? ui::px(8) + ui::mm(2) + pad : 0;
  if (k == C_DEVICE) lv_obj_set_pos(cdot_, r.w - ui::px(8) - ui::mm(2), ui::px(8));
  // Narrow 2x2 controls need the full line for the name. A dot only needs space beside the icon.
  if (detail_[k]) {
    detail_fits_[k] = r.h >= ih + 2 * wh + (rows_enabled_ ? 2 : 4) * pad;
    if (detail_fits_[k]) {
      lv_obj_set_width(detail_[k], r.w - 2 * pad);
      lv_obj_set_pos(detail_[k], pad, (r.h + ih + 2 * pad) / 2);
    }
  }
  const int spacing = std::min(pad, std::max(0, r.h - ih - wh));
  if (r.h < ih + wh || (r.w >= ui::mm(28) && r.h < ih + wh + 3 * pad)) {
    // Too low for the icon over the word (the device's row over the whole width): the two side by side, meeting a
    // little left of the middle so a short word balances the icon.
    const int split = r.w / 2 - ih / 2;
    lv_obj_set_width(cicon_[k], split - pad);
    lv_obj_set_style_text_align(cicon_[k], LV_TEXT_ALIGN_RIGHT, 0);
    lv_obj_set_pos(cicon_[k], 0, (r.h - ih) / 2);
    lv_obj_set_width(cword_[k], r.w - split - pad - m);
    lv_obj_set_style_text_align(cword_[k], LV_TEXT_ALIGN_LEFT, 0);
    lv_obj_set_pos(cword_[k], split + pad, (r.h - wh) / 2);
    return;
  }
  const int top = (r.h - ih - spacing - wh) / 2;
  lv_obj_set_width(cicon_[k], r.w - 2 * m);
  lv_obj_set_style_text_align(cicon_[k], LV_TEXT_ALIGN_CENTER, 0);
  lv_obj_set_pos(cicon_[k], m, top);
  lv_obj_set_width(cword_[k], r.w - 2 * pad);
  lv_obj_set_style_text_align(cword_[k], LV_TEXT_ALIGN_CENTER, 0);
  lv_obj_set_pos(cword_[k], pad, top + ih + spacing);
}

void DeskTile::paint_wide(int i, bool chosen) {
  const auto &key = sources_.keys[i];
  const int n = key.option;
  const auto device = computer_for(key.value, false, true, primary_.source.c_str(), sleeper_.source.c_str());
  bool running = status_on_[n], known = status_known_[n];
  std::string value;
  if (device != Computer::NONE) {
    const auto &d = device == Computer::PRIMARY ? primary_ : sleeper_;
    running = d.on;
    known = d.known;
    if (device == Computer::SLEEP && has_sleep_state_) value = roomy::plain(sleep_status_);
    if ((d.starting.on || starting_src_ == i) && !d.on && known &&
        (value.empty() || value == plugin_->text("sleep") || value == plugin_->text("state_off")))
      value = plugin_->text("starting");
    if (d.error.shown || d.starting.timeout.shown) value = plugin_->text("no_response");
  } else {
    const auto &ports = ports_->state;
    const int index = !strcmp(key.value, "PS5") ? 0 : !strcmp(key.value, "Switch 2") ? 1 : -1;
    if (index >= 0 && ports.size() == 2 && ports[index] >= '1' && ports[index] <= '9')
      value = plugin_->text("hdmi") + std::string(" ") + ports[index];
  }
  if (value.empty()) value = plugin_->text(!known ? "offline" : running ? "active" : "state_off");
  if (source_error_.shown && failed_source_ == i) value = plugin_->text("no_response");
  ui::set_text(subtitle_[i], value);
  const auto mint = lv_color_mix(ui::tone_color(tessera::Tone::GOOD, theme::ACCENT),
                                 ui::color(theme::ACCENT), 160);
  const auto pale = lv_color_mix(mint, ui::color(theme::ON_ACCENT), 150);
  const auto fill = chosen ? pale : ui::color(theme::TRACK);
  const auto ink = ui::color(chosen ? theme::INSTRUMENT : theme::INK);
  set_style_color(sblock_[i], LV_STYLE_BG_COLOR, fill);
  set_style_color(sblock_[i], LV_STYLE_BORDER_COLOR, fill);
  set_style_color(slogo_[i], LV_STYLE_IMAGE_RECOLOR, ink);
  set_style_color(sword_[i], LV_STYLE_TEXT_COLOR, ink);
  set_style_color(sauto_[i], LV_STYLE_TEXT_COLOR, ink);
  set_style_color(subtitle_[i], LV_STYLE_TEXT_COLOR, chosen ? ink :
                  running && known && device != Computer::NONE ?
                  lv_color_mix(ui::tone_color(tessera::Tone::GOOD, theme::INK), ui::color(theme::INK), 110) :
                  ui::color(theme::INK_SOFT));
  show(sauto_[i], chosen);
}

void DeskTile::paint() {
  if (wide_) snprintf(port_pair_, sizeof(port_pair_), "%.2s", ports_->state.c_str());
  if (menu_open_) return paint_menu();
  const int on = active();
  for (int i = 0; i < MAX_SOURCES; ++i) {
    if (!shown_src_[i]) continue;
    const bool chosen = source_lit(view_, i, pending_, on);
    if (wide_) {
      paint_wide(i, chosen && power_known_ && power_on_);
      continue;
    }
    ui::set_fill(sblock_[i], tessera::Tone::NORMAL, chosen ? theme::ACCENT : theme::TRACK);
    // REST: a frame around the source the monitor shows when it comes on.
    const bool framed = source_framed(view_, i, pending_, on);
    set_style_color(sblock_[i], LV_STYLE_BORDER_COLOR, ui::color(chosen || framed ? theme::ACCENT : theme::TRACK));
    ui::set_text(sword_[i], source_error_.shown && failed_source_ == i ? std::string(plugin_->text("no_response"))
                                                                        : std::string(sources_.keys[i].value));
    ui::set_color(sword_[i], chosen ? theme::ON_ACCENT : theme::INK_SOFT);
    set_style_color(slogo_[i], LV_STYLE_IMAGE_RECOLOR, ui::color(chosen ? theme::ON_ACCENT : theme::INK));
    ui::set_fill(sdot_[i], tessera::Tone::NORMAL, chosen ? theme::ON_ACCENT : theme::ACCENT);
    // The Auto mark, in both views: this source turns the monitor on by itself.
    if (sauto_[i]) ui::set_color(sauto_[i], chosen ? theme::ON_ACCENT : theme::INK_SOFT);
    const int option = sources_.keys[i].option;
    show(sauto_[i], mark_fits_[i] && !auto_[option].empty() && auto_on_[option]);
  }
  const int a = auto_index();
  const bool auto_on = a >= 0 && auto_on_[a];
  // The keys stay grey, the accent is the chosen source's: a switch that is off has a muted icon and says so.
  struct Look { bool off; uint32_t icon; std::string word; };
  std::string label = plugin_->text("no_device");
  if (current_) {
    const bool sleep = current_ == &sleeper_;
    if (current_->error.shown || current_->starting.timeout.shown) label = plugin_->text("no_response");
    else if (!current_->known) label = plugin_->text("offline");
    else if (pulsing_) label = plugin_->text(sleep ? "waking" : "starting");
    else if (current_->name.empty()) label = plugin_->text(sleep ? "sleep_device" : "device");
    else label = roomy::plain(current_->name);
  }
  const auto state_word = [this](bool known, bool on) {
    return plugin_->text(!known ? "offline" : on ? "state_on" : "state_off");
  };
  std::string states[C_COUNT];
  if (rows_enabled_) {
    states[C_PICTURE] = state_word(picture_known_, picture_on_);
    states[C_POWER] = state_word(power_known_, power_on_);
    states[C_AUTO] = a < 0 ? plugin_->text("no_device") : state_word(auto_known_[a], auto_on);
    if (wide_ && a >= 0 && (!power_known_ || !power_on_))
      states[C_AUTO] = std::string(sources_.keys[sources_.chosen].value) + " · " + states[C_AUTO];
  }
  if (current_ && current_->known && !pulsing_) {
    if (current_ == &sleeper_ && has_sleep_state_) {
      if (detail_fits_[C_DEVICE]) states[C_DEVICE] = roomy::plain(sleep_status_);
      else label += " · " + roomy::plain(sleep_status_);
    } else if (rows_enabled_) {
      states[C_DEVICE] = state_word(true, current_->on);
    }
  }
  if (menu_enabled_) {
    label = plugin_->text("power_title");
    states[C_DEVICE] = plugin_->text("power_pair");
  }
  const bool disabled = !power_.empty() && (!power_known_ || !power_on_);
  if (disabled) states[C_PICTURE] = plugin_->text("no_device");
  const bool picture_row = rows_enabled_ && detail_fits_[C_PICTURE];
  const bool auto_row = rows_enabled_ && detail_fits_[C_AUTO];
  Look looks[C_COUNT] = {
      {disabled || !picture_on_, ICON_EYE, plugin_->text(picture_row || picture_on_ ? "picture" : "picture_off")},
      {false, ICON_MONITOR, plugin_->text("monitor")},
      {!auto_on, ICON_AUTO, plugin_->text(a < 0 && !auto_row ? "no_device" : auto_row || auto_on ? "auto" : "auto_off")},
      // The device says on with its dot, as a source does, and "Starting ..." with the dot blinking.
      {!current_ || !current_->on, ICON_POWER, label},
  };
  for (int k = 0; k < C_COUNT; ++k) {
    if (!shown_ctl_[k]) continue;
    if (switch_error_[k].shown) looks[k].word = plugin_->text("no_response");
    if (detail_[k]) {
      const bool stacked = detail_fits_[k] && !states[k].empty();
      show(detail_[k], stacked);
      const int offset = stacked ? (ui::line_height(Font::BODY) + ui::px(4)) / 2 : 0;
      lv_obj_set_style_translate_y(cicon_[k], -offset, 0);
      lv_obj_set_style_translate_y(cword_[k], -offset, 0);
      if (stacked) {
        ui::set_text(detail_[k], states[k]);
        ui::set_color(detail_[k], rows_enabled_ ? theme::INK : theme::INK_SOFT);
      }
    }
    const bool menu_key = menu_enabled_ && k == C_DEVICE;
    if (wide_ && k == C_POWER && power_known_ && !power_on_) {
      set_style_color(cblock_[k], LV_STYLE_BG_COLOR,
                      lv_color_mix(ui::tone_color(tessera::Tone::GOOD, theme::ACCENT), ui::color(theme::TRACK), 80));
    } else if (menu_key) {
      set_style_color(cblock_[k], LV_STYLE_BG_COLOR, lv_color_mix(ui::color(theme::ACCENT), ui::color(theme::TRACK), 54));
    } else {
      ui::set_fill(cblock_[k], tessera::Tone::NORMAL, theme::TRACK);
    }
    ui::set_text(cicon_[k], k == C_DEVICE && !menu_key && !current_ ? std::string() : ui::icon(looks[k].icon));
    if (wide_ && !menu_key) {
      const auto role = k == C_PICTURE && disabled ? theme::MUTED : theme::INK;
      const auto fg = k == C_POWER && power_known_ && !power_on_
                        ? lv_color_mix(ui::tone_color(tessera::Tone::GOOD, theme::INK), ui::color(role), 115)
                        : ui::color(role);
      set_style_color(cicon_[k], LV_STYLE_TEXT_COLOR, fg);
      set_style_color(cword_[k], LV_STYLE_TEXT_COLOR, fg);
      set_style_color(detail_[k], LV_STYLE_TEXT_COLOR, fg);
      ui::set_text(cword_[k], looks[k].word);
      continue;
    }
    if (menu_key) {
      set_style_color(cicon_[k], LV_STYLE_TEXT_COLOR, lv_color_mix(ui::color(theme::ACCENT), ui::color(theme::INK), 122));
    } else {
      ui::set_color(cicon_[k], looks[k].off ? theme::MUTED : theme::INK);
    }
    ui::set_text(cword_[k], looks[k].word);
    ui::set_color(cword_[k], menu_key ? theme::INK : looks[k].off ? theme::MUTED : theme::INK_SOFT);
  }
  ui::set_fill(cdot_, tessera::Tone::NORMAL, theme::ACCENT);
  paint_dots();
  // Nothing to show: say what is missing.
  const bool empty = entity_.empty() || sources_.count == 0;
  ui::set_text(note_, empty ? plugin_->text("choose_select") : std::string(""));
  ui::set_color(note_, theme::MUTED);
  show(note_, empty);
}

// A dot shows while its device runs, and every other second while it starts.
void DeskTile::paint_dots() {
  if (wide_) {
    show(cdot_, false);
    return;
  }
  for (int i = 0; i < MAX_SOURCES; ++i) {
    if (!shown_src_[i]) continue;
    const int option = sources_.keys[i].option;
    const bool running = !status_[option].empty() && status_on_[option];
    show(sdot_[i], running || (i == starting_src_ && src_starting_.lit(esphome::millis())));
  }
  show(cdot_, !menu_enabled_ && shown_ctl_[C_DEVICE] && (pulsing_ ? pulse_lit_ : current_ && current_->on));
}

void DeskTile::tap_source(int i) {
  if (i >= sources_.count) return;
  const std::string value = sources_.keys[i].value;
  // With a script the key just tapped is marked until the select follows (pending_). Without one the select takes
  // the option as a wish: on_state has it at once, and has the old one again when Home Assistant refuses.
  bool sent, wished = false;
  if (!script_.empty()) {
    // The option under both names, so the script's field may be called either: a script takes what it has no field
    // for as a plain variable.
    JsonDocument d;
    d["variables"]["source"] = value;
    d["variables"]["quelle"] = value;
    sent = tessera::action("script.turn_on", roomy::plain(script_), d);
  } else {
    sent = wished = tessera::wish(roomy::plain(entity_), tessera::Wish::OPTION, value);
  }
  const uint32_t now = esphome::millis();
  if (!sent) {
    failed_source_ = i;
    source_error_.begin(now);
    paint();
  } else {
    failed_source_ = -1;
    if (!wished) {
      pending_ = i;
      pending_at_ = now;
    }
    // Its device is off: the dot blinks until it is there. Without a status option nothing says so, so nothing blinks.
    starting_src_ = -1;
    const int option = sources_.keys[i].option;
    if (!status_[option].empty() && !status_on_[option]) {
      src_starting_.begin(now);
      starting_src_ = i;
    }
    refresh();   // another source may bring or take away the Auto key
  }
}

// A switch or an input boolean, wished the other way: on_state has the new state at once, and the old one again when
// Home Assistant refuses or does not answer. Nothing is painted here.
void DeskTile::tap_switch(Ctl control, const tessera::Text &entity, bool on) {
  const std::string e = roomy::plain(entity);
  if (e.empty()) return;
  switch_error_[control].shown = false;
  if (!tessera::wish(e, tessera::Wish::ON_OFF, on ? "off" : "on")) {
    switch_error_[control].begin(esphome::millis());
    paint();
  }
}

// Off: turn it on and pulse until it is there. On: ask first, on the card. Starting: nothing, it is on its way.
void DeskTile::tap_device() {
  if (!current_ || (current_ == &sleeper_ && mac_route_ != MacRoute::NORMAL)) return;
  const bool starting = current_->starting.active(esphome::millis(), current_->on);
  const DeviceAction action = current_->action(starting);
  if (action == DeviceAction::IGNORE) return;
  const std::string e = roomy::plain(current_->entity);
  if (action == DeviceAction::CONFIRM) {
    const char *card = current_ == &sleeper_ ? "sleep" : "confirm";
    tessera::open_card(plugin_->plugin_id(), card, e, tile_, roomy::plain(current_->name));
    return;
  }
  if (tessera::action(switch_service(e.c_str(), true), e)) {
    current_->error.shown = false;
    current_->starting.begin(esphome::millis());
    pulsing_ = true;
    pulse_lit_ = true;
    paint();
  } else {
    current_->error.begin(esphome::millis());
    paint();
  }
}

}  // namespace esphome::desk_panel
