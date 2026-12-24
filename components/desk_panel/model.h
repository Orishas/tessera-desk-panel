#pragma once
// The tile's decisions, without LVGL and without Tessera, so the host tests (tests/run.sh) can check them: which view
// shows, what "running" means, where every key sits and which key a point hits, and when "Starting ..." pulses.
#include <cstdint>

namespace esphome::desk_panel {

constexpr uint32_t GUARD_MS = 400;
constexpr uint32_t CONFIRM_MS = 30000;
struct Notice {
  uint32_t since = 0;
  bool shown = false;
  void begin(uint32_t now) { since = now; shown = true; }
  bool expired(uint32_t now) {
    if (!shown || now - since < 8000) return false;
    shown = false;
    return true;
  }
};

enum class Computer { NONE, PRIMARY, SLEEP };
enum class DeviceAction { IGNORE, START, CONFIRM };
Computer computer_for(const char *source, bool pending, bool paired, const char *primary, const char *sleep);
struct DeviceState {
  bool known = false;
  bool on = false;
  void update(const char *state);
  DeviceAction action(bool starting) const;
};

enum class View { REST, WORK };
// SOURCE0 + k is the k-th source (k < 6).
enum class Key : int { NONE = -1, SOURCE0 = 0, PICTURE = 10, POWER, AUTO, DEVICE };
struct Rect { int x, y, w, h; };
enum class MacRoute { NORMAL, RESTORE, BLOCK };
MacRoute mac_route(bool configured, bool known, bool on, const char *status, bool ready, bool busy);
bool shutdown_available(const char *script, const char *source_script, const char *state);
inline Rect shutdown_option(Rect row) {
  return {row.x + row.w / 8, row.y + row.h / 3, row.w - 2 * (row.w / 8), row.h - row.h / 3};
}
struct PowerLayout {
  Rect back, devices[2], buttons[2];
  int hit(int x, int y, bool confirming, bool alternative = false) const;  // 0/1: row/button, 2: back, 3: alternative
};
PowerLayout power_layout(int width, int height, int gap);
bool menu_available(bool enabled, int rows, const char *pc, const char *mac);
struct Slot { Key key; Rect r; };
struct Layout { Slot slots[16]; int count = 0; };

static constexpr int MAX_SOURCES = 6;
// The sources that can have a status and an Auto switch: every one, by the manifest's options (status_1 to status_6,
// auto_1 to auto_6; plugin API 0.26 lets a tile have that many).
static constexpr int WITH_OPTIONS = MAX_SOURCES;
static constexpr uint32_t STARTING_MS = 120000;

// Keys are packed together, but status_N and auto_N always refer to the original option position.
struct Source {
  char value[65]{};
  int option = -1;
};
struct Sources {
  Source keys[MAX_SOURCES];
  int count = 0;
  int chosen = -1;
  // True when the keys need new labels, logos or bindings (not just a different selection).
  bool update(const char *const options[MAX_SOURCES], const char *selection);
};

// A state that says the device runs: on, home, playing, paused or idle. standby, unavailable and the rest do not.
bool is_running(const char *state);
// REST while the monitor's power is off; without a power switch, while no source with a status option runs.
View choose_view(bool has_power, bool power_on, const bool running[WITH_OPTIONS],
                 const bool has_status[WITH_OPTIONS]);

// What the person has, for laying out. autokey: the chosen source has an Auto switch. rows: the tile's grid rows; a
// tile one row high shows its sources alone, one of three or more has a row of its own for the device (tall()).
struct Have {
  int sources;
  bool picture, power, autokey, device;
  int rows = 2;
  bool tall() const { return rows >= 3; }
  bool operator==(const Have &o) const {
    return sources == o.sources && picture == o.picture && power == o.power && autokey == o.autokey &&
           device == o.device && rows == o.rows;
  }
};
Layout layout_wide(int w, int h, int gap);
Layout layout_rest(int w, int h, const Have &have, int gap);
Layout layout_work(int w, int h, const Have &have, int gap);
Key hit(const Layout &l, int x, int y);
// The layout must be made again: another view, another number of sources, or Auto that comes or goes.
bool needs_relayout(const Have &was, View was_view, const Have &now, View now_view);
// Whether source i is marked: in REST only the key just tapped (an answer to the finger), in WORK the chosen one.
bool source_lit(View view, int i, int pending, int active);
// Whether source i has a frame: in REST the chosen one (what the monitor shows when it comes on), unless a key was
// just tapped.
bool source_framed(View view, int i, int pending, int active);
// The action that turns a switch or an input boolean on or off, by the entity's domain.
const char *switch_service(const char *entity, bool on);
// "Starting ...": from a tap that turned a device on (its own key, or a source whose device is off) until it reports
// on, at most STARTING_MS. Its dot blinks meanwhile.
struct Starting {
  Notice timeout;
  uint32_t since_ms = 0;
  bool on = false;
  void begin(uint32_t now_ms);
  bool active(uint32_t now_ms, bool device_on);   // ends itself
  bool lit(uint32_t now_ms) const;                 // the pulse: lit in every other second since it began
};

}  // namespace esphome::desk_panel
