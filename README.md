# Desk panel

One desk tile with two layouts. In the original layout, with the monitor off it shows large keys that start a source. With the monitor on it
shows the sources in a row with a dot for each device that runs, the monitor's keys, an **Auto** key for the chosen
source and a device key. The key can follow the source to control a PC and a Mac.

- **A source key** runs your script with the option in the field `source` (and in `quelle`, so a script may call its
  field either). Without a script it chooses the option of the select directly.
- **The device key** turns the device on and says "Starting …" with a blinking dot until the device is there (at most two minutes). A dot on the key says the device is on.
  When the device is on, a confirmation identifies the target and offers Cancel and either Shut down or Sleep.
- **The original view follows the monitor switch.** Off is the large start keys, on is the row. Without a monitor switch,
  the view shows the row while any source with a state runs.

## Wide keys on a four-source desk

On a roomy tile with four sources, enable **Status rows** and **Power menu**. Assign both
computers, Picture and Monitor. Wide keys is on by default for this setup. The two rows of
sources display the computer states. A check identifies the selected input while the monitor
is on. Smaller tiles and other source counts keep the original layout.

Picture, Monitor, Auto and Power keep their places. Monitor sends only a request to the
configured monitor switch. Use a switch that wakes just the display if you want to leave the
computers asleep. Picture is disabled when the monitor is off or its state is unknown.
The source keys still run the configured script, including any wake actions it defines.

Hold the top bar and open **Settings → Plugins → Desk panel → Wide keys** to switch back.
This setting is stored per display. No rebuild or tile edits are needed. You can also change it
in the editor under the plugin's settings for this display.

For sources named exactly `PS5` and `Switch 2`, the optional HDMI setting accepts two digits,
in that order. For example, `42` labels PS5 as HDMI 4 and Switch 2 as HDMI 2. This only changes
the labels. Leave the field blank for device states.

## Power menu (optional)

On a tile at least two rows high, assign **Device** (PC) and **Sleep switch** (Mac) to
different switches. Enable **Power menu**. Enable **Status rows** for the separate control
captions. The menu replaces only the desk tile. Other tiles remain on the page.

Tap **Power** from any input, including a console. Each row targets its own switch.
Start or wake takes one tap. Shutdown and sleep ask for confirmation, which expires
after 30 seconds. Back returns to the desk. A missing switch state disables that row.
The displayed input is the select's reported value. Menu actions never write to the
select or call the source script. Automations in Home Assistant can still react to switch changes.

**Rollback:** turn **Power menu** off and save. This preserves the other options, including
the device key that follows the source. For the original single-switch behavior see below.
The option defaults to off. A one-row tile retains its source-only layout.

### Optional Mac shutdown

Assign a dedicated Home Assistant script under **Mac shutdown (optional)**. Leave this field
empty for sleep only. The normal Mac action still opens the sleep prompt. Choose **Shut down
instead …**, then explicitly confirm shutdown. The menu calls only the assigned script with
the variable `desk_action: shutdown`. It never uses the sleep switch for shutdown.
The script must be idle and the Mac switch must report on. Keep the script separate from
the source script. The shortcut or script may also be callable outside Tessera. Protect those
paths separately. Wake from full shutdown is not guaranteed. The state shown is supplied by
Home Assistant, which may not distinguish shutdown from sleep.

### Optional Mac cold start

Assign **Mac cold start (optional)** to a separate Home Assistant script and configure **Operating state**.
In the Power menu, the off switch with `Aus` or `Off` offers **Power on** and sends the script
`desk_action: power_on`. With `Ruhezustand`, `Sleep` or `Asleep` the same switch uses normal wake.
For an on switch the accepted states are `Aktiv`, `Display aus`, `Active` and `Display off`.
Unknown and inconsistent states block the row. The menu never toggles a mains relay directly.
The script must check that the outlet is already off, wait the required disconnected time and
only restore power. Keep the sleep switch separate from the outlet. Clear this field to revert.
Sleep remains the default. Shutdown and cold start require independently configured scripts.

## Status rows

Enable **Status rows** for separate state labels under Picture, Monitor, Auto and the device.
In wide standby, Auto names the selected source. While a source script is waiting for the select, Auto is disabled.
Unavailable controls ignore taps even with compact labels. Picture also requires a configured monitor to be on.
Missing Auto mappings stay in place as a disabled dash. Short keys retain compact labels.
For a 2×3 page use a 2×2 panel above an independent NAS tile and a switch tile named Speaker.
These tiles remain usable when the monitor is off. No speaker or NAS actions are added to this plugin.

To revert, turn **Status rows** off. Clear **Sleep switch** and the optional sleep state to restore
the original fixed device key. The source select and its scripts stay unchanged.

## Set up

1. In Tessera, open **Plugins**, choose **Add with a link** and paste `https://github.com/Orishas/tessera-desk-panel`.
2. Add the plugin to a screen. The screen builds once.
3. In **Layout**, place the **Desk panel** tile from the library's Plugins group and make it 2x2 (everything), 2x3
   on a grid that offers it, or the whole page; 2x1 shows the sources alone. The editor starts it at 1x1: drag its right edge, then
   its bottom edge.
4. In the inspector, choose the select whose options are the sources (such as `input_select.buro_monitor_quelle`).
5. Choose what you have, all optional:

   | Option | What |
   |---|---|
   | **Script** | Runs with the option as `source` and as `quelle`: call the script's field either. |
   | **State of the 1st to 6th source** | A device that is on while that source runs (`binary_sensor`, `media_player`, `switch` or `device_tracker`). Its key gets a dot. A media player in `standby` counts as off. |
   | **Auto of the 1st to 6th source** | A switch or input boolean that says whether that source turns the monitor on by itself. The Auto key switches the chosen source's. A source key shows a small Auto mark while it is on. |
   | **Picture switch**, **Monitor switch** | The monitor's keys. The monitor switch also chooses the view. |
   | **Device** | A switch for a device such as a PC. Its key carries the switch's name. |

What the script, the switches and the Auto toggles look like in Home Assistant, with a whole example for an LG OLED
as the monitor: [docs/HOME_ASSISTANT.md](docs/HOME_ASSISTANT.md).

The order of the sources is the order of the select's options. The 1st state and the 1st Auto belong to its first
option. The panel reads the first six options. It skips empty names and names longer than 64 bytes without
changing which state and Auto switch belong to the remaining options.

Logos, guessed from the option's name: `windows` (PC), `apple` (Mac), `playstation` (PS), `nintendo-switch` (Switch),
`xbox`, `linux`. A key without a logo shows its word.

## Two computers on one key

Keep **Device** set to the PC switch. In **Second computer**, choose the Mac switch under **Sleep switch**.
**Shutdown source** and **Sleep source** must match the select exactly, including case (defaults `PC` and `Mac`).
Optionally select a text sensor under **Operating state**. When the second computer is selected, the key shows
its name and the sensor state (for example Active, Display off or Asleep). A missing reading shows Unknown.
The sensor only changes the label. Commands and the power dot still follow the switch.

Use short, distinct switch names. For consistent dots, choose the same switches in the source status fields.

| Selection | Computer off | Computer on |
|---|---|---|
| PC | Start PC | Confirm shutdown of PC |
| Mac | Wake Mac | Confirm sleep of Mac |

The key sends explicit on and off commands. The Home Assistant switches implement those commands.
Choosing a source still runs your source script, which may wake a computer and switch the monitor input.
The computer key operates only its switch. It does not choose HDMI. A single-row tile only shows sources.

A source without a matching computer cannot operate either switch. The same applies during a pending
script selection or when both mappings collide. Unknown or unavailable switches ignore taps.
Each computer has its own startup timer. The confirmation stays bound to the computer that opened it.
Opening Power ignores device taps for 400 ms and repeated taps near the opening point for 3.5 seconds.
Both confirmation views ignore acceptance for 400 ms and expire after 30 seconds. A running Mac power
script blocks the Mac row even without a cold-start script. A simple sleep switch still works without a
status sensor. With a sensor, an explicit off state needs a cold-start script in Power.
A missing source selection (15 seconds), device start (120 seconds) or Power off response (12 seconds)
shows “No response” for eight seconds. Check the actual state before retrying.
See [setup and rollback](docs/COMPUTERS.md).

## Good to know

- The screen must be allowed to perform Home Assistant actions (Tessera turns it on when it adds the screen).
- Up to six sources, with the monitor on or off. Each can have a state and an Auto switch.
- A key lights by itself under a finger; the tile around it does not.
- A switch shows its new state the moment it is tapped, as Tessera's own tiles do. When Home Assistant refuses, the
  key goes back at once; without any answer it goes back after a few seconds, each key by itself. The
  card that asks before shutting down stays open when the screen could not send the action.
- On a screen turned in its settings (Rotation 90°, 180° or 270°) that turns its picture in software, such as the
  Guition 4", a tap on this tile is lost with firmware 0.60.0: the pressed card takes two slow frames, and the firmware
  counts the tap as a hold, which a plugin's tile does not get. It works with Rotation at 0°.
- The logos are Material Design Icons (Apache 2.0), the ones Home Assistant uses too; the brands belong to their owners.
  `tools/make_logos.py` makes `components/desk_panel/logos.h` from `tools/svg/`.
