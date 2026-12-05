# Lenticular

> **AI-assisted project.** This codebase was created with [Claude](https://claude.com/claude-code)
> (Anthropic), directed and reviewed by a human author. The optics are measured
> rather than asserted, by an offline harness that drives the plugin's own class in a
> headless GL context with **two** input textures at two different resolutions and
> reads each claim back out of the picture. In Resolume on macOS it's only been driven
> through Arena's REST API: v0.2.1 loads in Arena 7.29 and its controls are listed and
> take the values written, but nobody has watched it on screen. On Windows, Resolume
> Arena 7.27.1 loaded v0.1.0 and drove its tilt from the layer's fader and from a
> transition; v0.2.1 on Windows: Arena 7.27.1 on win-lab (Mesa llvmpipe) lists SW Lenticular among the layer blend modes with its 15 controls, Opacity hidden, and Squeeze, Ridge Shine and Distance take the values set. The **OpenFX transition** build plays in
> **DaVinci Resolve Studio 21.1** on macOS, on the Edit page with the clips the right
> way round, but it's **never been loaded into Vegas**, nor by any host on Windows or
> Linux. The numbers are under [Status](#status). Check it in your own rig before
> trusting it in a show.

A printed lenticular sheet that shows one layer or the other, as an FFGL
**mixer** for [Resolume](https://resolume.com) Arena and Avenue: the layer's
opacity fader tilts the card. Think of the winking picture from the cereal box,
scaled up for a video wall. It's the fleet's fourth FFGL *mixer*, after genlock, wipe
and relay, and the same card also builds as an
[OpenFX **transition**](#openfx--resolve-and-vegas-as-a-transition) for DaVinci
Resolve and Vegas Pro, tilted by the transition itself.

The [project page](https://stoatworks-labs.com/software/lenticular/) has the downloads, the [user guide](https://stoatworks-labs.com/software/lenticular/guide/) and the video.

![A lenticular card mid-flip, with a slight pitch mismatch](docs/hero.png)

<sub>The repo's two test cards through the plugin at Opacity 0.47 with the print
detuned from 60 to 62.7 periods a width, rendered by `lntest` (the offline
harness) rather than captured from Resolume. Each 21-pixel lens shows one sample of
whichever picture its focus lands on, so the picture is stepped; the ridges
catch the light as thin stripes; and because the print's pitch misses the
lens's, the flip happens in bands 466 px (about a third of the picture) apart, soft
where the focus straddles both strips.</sub>

**[Try it in your browser](https://lenticular-demo.stoatworks-labs.com)**: the
plugin's own shader in WebGL2 with its parameter conversions ported to
JavaScript, flipping between two generated clips. It's a port rather than the
plugin, and the page lists everything it doesn't reproduce, starting with the fact
that in Resolume the card is tilted by the layer's opacity fader, not a slider.

[![Lenticular — a printed lenticular card that shows one layer or the other, for Resolume](docs/video-thumb.png)](https://www.youtube.com/watch?v=I9bclzMmib4)

*[Watch it](https://www.youtube.com/watch?v=I9bclzMmib4) (51 seconds):
the fader tilting the card while the flip travels across it for a near viewer,
the whole card flipping at once with the viewer at infinity, the ghost of a wide
focus spot, moiré bands from a print pitch of 64 under 60 lenses, the card turned
past the edge of its viewing zone so it flips back, and 16 coarse lenses with the
light swinging across the ridges. It's all the plugin's own output. An FFGL plugin
doesn't have a window to film, so the footage comes from this repo's offline
harness (`lntest --pipe`, driven by a cue sheet) rather than a screen recording,
and the two pictures are Resolume's bundled demo media.*

<!-- downloads:start -->

## Download

**[v0.2.1](https://github.com/stoatworks-labs/lenticular/releases/tag/v0.2.1)** — prebuilt for macOS, Windows and Linux. Pick your platform:

<details>
<summary><b>macOS</b> — Universal (Apple Silicon + Intel)</summary>

| Build | Download | Size |
| --- | --- | --- |
| Universal (Apple Silicon + Intel) · .dmg disk image | [`lenticular-0.2.1-macos-universal.dmg`](https://github.com/stoatworks-labs/lenticular/releases/download/v0.2.1/lenticular-0.2.1-macos-universal.dmg) | 214 KB |
| Universal (Apple Silicon + Intel) · .zip archive | [`lenticular-macos-universal.zip`](https://github.com/stoatworks-labs/lenticular/releases/latest/download/lenticular-macos-universal.zip) | 168 KB |
| Universal (Apple Silicon + Intel) · .zip archive (OpenFX — Resolve, Vegas, Nuke) | [`lenticular-ofx-macos-universal.zip`](https://github.com/stoatworks-labs/lenticular/releases/latest/download/lenticular-ofx-macos-universal.zip) | 232 KB |

</details>

<details>
<summary><b>Windows</b> — x64</summary>

| Build | Download | Size |
| --- | --- | --- |
| x64 · .exe installer | [`lenticular-0.2.1-windows-x86_64-setup.exe`](https://github.com/stoatworks-labs/lenticular/releases/download/v0.2.1/lenticular-0.2.1-windows-x86_64-setup.exe) | 244 KB |
| x64 · .zip archive | [`lenticular-windows-x86_64.zip`](https://github.com/stoatworks-labs/lenticular/releases/latest/download/lenticular-windows-x86_64.zip) | 109 KB |
| x64 · .zip archive (OpenFX — Resolve, Vegas, Nuke) | [`lenticular-ofx-windows-x86_64.zip`](https://github.com/stoatworks-labs/lenticular/releases/latest/download/lenticular-ofx-windows-x86_64.zip) | 67 KB |

</details>

<details>
<summary><b>Linux</b> — x64</summary>

| Build | Download | Size |
| --- | --- | --- |
| x64 · .zip archive (OpenFX — Resolve, Vegas, Nuke) | [`lenticular-ofx-linux-x86_64.zip`](https://github.com/stoatworks-labs/lenticular/releases/latest/download/lenticular-ofx-linux-x86_64.zip) | 705 KB |

</details>

All builds, checksums and release notes: [github.com/stoatworks-labs/lenticular/releases](https://github.com/stoatworks-labs/lenticular/releases).

macOS builds are signed and notarised and open normally. The Windows builds are unsigned, so SmartScreen warns once.

<!-- downloads:end -->

## A lenticular card is two pictures and a sheet of lenses

A lenticular print is two pictures cut into thin strips and interleaved, A, B,
A, B, with a sheet of tiny cylindrical lenses on top, one lens per strip pair.
Each lens focuses the eye onto one point of the print under it, and which strip
that point is on depends on the angle the card is seen at. Tilt it and it flips.
Model the lens and the print, and everything a real card does falls out:

- **The flip.** A lens of focal length F focuses the rays arriving at angle t
  onto the print at F tan t from its axis. Square on that is the edge between
  the strips; tilt one way and it's on A, the other and it's on B; tilt past
  atan( 1 / 2F ) and the next lens's strips come round and the card flips back.
- **The ghost.** A real lens doesn't focus to a point. The eye sees the mean of
  the print across the focus spot, so near the flip it sees both pictures at
  once, and strip bleed on the print softens it further.
- **Moiré.** If the print's interleave pitch doesn't exactly match the lens
  pitch, each lens lands at a slightly different phase of the print, so different
  parts of the card flip at different angles and **bands** of A and B, of period
  1 / | 1/p_L − 1/p_P |, sweep across the picture as it tilts. That's just what
  a misregistered card looks like.
- **The sweep.** A viewer at a finite distance sees each column at its own
  angle, so the card doesn't flip all at once: the edge travels across it, at
  x = D sin T from the centre.
- **The ridged look.** Each lens shows one sample of the picture, so the picture
  is stepped at the lens pitch, and the ridges catch the light.

The interleave can squeeze each picture into its strips, as a real one does
(each strip holds its picture's band of one lens width, compressed), or not
(each strip is a window on the picture where it is). That's `Squeeze`.

**It's a mixer, not an effect.** It needs a layer below it: that layer is A,
printed in each lens's first strip, and the clip on this layer is B, in the
second. The layer's opacity tilts the card from A (0) to B (1).

## The controls

In Resolume the panel reads View, then Print, then Lens, then the About block.

**View** — Opacity (the tilt), Angle Range (how far Opacity 0 and 1 tilt the
card, up to 45°), Ridge Shine (the ridges' highlight and shading, and a slight
residual magnification in each lens) and Light Angle. **Opacity is the tilt**,
and it's named Opacity on purpose: Resolume binds a mixer parameter of that
name to the **layer's opacity fader**, and a layer transition ramps it
(measured on relay and on this plugin), so the layer's own fader, or a
transition, tilts the card. It's also the **first** parameter on purpose.
Resolume Arena doesn't show a mixer's first parameter (measured on genlock, wipe,
relay and this plugin), and it drives the control *named* Opacity wherever that
sits, so Opacity is the one control that loses nothing by being hidden. In Arena
the View group starts at Angle Range.

The ridge highlight is white laid over everything, transparent parts of the
picture included, because the plastic catches the light whatever is printed
under it. So at the default Ridge Shine of 0.3 a keyed layer's transparent areas
carry faint white streaks, up to 30% opaque. Ridge Shine 0 removes them.

**Print** — Squeeze (on: the strips hold each picture squeezed, as a real
interleave does; off: each strip is a window on the picture where it is),
Interleave Pitch (the print's periods of one A and one B strip across the
picture width, 4 to 480) and Bleed (the ramp between two strips, as a fraction
of a strip). Up to v0.2.0 Squeeze was the first parameter, so Arena hid it and
it was always on; from v0.2.1 it can be switched off in Resolume.

**Lens** — Lens Pitch (lenses across the picture width, on the same scale as the
print's: the same slider position is the same pitch, which is what matched
means), Focal Length (0.5 to 6 lens pitches; the viewing zone is
atan( 1 / 2F ) either side of square on), Focus Spot (the lens's aberration, up
to half a lens) and Distance (the viewer, from half a picture width away to
infinity at the top of the slider, where the whole card flips at once).

## OpenFX — Resolve and Vegas, as a transition

The same card also builds as an **OpenFX transition**. In a host with an OpenFX
Transition context (DaVinci Resolve and Vegas Pro) it's listed among the
transitions as **Stoatworks → Lenticular**, and the transition's own progress
tilts the card. The mixer's two layers and its fader map one to one:

| | FFGL mixer (Resolume) | OpenFX transition |
| --- | --- | --- |
| **A**, printed in each lens's first strip | the layer below | **SourceFrom**, the outgoing clip |
| **B**, in the second strip | this layer | **SourceTo**, the incoming clip |
| **The tilt** | Opacity, the layer's fader | the host's **Transition**, 0 → 1 |

The OpenFX build ships from **v0.2.0**, as its own zip per platform:
`lenticular-ofx-macos-universal.zip`, `lenticular-ofx-windows-x86_64.zip` and
`lenticular-ofx-linux-x86_64.zip`. Copy `Lenticular.ofx.bundle` from the one
for your platform into the standard OpenFX folder, then restart the host:

```
macOS    /Library/OFX/Plugins/
Windows  C:\Program Files\Common Files\OFX\Plugins\
Linux    /usr/OFX/Plugins/
```

**It's the same card.** Every other control is the FFGL build's (the same
names, 0..1 ranges, defaults and groups: Print, Lens, View), and so is the
arithmetic: the OpenFX build links the FFGL build's own parameter mappings,
lens setup and uniform computation (`source/Card.h`), and renders each pixel
with a line-for-line C++ transcription of the card shader, bilinear sampling
included, which `lntest --cpu` holds to the GPU per pixel. It renders on the
CPU, on every thread the host offers: about 8 ms a 1080p frame in a test host
that gives it 8 threads of an M4 Max, 40 ms on one thread.

What differs from the FFGL build, and why:

- **No Opacity control.** Its job is the host's Transition parameter:
  −Angle Range at the transition's start, square on halfway through, +Angle
  Range at its end. Angle Range sets how far it turns; the transition's
  length, how fast.
- **A transition, and nothing else.** A one-input filter would have nothing to
  flip to, and a General-context node would be a different product (a
  two-input node with a tilt slider of its own) that would, in Resolve, also
  appear among the clip effects. So a host with no Transition context (Nuke
  among them) doesn't list this build at all.
- **Clean ends: two controls of its own, Ends and End Length** (group Ends,
  after everything the Resolume build has). The lens has no end stops (the
  card at Transition 0 is the outgoing clip *through the lens*, stepped and
  ridged), so a transition that showed the card from its first frame to its
  last would cut to it and away from it, which on a timeline reads as a
  glitch. **Ends = Fade**, the default, starts on exactly SourceFrom and
  finishes on exactly SourceTo: over the first **End Length** of the
  transition (0 to 0.5 of it, 0.15 by default) the card fades in from the
  plain outgoing clip, and over the last it fades out to the plain incoming
  one. It's a smoothstep crossfade, so there's no kink, with the card's own tilt
  running throughout. At exactly 0 and 1 the plugin tells the host it's the
  clip (`isIdentity`) and, if asked to render anyway, copies the clip's
  pixels, so the ends are byte-identical to the clips. Resolve never asks for
  exactly 0 or 1, though: on its Edit page frame n of an N-frame transition is
  rendered at Transition (n + ½) / N, so the transition's first and last frames
  still carry a trace of the card (**5%** of it on a 24-frame transition at the
  default End Length, at most 12 of 255 off the plain clip, and more on a
  shorter transition or End Length), and the plain clips are the frames either
  side. **Ends = Cut** is the card from the first frame to the last: the
  Resolume build's behaviour, and this build's output before the ends existed,
  bit for bit.
- **The groups keep v0.2.0's order**: Print, Lens, View, then Ends. From
  v0.2.1 the Resolume build leads with View, so that Opacity is its first
  parameter (above); the controls themselves are the same. Up to v0.2.0 Squeeze
  was the one control only this build could reach.
- **Inputs of another size are stretched to the output**, each by its own
  bounds, as the mixer stretches each layer.

Nothing else is missing: the FFGL build has no audio, no clock, no buffer and
no presets, so every frame was already a pure function of the two inputs and
the parameters at that frame, which is what a host that renders frames out of
order, alone and on several threads needs.

## Build

You'll need CMake and the Resolume FFGL SDK, which is a submodule.

```bash
git clone --recursive https://github.com/stoatworks-labs/lenticular
cd lenticular
cmake -B build -DCMAKE_BUILD_TYPE=Release
cmake --build build
cmake --install build    # → ~/Documents/Resolume Arena/Extra Effects
```

macOS builds universal (arm64 + x86_64) by default. Add
`-DCMAKE_OSX_ARCHITECTURES=arm64` for a faster development build.

The same build makes the OpenFX transition, `build/Lenticular.ofx.bundle`
(`-DBUILD_OFX=OFF` to skip it). `cmake --install` doesn't install it: copy it
into the OpenFX folder above by hand. With `-DLENTICULAR_BUILD_FFGL=OFF` the
configure needs nothing but a compiler (no FFGL SDK, no GLEW) and builds the
OpenFX plugin alone; that's how the Linux release job builds it.

The install path is **Extra Effects**, although this is a mixer. Resolume has
one FFGL folder, and sources, effects and mixers all load from it: genlock, wipe
and relay were loaded from there by Resolume Arena 7.27.1 and offered as a
layer's Blend Mode and transition.

## Building and testing

The harness renders the plugin's own class headless, with **two** inputs
(`--input-a` is A, the layer below; `--input-b` is B, this layer), which may be
different sizes, with different hardware padding, rendered to a third size.

    ./build/lntest --out /tmp/frame.png     both cards, through the plugin
    ./build/lntest --list                   every parameter, kind and default
    ./build/lntest --names                  name lengths; index 0 is Opacity; the order, by literal id
    ./build/lntest --mixer                  two inputs, two MaxUVs, and the guards
    ./build/lntest --ends                   tilted all the way, A or B at the lens pitch, bitwise
    ./build/lntest --flip                   the whole card flips at the angles the lens predicts
    ./build/lntest --moire                  a pitch mismatch bands at 1/|1/p_L - 1/p_P|, by FFT
    ./build/lntest --distance               a near viewer's flip lands at D sin T
    ./build/lntest --opacity                Opacity tilts the card monotonically from -max to +max
    ./build/lntest --mutation               one character of the shipped GLSL fails --flip
    ./build/lntest --cpu                    the OpenFX build's CPU twin of the shader against the GPU, per pixel
    ./build/lntest --host                   a host that hides index 0 and drives Opacity by name, as Arena does
    ./build/lntest --glstate                a dirtied host's GL state handed back, and the same picture
    ./build/lntest --construct              the process's first constructor: microseconds, no disk
    ./build/lntest --alpha                  keyed over keyed: premultiplied, the ridge as white of its coverage
    ./build/lntest --twin --out /tmp/f.png  render through the CPU twin instead of the GPU
    ./build/lntest --bench                  720p through 4K
    ./build/lntest --pipe --pipe-src F      two raw RGBA streams in, frames out (filming, not a check)
    python3 tools/sweep.py                  no control is silently dead
    tools/verify.sh                         all of it, on a fresh universal build
    OFXPROBE=<probe> tools/verify.sh        and the OpenFX transition rendered through a
                                            probe host that has a Transition context

Every rendered check runs at **two rasters**, 640×360 and 320×180 (`--glstate`
at 320×180 only), on this Mac's GPU **and** on Apple's software renderer, and
every tolerance is derived from
something stated (a float's rounding through a counted number of operations,
one source texel, one lens, a Hann window's leakage from the picture's own other
spectral lines, a ramp's two kinks in a pixel sum) rather than from whatever
number this machine printed first. Each check carries a **negative control**, shipped
in the plugin as a fault switch the harness can throw: A's MaxUV folded into the
vertex shader, the focus at F sin t instead of F tan t, the viewer's distance
ignored, the lens pitch forced to the print's, the tilt reversed. Of the four
host checks added in v0.2.1, `--host`, `--glstate` and `--construct` fail on
v0.2.0's code; `--alpha` passes on both and holds the look to what the docs
say. They carry their own controls: a host that hides nothing, a framebuffer
that held another picture before the draw, and the ridge laid over the
straight way, one line of the shipped shader changed.
[AGENTS.md](AGENTS.md) lists every number and where it comes from.

## Status

**v0.2.1, and still early days.** v0.2.0 added the OpenFX transition. v0.2.1
fixes three things in the Resolume mixer:

- **Squeeze can be switched off in Resolume.** Arena hides a mixer's first
  control, and drives the control *named* Opacity from the layer's fader and
  from transitions, wherever it sits. In v0.2.0 the first control was Squeeze,
  so it was always on and couldn't be reached. Opacity is now first (hidden, as
  Arena hides any mixer's first control), and the panel reads View (Angle Range, Ridge Shine,
  Light Angle), then Print (Squeeze, Interleave Pitch, Bleed), then Lens (Lens
  Pitch, Focal Length, Focus Spot, Distance), then the About block. Arena stores
  values by name, so saved compositions keep theirs. The mixer's own Opacity
  slider, which never did anything in Arena, is no longer shown.
- **It leaves Resolume's drawing state as it found it**, and blending, a
  scissor or face culling that the host left on no longer changes the picture.
- **Loading no longer does disk work in the constructor**, which took about
  0.5 ms on the first instance; the log folder is made when the first line is
  written.

Opaque pictures are byte-identical to v0.2.0's.

**macOS, v0.2.1 in Resolume Arena 7.29**: Resolume has only driven it through
its REST API, with SW Lenticular selected as layer 1's blend mode. It's listed
among the blend modes; 15 controls are listed, starting Angle Range, Ridge
Shine, Light Angle, Squeeze, Interleave Pitch, Bleed, Lens Pitch, Focal Length,
Focus Spot, Distance; Opacity is hidden; and Squeeze switched off, Ridge Shine
and Distance took the values written and read them back. Nobody watched it on
screen, and the tilt from the fader and from a transition wasn't re-measured on
macOS for this release.

Verified by measurement on an Apple M4 Max, macOS 26.4.1, 2026-09-25 unless
dated, at 640×360 **and** 320×180 unless stated, on the GPU and on Apple's
software renderer:

| Check | Result |
| --- | --- |
| Two inputs, two sizes, two MaxUVs | A 200×120 of 256×256, B 96×70 of 128×128, out 320×200 and 320×180, through a sheet of 2-pixel lenses: **0 padding pixels** reached the picture at either end or with both inputs in one frame, every quadrant within **0.000 of 255**, the marker within one source texel (plus half a lens across) |
| The missing-input guards | a null input array, zero inputs, one input, a null A and a null B all return `FF_FAIL` without crashing |
| Tilted all the way | Squeeze on and off, Opacity 0 and 1: the card is A or B sampled at the lens pitch, **0 bytes wrong in all four channels**, on a card of three sub-blocks and four bands a lens with alpha from 64 to 255, every sample at least 1.67 texels inside its sub-block |
| The flip | F 1.2, 1.8 and 3.0: A to B square on and back at ±atan( 1 / 2F ) (±22.62°, ±15.52°, ±9.46°), measured off the ramp a 0.2-lens focus spot makes, worst **6.0e-8 rad** off (tolerance 1e-5, derived bound 9.1e-7); every pixel of the card the same B fraction (bitwise on the GPU, within 6e-8 on the software renderer) |
| Moiré | 64 lenses against 56, 57.5 and 69.25 print periods: band periods **79.998, 98.475 and 121.916 px** against 1/|1/p_L − 1/p_P| = 80.000, 98.462 and 121.905 (**0.0002, 0.0009, 0.0005 cycles a width**; tolerance 0.02, derived leakage bound ≤ 0.003); a tenth of a lens of focus moves the bands 0.5466, 0.5651 and 0.6805 rad against 0.5498, 0.5645 and 0.6799 (tolerance 0.03, derived bound ≤ 0.009) |
| Distance | D 1.5 and 3 widths, five tilts each: the flip lands at W (½ + D sin T) to **0.0009 px** worst (tolerance 0.05, derived bound ≤ 0.0035) |
| Opacity | 21 steps rise strictly, from −6.34019° to +6.34019°, each within **5.5e-8 rad** of (2o − 1) × Angle Range |
| Mutation | one character of the shipped GLSL — the strip edge moved a tenth of a period off the lens axis — fails **3 of 3** `--flip` crossings; the shipped text through the same hook passes and renders the default path's bytes. By hand: the viewer's offset added instead of subtracted fails **17** `--distance` assertions and nothing else |
| Negative controls | every one fails its check: folded MaxUV (4 and 5 assertions), F sin t (2 crossings), distance ignored (2 of 2 tilts), pitch locked (2), tilt reversed (not monotone; sweep the wrong way) |
| No dead controls | all **11** controls change the picture at 480×270, both inputs present; the other five parameters are the About block |
| Parameter order (`--names`, 2026-11-29) | ids 0 to 10 are Opacity, Angle Range, Ridge Shine, Light Angle, Squeeze, Interleave Pitch, Bleed, Lens Pitch, Focal Length, Focus Spot, Distance, pinned by literal id; index 0 is Opacity, standard, default 1. v0.2.0's order fails it (11 misplaced) |
| A host like Arena (`--host`, 2026-11-29) | a host that refuses writes to index 0 and drives the fader by the name Opacity: a look with every control off its default, Squeeze off among them, is held **10 of 10**, the fader tilts the card, Squeeze off changes the picture by up to **201 codes**, and every frame is bitwise the same as through a host that hides nothing. v0.2.0 fails 9 assertions (Squeeze refused, the picture unchanged by it) |
| GL state (`--glstate`, 320×180, 2026-11-29) | a host with its own program, textures on four units, vertex array, buffer, framebuffers, viewport, clear colour, alignments, blend function and depth test, drawn five times: with nothing more, with blending, a scissor over a quarter of the picture or face culling left on, and with all three. InitGL, DeInitGL and every draw hand all of it back, and the picture is **0 codes** off a clean context's every time. v0.2.0 fails 10 (the picture up to **191 codes** off) |
| Load (`--construct`, 2026-11-29) | the process's first constructor, timed in a child process: **7 µs** (budget 1 ms), and no log folder made; the first line logged makes it, through a folder name with a quote in it too. v0.2.0: 602 and 488 µs, and the folder made by the constructor |
| Keyed over keyed (`--alpha`, 2026-11-29) | both inputs premultiplied, four bands of alpha each, read through a float framebuffer at Opacity 0.25, 0.5 and 1 and Ridge Shine 0 and 1: no channel over alpha; both transparent is exactly (0, 0, 0, 0) at Ridge Shine 0 and the highlight's white alone at 1; every alpha between the two inputs' (above only by the highlight); opaque stays opaque. The ridge laid over the straight way (colour into transparency) fails it. Passes on v0.2.0 too |
| Against v0.2.0 (2026-11-29) | seven renders of opaque pictures: **byte-identical** |
| Pipe | 3 frames in, 3 out; Opacity ramps and Squeeze steps between cues; a closed stdout is **exit 1** |
| macOS binary | universal (`x86_64 arm64`), exports `plugMain`, ad-hoc signs |
| Host metadata | `oxbow probe` reads **SW Lenticular / LN01 / mixer / inputs 2..2**, parameter 0 **Opacity** (standard, 1), and a boolean **Squeeze**, on, past index 0 (v0.2.0: parameter 0 Squeeze). It also reports `version: 0.1`: the plugin's FFGL info still declares 0.1, a known oddity |
| Resolume Arena 7.29 (macOS, v0.2.1, 2026-11-29) | loads from Extra Effects; over REST, with SW Lenticular as layer 1's blend mode: listed among the blend modes, **15 controls** listed, starting Angle Range, Ridge Shine, Light Angle, Squeeze, Interleave Pitch, Bleed, Lens Pitch, Focal Length, Focus Spot, Distance; **Opacity hidden**; Squeeze switched off, Ridge Shine and Distance written and read back. Not watched on screen; the fader and transition tilt not re-measured |
| Resolume Arena 7.27.1 (Windows, llvmpipe, v0.1.0) | a CI build loads from Extra Effects, registers as `SW Lenticular` / LN01 / category 2, is offered as a layer **Blend Mode** and as a **transition**, initialises on Mesa; the panel shows **15 of 16** parameters, hiding only **Squeeze** (then index 0, on purpose); the layer's opacity 0.2 / 0.85 / 0.5 / 1.0 reached the plugin as `Opacity` (its own log), a write to the mixer's own Opacity was overridden; a 2 s transition ran its own instance from Opacity **0.007 to 0.944** (and 0.003 to 0.985) — probed over REST, no frame of the picture captured |
| Render cost | **0.021 ms/frame at 720p, 0.035 at 1080p, 0.10 at 4K** (0.6% of a 60 fps frame), worst of three runs on a shared machine |
| OpenFX: the CPU twin against the GPU (`--cpu`, 2026-10-03) | 14 settings — seven fader positions and seven others between them exercising every control (moiré, Squeeze off with a near viewer, the ghost, full shine on 16 lenses, an ideal lens, F 0.5 on 480 lenses, F 6 detuned) — at 640×360 and 320×180 with both inputs at the output's size, and at 640×360 with A 400×250 and B 256×144: float framebuffer against float, worst **0.65 of 255** a channel on the GPU, **3.1 of 255** on the software renderer (full shine: its sin and atan); an RGBA8 framebuffer against the twin rounded differs by at most **1 of 255** (4 on the software renderer); no pixel needed the lens-edge exclusion. Each tolerance is three times a bound derived per setting (the filter's 8-bit weights × the inputs' largest neighbouring step, the ridge's trigonometry at 2^-10, 2^-12 of float). Negative controls: a fader step off (**74 of 255**), GL_NEAREST for GL_LINEAR (**37 of 255**), and --mutation's one-character GLSL edit with the C++ left alone (**211 of 255**) all fail |
| OpenFX bundle | universal (`x86_64 arm64`), exports `OfxGetPlugin`, ad-hoc signs; `ofxprobe` loads it and reads **com.stoatworks.lenticular**, label Lenticular, group Stoatworks, contexts **Transition** only |
| OpenFX in a host (2026-10-03) | a test CPU host built from the bridge's `ofxprobe` with a Transition context (`--context transition`), driving SourceFrom, SourceTo and Transition, against the FFGL plugin's GPU render of the same premultiplied bytes (`lntest --pipe`), 640×360, inputs with alpha 0, 51 and 255. **Ends = Cut**: Transition 0, 0.25, 0.47, 0.5, 0.75 and 1, moiré, Squeeze off with a near viewer, the ghost, full shine on 16 lenses — worst **1 of 255** in every one, no pixel off by more, and every one **byte-identical** to the bundle from before the ends existed; float buffers the same. The host at 0.47 against the GPU at 0.53 differs by **124 of 255**, and the bundle with SourceFrom and SourceTo swapped by **255**. **Ends = Fade** (the default): Transition 0 is **byte-identical to SourceFrom** and 1 to **SourceTo**, rendered and through `isIdentity`, 8-bit and float; mid-ramp (0.03, 0.06, 0.1, 0.9, 0.95, 0.985) the picture is (1 − s) plain + s card within **1 of 255**; at 0.15, 0.5 and 0.85 it is the Cut render's bytes. The host's Transition keyed 0 → 1 over 24 frames and read at frame 12 renders the same hash as a constant 0.5, and frame 12 after frames 0..11 in one instance is byte-identical to frame 12 alone. `tools/verify.sh` runs a version of all this — five Cut settings against the GPU with the control, Fade's ends, two mid-ramp points — when its `OFXPROBE` can host a Transition, and the bundle from before the ends fails it |
| OpenFX ends, host-free (`--fade`) | the card's strength is exactly 1 under Cut at 1001 Transition values; under Fade exactly 0 at 0 and 1, exactly 1 at 1001 values from 0.15 to 0.85, monotone over both ramps, and a step of 1e-3 from the end of a ramp moves it 1.3e-4 (a linear ramp would move 6.7e-3); End Length 0 and 0.5 behave; an input the output's size comes back from the plain path bit for bit, and every 8-bit code survives the float round trip |
| OpenFX CPU cost | **7.1–8.4 ms a 1080p frame** over two 21-frame runs (the first rendered frame 10.3–10.5) in that host, which gives a plugin 8 threads of an M4 Max; under Fade the frames at exactly 0 and 1 are a copy, **0.2 ms**, and the ramp frames cost what the card does; **40 ms** on one thread, timed outside a host |
| OpenFX in DaVinci Resolve Studio 21.1 (macOS, 2026-10-04) | an arm64 build of the port placed between two opaque 1920×1080 test cards on the Edit page with Resolve's scripting API (`AddTransition`, category `ofx`), 24 frames at the defaults, rendered by Resolve to PNG: the frames before and after it are the two clips exactly, SourceFrom first; all 24 transition frames are **byte-identical** to the test host's renders of the v0.2.0 build at Transition (n + ½) / 24, and not to n / 24 (up to 150 of 255 off). So Resolve never renders Transition 0 or 1: under Fade the first and last transition frames carry the card at strength **0.053** (a least-squares fit to Resolve's frames gives 0.0528 and 0.0529), at most **12 of 255** from the plain clip, and the plain clip follows. Opaque inputs at full resolution, so premultiplication and render scale were not exercised; not timed |

Run `tools/verify.sh` before believing any of it. For v0.2.1 it passes with 54
checks (46 for v0.2.0), the oxbow host step and the OpenFX probe step included.

**What isn't done yet.** **In Resolume on macOS, v0.2.1 has only been driven
through Arena's REST API** (above): its controls list and take values, but
nobody has watched its picture there, and the fader and transition tilt weren't
re-measured. The v0.2.1 fixes are proven by the harness, not in Resolume. In
Arena on Windows v0.1.0 was probed over REST and read back from its own log
(the table above); no frame of its picture inside Resolume has been captured on
either platform, so a correct render there isn't shown yet. v0.2.1 on Windows:
Arena 7.27.1 on win-lab (Mesa llvmpipe) lists SW Lenticular among the layer blend modes with its 15 controls, Opacity hidden, and Squeeze, Ridge Shine and Distance take the values set. **A transition that uses it ends with a
pop**: Arena's last transition frame had Opacity 0.944, which is the new clip seen
through the lens, and the next frame is the plain clip. That's a consequence of the
lens having no end stops, inferred from the log rather than seen. The harness has
run on two rasterisers, this Mac's GPU and Apple's software renderer; Mesa llvmpipe
has compiled and run the shaders in Arena, but no check has been read off it. The
ridge highlight, the edge shading and the residual magnification are looks, not a
model of any sheet, and the lens is a thin lens in air, with no refraction into the
plastic. No presets. The browser demo is a port, not the plugin.

**The OpenFX transition has been in one production host: DaVinci Resolve
Studio 21.1 on macOS**, on the Edit page, where it rendered byte for byte what
the test host renders, with the clips the right way round (the table above).
That was one transition at the defaults between opaque cards at full
resolution, placed with Resolve's scripting API. I haven't seen how Resolve hands
it premultiplied alpha, a proxy render scale or clips of another size, and it
hasn't been timed there. Under Fade, Resolve's first and last transition frames
keep a trace of the card (above). It's **never been loaded into Vegas**. CI builds
it on macOS, Windows and Linux and dlopens it on Rocky 8; it's never been loaded on
Windows or Linux by a host.

[AGENTS.md](AGENTS.md) has the full list of what's assumed rather than
measured, the open questions, and the traps.

<!-- attributions:start -->
This project is built on other people's work — see [ATTRIBUTIONS.md](ATTRIBUTIONS.md).
<!-- attributions:end -->

## Licence

MIT — see [LICENSE](LICENSE).
