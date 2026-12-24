# Changelog

## 0.12.1 - 2026-12-23
- Guard repeated Power taps, classic confirmations, busy scripts and inconsistent Mac states.
- Identify the Auto target in standby and wait for source changes. Block unknown controls in both layouts.
- Refresh timed-out starts even after leaving Power and show missing feedback.

## 0.12.0 - 2026-12-22
- Wide four-source keys with persistent monitor controls, independent monitor wake and a reversible on-screen layout setting.

## 0.11.0 - 2026-12-21
- Optional dedicated Mac cold-start script for confirmed off status. Sleep and wake keep using the Mac switch. Block ambiguous states.

## 0.10.0 - 2026-12-21
- Offer an optional Mac shutdown script behind a second confirmation in the Power menu. Sleep remains the standard action.

## 0.9.0 - 2026-12-21
- Optional in-tile Power menu to control two computers independently of the input. Confirm shutdown or sleep without changing the source. Disable the option to restore the former key.

## 0.8.0 - 2026-12-21
- Add optional status rows and keep the Auto position stable across sources. Existing layouts stay classic.

## 0.7.1 - 2026-12-21
- Show an optional Home Assistant operating state on the second computer key. Compact layouts scroll the state alongside the name.

## 0.7.0 - 2026-12-21
- Optionally follow the selected computer with one device key. The second switch wakes or sleeps its computer.
- Separate sleep and shutdown confirmations. Ignore unknown states and block ambiguous source mappings.
- Leave the sleep switch blank to keep the original device key.

## 0.6.1 - 2026-12-12
- Renaming or reordering sources updates their labels and logos even when the number of sources stays the same.
- Skipping an empty or oversized option no longer shifts the following sources' status dots and Auto switches.
- With the monitor off, one or two sources use the available space instead of leaving an empty row.

## 0.6.0 - 2026-12-10
- A key lights by itself under a finger, on the tile and on the card that asks before shutting down. Before, the
  whole tile lit.
- The picture's, the monitor's and the Auto key, and a source chosen without a script, show their new state the way
  Tessera's own tiles do: at once, and back at once when Home Assistant refuses. Without any answer a key goes back
  after a few seconds; it was five.
- Needs Tessera 0.4.113 or later (plugin API 0.31, firmware 0.72.0).

## 0.5.0 - 2026-11-17
- The fifth and sixth source can have a state and an Auto switch too (four new options).
- The tile can be the whole page on every grid, also on a 2x3 grid, where 2x2 was the largest before.
- On a standing screen, a narrow key of six leaves out its Auto mark where the mark would lie on the state's dot.
- The inspector is shorter: the states, the Auto switches and the monitor's keys stand in three sections, folded
  until one of them has a value.
- Needs Tessera 0.4.98 or later (plugin API 0.26).

## 0.4.0 - 2026-11-10
- The fourth source can have a state and an Auto switch too (two new options). A tile has at most twelve options, so
  the fifth and sixth source stay without.
- The script gets the option in the field `source` as well as in `quelle`: call your script's field either.
- A switch that Home Assistant does not answer goes back by itself, also when you tapped another switch meanwhile.
  Before, only the last one tapped went back.
- The card that asks before shutting down stays open when the screen could not send the action, instead of closing
  as if it had.
- A logo is at most 160 pixels a side: on a very large key it no longer takes memory without end.
- The repository checks itself on every push (the model's tests and Tessera's `check.py`).

## 0.3.1 - 2026-11-10
- The tile draws a key again only when its look changes: an update from Home Assistant that changes nothing on the
  tile no longer redraws the source keys.
- Nothing else changes for you: the code was reviewed and tidied.

## 0.3.0 - 2026-11-09
- The accent is the chosen source's alone. The other keys stay grey: the device says on with a dot, as a source
  does, and a switch that is off has a muted icon and says "Picture off" or "Auto off".
- With the monitor off, a frame marks the source it shows when it comes on.
- A tapped source whose device is off blinks its dot until the device is there (at most two minutes).
- The monitor's key has a monitor as its icon, not the device key's power sign.
- The Auto mark is an icon, and shows with the monitor on too.
- A switch that Home Assistant does not answer within five seconds goes back to what it was.
- With the monitor off all six sources show, not the first four.

## 0.2.0 - 2026-11-09
- The two mood keys are gone, with their options and the permission `scene.turn_on`. With the monitor off the
  device's key takes the whole width under the sources.
- "Starting …" ends with the state that says the device is on, keeps its pulse when something else changes, and
  pulses on a screen whose clock is not set.
- With the monitor on and no key for the second row, the sources take the tile's height.
- An option of the select longer than 64 bytes is left out instead of being sent cut short.
- A key too low for its icon over its word (the device's key on a small screen) shows the two side by side instead
  of cutting the word.

## 0.1.2 - 2026-11-09
- On 2x2 everything fits: with the monitor off the sources side by side and the moods and the device under them,
  with it on the moods in a row of their own. On a 2x3 grid Tessera keeps the whole page for its own tiles, so 2x2
  is the largest a plugin's tile gets there.

## 0.1.1 - 2026-11-09
- The tile can be 2x1 too, with the sources in a row. The editor starts a new tile at 1x1 and grows it one way at a
  time, so it now reaches 2x3 by 2x1 and 2x2.

## 0.1.0 - 2026-11-09
- First version.
