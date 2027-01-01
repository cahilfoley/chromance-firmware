# Chromance

Firmware for an LED wall of 40 strips (560 APA102 LEDs) joined at 25 nodes, driven by an ESP32 and controlled from Home
Assistant. Includes a browser simulator that runs the real animation code.

## The layout

Every strip is the same length, and together they outline 16 identical rhombi. The eye reads that as a stack of cubes.
As seen from the front:

```
col  0    1    2    3    4    5    6
row 0     2         1         0
row 1 6        5         4         3
row 2     9         8         7
row 3 13       12        11        10
row 4     16       [15]       14
row 5          18        17
row 6     21        20        19
row 7          23        22
row 8               24
```

- **Node 15 is the exact centre**, and the only node where six strips meet.
- **Cube corners** are the eight nodes with three strips 120° apart: 7, 8, 9, 11, 12, 17, 18 and 20.
- **The wall is wider than it is tall**: 5.2 strips by 4. Rows are half a strip apart, columns √3/2 of a strip.
- **Everything is two or three hops from the centre**, apart from the nodes right next to it and the top outer corners
  (3 and 6), which are four.

Animations never deal with wiring. `Layout` gives every LED a position, distance and bearing from the centre, in strip
lengths and turns. The wiring tables in `layout.cpp` are checked at compile time.

**Check it on your wall:** choose "Layout Test" in Home Assistant. Red should be on your left, blue on your right, with
green in the centre. If red is on the right, set `kMirrored` to `true` in `layout.cpp`.

## Structure

| Path | What it is |
| --- | --- |
| `lib/ChromanceCore` | Layout, animations, playlists and transitions. Plain C++17 with no Arduino code. |
| `src` | The ESP32 side: LED output, WiFi, updates, Home Assistant, button and clock. |
| `simulator` | Web page that runs `ChromanceCore` as WebAssembly. |
| `simulator/draw.html` | The page for drawing on the wall from a phone. |
| `test` | Tests for `ChromanceCore`. They run on your computer. |

The automatic cycle follows the calendar (`season.h`): Christmas animations in December, New Year ones on 31
December and 1 January, Australia Day ones from 24 to 28 January, Halloween ones from 25 to 31 October, and the
everyday ones otherwise. Animations listed in `kCandidates` in `catalog.h` are on trial, and only appear
when chosen.

On New Year's Eve the wall counts down from 23:55 and celebrates until 00:03, whatever else it was showing, and then goes
back to that. It does the same three hours earlier, from 20:55 to 21:03, because it is midnight in Sydney then and the
fireworks are on TV. It does so every year, with the new year's own number. It has to be switched on already. Choosing another
animation calls it off. The countdown is in `animations/new_year_countdown.h` and the show's running order in
`midnight_show.cpp`. To see the night from any moment, use the "Play New Year's Eve from" buttons in the
simulator, add `?eve=-15` to its address (seconds after midnight), or run
`bun run snapshot eve --clock 23:59:49 --every 1`.

There is music to go with it, `simulator/public/midnight.mp3`, which the simulator plays along. It starts with a minute of
silence, and midnight strikes exactly 120 seconds in, so a speaker can be lined up with the clock. It is a mix of
"Vengeance", "Bouncer" and "Ai Contact" by [Of Far Different Nature](https://fardifferent.carrd.co), which are CC0. After changing the show,
adapt `simulator/scripts/make-music.py` and run it with `uv run`.

To show the wall off at any other time, press "Play light show" in Home Assistant. It plays the last ten seconds of the
countdown and the whole show once, just over three minutes, and then the wall goes back to what it was doing, or off.
Pressing it again starts over. Choosing an animation or switching the light off ends it.

The wall ignores the brightness set in Home Assistant, and shines at full, from 18:00 on New Year's Eve until 03:00 and
whenever the light show plays. Home Assistant keeps showing its own value, which counts again afterwards.

For guests there is a "Party mode" switch in Home Assistant. It swaps the cycle for a livelier playlist
(`kPartyPlaylist` in `catalog.h`) that changes every 16 seconds. It switches the wall on if need be, and ends when it or
the light is switched off, or when someone chooses an animation. The wall's button skips to the next one. Most of it
consists of pieces from the midnight show (`animations/show_pattern.h`). Four calmer ones also appear in the everyday
cycle, at half speed or less. The simulator plays the playlist too, or add `?party=on` to its address.

The wall can dance to music (`listener.h`, `beat_tracker.h`). It measures how loud eight octaves are, works out the tempo,
and predicts when the next beat falls, so there is no lag. Party pieces, Cube Disco and Shockwave lock on to the beat.
Equaliser and Sound Ripples show the music itself. Everything else that moves surges on each beat, except the clock, the
countdown, Reading Mode and drawings. Without music all of them run as usual. Try it with the "Dance to music" buttons in
the simulator, which runs the same code. It works best with a clear, steady beat.

The wall itself needs a microphone for this: an INMP441 (digital), or a MAX4466 (analogue). Wire it up as described in
`src/config.h` and set `kMicrophone` there. `/status` then shows the tempo it hears. A "Dance to music" switch then appears in Home Assistant. The sound is analysed on the board and never stored or sent.
This part hasn't been tried with a real microphone yet.

Core 1 draws and core 0 does everything else, so a slow network can't make an animation stutter. They share one 32-bit
atomic value (`src/scene_link.h`), plus a queue of strokes while someone is drawing (`src/draw_link.h`).

On core 0, Home Assistant has a task of its own (`src/home_assistant.cpp`). It passes commands to the controller through
a queue (`src/control_link.h`), so the button and the automatic cycle carry on as usual while the broker is down.

If drawing stops for 10 seconds, or the controller for a minute, the board restarts itself (`src/watchdog.cpp`). To see how
the wall is doing, open `http://chromance-esp32.local/status`. It shows the reason for the last restart, the frame rate,
free memory and WiFi signal.

The wall is redrawn 500 times a second. All four LED chains are sent at once by the ESP32's SPI hardware
(`src/led_output.cpp`), while the next frame is being drawn.

## Drawing from a phone

On the same WiFi as the wall, open `http://chromance-esp32.local`, or the wall's IP address if that name doesn't work. The
wall shows whatever is drawn, from several phones at once, and goes back to what it was doing two minutes after the last
stroke, or when someone taps "Hand back". There is no password: anyone on the WiFi can draw. The public simulator has the
same page for practice.

The page is served by the wall itself (`src/draw_server.cpp`), from `src/draw_page.html.gz`. After changing the page or
`drawing.cpp`, rebuild that file with `bun run wall-page` in `simulator`.

## Commands

Copy `src/secrets.h.template` to `src/secrets.h` first, and fill it in.

```sh
pio run -e esp32dev-usb -t upload   # first flash, over USB
pio run -t upload                   # after that, over WiFi
pio test -e native                  # tests

cd simulator
bun install
bun run dev                         # needs uv or zig, to compile the C++
bun run snapshot rain 1 2.5 4       # draw those moments to a PNG, no browser needed
```

Settings are in `src/config.h`. Home Assistant shows the measured frame rate and the slowest frame.

## Adding an animation

1. Write a class with a `render(stage, frame, dt)` method in `lib/ChromanceCore/src/chromance/animations`.
2. Register it in `catalog.h` and `catalog.cpp`. The steps are at the top of `catalog.h`.
3. Check it with `bun run snapshot <name> --every 0.5`, which draws a sheet of frames in a few seconds. The top of
   `simulator/scripts/snapshot.ts` lists the options.
4. Run the simulator. The new animation has a button there, and becomes an option in Home Assistant when flashed.
