#include "confirm_card.h"
#include "model.h"
#include "esphome/core/hal.h"
#include "parts.h"
#include <algorithm>
#include <string>

namespace esphome::desk_panel {

using tessera::Font;
namespace ui = tessera::ui;

static lv_obj_t *button(lv_obj_t *parent, lv_obj_t **word) {
  lv_obj_t *b = key_block(parent);
  *word = ui::label(b, Font::BODY_LARGE, theme::INK);
  lv_obj_set_style_text_align(*word, LV_TEXT_ALIGN_CENTER, 0);
  return b;
}

void ConfirmCard::open(const tessera::CardContext &c) {
  opened_at_ = esphome::millis();
  ready_ = false;
  entity_ = roomy::text(std::string(c.entity ? c.entity : ""));
  width_ = c.width;
  height_ = c.height;
  gap_ = ui::px(12);
  question_ = ui::text(c.parent, Font::BODY_LARGE, theme::INK);
  lv_obj_set_width(question_, width_);
  lv_obj_set_style_text_align(question_, LV_TEXT_ALIGN_CENTER, 0);
  const int lh = ui::line_height(Font::BODY_LARGE);
  lv_obj_set_height(question_, 2 * lh);
  lv_obj_set_pos(question_, 0, std::max(0, height_ / 2 - 2 * lh - gap_));
  key_w_ = (width_ - gap_) / 2;
  key_h_ = std::max(ui::mm(12), std::min(height_ / 3, ui::mm(20)));
  keys_y_ = height_ / 2 + gap_;
  cancel_ = button(c.parent, &cancel_word_);
  off_ = button(c.parent, &off_word_);
  lv_obj_t *words[2] = {cancel_word_, off_word_};
  lv_obj_t *blocks[2] = {cancel_, off_};
  for (int i = 0; i < 2; ++i) {
    lv_obj_set_pos(blocks[i], i ? key_w_ + gap_ : 0, keys_y_);
    lv_obj_set_size(blocks[i], i ? width_ - key_w_ - gap_ : key_w_, key_h_);
    lv_obj_set_width(words[i], i ? width_ - key_w_ - gap_ : key_w_);
    lv_obj_set_pos(words[i], 0, (key_h_ - lh) / 2);
  }
  ui::set_text(cancel_word_, plugin_->text("cancel"));
  ui::set_text(off_word_, plugin_->text(sleep_ ? "sleep" : "shutdown"));
  paint();
}

void ConfirmCard::on_state(JsonObjectConst data) {
  // Opened from the desk: its device's name. Opened another way: the entity's own name.
  JsonObjectConst target = data["entities"][sleep_ ? "sleep_device" : "device"];
  if (data["entities"].isNull()) target = data;
  DeviceState state;
  state.update(target["state"] | "");
  ready_ = state.on;
  if (sleep_ && !data["entities"].isNull()) {
    const auto entities = data["entities"];
    const std::string start = entities["mac_start"]["state"] | "";
    const std::string stop = entities["mac_shutdown"]["state"] | "";
    const char *status = entities["sleep_status"]["state"] | "";
    ready_ &= mac_route(false, state.known, state.on, status, false, start == "on" || stop == "on") == MacRoute::NORMAL;
  }
  const char *name = target["name"] | "";
  name_ = roomy::text(std::string(name));
  paint();
}

void ConfirmCard::paint() {
  if (!question_) return;
  // With the device's name: "Shut down PC?"; without one: "Shut down?".
  const std::string name = name_.empty() ? std::string("") : roomy::plain(name_);
  const char *question = sleep_ ? (name.empty() ? "sleep_q_plain" : "sleep_q")
                                : (name.empty() ? "shutdown_q_plain" : "shutdown_q");
  std::string q = plugin_->text(ready_ ? question : "no_action");
  const size_t at = q.find("{name}");
  if (at != std::string::npos) q.replace(at, 6, name);
  ui::set_text(question_, q);
  ui::set_color(question_, theme::INK);
  ui::set_fill(cancel_, tessera::Tone::NORMAL, theme::TRACK);
  ui::set_color(cancel_word_, theme::INK);
  ui::set_fill(off_, ready_ ? tessera::Tone::ALERT : tessera::Tone::NORMAL, ready_ ? theme::ACCENT : theme::TRACK);
  ui::set_color(off_word_, ready_ ? theme::ON_ACCENT : theme::MUTED);
}

void ConfirmCard::on_tick(uint32_t) {
  if (esphome::millis() - opened_at_ >= CONFIRM_MS) tessera::close_card();
}

void ConfirmCard::on_tap() {
  const uint32_t elapsed = esphome::millis() - opened_at_;
  if (elapsed >= CONFIRM_MS) {
    tessera::close_card();
    return;
  }
  const tessera::Point p = tessera::tap_point();
  if (p.x < 0 || p.y < keys_y_ || p.y >= keys_y_ + key_h_) return;
  if (p.x < key_w_) {
    tessera::close_card();
    return;
  }
  if (elapsed < GUARD_MS || !ready_ || p.x >= width_ || p.x < key_w_ + gap_) return;   // between the two
  const std::string e = roomy::plain(entity_);
  if (e.empty()) return;
  // Not sent (Home Assistant is away): the card stays, so the person sees that nothing happened and can tap again.
  if (tessera::action(switch_service(e.c_str(), false), e)) tessera::close_card();
  else ui::set_text(question_, plugin_->text("no_response"));
}

}  // namespace esphome::desk_panel
