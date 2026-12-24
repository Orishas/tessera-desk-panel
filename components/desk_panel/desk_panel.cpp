#include "desk_panel.h"
#include "confirm_card.h"
#include "desk_tile.h"

namespace esphome::desk_panel {

bool DeskPanel::settings(tessera::SettingsPage &page) {
  page.icon = "\U000F0379";
  page.toggle(text("wide"), [this] { return wide_->state; },
              [this](bool on) { on ? wide_->turn_on() : wide_->turn_off(); });
  return true;
}

void DeskPanel::setup() {
  add_tile("desk", [this]() { return new DeskTile(this, wide_, ports_); });
  add_card("sleep", [this]() { return new ConfirmCard(this, true); });
  add_card("confirm", [this]() { return new ConfirmCard(this); });
}

}  // namespace esphome::desk_panel
