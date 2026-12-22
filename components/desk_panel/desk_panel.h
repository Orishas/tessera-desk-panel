#pragma once
#include "esphome/components/switch/switch.h"
#include "esphome/components/text/text.h"
#include "esphome/core/component.h"
#include "esphome/components/smart_display/plugin_api.h"

namespace esphome::desk_panel {

// The plugin: an ESPHome component and a tessera::Plugin. It registers its tile and its card in setup().
class DeskPanel : public Component, public tessera::Plugin {
 public:
  void set_wide(switch_::Switch *s) { wide_ = s; }
  void set_ports(text::Text *p) { ports_ = p; }
  bool settings(tessera::SettingsPage &page) override;
  void setup() override;
  float get_setup_priority() const override { return setup_priority::DATA; }
 private:
  switch_::Switch *wide_{};
  text::Text *ports_{};
};

}  // namespace esphome::desk_panel
