#include "desk_tile.h"
#include "logo.h"
#include "parts.h"
#include "esphome/core/hal.h"
#include <algorithm>
#include <string>

namespace esphome::desk_panel {
namespace ui = tessera::ui;
using tessera::Font;
using tessera::Tone;

static constexpr uint32_t SENT_MS = 12000;

static void place(lv_obj_t *obj, Rect r) {
  lv_obj_set_size(obj, r.w, r.h);
  lv_obj_set_pos(obj, r.x, r.y);
}

static lv_obj_t *line(lv_obj_t *parent, int x, int center, int width, lv_text_align_t align,
                      Font font = Font::BODY) {
  auto *label = ui::label(parent, font, theme::INK);
  lv_obj_set_width(label, width);
  lv_obj_set_pos(label, x, center - ui::line_height(font) / 2);
  lv_obj_set_style_text_align(label, align, 0);
  ui::marquee(label);
  return label;
}

// Keep the desk's own coordinate system. The two other tiles below it remain available.
void DeskTile::create_menu(lv_obj_t *parent) {
  const int gap = ui::px(8), lh = ui::line_height(Font::BODY);
  menu_layout_ = power_layout(width_, height_, gap);
  const Rect head = menu_layout_.back;
  back_ = key_block(parent);
  place(back_, head);
  arrow_ = line(back_, 0, head.h / 2, head.w, LV_TEXT_ALIGN_CENTER, Font::ICON_SMALL);
  ui::set_text(arrow_, ui::icon(0xF0141));
  title_ = line(parent, head.w + gap, head.h / 2, width_ / 2 - head.w - gap,
                LV_TEXT_ALIGN_LEFT, head.h >= ui::line_height(Font::BODY_LARGE) ? Font::BODY_LARGE : Font::BODY);
  ui::set_text(title_, plugin_->text("power_title"));
  input_ = line(parent, width_ / 2, head.h / 2, width_ / 2 - gap, LV_TEXT_ALIGN_RIGHT);
  question_ = line(parent, gap, menu_layout_.devices[0].y + menu_layout_.devices[0].h / 2,
                   width_ - 2 * gap, LV_TEXT_ALIGN_CENTER);
  if (!shutdown_script_.empty()) {
    const auto r = menu_layout_.devices[0];
    alternative_ = key_block(parent);
    place(alternative_, r);
    alternative_word_ = line(alternative_, gap, r.h / 2, r.w - 2 * gap, LV_TEXT_ALIGN_CENTER);
    ui::set_text(alternative_word_, plugin_->text("instead"));
    show(alternative_, false);
  }
  for (int i = 0; i < 2; ++i) {
    auto &m = menu_[i];
    const Rect r = menu_layout_.devices[i], b = menu_layout_.buttons[i];
    m.row = key_block(parent);
    place(m.row, r);
    const int side = std::min({ui::px(44), r.h - gap, r.w / 9});
    m.logo = lv_image_create(m.row);
    m.mask.assign(side * side, 0);
    resample(logo_alpha(i ? "apple" : "windows"), side, m.mask.data());
    m.image.header.magic = LV_IMAGE_HEADER_MAGIC;
    m.image.header.cf = LV_COLOR_FORMAT_A8;
    m.image.header.w = m.image.header.h = m.image.header.stride = side;
    m.image.data = m.mask.data();
    m.image.data_size = m.mask.size();
    lv_image_set_src(m.logo, &m.image);
    lv_obj_set_style_image_recolor_opa(m.logo, LV_OPA_COVER, 0);
    lv_obj_set_pos(m.logo, gap * 2, (r.h - side) / 2);
    const int x = side + 3 * gap, chip_w = r.w * 42 / 100, chip_x = r.w - gap - chip_w;
    const int chip_h = std::min(r.h, std::max(lh, r.h * 2 / 3));
    const bool two = r.h >= 2 * lh;
    const int offset = two ? (lh + std::min(gap / 2, r.h - 2 * lh)) / 2 : 0;
    m.name = line(m.row, x, r.h / 2 - offset, chip_x - x - gap, LV_TEXT_ALIGN_LEFT);
    m.dot = ui::block(m.row, theme::MARK_GREEN);
    lv_obj_set_style_radius(m.dot, LV_RADIUS_CIRCLE, 0);
    place(m.dot, {x, r.h / 2 + offset - gap / 2, gap, gap});
    m.state = line(m.row, x + 2 * gap, r.h / 2 + offset, chip_x - x - 3 * gap, LV_TEXT_ALIGN_LEFT);
    show(m.dot, two);
    show(m.state, two);
    m.chip = ui::block(m.row, theme::RAISED);
    lv_obj_set_style_pad_all(m.chip, 0, 0);
    place(m.chip, {chip_x, (r.h - chip_h) / 2, chip_w, chip_h});
    m.action = line(m.chip, gap / 2, chip_h / 2, chip_w - gap, LV_TEXT_ALIGN_CENTER);
    m.button = key_block(parent);
    place(m.button, b);
    m.word = line(m.button, gap / 2, b.h / 2, b.w - gap, LV_TEXT_ALIGN_CENTER);
    show(m.row, false);
    show(m.button, false);
  }
  show(back_, false);
  show(title_, false);
  show(input_, false);
  show(question_, false);
}

void DeskTile::show_menu(bool open) {
  if (open) {
    const auto point = tessera::tap_point();
    open_x_ = point.x;
    open_y_ = point.y;
    opened_at_ = esphome::millis();
  }
  menu_open_ = open;
  shutdown_prompt_ = false;
  show(alternative_, false);
  confirm_ = -1;
  show(back_, open);
  show(title_, open);
  show(input_, open);
  show(question_, false);
  show(note_, false);
  for (auto &m : menu_) {
    show(m.row, open);
    show(m.button, false);
  }
  build();
}

void DeskTile::paint_menu() {
  const uint32_t now = esphome::millis();
  const std::string source = sources_.chosen < 0 ? plugin_->text("no_device") : std::string(sources_.keys[sources_.chosen].value);
  ui::set_text(input_, plugin_->text("source_label") + std::string(" · ") + source);
  ui::set_color(input_, theme::INK_SOFT);
  ui::set_color(title_, theme::INK);
  ui::set_color(arrow_, theme::INK);
  ui::set_fill(back_, Tone::NORMAL, theme::TRACK);
  if (confirm_ >= 0 && (!(confirm_ ? sleeper_ : primary_).on || now - asked_at_ >= CONFIRM_MS)) confirm_ = -1;
  if (confirm_ == 1 && mac_route_ == MacRoute::BLOCK) confirm_ = -1;
  if (shutdown_prompt_ && !shutdown_ready_) confirm_ = -1;
  if (confirm_ < 0) shutdown_prompt_ = false;
  const bool offer = offer_shutdown();
  show(question_, confirm_ >= 0 && (!offer || wide_));
  const auto r = menu_layout_.devices[0];
  const int lh = ui::line_height(Font::BODY);
  lv_obj_set_y(question_, r.y + ((wide_ && offer ? r.h / 3 : r.h) - lh) / 2);
  show(alternative_, offer);
  ui::set_text(title_, offer ? (sleeper_.name.empty() ? std::string(plugin_->text("mac")) : roomy::plain(sleeper_.name))
                             : std::string(plugin_->text("power_title")));
  if (offer) {
    const auto area = wide_ ? shutdown_option(r) : r;
    place(alternative_, area);
    lv_obj_set_width(alternative_word_, area.w - 2 * ui::px(8));
    lv_obj_set_y(alternative_word_, (area.h - lh) / 2);
    ui::set_fill(alternative_, Tone::NORMAL, theme::TRACK);
    ui::set_color(alternative_word_, theme::INK_SOFT);
  }
  for (int i = 0; i < 2; ++i) {
    auto &m = menu_[i];
    auto &d = i ? sleeper_ : primary_;
    const std::string name = d.name.empty() ? plugin_->text(i ? "mac" : "pc") : roomy::plain(d.name);
    show(m.row, confirm_ < 0);
    show(m.button, confirm_ >= 0);
    if (confirm_ >= 0) {
      if (confirm_ == i) {
        std::string q = plugin_->text(shutdown_prompt_ ? "mac_shutdown_q" : i ? "sleep_q" : "shutdown_q");
        const auto at = q.find("{name}");
        if (at != std::string::npos) q.replace(at, 6, name);
        ui::set_text(question_, q);
        ui::set_color(question_, theme::INK);
      }
      const bool sleep = confirm_ == 1 && !shutdown_prompt_;
      ui::set_text(m.word, plugin_->text(!i ? "cancel" : sleep ? "sleep" : "shutdown"));
      ui::set_fill(m.button, !i ? Tone::NORMAL : sleep ? Tone::ACCENT : Tone::ALERT, theme::TRACK);
      ui::set_color(m.word, i ? theme::ON_ACCENT : theme::INK);
      continue;
    }
    const bool starting = d.starting.active(now, d.on);
    const bool blocked = i && mac_route_ == MacRoute::BLOCK;
    const bool restore = i && mac_route_ == MacRoute::RESTORE;
    const bool failed = d.error.shown || d.starting.timeout.shown;
    const bool ready = d.known && !starting && !m.sent && !blocked && !failed;
    std::string state = plugin_->text(!d.known ? "offline" : d.on ? "active" : i ? "sleep" : "state_off");
    if (i && d.known && has_sleep_state_) state = roomy::plain(sleep_status_);
    const char *action = failed ? "no_response" : !d.known ? "no_device" : m.sent ? "sent"
                         : starting ? (i && !restore && !blocked ? "waking" : "starting")
                         : blocked ? "no_device" : restore ? "power_up"
                         : d.on ? (i ? "sleep" : "shutdown") : (i ? "wake" : "start");
    ui::set_fill(m.row, Tone::NORMAL, theme::TRACK);
    set_style_color(m.logo, LV_STYLE_IMAGE_RECOLOR, ui::color(theme::INK));
    ui::set_text(m.name, name);
    ui::set_color(m.name, theme::INK);
    ui::set_text(m.state, state);
    ui::set_color(m.state, theme::INK_SOFT);
    ui::set_fill(m.dot, d.on ? Tone::GOOD : Tone::NORMAL, theme::MUTED);
    const auto accent = !ready ? ui::color(theme::MUTED) : !d.on ? ui::color(theme::ACCENT)
                        : i ? ui::color(theme::MARK_PURPLE) : ui::tone_color(Tone::ALERT, theme::ACCENT);
    set_style_color(m.chip, LV_STYLE_BG_COLOR, lv_color_mix(accent, ui::color(theme::TRACK), 54));
    ui::set_text(m.action, plugin_->text(action));
    set_style_color(m.action, LV_STYLE_TEXT_COLOR, lv_color_mix(accent, ui::color(theme::INK), ready ? 82 : 130));
  }
}

void DeskTile::tick_menu(uint32_t now) {
  bool changed = confirm_ >= 0 && now - asked_at_ >= CONFIRM_MS;
  for (int i = 0; i < 2; ++i) {
    auto &m = menu_[i];
    auto &d = i ? sleeper_ : primary_;
    changed |= d.error.expired(now);
    changed |= d.starting.timeout.expired(now);
    if (m.sent && ((d.known && !d.on) || now - m.sent_at >= SENT_MS)) {
      if (!d.known || d.on) d.error.begin(now);
      m.sent = false;
      changed = true;
    }
    if (d.starting.on && !d.starting.active(now, d.on)) changed = true;
  }
  if (changed) refresh();
}

void DeskTile::tap_menu(int x, int y) {
  const int key = menu_layout_.hit(x, y, confirm_ >= 0, offer_shutdown());
  if (key < 0) return;
  if (wide_ && key == 3) {
    const auto r = shutdown_option(menu_layout_.devices[0]);
    if (x < r.x || x >= r.x + r.w || y < r.y || y >= r.y + r.h) return;
  }
  if (confirm_ < 0 && key == 2) return show_menu(false);
  const uint32_t now = esphome::millis();
  // The Power key lies under the Mac row. Reject a repeated touch at the opening point.
  const uint32_t elapsed = now - opened_at_;
  if (confirm_ < 0 && (elapsed < GUARD_MS ||
      (elapsed < 3500 && std::abs(x - open_x_) <= ui::px(16) && std::abs(y - open_y_) <= ui::px(16)))) return;
  if (confirm_ >= 0) {
    const int target = confirm_;
    auto &d = target ? sleeper_ : primary_;
    if ((key == 1 || key == 3) && now - asked_at_ < GUARD_MS) return;
    if (key == 3 && now - asked_at_ < CONFIRM_MS && d.known && d.on && !menu_[target].sent) {
      shutdown_prompt_ = true;
      asked_at_ = now;
      return paint_menu();
    }
    const bool shutdown = shutdown_prompt_;
    shutdown_prompt_ = false;
    confirm_ = -1;
    if (key == 1 && now - asked_at_ < CONFIRM_MS && d.known && d.on && !menu_[target].sent) {
      bool sent = false;
      if (shutdown) {
        // Never fall back to sleep if the script becomes unavailable.
        if (target == 1 && shutdown_ready_) {
          JsonDocument fields;
          fields["variables"]["desk_action"] = "shutdown";
          sent = tessera::action("script.turn_on", roomy::plain(shutdown_script_), fields);
        }
      } else {
        const auto e = roomy::plain(d.entity);
        sent = tessera::action(switch_service(e.c_str(), false), e);
      }
      if (!sent) d.error.begin(now);
      else {
        d.error.shown = false;
        menu_[target].sent = true;
        menu_[target].sent_at = now;
      }
    }
    return paint_menu();
  }
  auto &d = key ? sleeper_ : primary_;
  if (menu_[key].sent || d.error.shown || d.starting.timeout.shown || (key == 1 && mac_route_ == MacRoute::BLOCK)) return;
  switch (d.action(d.starting.active(now, d.on))) {
    case DeviceAction::IGNORE: return;
    case DeviceAction::CONFIRM:
      confirm_ = key;
      asked_at_ = now;
      break;
    case DeviceAction::START: {
      const auto e = roomy::plain(d.entity);
      bool sent;
      if (key == 1 && mac_route_ == MacRoute::RESTORE) {
        JsonDocument fields;
        fields["variables"]["desk_action"] = "power_on";
        sent = tessera::action("script.turn_on", roomy::plain(start_script_), fields);
      } else {
        sent = tessera::action(switch_service(e.c_str(), true), e);
      }
      d.error.shown = false;
      if (sent) d.starting.begin(now);
      else d.error.begin(now);
      break;
    }
  }
  paint_menu();
}

}  // namespace esphome::desk_panel
