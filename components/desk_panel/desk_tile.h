#pragma once
#include "esphome/components/smart_display/plugin_api.h"
#include "model.h"
#include "desk_panel.h"

namespace esphome::desk_panel {

// The desk: with the monitor off (REST) large keys that start a source, with it on (WORK) the sources in a row, the
// monitor's keys, Auto and the device under them. The decisions are model.h's. The accent is the chosen source's
// alone; a dot says a device runs, and a switch that is off has a muted icon and says "off".
class DeskTile : public tessera::Tile {
 public:
  DeskTile(const tessera::Plugin *plugin, switch_::Switch *wide, text::Text *ports)
      : plugin_(plugin), wide_switch_(wide), ports_(ports) {}
  void create(const tessera::TileContext &c) override;
  void on_state(JsonObjectConst data) override;
  void on_tick(uint32_t epoch) override;
  void on_theme() override { paint(); }
  void on_tap() override;

 private:
  // A key that is not a source: a block with an icon over a word.
  enum Ctl { C_PICTURE, C_POWER, C_AUTO, C_DEVICE, C_COUNT };

  void build();   // lays out the current view and shows the keys it has
  void paint();   // fills, colours and words, without laying out again
  void paint_dots();   // the dots alone: what runs, and what blinks while it starts
  void refresh(); // build() when the layout must change (needs_relayout), else paint()
  int active() const { return pending_ >= 0 ? pending_ : sources_.chosen; }        // the chosen source: the one just tapped, else the select's option; -1 none
  int auto_index() const;    // the chosen source's Auto switch, -1 none
  Have have() const;
  static Ctl ctl_of(Key k);
  void place_source(int i, const Rect &r);
  void place_ctl(Ctl k, const Rect &r);
  void update_source_start(uint32_t now);
  void tap_source(int i);
  void tap_switch(Ctl control, const tessera::Text &entity, bool on);
  void tap_device();
  void create_menu(lv_obj_t *parent);
  void paint_menu();
  void tap_menu(int x, int y);
  void tick_menu(uint32_t now);
  void show_menu(bool open);
  bool menu_open_ = false, menu_enabled_ = false;
  tessera::Text shutdown_script_, start_script_;
  MacRoute mac_route_ = MacRoute::BLOCK;
  bool shutdown_ready_ = false, shutdown_prompt_ = false;
  lv_obj_t *alternative_{}, *alternative_word_{};
  bool offer_shutdown() const { return confirm_ == 1 && !shutdown_prompt_ && shutdown_ready_; }
  int confirm_ = -1;
  uint32_t asked_at_ = 0, opened_at_ = 0;
  int open_x_ = 0, open_y_ = 0;
  Notice source_error_;
  int failed_source_ = -1;
  Notice switch_error_[C_COUNT];
  PowerLayout menu_layout_{};
  lv_obj_t *back_{}, *arrow_{}, *title_{}, *input_{}, *question_{};
  struct MenuRow {
    lv_obj_t *row{}, *logo{}, *name{}, *dot{}, *state{}, *chip{}, *action{}, *button{}, *word{};
    lv_image_dsc_t image{};
    tessera::List<uint8_t> mask;
    bool sent = false;
    uint32_t sent_at = 0;
  } menu_[2];

  const tessera::Plugin *plugin_;
  switch_::Switch *wide_switch_;
  text::Text *ports_;
  bool wide_ = false, status_known_[WITH_OPTIONS]{};
  char port_pair_[3]{};
  lv_obj_t *subtitle_[4]{};
  bool use_wide() const;
  void paint_wide(int i, bool chosen);
  int width_ = 0, height_ = 0, tile_ = -1;
  int rows_ = 3;
  tessera::Text entity_, script_, picture_, power_;
  tessera::Text status_[WITH_OPTIONS], auto_[WITH_OPTIONS];
  struct Device : DeviceState {
    tessera::Text entity, name, source;
    Starting starting;
    Notice error;
  };
  Device primary_, sleeper_;
  tessera::Text sleep_status_;
  lv_obj_t *detail_[C_COUNT]{};
  bool detail_fits_[C_COUNT]{}, rows_enabled_ = false, has_sleep_state_ = false;
  bool picture_known_ = false, power_known_ = false, auto_known_[WITH_OPTIONS]{};
  Device *current_ = nullptr;
  void select_device();

  Sources sources_;
  int pending_ = -1;
  uint32_t pending_at_ = 0;
  bool built_ = false;
  Have laid_{};            // what the current layout was made for
  View laid_view_ = View::REST;
  bool status_on_[WITH_OPTIONS]{}, auto_on_[WITH_OPTIONS]{};
  bool picture_on_ = false, power_on_ = false;
  View view_ = View::REST;
  Layout layout_;
  bool pulsing_ = false, pulse_lit_ = false;   // "Starting ..." shows, and whether its dot is lit this second
  Starting src_starting_;   // a tapped source whose device was off: its dot blinks until the device is there
  int starting_src_ = -1;

  lv_obj_t *sblock_[MAX_SOURCES]{}, *slogo_[MAX_SOURCES]{}, *sword_[MAX_SOURCES]{}, *sdot_[MAX_SOURCES]{},
      *sauto_[MAX_SOURCES]{};
  tessera::List<uint8_t> mask_[MAX_SOURCES];
  lv_image_dsc_t image_[MAX_SOURCES]{};
  int made_side_[MAX_SOURCES]{};
  const uint8_t *made_logo_[MAX_SOURCES]{};
  bool shown_src_[MAX_SOURCES]{};
  bool mark_fits_[MAX_SOURCES]{};   // the Auto mark has room beside the logo (not on a small key)
  lv_obj_t *cblock_[C_COUNT]{}, *cicon_[C_COUNT]{}, *cword_[C_COUNT]{}, *cdot_{};
  bool shown_ctl_[C_COUNT]{};
  lv_obj_t *note_{};
};

}  // namespace esphome::desk_panel
