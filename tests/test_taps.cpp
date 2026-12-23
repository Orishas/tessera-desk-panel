#include "model.h"
#include <cassert>
#include <cstdlib>
#include <iostream>
#include <string>
#include <vector>
using namespace esphome::desk_panel;
using std::string;

static uint32_t now_ms = UINT32_MAX - 200;
static bool accept = true, closed = false;
static std::vector<string> commands;
struct JsonDocument {
  string value, path;
  JsonDocument &operator[](const char *name) { path += string("/") + name; return *this; }
  void operator=(const char *s) { assert(path == "/variables/desk_action"); value = s; }
};
namespace esphome { uint32_t millis() { return now_ms; } }
namespace roomy { string plain(const string &x) { return x; } }
namespace ui { int px(int n) { return n; } void set_text(int, const char *) {} }
namespace tessera {
struct Point { int x, y; };
Point point;
Point tap_point() { return point; }
void close_card() { closed = true; }
bool action(string service, string target, JsonDocument data = {}) {
  commands.push_back(service + " " + target + " " + data.value);
  return accept;
}
}
struct Card {
  int keys_y_ = 100, key_h_ = 80, key_w_ = 200, gap_ = 10, width_ = 410, question_ = 0;
  bool ready_ = true;
  uint32_t opened_at_ = now_ms;
  string entity_ = "switch.pc";
  Card *plugin_ = this;
  const char *text(const char *s) { return s; }
#include "card.inc"
};
struct Desk {
  static constexpr uint32_t SENT_MS = 12000;
  Layout layout_ = layout_wide(422, 222, 7);
  PowerLayout menu_layout_ = power_layout(422, 222, 8);
  int confirm_ = -1, open_x_ = 0, open_y_ = 0, draws = 0;
  bool wide_ = true, shutdown_prompt_ = false, shutdown_ready_ = true, menu_open_ = false, menu_enabled_ = true;
  uint32_t asked_at_ = 0, opened_at_ = 0;
  struct Device : DeviceState { Starting starting; Notice error; string entity; } sleeper_, primary_;
  struct Row { bool sent = false; uint32_t sent_at = 0; int row = 0, button = 0; } menu_[2];
  string shutdown_script_ = "script.stop", start_script_ = "script.start", entity_ = "select.source";
  MacRoute mac_route_ = MacRoute::NORMAL;
  bool offer_shutdown() const { return confirm_ == 1 && !shutdown_prompt_ && shutdown_ready_; }
  int alternative_=0, back_=0, title_=0, input_=0, question_=0, note_=0;
  void show(int, bool) {}
  void build() {}
  void paint_menu() {}
  void refresh() { ++draws; }
  void tap_source(int) { assert(false); }
  void tap_device() { assert(false); }
  enum { C_PICTURE, C_POWER, C_AUTO };
  bool power_known_ = true, power_on_ = false, picture_known_ = true, picture_on_ = true;
  bool auto_known_[1]{}, auto_on_[1]{};
  string picture_ = "picture", power_ = "monitor", auto_[1]{"auto"};
  Sources sources_{};
  int pending_ = -1;
  void tap_switch(int, string name, bool on) { commands.push_back(name + (on ? " off" : " on")); }
  void tap(int x, int y, uint32_t delay = 500) {
    now_ms += delay;
    tessera::point = {x, y};
    on_tap();
  }
  Desk() {
    commands.clear();
    sources_.chosen = 0;
    sources_.keys[0].option = 0;
    sleeper_.entity = "switch.mac";
    primary_.entity = "switch.pc";
    sleeper_.update("on");
    primary_.update("on");
  }
#include "menu.inc"
};

int main() {
  for (auto state : {"Sleep", "Off", "Unknown"}) {
    Desk d;
    d.sleeper_.update("off");
    d.mac_route_ = mac_route(true, true, false, state, true, false);
    d.tap(375, 185, 0);
    d.tap(375, 185, 100);
    d.tap(375, 185, 1400);
    d.tap(375, 185, 1500);
    assert(commands.empty());
    d.tap(310, 185);
    d.tap(310, 185);
    if (string(state) == "Unknown") { assert(commands.empty()); continue; }
    assert(commands.size() == 1);
    assert(commands[0] == (string(state) == "Sleep" ? "switch.turn_on switch.mac " : "script.turn_on script.start power_on"));
    d.tap(10, 10);
    assert(!d.menu_open_);
    d.tick_menu(now_ms += STARTING_MS);
    assert(d.draws == 1 && d.sleeper_.starting.timeout.shown);
    d.tick_menu(now_ms += 8000);
    assert(d.draws == 2 && !d.sleeper_.starting.timeout.shown);
  }
  Desk delayed;
  delayed.sleeper_.update("off");
  delayed.tap(375, 185);
  delayed.tap(375, 185, 3500);
  assert(commands == std::vector<string>{"switch.turn_on switch.mac "});
  for (bool configured : {false, true}) {
    Desk d;
    d.sleeper_.update("off");
    d.mac_route_ = mac_route(configured, true, false, "Sleep", true, true);
    d.tap(375, 185);
    d.tap(310, 185);
    assert(commands.empty());
  }
  for (int mode = 0; mode < 4; ++mode) {
    Desk d;
    d.tap(375, 185);
    d.tap(310, 185);
    d.tap(310, 185, 100);
    assert(commands.empty());
    if (mode != 0) d.tap(205, 105);
    d.tap(mode == 1 ? 50 : 310, 185, mode == 2 ? CONFIRM_MS : 500);
    if (mode == 1 || mode == 2) { assert(commands.empty()); continue; }
    assert(commands.size() == 1);
    assert(commands[0] == (mode ? "script.turn_on script.stop shutdown" : "switch.turn_off switch.mac "));
    d.tick_menu(now_ms += 12000);
    assert(d.sleeper_.error.shown);
  }
  // A stale confirmation must never fall back to a different action.
  Desk unavailable;
  unavailable.tap(375, 185);
  unavailable.tap(310, 185);
  unavailable.tap(205, 105);
  assert(unavailable.shutdown_prompt_);
  unavailable.shutdown_ready_ = false;
  unavailable.tap(310, 185);
  assert(commands.empty());
  Desk disconnected;
  disconnected.tap(375, 185);
  disconnected.tap(270, 80);
  disconnected.primary_.update("unavailable");
  disconnected.tap(310, 185);
  assert(commands.empty());
  Desk d;
  d.tap(375, 185);
  d.tap(270, 80);
  d.tap(310, 185);
  assert(commands == std::vector<string>{"switch.turn_off switch.pc "});
  Desk pc;
  pc.primary_.update("off");
  pc.tap(375, 185);
  pc.tap(270, 80);
  pc.tap(10, 10);
  assert(commands == std::vector<string>{"switch.turn_on switch.pc "});
  pc.tick_menu(now_ms += STARTING_MS);
  assert(!pc.menu_open_ && pc.draws == 1 && pc.primary_.starting.timeout.shown);
  pc.primary_.update("on");
  pc.primary_.starting.active(now_ms, pc.primary_.on);
  assert(!pc.primary_.starting.timeout.shown);
  Desk monitor;
  monitor.tap(50, 185);
  monitor.tap(160, 185);
  monitor.power_known_ = false;
  monitor.tap(160, 185);
  monitor.tap(270, 185);
  assert(commands == std::vector<string>{"monitor on"});
  monitor.auto_known_[0] = true;
  monitor.pending_ = 1;
  monitor.tap(270, 185);
  assert(commands.size() == 1);
  monitor.pending_ = -1;
  monitor.tap(270, 185);
  assert(commands.size() == 2 && commands.back() == "auto on");
  Desk rejected;
  rejected.sleeper_.update("off");
  rejected.tap(375, 185);
  accept = false;
  rejected.tap(310, 185);
  assert(rejected.sleeper_.error.shown && !rejected.sleeper_.starting.on);
  accept = true;
  commands.clear();
  Card card;
  tessera::point = {300, 150};
  card.on_tap();
  assert(commands.empty() && !closed);
  now_ms += CONFIRM_MS;
  card.on_tap();
  assert(commands.empty() && closed);
  Card fresh;
  now_ms += GUARD_MS;
  fresh.on_tap();
  assert(commands == std::vector<string>{"switch.turn_off switch.pc "});
  std::cout << "all tap sequences passed\n";
}
