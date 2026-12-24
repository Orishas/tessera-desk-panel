#include "model.h"
#include <cstring>
#include <algorithm>
#include <initializer_list>

namespace esphome::desk_panel {

bool menu_available(bool enabled, int rows, const char *pc, const char *mac) {
  return enabled && rows >= 2 && *pc && *mac && strcmp(pc, mac) != 0;
}

MacRoute mac_route(bool configured, bool known, bool on, const char *status, bool ready, bool busy) {
  if (!known || busy) return MacRoute::BLOCK;
  if (!configured && (!status || !*status)) return MacRoute::NORMAL;
  if (!status) return MacRoute::BLOCK;
  if (on) {
    return !strcmp(status, "Aktiv") || !strcmp(status, "Display aus") ||
           !strcmp(status, "Active") || !strcmp(status, "Display off") ? MacRoute::NORMAL : MacRoute::BLOCK;
  }
  if (!strcmp(status, "Aus") || !strcmp(status, "Off")) return configured && ready ? MacRoute::RESTORE : MacRoute::BLOCK;
  if (!strcmp(status, "Ruhezustand") || !strcmp(status, "Sleep") || !strcmp(status, "Asleep")) return MacRoute::NORMAL;
  return MacRoute::BLOCK;
}

bool shutdown_available(const char *script, const char *source_script, const char *state) {
  return strncmp(script, "script.", 7) == 0 && script[7] && strcmp(script, source_script) != 0 &&
         strcmp(state, "off") == 0;
}

PowerLayout power_layout(int w, int h, int gap) {
  PowerLayout l{};
  const int header = h / 5;
  l.back = {0, 0, std::min(w / 5, header + gap), header};
  const int row = (h - header - 2 * gap) / 2;
  const int half = (w - gap) / 2;
  for (int i = 0; i < 2; ++i) {
    l.devices[i] = {0, header + gap + i * (row + gap), w, row};
    l.buttons[i] = {i * (half + gap), h - row, half, row};
  }
  return l;
}

int PowerLayout::hit(int x, int y, bool confirming, bool alternative) const {
  auto inside = [x, y](const Rect &r) {
    return x >= r.x && x < r.x + r.w && y >= r.y && y < r.y + r.h;
  };
  if (inside(back)) return 2;
  if (confirming && alternative && inside(devices[0])) return 3;
  for (int i = 0; i < 2; ++i)
    if (inside(confirming ? buttons[i] : devices[i])) return i;
  return -1;
}

Computer computer_for(const char *source, bool pending, bool paired, const char *primary, const char *sleep) {
  if (!paired) return Computer::PRIMARY;  // Original layouts have one independent device key.
  if (pending || !*source || strcmp(primary, sleep) == 0) return Computer::NONE;
  if (strcmp(source, primary) == 0) return Computer::PRIMARY;
  if (strcmp(source, sleep) == 0) return Computer::SLEEP;
  return Computer::NONE;
}

void DeviceState::update(const char *state) {
  on = state && strcmp(state, "on") == 0;
  known = on || (state && strcmp(state, "off") == 0);
}

DeviceAction DeviceState::action(bool starting) const {
  if (!known || starting) return DeviceAction::IGNORE;
  return on ? DeviceAction::CONFIRM : DeviceAction::START;
}

bool Sources::update(const char *const options[MAX_SOURCES], const char *selection) {
  const int previous = count;
  count = 0;
  chosen = -1;
  bool changed = false;
  for (int i = 0; i < MAX_SOURCES; ++i) {
    const char *value = options[i];
    // Never truncate an option: the select would reject the shortened value.
    if (!value || !*value) continue;
    const size_t length = strlen(value);
    if (length >= sizeof(keys[0].value)) continue;
    Source &key = keys[count];
    if (key.option != i || strcmp(key.value, value) != 0) {
      key.option = i;
      memcpy(key.value, value, length + 1);
      changed = true;
    }
    if (selection && strcmp(selection, value) == 0) chosen = count;
    ++count;
  }
  return changed || count != previous;
}

bool is_running(const char *state) {
  if (state == nullptr) return false;
  for (const char *s : {"on", "home", "playing", "paused", "idle"})
    if (strcmp(state, s) == 0) return true;
  return false;
}

View choose_view(bool has_power, bool power_on, const bool running[WITH_OPTIONS],
                 const bool has_status[WITH_OPTIONS]) {
  if (has_power) return power_on ? View::WORK : View::REST;
  for (int i = 0; i < WITH_OPTIONS; ++i)
    if (has_status[i] && running[i]) return View::WORK;
  return View::REST;
}

static void add(Layout &l, Key k, int x, int y, int w, int h) {
  if (l.count < int(sizeof(l.slots) / sizeof(l.slots[0]))) l.slots[l.count++] = Slot{k, Rect{x, y, w, h}};
}

// n keys side by side over w with gap between them, the widths within a pixel of each other; the row ends at w.
static void row(Layout &l, const Key *keys, int n, int y, int w, int h, int gap) {
  for (int i = 0; i < n; ++i) {
    const int x = i * (w + gap) / n, next = (i + 1) * (w + gap) / n;
    add(l, keys[i], x, y, next - gap - x, h);
  }
}

// Row heights in the parts given, gap between the rows; the last row takes the rest.
static void heights(int h, int gap, const int *parts, int n, int *out) {
  int sum = 0, used = 0;
  for (int i = 0; i < n; ++i) sum += parts[i];
  const int avail = h - (n - 1) * gap;
  for (int i = 0; i < n; ++i) {
    out[i] = i == n - 1 ? avail - used : avail * parts[i] / sum;
    used += out[i];
  }
}

static Key source(int k) { return Key(int(Key::SOURCE0) + k); }

// A tile one row high (2x1): the sources in a row, nothing else fits there.
static Layout one_row(int w, int h, int n, int gap) {
  Layout l;
  Key keys[MAX_SOURCES];
  for (int k = 0; k < n; ++k) keys[k] = source(k);
  row(l, keys, n, 0, w, h, gap);
  return l;
}

Layout layout_wide(int w, int h, int gap) {
  Layout l;
  const Key sources[] = {Key::SOURCE0, source(1), source(2), source(3)};
  const Key controls[] = {Key::PICTURE, Key::POWER, Key::AUTO, Key::DEVICE};
  const int height = (h - 2 * gap) * 66 / 207;
  row(l, sources, 2, 0, w, height, gap);
  row(l, sources + 2, 2, height + gap, w, height, gap);
  const int y = 2 * (height + gap);
  row(l, controls, 4, y, w, h - y, gap);
  return l;
}

Layout layout_rest(int w, int h, const Have &have, int gap) {
  Layout l;
  if (have.sources <= 0) return l;   // nothing shows, so nothing takes a tap
  const int n = have.sources < MAX_SOURCES ? have.sources : MAX_SOURCES;
  if (have.rows == 1 || (n <= 2 && !have.device)) return one_row(w, h, n, gap);
  const Key device[1] = {Key::DEVICE};
  Key keys[MAX_SOURCES];
  for (int k = 0; k < n; ++k) keys[k] = source(k);
  // A short tile or just one row of sources: put the device directly below them.
  if (have.device && (!have.tall() || n <= 2)) {
    const int parts[2] = {2, 1};
    int two[2];
    heights(h, gap, parts, 2, two);
    row(l, keys, n, 0, w, two[0], gap);
    row(l, device, 1, two[0] + gap, w, two[1], gap);
    return l;
  }
  // Two rows of sources: two in a row up to four, three with five or six; the second row's keys share the width.
  // A tall tile has a third row for the device; without a device the sources take the height.
  const bool third = have.tall() && have.device;
  const int cols = n <= 4 ? 2 : 3, first = n < cols ? n : cols;
  int rh[3];
  if (third) {
    const int parts[3] = {2, 2, 1};
    heights(h, gap, parts, 3, rh);
  } else {
    const int parts[2] = {1, 1};
    heights(h, gap, parts, 2, rh);
  }
  row(l, keys, first, 0, w, rh[0], gap);
  if (n > first) row(l, keys + first, n - first, rh[0] + gap, w, rh[1], gap);
  if (third) row(l, device, 1, rh[0] + rh[1] + 2 * gap, w, rh[2], gap);
  return l;
}

Layout layout_work(int w, int h, const Have &have, int gap) {
  Layout l;
  if (have.sources <= 0) return l;   // nothing shows, so nothing takes a tap
  const int n = have.sources < MAX_SOURCES ? have.sources : MAX_SOURCES;
  if (have.rows == 1) return one_row(w, h, n, gap);
  Key mid[4];
  int m = 0;
  if (have.picture) mid[m++] = Key::PICTURE;
  if (have.power) mid[m++] = Key::POWER;
  if (have.autokey) mid[m++] = Key::AUTO;
  if (have.device) mid[m++] = Key::DEVICE;
  if (m == 0) return one_row(w, h, n, gap);   // no key for a second row: the sources take the height
  const int parts[2] = {4, 3};
  int rh[2];
  heights(h, gap, parts, 2, rh);
  Key keys[MAX_SOURCES];
  for (int k = 0; k < n; ++k) keys[k] = source(k);
  row(l, keys, n, 0, w, rh[0], gap);
  row(l, mid, m, rh[0] + gap, w, rh[1], gap);
  return l;
}

Key hit(const Layout &l, int x, int y) {
  for (int i = 0; i < l.count; ++i) {
    const Rect &r = l.slots[i].r;
    if (x >= r.x && x < r.x + r.w && y >= r.y && y < r.y + r.h) return l.slots[i].key;
  }
  return Key::NONE;
}

bool needs_relayout(const Have &was, View was_view, const Have &now, View now_view) {
  return was_view != now_view || !(was == now);
}

bool source_lit(View view, int i, int pending, int active) {
  return view == View::REST ? i == pending : i == active;
}

bool source_framed(View view, int i, int pending, int active) {
  return view == View::REST && pending < 0 && i >= 0 && i == active;
}

const char *switch_service(const char *entity, bool on) {
  const bool boolean = entity != nullptr && strncmp(entity, "input_boolean.", 14) == 0;
  if (boolean) return on ? "input_boolean.turn_on" : "input_boolean.turn_off";
  return on ? "switch.turn_on" : "switch.turn_off";
}

void Starting::begin(uint32_t now_ms) {
  timeout.shown = false;
  since_ms = now_ms;
  on = true;
}

bool Starting::active(uint32_t now_ms, bool device_on) {
  if (device_on) {
    timeout.shown = false;
    on = false;
  } else if (on && now_ms - since_ms >= STARTING_MS) {
    timeout.begin(now_ms);
    on = false;
  }
  return on;
}

bool Starting::lit(uint32_t now_ms) const { return (now_ms - since_ms) / 1000 % 2 == 0; }

}  // namespace esphome::desk_panel
