// Host tests of model.h and logo.h: sh tests/run.sh
#include <algorithm>
#include <cassert>
#include <cstdio>
#include <cstring>
#include <initializer_list>
#include "model.h"
#include "logo.h"

using namespace esphome::desk_panel;

static const Slot *find(const Layout &l, Key k) {
  for (int i = 0; i < l.count; ++i)
    if (l.slots[i].key == k) return &l.slots[i];
  return nullptr;
}
static int count_sources(const Layout &l) {
  int n = 0;
  for (int i = 0; i < l.count; ++i)
    if (int(l.slots[i].key) >= int(Key::SOURCE0) && int(l.slots[i].key) < int(Key::SOURCE0) + 6) ++n;
  return n;
}
static Have full(int sources, bool tall = true) { return Have{sources, true, true, true, true, tall ? 3 : 2}; }

static void test_running_states() {
  for (const char *s : {"on", "home", "playing", "paused", "idle"}) assert(is_running(s));
  for (const char *s : {"off", "standby", "unavailable", "unknown", ""}) assert(!is_running(s));
  assert(!is_running(nullptr));
}

static void test_view_follows_power() {
  const bool all[WITH_OPTIONS] = {true, true, true, true}, none[WITH_OPTIONS] = {},
             has[WITH_OPTIONS] = {true, true, true, true};
  assert(choose_view(true, false, all, has) == View::REST);
  assert(choose_view(true, true, none, has) == View::WORK);
}

static void test_view_without_power() {
  const bool none[WITH_OPTIONS] = {}, one[WITH_OPTIONS] = {false, true, false, false},
             has[WITH_OPTIONS] = {true, true, true, true};
  const bool only_first[WITH_OPTIONS] = {true, false, false, false};
  // The fourth source has a status too.
  const bool fourth[WITH_OPTIONS] = {false, false, false, true};
  assert(choose_view(false, false, fourth, has) == View::WORK);
  // So does the sixth, the last a tile shows.
  const bool sixth[WITH_OPTIONS] = {false, false, false, false, false, true};
  const bool has_all[WITH_OPTIONS] = {true, true, true, true, true, true};
  assert(choose_view(false, false, sixth, has_all) == View::WORK);
  assert(choose_view(false, false, sixth, has) == View::REST);
  assert(choose_view(false, false, none, has) == View::REST);
  assert(choose_view(false, false, one, has) == View::WORK);
  // A running flag of a source without a status option does not count.
  assert(choose_view(false, false, one, only_first) == View::REST);
}

static void test_layout_rest_tall_four() {
  const Layout l = layout_rest(480, 480, full(4), 8);
  assert(l.count == 5);   // four sources two by two, the device under them over the whole width
  const Slot *s0 = find(l, Key::SOURCE0);
  assert(s0 && s0->r.x == 0 && s0->r.y == 0 && s0->r.w == 236);
  assert(l.slots[l.count - 1].key == Key::DEVICE);
  const Rect d = l.slots[l.count - 1].r;
  assert(d.x == 0 && d.w == 480 && d.y + d.h == 480);
}

static void test_layout_rest_shows_six() {
  // Tall with a device: three by two, the device under them.
  const Layout l = layout_rest(480, 480, full(6), 8);
  assert(count_sources(l) == 6 && find(l, Key::DEVICE));
  const Slot *s0 = find(l, Key::SOURCE0), *s2 = find(l, Key(2)), *s3 = find(l, Key(3)), *s5 = find(l, Key(5));
  assert(s0->r.y == 0 && s2->r.y == 0 && s2->r.x + s2->r.w == 480);
  assert(s3->r.y == s0->r.h + 8 && s3->r.x == 0 && s5->r.x + s5->r.w == 480);
  // Five: the second row's two keys share the width.
  const Layout f = layout_rest(480, 480, full(5), 8);
  assert(count_sources(f) == 5 && find(f, Key(4))->r.x + find(f, Key(4))->r.w == 480);
  // Two rows high with a device: all six side by side.
  const Layout r = layout_rest(480, 310, full(6, false), 8);
  assert(count_sources(r) == 6 && find(r, Key(5))->r.y == 0);
}

static void test_source_framed() {
  assert(source_framed(View::REST, 1, -1, 1));    // REST: the select's choice has a frame
  assert(!source_framed(View::REST, 0, -1, 1));
  assert(!source_framed(View::REST, 2, 2, 2));    // the key just tapped is lit, not framed
  assert(!source_framed(View::WORK, 1, -1, 1));   // WORK marks the chosen one by its fill
  assert(!source_framed(View::REST, 0, -1, -1));
}

static void test_layout_work_no_auto() {
  Have h = full(4);
  h.autokey = false;
  const Layout l = layout_work(480, 480, h, 8);
  const Slot *p = find(l, Key::PICTURE), *w = find(l, Key::POWER), *d = find(l, Key::DEVICE);
  assert(p && w && d && !find(l, Key::AUTO));
  assert(p->r.y == w->r.y && w->r.y == d->r.y);
  assert(p->r.w - w->r.w <= 1 && w->r.w - p->r.w <= 1 && d->r.w - p->r.w <= 1 && p->r.w - d->r.w <= 1);
  assert(count_sources(layout_work(480, 480, full(6), 8)) == 6);
}

static void test_hit_gap_is_none() {
  const Layout l = layout_rest(480, 480, full(4), 8);
  const Slot *s0 = find(l, Key::SOURCE0);
  assert(hit(l, s0->r.x + s0->r.w + 3, s0->r.y + s0->r.h / 2) == Key::NONE);
  for (int i = 0; i < l.count; ++i) {
    const Rect r = l.slots[i].r;
    assert(hit(l, r.x + r.w / 2, r.y + r.h / 2) == l.slots[i].key);
  }
  assert(hit(l, -5, -5) == Key::NONE);
}

static void test_starting_ends_on_device_on() {
  Starting s;
  s.begin(1000);
  assert(s.active(5000, false));
  assert(!s.active(6000, true));
  assert(!s.active(7000, false));
}

static void test_starting_times_out() {
  Starting s;
  s.begin(0);
  assert(s.active(119999, false));
  assert(!s.active(120000, false));
}

static void test_starting_blocks_retap() {
  Starting s;
  assert(!s.active(10, false));   // not begun: a tap may act
  s.begin(10);
  assert(s.active(20, false));    // begun, device still off: the tile ignores a second tap
  assert(s.lit(10) && s.lit(1009) && !s.lit(1010) && s.lit(2010));   // counted from the tap, not the clock
}

static void test_guess_logo() {
  assert(strcmp(guess_logo("PC").c_str(), "windows") == 0);
  assert(strcmp(guess_logo("Mac").c_str(), "apple") == 0);
  assert(strcmp(guess_logo("PS5").c_str(), "playstation") == 0);
  assert(strcmp(guess_logo("Switch 2").c_str(), "nintendo-switch") == 0);
  assert(guess_logo("Radio").empty());
}

static void test_switch_service() {
  assert(strcmp(switch_service("switch.pc", true), "switch.turn_on") == 0);
  assert(strcmp(switch_service("switch.pc", false), "switch.turn_off") == 0);
  assert(strcmp(switch_service("input_boolean.auto", true), "input_boolean.turn_on") == 0);
  assert(strcmp(switch_service("input_boolean.auto", false), "input_boolean.turn_off") == 0);
  assert(strcmp(switch_service("", false), "switch.turn_off") == 0);
}

static void test_layout_without_bottom_fills() {
  const Have bare{4, false, false, false, false, 3};
  const Layout r = layout_rest(480, 480, bare, 8);
  int bottom = 0;
  for (int i = 0; i < r.count; ++i) bottom = r.slots[i].r.y + r.slots[i].r.h > bottom ? r.slots[i].r.y + r.slots[i].r.h : bottom;
  assert(bottom == 480);
  const Layout w = layout_work(480, 480, Have{4, true, true, false, false, 3}, 8);
  bottom = 0;
  for (int i = 0; i < w.count; ++i) bottom = w.slots[i].r.y + w.slots[i].r.h > bottom ? w.slots[i].r.y + w.slots[i].r.h : bottom;
  assert(bottom == 480);
  // WORK without a key for the second row: the sources take the height, no empty band.
  const Layout s = layout_work(480, 480, bare, 8);
  assert(s.count == 4);
  for (int i = 0; i < s.count; ++i) assert(s.slots[i].r.y == 0 && s.slots[i].r.h == 480);
}

static void test_relayout_on_auto_change() {
  const Have mac{4, true, true, true, true, 3}, sw{4, true, true, false, true, 3};
  assert(needs_relayout(mac, View::WORK, sw, View::WORK));
  assert(needs_relayout(sw, View::WORK, mac, View::WORK));
  assert(!needs_relayout(mac, View::WORK, mac, View::WORK));
  assert(needs_relayout(mac, View::WORK, mac, View::REST));
  Have six = mac;
  six.sources = 6;
  assert(needs_relayout(mac, View::WORK, six, View::WORK));
}

static void test_layout_empty_without_sources() {
  const Have none{0, true, true, true, true, 3};
  assert(layout_rest(480, 480, none, 8).count == 0);
  assert(layout_work(480, 480, none, 8).count == 0);
  assert(hit(layout_work(480, 480, none, 8), 240, 400) == Key::NONE);
}

static void test_source_lit_rest_pending() {
  assert(source_lit(View::REST, 2, 2, 1));     // REST: the tapped key answers at once
  assert(!source_lit(View::REST, 1, -1, 1));   // REST: the chosen one is not marked
  assert(source_lit(View::WORK, 1, -1, 1));    // WORK: the chosen one
  assert(!source_lit(View::WORK, 0, -1, -1));  // WORK: unknown choice marks none
}

static void test_layout_one_row_only_sources() {
  Have one{4, true, true, true, true, 2};
  one.rows = 1;
  const Layout r = layout_rest(480, 160, one, 8), w = layout_work(480, 160, one, 8);
  assert(r.count == 4 && w.count == 4);
  for (int i = 0; i < 4; ++i) {
    assert(r.slots[i].r.y == 0 && r.slots[i].r.h == 160);
    assert(w.slots[i].r.y == 0 && w.slots[i].r.h == 160);
  }
  assert(r.slots[3].r.x + r.slots[3].r.w == 480);
}

static void test_layout_two_rows_fits_everything() {
  Have two{4, true, true, true, true, 2};
  two.rows = 2;
  const Layout r = layout_rest(480, 310, two, 8);
  // REST: the four sources side by side on top, the device under them over the whole width.
  const Slot *s0 = find(r, Key::SOURCE0), *s3 = find(r, Key(3));
  const Slot *d = find(r, Key::DEVICE);
  assert(r.count == 5 && s0 && s3 && d);
  assert(s0->r.y == 0 && s3->r.y == 0 && s3->r.x + s3->r.w == 480);
  assert(d->r.y > s0->r.y + s0->r.h && d->r.x == 0 && d->r.w == 480 && d->r.y + d->r.h == 310);
  // REST without a device: two by two over the whole height.
  Have plain = two;
  plain.device = false;
  const Layout g = layout_rest(480, 310, plain, 8);
  assert(g.count == 4 && find(g, Key(3))->r.y + find(g, Key(3))->r.h == 310);
  // WORK: two rows, sources and the four keys.
  const Layout w = layout_work(480, 310, two, 8);
  assert(w.count == 8 && find(w, Key::DEVICE) && find(w, Key::AUTO));
  int bottom = 0;
  for (int i = 0; i < w.count; ++i) bottom = std::max(bottom, w.slots[i].r.y + w.slots[i].r.h);
  assert(bottom == 310);
}

static void test_source_updates() {
  Sources sources;
  const char *options[MAX_SOURCES] = {"Mac", "PC"};
  assert(sources.update(options, "Mac"));
  assert(sources.count == 2 && sources.chosen == 0);
  assert(!sources.update(options, "PC"));  // a selection change only needs paint()
  assert(sources.chosen == 1);
  std::swap(options[0], options[1]);
  assert(sources.update(options, "PC"));
  assert(sources.chosen == 0 && !strcmp(sources.keys[0].value, "PC"));
  options[0] = "Xbox";
  assert(sources.update(options, "PC"));
  assert(sources.chosen == -1 && !strcmp(sources.keys[0].value, "Xbox"));
  options[0] = options[1] = nullptr;
  assert(sources.update(options, nullptr));
  assert(sources.count == 0 && sources.chosen == -1);
}

static void test_source_option_positions() {
  Sources sources;
  const std::string fits(64, 'x'), oversized(65, 'x');
  const char *options[MAX_SOURCES] = {nullptr, "", oversized.c_str(), fits.c_str(), nullptr, "PC"};
  assert(sources.update(options, oversized.c_str()));
  assert(sources.count == 2 && sources.chosen == -1);
  assert(sources.keys[0].option == 3 && fits == sources.keys[0].value);
  assert(sources.keys[1].option == 5);
  // Even identical visible labels need fresh bindings when a hole moves.
  std::swap(options[4], options[5]);
  assert(sources.update(options, "PC"));
  assert(sources.chosen == 1 && sources.keys[1].option == 4);
  assert(!sources.update(options, "PC"));
}

static void test_rest_single_source_row() {
  for (int n : {1, 2}) {
    for (int rows : {2, 3}) {
      Have h{n, false, false, false, false, rows};
      const Layout plain = layout_rest(481, 479, h, 8);
      assert(plain.count == n && hit(plain, 480, 478) == Key(n - 1));
      h.device = true;
      const Layout device = layout_rest(481, 479, h, 8);
      assert(device.count == n + 1 && hit(device, 480, 478) == Key::DEVICE);
      assert(find(device, Key::DEVICE)->r.y == device.slots[0].r.h + 8);
    }
  }
}

static void test_computer_key() {
  const auto route = [](const char *source, bool pending = false) {
    return computer_for(source, pending, true, "PC", "Mac");
  };
  assert(computer_for("Mac", false, false, "", "") == Computer::PRIMARY);
  assert(route("PC") == Computer::PRIMARY);
  assert(route("Mac") == Computer::SLEEP);
  assert(route("Mac", true) == Computer::NONE);
  assert(route("PS5") == Computer::NONE);
  assert(route("MacBook") == Computer::NONE);
  assert(route("") == Computer::NONE);
  assert(computer_for("PC", false, true, "PC", "PC") == Computer::NONE);
  assert(computer_for("Studio", false, true, "Tower", "Studio") == Computer::SLEEP);
  DeviceState device;
  assert(device.action(false) == DeviceAction::IGNORE);
  const auto device_action = [&device](const char *state, bool starting) {
    device.update(state);
    return device.action(starting);
  };
  assert(device_action(nullptr, false) == DeviceAction::IGNORE);
  assert(device_action("on", false) == DeviceAction::CONFIRM);
  assert(device_action("off", false) == DeviceAction::START);
  for (auto state : {"unknown", "unavailable", "", "playing", "off"})
    assert(device_action(state, true) == DeviceAction::IGNORE);
  for (auto state : {"unknown", "unavailable", "", "playing"})
    assert(device_action(state, false) == DeviceAction::IGNORE);
}

static void test_independent_computers() {
  Starting pc, mac;
  DeviceState pc_state, mac_state;
  pc_state.update("off");
  mac_state.update("off");
  pc.begin(100);
  assert(pc_state.action(pc.active(101, pc_state.on)) == DeviceAction::IGNORE);
  assert(mac_state.action(mac.active(101, mac_state.on)) == DeviceAction::START);
  mac.begin(200);
  mac_state.update("on");
  assert(mac_state.action(mac.active(201, mac_state.on)) == DeviceAction::CONFIRM);
  assert(pc.active(201, pc_state.on));
  mac_state.update("unavailable");
  assert(!mac_state.on && !mac_state.known);
  assert(mac_state.action(false) == DeviceAction::IGNORE);
  assert(pc_state.action(pc.active(100 + STARTING_MS, pc_state.on)) == DeviceAction::START);
}

static void test_device_hit_matrix() {
  for (int rows : {1, 2, 3}) {
    for (int n = 1; n <= MAX_SOURCES; ++n) {
      for (int mask = 0; mask < 16; ++mask) {
        const Have h{n, bool(mask & 1), bool(mask & 2), bool(mask & 4), bool(mask & 8), rows};
        for (const Layout &layout : {layout_rest(448, 120 * rows, h, 8), layout_work(448, 120 * rows, h, 8)}) {
          assert(bool(find(layout, Key::DEVICE)) == (h.device && rows > 1));
          for (int i = 0; i < layout.count; ++i) {
            const Slot &slot = layout.slots[i];
            const Rect &r = slot.r;
            assert(r.w > 0 && r.h > 0);
            assert(hit(layout, r.x + r.w / 2, r.y + r.h / 2) == slot.key);
            assert(hit(layout, r.x + r.w - 1, r.y + r.h - 1) == slot.key);
          }
        }
      }
    }
  }
}

static void test_power_menu() {
  assert(mac_route(false, true, false, "Aus", false, false) == MacRoute::BLOCK);
  assert(mac_route(false, true, false, "", false, false) == MacRoute::NORMAL);
  assert(mac_route(false, true, false, "", false, true) == MacRoute::BLOCK);
  assert(mac_route(false, true, true, "Sleep", false, false) == MacRoute::BLOCK);
  for (auto off : {"Aus", "Off"}) {
    assert(mac_route(true, true, false, off, true, false) == MacRoute::RESTORE);
    assert(mac_route(true, true, false, off, false, false) == MacRoute::BLOCK);
    assert(mac_route(true, true, true, off, true, false) == MacRoute::BLOCK);
    assert(mac_route(true, false, false, off, true, false) == MacRoute::BLOCK);
    assert(mac_route(true, true, false, off, true, true) == MacRoute::BLOCK);
  }
  for (auto sleep : {"Ruhezustand", "Sleep", "Asleep"})
    assert(mac_route(true, true, false, sleep, false, false) == MacRoute::NORMAL);
  for (auto state : {"Aktiv", "Display aus", "Active", "Display off"}) {
    assert(mac_route(true, true, true, state, true, false) == MacRoute::NORMAL);
    assert(mac_route(true, true, false, state, true, false) == MacRoute::BLOCK);
  }
  for (auto state : {"Unklar", "", "unknown", "unavailable", "Startet", "Einschlafen"})
    assert(mac_route(true, true, false, state, true, false) == MacRoute::BLOCK);
  assert(shutdown_available("script.mac_shutdown", "script.source", "off"));
  for (auto state : {"", "unknown", "unavailable", "on"})
    assert(!shutdown_available("script.mac_shutdown", "script.source", state));
  for (auto script : {"", "script.", "script.source", "switch.mac"})
    assert(!shutdown_available(script, "script.source", "off"));
  assert(menu_available(true, 2, "switch.pc", "switch.mac"));
  assert(!menu_available(false, 2, "switch.pc", "switch.mac"));
  assert(!menu_available(true, 1, "switch.pc", "switch.mac"));
  assert(!menu_available(true, 2, "switch.pc", ""));
  assert(!menu_available(true, 2, "", "switch.mac"));
  assert(!menu_available(true, 2, "switch.pc", "switch.pc"));

  for (auto size : {Rect{0, 0, 302, 110}, Rect{0, 0, 448, 253}, Rect{0, 0, 448, 377},
                    Rect{0, 0, 450, 770}, Rect{0, 0, 1000, 690}}) {
    const auto menu = power_layout(size.w, size.h, 8);
    for (bool confirm : {false, true}) {
      assert(menu.hit(1, 1, confirm) == 2);
      assert(menu.hit(menu.back.w, 1, confirm) == -1);
      assert(menu.hit(-1, 1, confirm) == -1);
      assert(menu.hit(size.w, size.h, confirm) == -1);
      for (int i = 0; i < 2; ++i) {
        const auto r = confirm ? menu.buttons[i] : menu.devices[i];
        assert(r.w > 0 && r.h > 0 && r.x + r.w <= size.w && r.y + r.h <= size.h);
        assert(menu.hit(r.x, r.y, confirm) == i);
        assert(menu.hit(r.x + r.w - 1, r.y + r.h - 1, confirm) == i);
        assert(menu.hit(r.x + r.w, r.y, confirm) == -1);
        assert(menu.hit(r.x, r.y + r.h, confirm) == -1);
      }
    }
    assert(menu.hit(size.w / 2, size.h - 3, true) == -1);
    assert(menu.hit(size.w / 2, menu.devices[0].y, true) == -1);
  }
  // 480 square panel, PC shutdown with Mac selected; no source is part of menu hit testing.
  const auto m = power_layout(448, 253, 8);
  assert(m.hit(340, 107, false) == 0);
  assert(m.hit(340, 107, true) == -1);
  assert(m.hit(340, 107, true, true) == 3);
  assert(m.hit(340, 206, true, true) == 1);
  assert(m.hit(95, 206, true, true) == 0);
  assert(m.hit(340, 206, false) == 1);
  assert(m.hit(340, 206, true) == 1);
  assert(m.hit(95, 206, true) == 0);
}

int main() {
  const auto wide = layout_wide(422, 222, 7);
  assert(wide.count == 8);
  assert(hit(wide, 320, 32) == Key(int(Key::SOURCE0) + 1));
  assert(hit(wide, 160, 185) == Key::POWER);
  assert(hit(wide, 50, 185) == Key::PICTURE);
  assert(hit(wide, 267, 185) == Key::AUTO);
  assert(hit(wide, 375, 185) == Key::DEVICE);
  assert(hit(wide, 210, 32) == Key::NONE);
  for (int i = 0; i < wide.count; ++i) {
    auto r = wide.slots[i].r;
    for (int x = r.x; x < r.x+r.w; ++x)
      for (int y = r.y; y < r.y+r.h; ++y) assert(hit(wide, x, y) == wide.slots[i].key);
  }
  test_power_menu();
  test_independent_computers();
  test_device_hit_matrix();
  test_computer_key();
  test_source_updates();
  test_source_option_positions();
  test_rest_single_source_row();
  test_running_states();
  test_view_follows_power();
  test_view_without_power();
  test_layout_rest_tall_four();
  test_layout_rest_shows_six();
  test_source_framed();
  test_layout_work_no_auto();
  test_hit_gap_is_none();
  test_starting_ends_on_device_on();
  test_starting_times_out();
  test_starting_blocks_retap();
  test_guess_logo();
  test_switch_service();
  test_layout_without_bottom_fills();
  test_relayout_on_auto_change();
  test_layout_empty_without_sources();
  test_source_lit_rest_pending();
  test_layout_one_row_only_sources();
  test_layout_two_rows_fits_everything();
  puts("all model tests passed");
  return 0;
}
