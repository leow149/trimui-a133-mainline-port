# perfkit: measure how games run, without anyone holding the handheld

Starts a game the way the menu does (`runemu.sh`), presses the buttons, measures, and puts everything back.
Runs from the computer over ssh (host `rocknix`, or `PERFKIT_HOST`). Needs Python 3 and `aarch64-linux-gnu-gcc` here,
nothing extra on the handheld.

    ./perfkit selftest                      # freezes a game on purpose: is it noticed?
    ./perfkit run -l before -n 3 sm64 nfs   # label and repeats
    (change something)
    ./perfkit run -l after -n 3 sm64 nfs
    ./perfkit compare before after

`-g performance` runs with another CPU frequency governor. `-p 'SHELL CODE'` runs in the game's namespace before it starts,
e.g. `sed -i ...` on a file in `/storage/.config`: only the test sees the change.

## What is measured

| Value | How |
|---|---|
| fps, speed | At every refresh of the panel (59.2 Hz), `vbmon` asks the display driver which framebuffer is shown. Works for all emulators and changes nothing in them. |
| stutters | Gaps longer than an even spread needs: at 50 fps on 59.2 Hz, one repeated picture now and then is normal, two are a stutter. |
| over 50 ms, longest, 1% low | The gaps one notices. |
| sound dropouts | The output is recorded inside PipeWire. A dropout is a jump to exact silence and back. "server" are the errors PipeWire counts itself. |
| system | Load per core, time per frequency, frequency changes, I2C interrupts, temperatures, throttling, free memory, new kernel errors |

`compare` says BETTER or WORSE only if all runs of one side are beyond all runs of the other, and by a relevant amount.
Use at least 3 repeats for that. With one run per side it only gives hints.

## Safety

- Writes of the game to `/storage/roms` and `/storage/.config` go to RAM and are dropped. Saves are hidden, so every run starts
  at the same point, and nobody's saves change. `/storage/.cache` (shader caches) is the real one: ignore the very first run.
- The speaker is muted. The menu is stopped during a run and started again afterwards, also after an error or a lost connection.
- It refuses to start while a game is running.
- The game gets a virtual copy of the gamepad. Pressing real buttons doesn't disturb it, apart from power and volume.

## Limits

- A game that shows the same picture twice counts as two pictures. SM64 computes 25 per second but the emulator shows 50.
- Sound in a game that is exactly silent between two loud tones looks like a dropout. Compare numbers of the same game only.
- NFS picks a random track, and NSMB in DraStic runs at 39 to 92 % depending on the launch. Use 4 or more repeats there.
- The buttons are pressed at fixed times. After an emulator update, check with `explore` that the game still gets where it should.
- Input lag, colours and rendering errors are not measured. `before.png` and `after.png` of each run show the picture.

## New games

Add an entry to `scenarios.json`: `inputs` is `[second, button, duration]`, `repeat` is `[from second, button, duration, every]`.
Buttons: south east north west l1 r1 select start up down left right, sticks `lx+ lx- ly+ ly- rx+ ...`, several with `&`.
`./perfkit explore NAME 8` takes a screenshot every 8 s, to find the times.
