# PC and Mac setup

## Before updating

1. Record the installed plugin and screen firmware versions. Export the layout and keep a copy of the working firmware if available. A plugin archive alone does not restore the flashed screen.
2. Keep the existing source script and its monitor and audio logic. Check that the PC switch starts the PC and requests a graceful shutdown. Check that the Mac switch wakes the Mac and requests sleep. Never use a power outlet for either computer.
3. Build on a test screen first. Firmware must include both confirmation cards before the second switch is configured.

## Configure the tile

| Editor field | Example | Purpose |
|---|---|---|
| Device | `switch.desk_pc` | PC start and graceful shutdown |
| Second computer → Shutdown source | `PC` | Exact option of the source select |
| Second computer → Sleep source | `Mac` | Exact option of the source select |
| Second computer → Sleep switch | `switch.desk_mac` | Mac wake and sleep |

The switches are examples. Select your existing entities. Assign both status dots in the order of the select.
A Mac switch based on display status may report off when the computer is still working with its display asleep.
Network wake needs a sleeping machine that accepts wake packets. Test with the computer asleep.

## Acceptance checks

- With the second switch empty, verify the existing device key on each source.
- Configure both switches. With PC selected, tap the active PC, read the prompt and cancel. Check the same for Mac.
- Check the target after a source change. A console or an ambiguous mapping must never send a computer command.
- Start each sleeping or powered-down device. Verify that only its own indicator pulses and stops when the state arrives.
- Disconnect a test switch. Its unknown state must not be interpreted as permission to start.
- With work saved, confirm sleep on the Mac and wake it. Test PC shutdown separately when safe.
- Check both themes on the target hardware, including a rotated screen if used.

## Rollback

Clear **Sleep switch** and save the layout to recover the single device key. The unknown-state guard remains.
For an exact rollback, clear the new options first, restore the previous plugin source and rebuild and flash
the screen with its original Tessera version and layout. The baseline for this change is
[v0.6.1](https://github.com/Orishas/tessera-desk-panel/tree/v0.6.1).
Use a matching saved firmware image if a rebuild is unavailable. Home Assistant switches and scripts stay unchanged.
