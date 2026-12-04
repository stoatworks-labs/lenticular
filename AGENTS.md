# lenticular — orientation for another LLM (or a newcomer)

**What it is:** an FFGL 2.1 **mixer** for Resolume Arena/Avenue that shows this
layer or the layer below the way a printed lenticular card does: two pictures cut
into strips and interleaved under a sheet of cylindrical lenses, with the layer's
opacity fader tilting the card. C++17 + GLSL 4.10, CMake, universal macOS
`.bundle` and a Windows x64 `.dll`. MIT. Public at
`github.com/stoatworks-labs/lenticular` (moved from `~/dev/lenticular` to
`~/Projects/resolume/lenticular` on 2026-09-25), released at v0.2.0 (v0.1.0 was
the FFGL mixer alone; v0.2.0 added the OpenFX build). v0.1.0 was loaded in
Resolume Arena 7.27.1 on Windows (see "What Lenticular showed in Arena"), and
v0.2.1 in Arena 7.29 on macOS through REST only. The fleet's fourth mixer,
after genlock, wipe and relay. Tranche five, started 2026-09-25; Allan picked the
idea. Since 2026-10-03 the same card also builds as an **OpenFX Transition**
(`source/ofx/LenticularOFX.cpp`), one of the fleet's first, rendered on the CPU
by a C++ twin of the shader — see "The OpenFX build". Rendered through a test
OFX host with a Transition context, and in DaVinci Resolve Studio 21.1 on macOS
on 2026-10-04 (Edit page, byte-identical to that host; see "In DaVinci
Resolve"); never loaded into Vegas.

**v0.2.1** (2026-11-29) fixes three defects in the FFGL mixer, each proven by a
new `lntest` check that fails on v0.2.0's code: Opacity is now index 0, so
Squeeze, which sat there, can be reached in Arena; `HostGLState` hands the
host's GL state back; and the constructor does no disk work. See "Resolume's
habits, found for v0.2.1" in the traps. On macOS v0.2.1 has been in Arena 7.29
through its REST API only (see "v0.2.1 in Arena 7.29 on macOS"); v0.2.1 on
Windows: Arena 7.27.1 on win-lab (Mesa llvmpipe) lists SW Lenticular among the layer blend modes with its 15 controls, Opacity hidden, and Squeeze, Ridge Shine and Distance take the values set. No Arena presets: the fleet's preset kit cannot build
or check a mixer yet.

`CLAUDE.md` is the command reference. This file is the *why*: the idea, every
number in the harness and where it comes from, the traps this build actually hit,
what is verified and what is assumed, and the decisions taken without asking.

For how an FFGL mixer behaves at the ABI and in Arena — the type being one
argument, the input count a separate declaration, which base class, index 0
hidden from the panel and REST, `Opacity` bound by name to the layer fader and
ramped by transitions — read genlock's `AGENTS.md` and relay's "What Relay
showed in Arena" (`~/Projects/resolume/genlock/`, `~/Projects/resolume/relay/`).
Nothing here contradicts them. Index 0 hidden, `Opacity` bound to the layer
fader, transitions driving it and padded inputs were re-measured on this plugin:
see "What Lenticular showed in Arena". That Arena drives the control NAMED
Opacity wherever it sits, and leaves a real control at index 0 at its default,
was measured on wipe in Arena 7.29 (Opacity at index 4 and at index 0).

---

## The one idea

**Model the lens and the print, and the card does the rest.**

Across the picture there are N_L lenses and, under them, N_P interleave periods,
each an A strip then a B strip (both counted per picture width). A thin
cylindrical lens of focal length F (in lens pitches) focuses rays arriving at
angle t onto its focal plane at F tan t from its axis, and the print is in that
plane. So the eye looking at pixel column x — under lens k, at e from its centre —
sees the print at

    x_print = k + 1/2 + F tan t + mu e      lens pitches
    phase   = x_print N_P / N_L             print periods: fract < 1/2 is A, >= 1/2 is B

and everything a lenticular card does is a consequence:

- **The flip.** Matched pitches, viewer at infinity: the phase is k + 1/2 + F tan t,
  the same fraction under every lens, so the whole card flips at once — to B as
  tan t crosses 0, back to A as F tan t crosses 1/2, the edge of the viewing zone.
- **The ghost.** The lens focuses to a spot of width w, not a point; the eye sees
  the mean of the print across it, and near a strip edge that is both pictures.
  The print's bleed ramps the edge further. The mean is a closed form (the
  antiderivative of a square wave with linear ramps), not a sum.
- **Moiré.** Mismatched pitches: the phase advances N_P/N_L per lens instead of 1,
  so the flip happens in bands of period 1 / | 1/p_L − 1/p_P | = W / | N_L − N_P |
  pixels, and they sweep across as the card tilts, by F Δ(tan t) N_P/N_L of a band.
- **The sweep.** A viewer D picture widths away at tilt T sees column x (widths
  from the centre) at tan t = ( sin T − x / D ) / cos T, so the flip is where that
  is 0: x = D sin T.
- **The stepped, ridged look.** Every pixel of a lens shows the print at one point
  (mu = 0), so the picture is sampled once a lens; the ridges catch the light.

`Squeeze` decides what a strip holds: a real interleave squeezes each picture's
band of one period into its half-period strip (A at n + 2u), or the strip is a
window on the picture where it is (A at n + u). Where the spot centre is on the
OTHER picture's strip, each picture is taken from its nearest strip edge —
A at n + min( 2u, 1 ), B at n + max( 2u − 1, 0 ) — which is continuous in u.

In the FFGL build the CPU does nothing but convert parameters (`Controls.cpp`),
make them into the setup and the uniforms (`Card.cpp`) and hand them over
(`ProcessOpenGL`). There is no clock, no buffer and no state from one frame to
the next. The OpenFX build runs the same conversion and then the shader's
per-pixel stage itself, from a C++ transcription (`card::Shade`).

---

## How the mixer is wired, and what is new

The mixer mechanics are relay's, unchanged: `CFFGLPlugin` with `FF_MIXER` as the
eighth argument, `SetMinInputs( 2 )` / `SetMaxInputs( 2 )` separately, guards on
the array, the count, each pointer and a zero size (each logged once), one MaxUV
and one half-texel inset per input applied once in its own fetch, the vertex
shader passing UV through unscaled, the scoped bindings declared interleaved.

What is new:

- **Every position is computed from `floor( uv * OutSize )`.** The interpolated
  `uv` is good only to the GL's "about 1 part in 10^5" (wipe's software-renderer
  lesson, which cost wipe a red CI run). Half a pixel from any integer, a
  1e-5 error cannot change the floor below 50,000 pixels wide, so the pixel is an
  exact integer on any conforming rasteriser and everything downstream is
  arithmetic on it. This is why no check here needed the co-area allowance wipe's
  `--area` needs.
- **The phase is a whole number of periods plus a lead.** `base = ( k + 0.5 ) *
  PitchRatio`, `nb = floor( base )`, `lead = ( base − nb ) + ( F tan t + mu e ) *
  PitchRatio`. See the traps: in one product the lens index rounds into the
  fraction.
- **The coverage is a branch where the spot is on one strip's flat part.** Then
  the output is exactly one picture's texel, not a mix that happens to cancel.
- **Predictions come from what the harness asked.** `asked()` converts the
  parameters the harness set through `Controls.h`; the plugin's `SetupForTest()`
  is never an input to a prediction (see the traps).

---

## Every number in the harness

Every numeric check runs at **640×360 and 320×180** (`--mixer` at genlock's
320×200 and at 320×180, `--glstate` at 320×180 only), on this Mac's GPU **and**
on Apple's software renderer (`LNTEST_RENDERER=software`, what a GPU-less runner
gets; `--names`, `--fade` and `--construct` are not GL, or not the rasteriser's,
and run once). Physics checks render
flat black A and flat white B into a **float** framebuffer, so a pixel IS the B
fraction m. Where a bound is computed, the check asserts that the tolerance is at
least three times it.

### The tolerance-source list

| Check | The number | Where it comes from |
|---|---|---|
| `--mixer` guards | none | Five `FFResult` comparisons. No raster, no rasteriser. |
| `--mixer` sentinel | **135** in summed channel difference | genlock's: the nearest card colour is 302 (A) and 315 (B) from the magenta padding, asserted, and half of that is unreachable by any blend of two card colours. The third render has a viewer one width away square on, so the left half of the card is B and the right A: both inputs fetched through their own MaxUV in one picture. |
| `--mixer` quadrant means | **1 of 255** | One 8-bit code. A constant region sampled anywhere inside is the constant. The inset is `ceil( out / used ) + ceil( lens px ) + 1` pixels: the width a boundary can smear over, plus the one lens a boundary can move by, because the picture is sampled at each lens's centre. |
| `--mixer` marker | **one source texel**, and **half a lens** more across | The quantum the marker's edges are drawn on; across, an edge lands on whichever lens centre it covers. A 2-pixel lens (160 across 320) keeps half a lens under a third of B's texel. |
| `--ends` | **zero bytes**, all four channels, 4 settings × 2 rasters | At the ends the spot is wholly on one strip's flat part, so coverage is a branch and the output is one fetch; the prediction asserts each lens's sample sits **at least one texel** inside a sub-block of constant colour (measured 3.33 texels squeezed, 1.67 not), so bilinear filtering returns that texel on any rasteriser. The card has three sub-blocks and four row bands a lens, each its own colour and alpha (64–255), so a wrong lens, a wrong sub-block, a wrong row or a wrong alpha is a wrong byte. Rows are sampled at their own texel centre. |
| `--flip` crossing | **1e-5 rad**; derived bound **9.1e-7** | Each m is a closed form of about eight float operations on numbers under 2 — the lens index is never in the fraction — so good to 8 ULP / w. Inside the ramp m is linear in t = F tan (a box spot over a hard edge), so the crossing from two m's a quarter spot either side is good to w × 2 × (8 ULP / w) = 16 ULP in t, whatever w is; over F ≥ 1.2 in angle; plus 2 ULP for the tilt handed over as a float sine and cosine. Measured worst 6.0e-8 rad, both renderers. |
| `--flip` whole card | **4.8e-6** spread across every pixel | Two pixels' m can differ by twice one m's bound, 2 × 8 ULP / 0.2. Bitwise equal on the GPU (and reported so); the software renderer spreads it by 6e-8 (see the traps). |
| `--moire` period | **0.02 cycles per picture width** (a fiftieth of a band across the picture); derived bound ≤ **2.9e-3** | The peak of a Hann-windowed DTFT, evaluated directly at any frequency (no bins) and found by golden section, is pulled only by the picture's OTHER spectral lines. Those are enumerated: the print's odd harmonics j, imaged by the lens cells' hold to q N_L + j ΔN and folded by the pixel grid mod W, each weighing at most (1/j²)·|sinc( j w )|/|sinc( w )| (a triangle-wave print, Bleed 1, under a box spot) times the hold's response there over the fundamental's. A line clear of the main lobe pulls the peak by its weight × the kernel's slope / the peak's curvature; one inside it (under 1.5 cycles) merges and moves it by at most a·δ/(1 − a), and must weigh under a half (measured heaviest 0.026). The kernel is the window's own closed form, checked against its direct sum to 1.6e-15. Measured 0.0002, 0.0009, 0.0005 cycles off. |
| `--moire` bands present | **amplitude ≥ 0.1** of the 0..1 swing | A floor the pitch-locked fault (no bands, amplitude ~0) cannot reach; measured 0.26–0.30. |
| `--moire` sweep | **0.03 rad** of band phase (a 200th of a band); derived bound ≤ **9.0e-3** | Same enumeration. A j = 1 line is the fundamental's own image and rotates WITH it when the card tilts, so it cannot bias a phase difference; every other line rotates j times as fast, and each of the two phases can be off by its pull, so twice the sum of weight × kernel. The worst case is the whole-number one at 320 wide, where the lens sampling folds the 7th and 9th harmonics exactly onto the fundamental. Measured 3.2e-3, 5.7e-4, 6.8e-4 rad off. |
| `--distance` | **0.05 px**; derived bound ≤ **0.0035 px** | The flip's position is the sum of m across a window holding the one ramp (a linear functional, so a translated ramp moves the sum exactly, genlock's lesson). The sum of a linear ramp at pixel centres is its integral but for its two kinks, each at most slope / 8 px²; plus 8 ULP / w of m on each ramp pixel; plus a few ULP of tan carried to x through D / cos T. The window is derived from the geometry (half way between this ramp and the next strip edge's) and asserted to hold exactly one ramp and to fit the picture. Measured worst 0.0009 px. |
| `--opacity` | **1e-5 rad**; derived bound **6.0e-7** | m to 8 ULP / w, the tilt from it to w × that / F, plus 2 ULP of the tilt's sine and cosine. The inversion m → t is the box spot's linear ramp, valid because F tan( max ) = 0.2 is inside the ramp's ±0.225. Measured worst 5.5e-8 (GPU), 4.0e-8 (software). |
| `--mutation` | **fails** | See below. |
| `--cpu` | **three times a bound derived per setting**: 6.2 to 20.1 of 255 a channel here; bounds 2.05 to 6.71 | The OpenFX build's CPU twin against the GPU, float framebuffer against float, every pixel, 14 settings × 3 raster/input-size cases. Three terms. (1) The GPU's bilinear weights may be quantised — 8 bits of sub-texel precision is Direct3D 11's figure (`D3D11_SUBTEXEL_FRACTIONAL_BIT_COUNT`) — so each axis's weight may be off by 2^-8, moving a fetch by that times the largest step between neighbouring texels of the inputs (measured from them, ≤ 1): 2 × 2^-8 × step. (2) GLSL 4.10 specifies no precision for `sin` or `atan`; taking each as good to 2^-10 absolute (Direct3D specifies its sincos to 0.0008), the highlight's centre moves by 1.5 × 2^-10 / ( 2 sin 35° ) of a lens, g by that over HighlightWidth, and h = Shine exp( −g² ) by Shine √(2/e) times g's error — zero at Ridge Shine 0, 4.7 of 255 at Shine 1 on 16 lenses. (3) 2^-12 for the rest of the float arithmetic. A column whose X N_L is within 8 ULP of a lens edge is excluded and counted (a GPU division is 2.5 ULP and a lens edge is a step); none occurred in 7.3 M pixels, and at most 1 in 1000 is allowed. Measured worst **0.65 of 255** (GPU), **3.1 of 255** (software, at full shine — its trigonometry). RGBA8 framebuffer against the twin rounded: **1 of 255** (GPU), 4 (software). |
| `--fade` | exact, and **3 (d / L)²** | The OpenFX build's ends, no GL. Exact claims are exact: strength 1 under Cut, 0 at Transition 0 and 1 under Fade, 1 between the ramps, the plain picture of an input the output's size bit for bit, every 8-bit code through float and back. The kink: smoothstep moves by 3x² − 2x³ ≤ 3x² from the end of a ramp, so a step d moves it at most 3 (d / L)² (1.3e-4 at d = 1e-3, L = 0.15); a linear ramp, the negative control, moves d / L = 6.7e-3. |
| `--names` order (v0.2.1) | exact | ids 0..10 against a table of names by LITERAL id (Opacity, Angle Range, Ridge Shine, Light Angle, Squeeze, Interleave Pitch, Bleed, Lens Pitch, Focal Length, Focus Spot, Distance), and the table's length against `PT_ABOUT_FIRST`. Everything else in the harness finds a control by name or by its enum, which moves with the code, so only this pins the order. v0.2.0's order: 11 misplaced. |
| `--host` (v0.2.1) | exact: **0** refused writes, **10 of 10** held, takes bitwise | `ArenaLikeHost` refuses panel writes to index 0 and drives the fader by the name Opacity. A look with every control off its default (fat 24-lens sheets so a strip's contents show; Squeeze is the one in question) is set through it, then the fader 0 → 1 in 12 steps, every frame kept, at both rasters. Squeeze off must change the take (measured worst 201 codes) and every frame must equal the take through a plain rig, byte for byte. Negative control: through a host that hides nothing, Squeeze off changes the picture. v0.2.0: 9 failed (2 writes refused, 9 of 10 held, Squeeze off 0 codes). |
| `--glstate` (v0.2.1) | exact: every item read back equal, **0 codes** | 320×180 only; the restore is API, not raster. `DirtyHost` binds something everywhere the plugin binds and everywhere it never touches (program, units 0–3 with unit 3 active, VAO, array buffer, draw and read framebuffers, viewport, scissor box, clear colour, pack and unpack alignment, blend function and equation, cull mode, depth test), and `GLSnapshot` reads 22 items back after InitGL and DeInitGL (on a second instance) and after each of five draws: bindings only, additive blend on, a quarter-picture scissor on, every face culled, all at once. Each draw must match a clean context's picture exactly. The draw is square on to a viewer one width away, so both units are fetched. Negative control: the framebuffer held another picture before the draw. v0.2.0: 10 failed (InitGL left the VAO and array buffer at 0; every draw the program, active unit, units 0 and 1 and the VAO; blend, scissor and cull 191 codes off). |
| `--construct` (v0.2.1) | **1 ms**, and no folder | The process's FIRST constructor, so it runs in a child: lntest `posix_spawn`s itself with the internal `--construct-probe DIR` flag, which times two constructors before anything else, checks the log folder does not exist, then logs one line and checks the build line precedes it. Twice: a plain folder and `it's a "log" folder` (what a shell would have had to quote). The budget is a third of the fastest `mkdir -p` the fleet's slow constructors took; measured **7 µs** (the next 2–3 µs). v0.2.0: 602 and 488 µs, inside the budget, but the folder made by the constructor, so it fails. No GL, and skipped on the software renderer. |
| `--alpha` (v0.2.1) | **1e-5** | Both inputs premultiplied, keyed in four bands (both clear; A clear, B 128; A 128, B opaque; both opaque) in colours whose straight values differ, read through a float framebuffer at Opacity 0.25, 0.5 and 1, Ridge Shine 0 and 1, spot 0.3, Distance 2, both rasters; rows beside a band edge skipped. Asserts no channel over alpha, both-clear exactly (0,0,0,0) at Shine 0 and grey = alpha (the highlight's white) at Shine 1, alpha between the inputs' (above only by the highlight), opaque stays opaque. 1e-5 is far above float32 on order-1 numbers through a mix and an OVER and far below one 8-bit code (3.9e-3). Passes on v0.2.0 too: it guards the documented look, it found no defect. |
| `--bench` | not asserted | No threshold is worth asserting on somebody else's GPU, on a machine shared with seven other builds. |

**Negative controls live in the shipping class.** `Lenticular::SetFaultForTest`
takes a bitmask of `lenticular::Fault`; the shipped plugin carries 0 and nothing
but the harness sets it. Each builds the wrong answer into the real
`ProcessOpenGL` or the real shaders:

| Fault | Check | What it does, and what fails |
|---|---|---|
| `kFaultFoldedMaxUV` | `--mixer` | The vertex shader folds A's MaxUV into the varying and the fragment shader treats it as texture space for both inputs — the genlock trap, done the way the trap does it. Fails 4 assertions at 320×200, 5 at 320×180. |
| `kFaultSinFocal` | `--flip` | The focus at F sin t instead of F tan t. Fails the two zone-edge crossings at F 1.2 (atan vs asin: 22.6° against 24.6°) and, correctly, not the square-on one. |
| `kFaultFlatDistance` | `--distance` | The viewer at infinity whatever Distance says. Fails both tilts tried. |
| `kFaultPitchLocked` | `--moire` | The lens pitch forced to the print's, the spec's negative control. No bands: fails the amplitude floor and the period at a 6.5-band mismatch. |
| `kFaultTiltReversed` | `--opacity`, `--moire` | Opacity tilts the card the other way: not monotone rising, and the bands sweep the wrong way. |

Plus picture-level negatives with no fault: `--ends` rejects the other Squeeze's
samples, the card at the flip and the card with shine; `--flip` rejects a card at
Distance 2 as one value.

`--cpu` carries three of its own, each of which fails the same comparison: the
twin a fader step off the GPU (0.47 against 0.53: worst 74 of 255), the twin
sampling GL_NEAREST where the GPU samples GL_LINEAR (`kFaultNearestTexel`, the
one fault that lives in `Card.cpp` rather than the shader: worst 37 of 255), and
`--mutation`'s one-character GLSL edit compiled into the GPU with the C++ left
alone (worst 211 of 255) — the drift the check exists to catch.

The v0.2.1 host checks carry no fault bit; each has its own control. `--host`:
the same look through a host that hides nothing, where Squeeze off must change
the picture. `--glstate`: the framebuffer held another picture before the draw,
so a draw that blended onto it or never happened would show. `--alpha`: the
shipped shader with the ridge's OVER line,
`colour        = vec4( h ) + ( 1.0 - h ) * colour;`, replaced by the straight
version (`colour.rgb    = vec3( h ) + ( 1.0 - h ) * colour.rgb;`, alpha left alone,
so colour lands in transparency), compiled through the rig's fragment hook; it
fails 2 assertions. The line is found by its exact text, spaces included: if
that line of `Shaders.cpp` changes, `--alpha` fails with "the ridge's OVER is
in the shipped shader, to be mutated" until the string in `tools/lntest/main.cpp`
is updated to match. And the old code is each one's real negative: v0.2.0 fails
`--names`, `--host`, `--glstate` and `--construct`.

### Would this hold on another rasteriser, at another raster?

- `--mixer`: yes — constant regions, one source texel and one lens, as genlock
  argued; the lens count scales with the raster (2 px a lens at both).
- `--ends`: yes — a branch and a fetch at least a texel inside a constant
  sub-block; the only rasteriser dependence is that GL_LINEAR of a constant region
  is the constant. Lenses are 20 whole pixels at both rasters, so a pixel's lens is
  never within half a pixel of ambiguous.
- `--flip`: yes — no raster in it: at infinity every pixel computes from the same
  uniforms, and the crossing is arithmetic on m. The whole-card spread is asserted
  to a float bound, not bitwise, because the software renderer is not bitwise.
- `--moire`: yes — both rasters give lenses of whole pixels (10 and 5), the
  leakage bound is computed for each raster's own W, and the positions come from
  the integer pixel, not from `uv`.
- `--distance`: yes — a linear functional over a window derived from this raster;
  the kink residual scales as 1 / (ramp width in pixels) and is computed for it
  (0.0023 px at 640, 0.0035 at 320).
- `--opacity`: yes — no raster in it, as `--flip`.
- `--cpu`: on another GPU, as far as its filter weights have 8 bits and its
  `sin` and `atan` 2^-10, which is what the bound assumes and says. A GPU
  coarser than that fails it at Ridge Shine 1 first; that would be a finding
  about the GPU's trigonometry, and the bound is where to change it.
- `--mutation`: the default path and the hook are two compiles of the same text
  in one context; a compiler that compiled the same source two ways would fail it.
- `--host`: yes — it compares the plugin with itself, byte for byte, through two
  hosts on one rasteriser, and asks only that Squeeze off changes something.
- `--glstate`: the state half is API, not raster. The picture half is exact
  equality with a clean context on the same rasteriser, which any conforming
  GL gives when the plugin disables what the host left on.
- `--construct`: no GL. A slower machine moves the 7 µs, not the 1 ms budget's
  meaning; the folder check is the one that failed on v0.2.0.
- `--alpha`: yes — constant bands read away from their edges, and a float
  framebuffer, so nothing depends on 8-bit rounding.
- Two rasterisers have run all of it: this Mac's GPU and Apple's software
  renderer, at both rasters (the exceptions above), with the same numbers to the printed digit except the
  whole-card spread and `--opacity`'s last digit. llvmpipe and any other GPU have
  not.

### The mutation

**Shipped (`--mutation`, run by `verify.sh`):** `float base = ( k + 0.5 ) *
PitchRatio;` → `( k + 0.6 )`, one character: the strip edge moves a tenth of a
period off each lens's axis. It fails **3 of 3** `--flip` crossings (each 0.1 / F
off in tan); the shipped text through the same hook passes and renders the
default path's bytes.

**By hand, once, on the working tree (2026-09-25):** in `source/Shaders.cpp`,
`float tanView = ( SinTilt - across ) / CosTilt;` → `( SinTilt + across )` — one
character, the viewer's offset across the card added instead of subtracted. The
dev build then failed **17 `--distance` assertions** (the flip landing 3.1 to
92.6 px from W (½ + D sin T)) and nothing else: `--mixer`, `--ends`, `--flip`,
`--moire`, `--opacity` and `--mutation` passed, correctly, because every one of
them has the viewer at infinity (or, in `--mixer`'s third frame, only asks that
both inputs appear). Reverted from a copy, `touch`ed against the same-second make
trap, and `--distance` passed again.

---

## The traps

Ordered by how much time they cost. Only the ones this build actually hit; where
one was caught in design rather than in a run, it says so.

**The leakage bound's first version flagged a full-weight line 6e-5 cycles from
the fundamental — the pixel grid's alias of the fundamental itself.** At 640 wide
with 64 lenses, q = 10 lens images is 640 = W, so the hold's image of the
fundamental folds back onto it, 6e-5 away because N_L is 63.99999 after the
slider's float. The weight was 1 because the bound had left out the lens cell's
hold response, |sinc( q + j ΔN / N_L )|, which is about 0.012 there. With the
hold in, and lines inside the main lobe bounded by the two-lobe merge a·δ/(1 − a)
instead of the slope formula (which is only valid clear of the lobe), the
frequency bound fell to ≤ 2.9e-3. The measurements had been right all along
(0.0002–0.0009 cycles off); the bound was wrong.

**The phase bound counted what cannot bias it and missed what can.** The fundamental's own images
(j = 1) rotate with it when the card tilts, so they cancel out of a phase
difference; they had been counted. A phase difference is two measurements, each
with its own error, so the sum needs a factor of 2; it had been missing. And in
the whole-number case (8 bands at 64 lenses) the 7th and 9th harmonics fold
EXACTLY onto the fundamental's frequency — harmless to the peak, not to the phase,
because they turn 7 and 9 times as fast. Fixed, the whole-number case's bound is
9.0e-3 rad, which is why the sweep's tolerance is 0.03 and not the 0.02 first
written: 0.02 was under three times the derived bound, and the measured 3.2e-3 is
inside the bound, as it should be.

**A prediction read from the plugin follows a fault instead of catching it.** The
band-sweep prediction used the tilt from `SetupForTest()`, the plugin's report of
what it used. With `kFaultTiltReversed` on, the prediction reversed with the
picture and the check passed. Every prediction now comes from `asked()` — the
parameters the harness set, through `Controls.h` — and the reversed tilt fails
the sweep. `--ends` and `--distance` had the same weakness and were moved to
`asked()` before any fault exercised it.

**Apple's software renderer is not bitwise across pixels that compute from the
same uniforms.** At infinite distance with matched pitches every pixel's m is a
function of uniforms only, and on this Mac's GPU every pixel is the same float,
bit for bit. On the software renderer they spread by one ULP (6e-8) — the
"whole card at once" check failed there on its first run with every tolerance
passing. Why is not known (per-lane code paths are a guess, not a finding). The
claim was never one GLSL makes, so it is now a float bound (4.8e-6) and the output
says "bitwise" or "not bitwise" beside it.

**In one product, the lens index rounds into the phase.** `( k + 0.5 + F tan t ) *
PitchRatio` at k ≈ 60 has an ULP of 3.8e-6 periods, different for every lens, so
the whole card is not one number and a check of it is about rounding.
Caught in design, working the float budget for `--flip` before its first run: the
phase is now a whole number of periods plus a lead under two.

**`git submodule add --reference` leaves the submodule borrowing another repo's
objects.** It writes an `alternates` file into
`.git/modules/external/ffgl/objects/info/` pointing at tinsel's modules
directory under `~/Projects`, so this repo's SDK checkout would break the day
tinsel's did. Dissociated at creation: `git -C external/ffgl repack -a -d`, then
the alternates file removed, then `fsck`.

**A nested heredoc ends the outer one.** Writing verify.sh's pipe block from a
`python3 - <<'PY'` script that itself contained a `<<'PY'` heredoc terminated the
outer one at the inner `PY` and handed zsh the rest. Tooling, not the plugin;
the adaptation scripts now live in files.

**Bleed and Focus Spot are dead at the default Opacity, correctly.** At Opacity
1 the default spot (0.1 lens) sits wholly on B's flat part, so neither changes a
pixel. Anticipated in design; the sweep sweeps them at Opacity 0.5, the flip, and
says why in its docstring.

**The worktree guard judges by the session's directory, not by a `cd`.** The
first commit, written `cd ~/dev/lenticular && git commit`, was BLOCKED as "a
shared checkout" of `stoatworks-backend` — the directory this session started
in, under `~/Projects`. `git -C /Users/allansargeant/dev/lenticular commit`
passes, as the machine's rule (always `git -C`) says it should. No
`CLAUDE_WORKTREE_EXEMPT` was needed or used anywhere in this repo.

**`--cpu`'s first bound passed the software renderer for the wrong reason.** It
allowed 2^-12 for "float", reasoning that no GPU's `sin` is worse than 2^-16. Apple's
software renderer's is about 1e-3 (inferred from the highlight: 3.1 of 255 at
full shine is a 0.014 error in g, i.e. ~9.8e-4 in the sine), so the full-shine
setting measured 3.1 of 255 against a 2.05 bound and passed only because the
tolerance was three times it. GLSL 4.10 promises nothing for `sin` or `atan`;
the bound now carries the ridge's trigonometry per setting at 2^-10, scaled by
that setting's Shine and HighlightWidth, and every measurement is inside its
bound.

### Resolume's habits, found for v0.2.1

The first three were real defects in v0.2.0, and each has a check that fails on
v0.2.0's code. The fourth was suspected, checked, and is the documented look.

**Arena hides index 0; it does not drive it.** Up to v0.2.0 index 0 was
Squeeze, on the reasoning that a mixer's first parameter is lost, so it should
hold "a control whose default is right for ever". That made Squeeze off
unreachable in Arena (v0.1.0 in 7.27.1: the panel carried 15 of 16, and the
missing one was Squeeze). What Arena drives, from the layer fader and from
transitions, is the control NAMED Opacity, wherever it sits (wipe in 7.29:
Opacity ramped at index 4 and at index 0; a real control at index 0 stayed at
its default). **So index 0 is Opacity, the one control that loses nothing by
being hidden**, and the View group leads: View (Opacity, Angle Range, Ridge
Shine, Light Angle), Print, Lens, About. Arena keys saved values by name, so a
saved composition keeps its look. Never write that Arena "drives index 0", and
never put a real control there. `--names` pins the order by literal id (the
rest of the harness finds controls by name or enum and would pass any
reorder); `--host` plays the hiding host (v0.2.0: 9 failed); verify.sh's oxbow
step expects `[ 0] Opacity` and a boolean Squeeze past index 0. The OpenFX build
has no Opacity and was left in v0.2.0's order. `CFFGLPluginInfo` still declares
plugin version 0.1, so `oxbow probe` prints `version: 0.1`: an oddity, not
touched in this release.

**Every `ffglex::Scoped*` clears, and the host's capabilities reach the draw.**
On a host not in the FFGL default state, InitGL left its vertex array and
array buffer at 0 (`FFGLScreenQuad::Initialise`), and every draw left its
program, active unit, units 0 and 1 and vertex array at 0. A host's additive
blend added the card onto its framebuffer, its scissor clipped the card, and
its face culling drew nothing (`--glstate` on v0.2.0: 10 failed, 191 codes
off). **`HostGLState` (`source/GLState.h`, relay's, cut to the two units this
plugin binds) wraps InitGL, ProcessOpenGL and DeInitGL**: it saves the bindings
and puts them back, and turns blend, depth, cull and scissor off while the card
draws (it writes every pixel), then restores them. Declare it before any
`Scoped*` so it is destroyed last. Nothing else here changes GL state, but
`--glstate` reads back framebuffers, viewport, clear colour and alignments too.

**The constructor did disk work.** `diag::init()`, called from the
constructor, made the log folder (a mkdir per level of the path) and appended
the build line: about 0.5 ms on the process's first instance (602 and 488 µs
in `--construct`). Arena 7.29 deinitialises one instance on another thread
while it instantiates the next, and deletes the SDK's prototype
mid-instantiateGL behind a slow constructor. **`diag::init()` now only switches
logging on**; the folder, the file and the build line wait for the first line
logged, SetHostInfo's or InitGL's. **`diag::logPath()` is empty until then**:
anything that reads it (a test, a log message) must log first. `--construct`
has to time the process's FIRST `Lenticular`, so it runs in a child process
through the internal `--construct-probe DIR` flag, which `main()` handles
before anything else is constructed; never construct a plugin before that
branch.

**The ridge's white over transparency is the look, not a leak.** Checked for
this release, and not a defect: the highlight is premultiplied white of
coverage h OVER everything, so at the default Ridge Shine 0.3 a keyed layer's
transparent areas carry white streaks up to 30% alpha, and Ridge Shine 0
removes them. `--alpha` holds the composite to exactly that (it passes on
v0.2.0); its negative control mutates the shipped OVER line by its literal
text, so a reformat of that one line of `Shaders.cpp` makes `--alpha` report
that it cannot find it (FAIL "the ridge's OVER is in the shipped shader, to be
mutated") until the string in `tools/lntest/main.cpp` matches.

Inherited and avoided on cue: the scoped bindings clearing rather than restoring;
`StoatworksAboutParams.h` needing the SDK first; the OBJECT library; the 0..1
clamp on STANDARD defaults; the `SetTextParameter` override; GLSL reserved words
(`packed`, `smooth`, `round`, `half`, … none used); MSVC's missing `M_PI` (`kPi`),
`<cmath>` included, no `near`/`far`.

---

## The OpenFX build

`source/ofx/LenticularOFX.cpp`, `com.stoatworks.lenticular`, label
**Lenticular**, group **Stoatworks**, bundle id `com.stoatworks.lenticular.ofx`.
One of the fleet's first OpenFX **Transition**-context plugins (wipe, relay and
pilot were being ported alongside it).

**The mapping is one to one.** The mixer's A (`inputTextures[0]`, the layer
below) is the transition's `SourceFrom`; B (`inputTextures[1]`, this layer) is
`SourceTo`; Opacity, which Resolume binds to the layer's fader and ramps in a
transition, is the host's mandated `Transition` parameter, 0 → 1. In the
Transition context the plugin may describe that parameter and read it, nothing
more, so it carries no label, range or page here. Every other parameter keeps
its FFGL name (as a camelCase script name: `squeeze`, `interleavePitch`,
`bleed`, `lensPitch`, `focalLength`, `focusSpot`, `distance`, `angleRange`,
`ridgeShine`, `lightAngle` — a saved project refers to these, never rename one),
its 0..1 range, its default and its group. The About block is the fleet's
`StoatworksAboutOFX.h`.

**One copy of everything but the per-pixel stage.** `source/Card.{h,cpp}` is
GL-free and linked into both builds through the `lenticular_card` OBJECT
library: `HostValues` (whose member initialisers are both builds' defaults),
`SetupFor` (the setup arithmetic that used to be inline in `ProcessOpenGL`) and
`UniformsFor` (the floats the shader is handed). `ProcessOpenGL` now calls the
last two, so the GPU and the CPU twin are handed the same floats bit for bit;
the move was checked by rendering five settings through the old and new FFGL
builds and comparing the PNGs byte for byte (identical). The shader's per-pixel
stage is written twice: in GLSL, and in `card::Shade`, line for line in float,
each function marked `//= mirrored` on both sides under its GLSL name. The
sampler is the GL's: the level-0 GL_LINEAR equation, CLAMP_TO_EDGE, texel
centres at ( i + ½ ) / W, after the shader's own half-texel clamp. The moiré and
the ghost both depend on that — a lens samples the print once, between texels —
which is why GL_NEAREST is one of `--cpu`'s negative controls. The GLSL's marker
comments are part of its text, so `demo/plugin.js` carries them too
(check_shaders.py holds the two to the character).

**What the OpenFX file does** is marshalling: each input gathered to
premultiplied float RGBA, row 0 at the bottom (OpenFX's orientation and the
GL's, so nothing flips), on the host's threads; `card::Shade` per pixel of the
render window through an `OFX::ImageProcessor`; out to 8-bit, 16-bit or float,
RGBA or RGB, un-premultiplied if the host asked. The picture is the output's
bounds; each input is stretched over it by its own bounds, as the mixer stretches
each layer. A side with no frame is one transparent texel. Tiles are declined (a
lens fetches up to a whole interleave period from the pixel it lands in).
Factories are heap-leaked in `getPluginIDs` (the fleet's exit-teardown trap).

**Contexts: Transition only.** A Filter has one input and nothing to flip to.
General would be a few lines but a different product — a two-input node whose
tilt nobody drives, since the host owns `Transition` only in the Transition
context — and in Resolve a General-context plugin is offered among the clip
effects too (as the fleet's filters are; not tried with this one), where it
would appear with one clip and nothing to flip to. So Nuke, which has no
Transition context, does not list this build. A decision, not an oversight.

**Nothing to drop.** The FFGL build has no audio, no clock, no buffer, no presets
and no event controls but the About links, so every OpenFX frame is a pure
function of the two inputs and the parameters at that frame's time — exactly
what a host that renders frames out of order, alone and concurrently needs. Up
to v0.2.0 the one thing that did not carry over was Squeeze being hidden: Arena
hid it at the mixer's parameter 0, and an OpenFX host shows it. From v0.2.1 the
FFGL build's index 0 is Opacity, which this build has no counterpart for (the
host's `Transition` is the tilt), so nothing differs there; the FFGL build now
leads with View, and this build keeps v0.2.0's order (Print, Lens, View, Ends;
a saved project refers to its parameters by script name, above, not by
position).

**The one addition: the ends.** The lens has no end stops — the card at
Transition 0 is A *through the lens*, stepped and ridged — so a transition that
showed the card throughout would cut to it on its first frame and away from it
after its last, which on an NLE timeline reads as a glitch. So this build has
two parameters the FFGL build does not, declared after all of its own in a
group **Ends**:

- `ends`, a choice: **Fade** (index 0, the default) or **Cut** (index 1). The
  order is saved by index; never reorder it.
- `endLength`, 0..0.5 of the transition, 0.15 by default: how long each ramp
  lasts.

Under Fade the card's strength is `card::CardStrength`: a smoothstep of the
distance to the nearer end over End Length — exactly 0 at Transition 0 and 1,
exactly 1 from End Length to 1 − End Length, zero slope at both ends of each
ramp, so no kink — and the picture is a premultiplied crossfade between the
plain clip (`card::Plain`: SourceFrom in the first half, SourceTo in the
second; an input the output's size is returned texel for texel) and the card,
whose own tilt runs throughout as before. A crossfade is the honest composite
for a printed card: it is a fade between a picture and a picture of a card,
not a claim about optics. At exactly 0 and 1 the plugin says it is the clip
through `isIdentity`, and a render asked anyway copies the clip's pixels in
their own format when they share the output's bounds, depth, components and
premultiplication, so the ends are the clips byte for byte. End Length 0 is the
card everywhere but at exactly 0 and 1. **Cut** is strength 1 everywhere: the
same code path as before the ends existed, and the Resolume behaviour. None of
this has a GLSL twin; `lntest --fade` checks it host-free and verify.sh's
openfx step through a host.

**Verified:** `lntest --cpu` (the twin against the GPU, every pixel, the
tolerance table above), on the GPU and the software renderer; the bundle is
universal, exports `OfxGetPlugin`, ad-hoc signs, and `ofxprobe` (the fleet's
probe host, from resolume-ofx-bridge) loads it and reads its identifier, label,
group and contexts — all in `tools/verify.sh`. The bridge's origin/main probe
instantiates only the Filter context, so it cannot render a transition.

**Through a host, 2026-10-03.** A test build of that probe with a Transition
context (`--context transition --from --to --transition`, a CPU host: 8-bit
or float RGBA, premultiplied clips, render scale 1, no tiles, up to 8 threads)
rendered the bundle against the FFGL plugin's GPU render of the same bytes
(`lntest --pipe`, B on `--pipe-src`), at 640×360 with PNG inputs carrying alpha
0, 51 and 255 (premultiplied exactly in 8 bits, so the bytes the host's
CoreGraphics reader hands over are known). With **Ends = Cut**: Transition 0,
0.25, 0.47, 0.5, 0.75 and 1, moiré (Lens 0.6 over Interleave 0.58), Squeeze off
with Distance 0.5, the ghost (spot and bleed at 1), full shine on 16 lenses —
worst **1 of 255** in all ten, nothing off by 2, and all ten **byte-identical**
to the same renders by a copy of the bundle from before the ends existed; float
buffers at 0.47 the same. The host at 0.47 against the GPU at 0.53: 124 of 255
over 144,520 px. The bundle rebuilt with SourceFrom and SourceTo swapped: 255
of 255 everywhere — reverted. With **Ends = Fade**, the default: Transition 0
byte-identical to SourceFrom and 1 to SourceTo, through `isIdentity` and
through a render, 8-bit and float; mid-ramp at 0.03, 0.06, 0.1, 0.9, 0.95 and
0.985 (strength 0.104 to 0.741), the output within **1 of 255** of
(1 − s) plain + s GPU card; at 0.15, 0.5 and 0.85 the Cut render's bytes; End
Length 0 gives SourceFrom at 0 and the Cut render at 0.001. The host's Transition keyed 0 → 1 over frames 0..24 and read at
frame 12 gives the same output hash as a constant 0.5 (the plugin reads the
parameter at the render time), and frame 12 after frames 0..11 in one instance
is byte-identical to frame 12 alone. The CI-built universal bundle renders the
same hash as the local arm64 one (before the ends). `tools/verify.sh` runs a
version of this whenever `OFXPROBE` is a probe that can host a Transition, and
says it skipped otherwise: on opaque PPM cards, five Cut settings against the
GPU (4-code tolerance derived from `--cpu`'s bound) with the control, Fade's
two ends byte for byte rendered and through `isIdentity`, two mid-ramp points
against the crossfade (the same 4 codes: the card's bound scaled by s < 1, plus
the composite's rounding), and Fade between the ramps against Cut. The bundle
from before the ends fails it (Fade's ends DIFFER; mid-ramp off by 165 and 81).

**The CPU cost** at 1920×1080 in that host: **7.1–8.4 ms a frame** over two
21-frame ramps (the first rendered frame 10.3–10.5), on the 8 threads it gives a
plugin (it caps its pool at min(cores, 8)); under Fade the frames at exactly 0
and 1 are the copy, 0.2 ms, and the ramp frames (card plus plain) cost no more
than the card's; **40 ms** single-threaded, timed outside a host (the
gather and the twin over every row). M4 Max. CI builds the bundle on macOS,
Windows and Linux (AlmaLinux 8, glibc 2.28 — it asks for 2.27) and dlopens it
on Rocky 8, which finds `com.stoatworks.lenticular`.

**In DaVinci Resolve, 2026-10-04.** An arm64 build of the port (RelWithDebInfo
with `-DDEBUG`, so the OFX Support library logs) in DaVinci Resolve
Studio 21.1 on macOS, placed on the Edit page between two opaque 1920×1080
test cards with the scripting API (`TimelineItem.AddTransition`, category
`ofx`), 24 frames on a 24 fps timeline, every control at its default, and
rendered by Resolve to a PNG sequence. The frames before and after the
transition are the two cards exactly, SourceFrom first. All 24 transition
frames are **byte-identical** to the test host's renders of the v0.2.0
universal build (`--depth float`, same two PNGs) at Transition (n + ½) / 24 for
frame n; against n / 24 they are off by up to 150 of 255. So Resolve's Edit
page hands frame n of an N-frame transition the middle of its interval and
never renders Transition 0 or 1, and `isIdentity` at the ends is never asked:
under Fade the first and last transition frames carry the card at
CardStrength( ½ / (N · End Length) ) — **0.0525** here, and a least-squares fit
of Resolve's frames against the Cut render gives 0.0528 and 0.0529 — at most
**12 of 255** off the plain clip, which follows on the next frame. At
N = 12 the same formula gives 0.19. Not a fault in the ends (Transition 0 and
1 are still exact where a host asks for them), but the "starts on exactly
SourceFrom" claim holds only for a host that renders the ends. Not checked in
Resolve: premultiplied alpha (the cards are opaque), a proxy render scale,
clips of another size, and its cost.

**Not verified:** Vegas or any other production host, and the parts of
Resolve's marshalling listed above. Nor has a Windows or Linux host loaded
it.

---

## Shape of the code

    source/Shaders.cpp      the pass. One vertex, one fragment: the lens, the
                            print's phase, the spot's coverage in closed form,
                            the two fetches, the ridge.
    source/Card.*           GL-free: the host values and their defaults, the
                            setup and the uniforms (both builds), the
                            shader's per-pixel stage in C++ (card::Shade,
                            //= mirrored), which the OpenFX build renders with,
                            and the OpenFX build's ends (CardStrength, Plain;
                            no GLSL twin).
    source/ofx/             the OpenFX transition: LenticularOFX.cpp
                            (marshalling only) and the fleet's
                            StoatworksAboutOFX.h.
    external/openfx/        the fleet's vendored OFX SDK subset (BSD-3).
    source/Lens.h           the geometry, written down; the model constants
                            (ridge slope, highlight, shading, residual
                            magnification); the per-frame Setup.
    source/Lenticular.*     the FFGL plugin: type, parameters, the two inputs,
                            the uniforms (from Card.cpp) handed to the shader.
    source/Controls.*       0..1 host parameters to counts, lens pitches,
                            picture widths, radians.
    source/GLState.h        HostGLState (relay's, from v0.2.1): the host's
                            bindings saved and put back, blend, depth, cull
                            and scissor off while the card draws, around
                            InitGL, ProcessOpenGL and DeInitGL.
    source/Diag.*           a log file: the host, the inputs' sizes, what drove
                            Opacity, each guard once. From v0.2.1 nothing
                            touches the disk until the first line is logged;
                            logPath() is empty until then.
    tools/lntest/           the offline harness. Two inputs, a float FBO.
    tools/sweep.py          no control is silently dead.
    tools/verify.sh         all of it.

---

## Decisions taken without asking

**Opacity 0 is A, 1 is B, 0.5 is square on.** The spec maps the tilt from −max to
+max; which end is which is a choice, and this one makes the layer fader behave
like every other mixer's: down is the layer below, up is this layer. `Opacity`
defaults to 1, as relay's does — a mixer dropped on a layer at full opacity shows
this layer, and in Resolume the fader overrides it at once.

**The strip edge is registered to the lens axis.** The phase at a lens's centre is
exactly half a period, so square on is the flip. A card whose strips were printed
off-axis would flip at another angle; that registration offset is not a control.

**Both pitches are counts per picture width on one geometric scale, 4 to 480.**
The spec's "strips per unit width": so a setting means the same thing at 720p and
4K, and the same slider position is the same pitch bit for bit, which is the only
way an operator can MATCH them. The cost: a detune is fine-grained on a geometric
slider — one thousandth of the slider is a 0.48% pitch change, 0.29 bands a width
at 60 lenses. Default 60, matched.

**The lens is a thin lens in air: the focus at F tan t.** A real sheet refracts
into the plastic first (sin t = n sin t'), which would put the zone edge where
Snell's law puts it rather than at atan( 1 / 2F ). F is therefore an effective
focal length in air, not the sheet's thickness. `--flip` measures the thin-lens
law, and its negative control (F sin t) is rejected.

**The focus spot is a box, and constant across the tilt.** Real aberration grows
off-axis and is not flat-topped. A box keeps the coverage a closed form and makes
the flip's ramp linear in tan t, which is what `--flip` and `--opacity` read the
tilt off; a Gaussian would need its own inversion and would not change what the
checks prove.

**Focus Spot is in lens pitches, Bleed in strips.** The spot is the lens's
property, the bleed the print's. The spot is clamped to 4 print periods (a lens far
coarser than the print would otherwise average dozens of periods through a closed
form that is only as good as its float cancellation).

**Distance is linear in 1/D, and infinity is a value.** The thing Distance does to
the picture, the spread of angle across the card, is linear in 1/D; slider 1.0 is
exactly 1/D = 0, the flat flip, not a limit approached. Default 5 widths: the flip
sweeps across the middle of the fader travel, and both ends are still clean
(−8° ± 5.7° stays inside the 15.5° zone at the default F 1.8).

**Angle Range defaults to 8°.** At F 1.8, F tan 8° = 0.253: the ends land at the
middle of each strip, as far from a flip as the lens allows.

**Opacity is index 0 (from v0.2.1).** Arena hides a mixer's first parameter
(four for four) and drives Opacity by name wherever it sits, so the tilt is the
one control that loses nothing there. Up to v0.2.0 this decision read "Squeeze
is index 0, on": a real interleave squeezes, so off was taken for a curiosity
whose default could be right for ever. It worked as designed (Arena 7.27.1 hid
Squeeze) and cost every Arena user Squeeze off; once wipe in 7.29 showed Arena
driving Opacity at index 0 as well as at index 4, Opacity could take the slot at
no cost. Squeeze still defaults on.

**The "slight lens distortion" is coupled to Ridge Shine.** The spec's control list
has no slot for it. At Ridge Shine s each lens shows 0.12 s of a lens width of
print across its width — the residual magnification a slightly defocused lens
shows — together with the highlight and the edge shading. At Ridge Shine 0 the
lens is ideal, which is what every physics check runs at.

**Output alpha is the seen picture's.** The mix of A's and B's alpha by the B
fraction, so at the ends it is the sampled input's alpha untouched (`--ends`
asserts all four channels on cards whose alpha runs 64–255; Resolume's DXV demo
clips carry alpha). The ridge highlight is composited OVER as white of coverage
h, so a transparent picture behind a shiny sheet still shows the shine, as the
plastic would: at the default Ridge Shine of 0.3 a keyed layer's transparent
areas carry faint white streaks (up to 30% alpha), and Ridge Shine 0 removes
them. Premultiplied alpha is assumed, as the fleet assumes it; from v0.2.1
`--alpha` checks keyed over keyed against exactly this.

**No end stops.** Opacity 0 and 1 are not a bitwise A and B, as wipe's are: they
are A and B *through the lens*, stepped and ridged. That is the product, but it
means a transition that ends on this mixer will pop from the card to the plain
clip when Resolume stops using it. See the open questions. The OpenFX build has
end stops as an option of its own — Ends, Fade by default (see "The OpenFX
build"); the FFGL mixer does not.

**No clock.** Nothing in a card moves unless the viewer or the card does, so
`SetTime` is not overridden and the harness drives no clock. The fleet's float
clock trap does not arise. `oxbow probe` still reads `set-time: yes`: that is the
SDK's default declaration, left alone because saying "no" to a host that then
behaves differently is a host behaviour nobody has measured, and the base class's
`SetTime` only stores the value.

**No presets.** Eleven controls in three groups, View, Print and Lens in the
FFGL build's order from v0.2.1. No Arena presets either: the fleet's preset kit
cannot build or check a mixer yet.

**The About block is generated** by the backend's `sync-about.py` (since
806c9ce). The links header leaves a missing link out rather than showing a
button that opens a 404; with the user guide published there are four buttons:
User guide, Project page, Source on GitHub, Support the work.

---

## What is genuinely verified, and what is assumed

**Verified, by measurement, on this machine (Apple M4 Max, macOS 26.4.1),
2026-09-25, at 640×360 and 320×180, on the GPU and on Apple's software
renderer:** everything in the tolerance table, and the README's Status table
restates it with the numbers. `tools/verify.sh` runs all of it on a fresh
universal build: 2 shaders compile through glslc, 14 suites on the GPU and 11 on
the software renderer (`--cpu` and `--fade` since 2026-10-03; `--host`,
`--glstate`, `--construct` and `--alpha` since v0.2.1; `--names`, `--fade` and
`--construct` are not run on the software renderer), 11 controls swept, the
pipe's three assertions, `plugMain` exported, `x86_64 arm64`, plist, ad-hoc
codesign, `oxbow probe` reading SW Lenticular / LN01 / mixer / inputs 2..2 /
Opacity (standard, 1) at `[ 0]` / a boolean Squeeze, on, past index 0 / a
standard Opacity (up to v0.2.0 it read Squeeze at 0); and for the OpenFX
bundle, plist, ad-hoc codesign,
`OfxGetPlugin`, `x86_64 arm64`, and `ofxprobe` reading com.stoatworks.lenticular /
Lenticular / Stoatworks / Transition only — plus, when `OFXPROBE` names a probe
that can host a Transition, five renders through it against the GPU and a
rejected control.

**The render cost**, `lntest --bench`, 120 frames after a 20-frame warm-up,
`glFinish` both sides, worst of three runs (defaults at the flip; the moiré case
is the same pass and costs the same):

| | ms/frame | % of a 60fps frame |
| --- | --- | --- |
| 1280×720 | 0.021 | 0.1% |
| 1920×1080 | 0.035 | 0.2% |
| 2560×1440 | 0.055 | 0.3% |
| 3840×2160 | 0.104 | 0.6% |

One pass and two texture fetches. As genlock found, a tenth of a millisecond is
close to what a `glFinish` round trip costs to observe, and 4K came back at 0.038,
0.082 and 0.104 on three runs on a shared machine: take the ceiling.

**Added for v0.2.1 (2026-11-29, same machine).** `tools/verify.sh` green on a
fresh universal build: **54 ok** (46 for v0.2.0), the oxbow host step and the
OpenFX probe step included.

- **Order.** `--names`: ids 0..10 by literal id, Opacity at 0 (v0.2.0: 11
  misplaced, and index 0 Squeeze).
- **A hiding host.** `--host` at both rasters: 0 writes refused, the look held
  10 of 10, Squeeze off changes the take by up to 201 codes, every frame bitwise
  the plain rig's (v0.2.0: 9 failed).
- **GL state.** `--glstate`: InitGL, DeInitGL and five dirtied draws hand all
  22 items back, 0 codes off a clean context (v0.2.0: 10 failed, 191 codes off).
- **Load.** `--construct`: the first constructor 7 µs, no folder; the first line
  makes it under a quoted name too (v0.2.0: 602 and 488 µs, the folder made).
- **Keyed over keyed.** `--alpha`: every assertion within 1e-5 (measured worst
  2.97e-8) at three tilts and two shines on both rasters; the straight-OVER
  mutation fails 2. Passes on v0.2.0 too.
- **Unchanged picture.** Seven renders of opaque pictures, v0.2.0 against
  v0.2.1: byte-identical.
- **In Arena 7.29 on macOS**, through REST only: see "v0.2.1 in Arena 7.29 on
  macOS". Not watched on screen.

**Assumed, or not yet done:**

- **In Resolume on macOS, only driven through REST.** v0.2.1 in Arena 7.29 lists
  its controls, hides Opacity and takes the values written (below); nobody
  watched it on screen, and the fader and transition tilt were not re-measured
  on macOS. The v0.2.1 fixes (`HostGLState`, the quiet constructor, the order)
  are proven by the harness against what Arena does, not watched in Arena. On
  Windows, Arena 7.27.1 on llvmpipe loads v0.1.0, offers it as a Blend Mode and
  a transition, hides Squeeze (then index 0), binds Opacity to the layer fader
  and ramps it in a transition (below) — from REST and the plugin's log. v0.2.1
  on Windows: Arena 7.27.1 on win-lab (Mesa llvmpipe) lists SW Lenticular among the layer blend modes with its 15 controls, Opacity hidden, and Squeeze, Ridge Shine and Distance take the values set. **No frame of its picture inside Resolume has
  been captured**, so a correct render there is not claimed, and the pop at a
  transition's end is inferred.
- **CI and Windows**: both workflows ran green on the first push (MSVC compiled
  the first time; the fleet's hazards were checked before it).
- **Two rasterisers for the checks.** The harness has run on this Mac's GPU and
  Apple's software renderer. Mesa llvmpipe compiled and ran the shaders in Arena,
  but no check has been read off it.
- **The optics are a model.** A thin lens in air, a box spot, a trapezoid print,
  a viewer's eye as a point. The ridge highlight (a 35° lens edge, a 0.06-lens
  highlight), the edge shading and the residual magnification are looks, argued
  in `Lens.h`, measured against nothing.
- **Premultiplied alpha** is assumed, as the fleet assumes it.
- **Vertical lenticules only.** Real cards are also made with horizontal ones
  (flip by tipping, not turning); not a control.
- **The hero image** is the harness's render, not Resolume's.
- **The OpenFX transition has been in one production host**, DaVinci Resolve
  Studio 21.1 on macOS (Edit page, 2026-10-04): byte-identical to the test OFX
  host at Transition (n + ½) / N, so under Fade the first and last transition
  frames keep 5% of the card on a 24-frame transition. Its per-pixel stage is
  measured against the GPU (`--cpu`) and it matched the GPU through that test
  host. Never loaded into Vegas, or by a host on Windows or Linux; Resolve with
  transparent clips or a proxy render scale is unseen. See "The OpenFX build".
- No presets. The browser demo exists and is a port, not the plugin; see *The
  browser demo* below.

---

## What Lenticular showed in Arena

A CI build of v0.1.0 (release.yml dispatched on main at 806c9ce, the tagged
source) in **Resolume Arena 7.27.1** (build 15990) on win-lab — Windows x64,
Mesa llvmpipe, no GPU — on 2026-09-25. The fleet's Arena gate cannot gate a
mixer, so it was probed by hand over Arena's REST API (relay's recipe: the
carrier still on layer 2 and on layer 3, both connected, SW Lenticular as layer
3's Blend Mode) and read back from the plugin's own diag log, which since
aa3003f numbers each instance and logs every Opacity change (up to 400 an
instance) and the last Opacity at DeInitGL — the only evidence a host gives of
what reached the mixer. The answers to the build's four open questions:

1. **Squeeze (index 0) is hidden. Four for four.** Arena's log registers
   `'SW Lenticular' uid: LN01 category: 2`; the mixer's REST panel carries 15 of
   the 16 declared parameters, and the missing one is Squeeze, parked there on
   purpose. So Squeeze off is unreachable in Arena, and its default (on) is what
   every Arena user gets. (History: from v0.2.1 index 0 is Opacity and Squeeze
   is reachable; see the traps and "v0.2.1 in Arena 7.29 on macOS".)
2. **`Opacity` is the layer's opacity fader — from inside the plugin.** Layer
   opacity 0.2, 0.85, 0.5 and 1.0 read back as the mixer's `Opacity`, and the
   diag log recorded `Opacity 0.200000 at frame 41`, `0.850000 at frame 61`,
   `0.500000 at frame 80`, `1.000000 at frame 98` (instance #2). A REST write of
   0.15 to the mixer's own `Opacity` was overridden (read back 1.0, the layer's).
3. **A layer transition drives the tilt.** With SW Lenticular as layer 3's
   *transition* blend mode (`transition.blend_mode`, offered there too) and
   duration 2 s, connecting a second clip made a **separate instance** (#3, its
   own `Created Lenticular mixer` line), whose Opacity climbed 0.007, 0.278,
   0.342 ... 0.884, **0.944** over 13 frames (llvmpipe rendered ~6 fps); the
   transition back climbed 0.003 ... **0.985** over 14 frames in the SAME
   instance, which Arena kept and reused. So a transition tilts the card from
   the old clip (A) to the new one (B): the flip happens as the transition
   crosses its middle.
4. **The card pops at a transition's end — inferred, not seen.** The
   transition's last rendered frame was at Opacity 0.944 (and 0.985 on the
   second): Arena never handed the mixer 1.0, and after that frame the layer
   shows the new clip without the transition's mixer. At 0.944 the tilt is
   +7.1°, F tan t = 0.22, so every lens's focus sits on B's flat part: the last
   transition frame is B **through the lens**, stepped at the lens pitch and
   ridged (`--ends` measures exactly that at 1.0), and the next frame is the plain
   clip. The step from card to plain picture is the pop the build predicted. No
   frame of the output could be captured (Arena's REST serves no mixer picture),
   so this is the log plus the model, not a picture of Arena.

Also seen: both inputs arrive padded, `A 1280x720 of 1280x768, B 1280x720 of
1280x768, out 1280x720` (genlock's measurement, repeated); the shaders compiled
and initialised on Mesa llvmpipe 26.2.0 (`GL vendor=Mesa renderer=llvmpipe`),
so Mesa has now seen them; no error lines in either log. The layer's instance
started at Opacity 0.5 because the layer's fader was there when the probe
mounted it.

### v0.2.1 in Arena 7.29 on macOS

v0.2.1, installed into Extra Effects, loaded by
**Resolume Arena 7.29.0** (revision 33052) on this Mac on 2026-11-29: Arena's
log loads the bundle and registers `'SW Lenticular' uid: LN01 category: 2`.
Driven only through Arena's REST API, with SW Lenticular selected as **layer 1's
blend mode**:

- SW Lenticular is listed among the blend modes.
- **15 controls** are listed, starting Angle Range, Ridge Shine, Light Angle,
  Squeeze, Interleave Pitch, Bleed, Lens Pitch, Focal Length, Focus Spot,
  Distance (then the About block). **Opacity, now index 0, is the hidden one.**
- **Squeeze switched off**, and Ridge Shine and Distance, took the values
  written and read them back: the control v0.1.0's Arena run could not reach is
  reachable.

Not done there: nobody watched it on screen, no frame of its picture was
captured, and the layer fader and a transition driving Opacity were not
re-measured on macOS for this release (that rests on v0.1.0's Windows run above
and on wipe in 7.29). The preset kit has no mixer support, so this was a
one-off REST probe, not `arena_presets.py check`.

---

## Open questions

1. **Should the FFGL mixer's Opacity 0 and 1 be end stops too?** A Resolume
   transition that uses this mixer ends with a pop from the lenticular card to
   the plain clip — inferred from Arena's own numbers: its last transition
   frame was at Opacity 0.944 or 0.985, B through the lens, and then the plain
   clip. The OpenFX build answered it for itself on 2026-10-03 with Ends (Fade,
   the default; Cut is the Resolume behaviour), because a host there drives
   Transition to exactly 0 and 1. The same fade in the mixer would have to
   start well below 0.94 (Arena never sends 1.0) and would break `--ends`'
   meaning at that setting. Left for a later release.
2. **Should the print's registration to the lens be a control?** A card printed
   a fraction of a strip off-axis flips at another angle — a real defect, one
   parameter away (it is the constant `0.5` the shipped mutation moves).
3. **Should Interleave Pitch be a detune instead?** An absolute count on a
   geometric slider makes matching easy and small detunes coarse-ish (0.48% a
   thousandth of the slider). A "Misregistration" control in parts per thousand
   of the lens pitch would make moiré finely playable, at the cost of the spec's
   "strips per unit width".
4. **Refraction.** Modelling the plastic's index moves the zone edge from
   atan( 1 / 2F ) to where Snell puts it; a Refractive Index control, or a fixed
   1.5 with F meaning the real thickness, is the physically honest version.
5. **More than two frames.** The spec's "N-frame interleave with in-between
   frames as blends" was left at N = 2: two inputs, two strips, and the ghost is
   the in-between. An N-strip print of blends of A and B is a Frames control away,
   and the coverage integral generalises (N ramps a period).
6. ~~Does Arena hide Squeeze, and does a transition drive the tilt?~~ **Yes and
   yes — answered in Arena 7.27.1 on 2026-09-25** (above).

---

## The browser demo

**<https://lenticular-demo.stoatworks-labs.com>**, served from `demo/` by this
repo's own Worker (`wrangler.toml`). Built 2026-09-25 on the shared kit
(`stoatworks-backend/resolume-demo`, vendored into `demo/vendor/` by
`sync.sh`), wipe's and relay's two-input arrangement.

**What runs for real.** The plugin's two shaders, `kVertexShader` and
`kLenticularShader`, spliced into `demo/plugin.js` from `source/Shaders.cpp` by
script, unedited, and compiled by the kit's `port()` (the version line and
precision qualifiers, nothing else) into WebGL2. Every uniform `ProcessOpenGL`
sets is set by the page (`OutSize` through `glUniform2i`, `Squeeze` and `Fault`
as ints). `demo/tools/check_shaders.py` compares the copies with the C++
character for character and `tools/verify.sh` runs it (negative-controlled: one
added `+ 0.0` in the JS copy fails it at line 171).

**What is a port.** `demo/plugin.js` carries Controls.cpp (every `...FromParam`
and the `ParamFor...` the constructor's defaults use, on float32-rounded
values as the plugin's floats are), Lens.h's constants, and the arithmetic of
`ProcessOpenGL` that makes a `lens::Setup` and the uniforms from it (the
ratio, the spot clamped to 4 periods, half the bleed, the tilt, the shine, the
distortion, the highlight width's pixel floor). The plugin is stateless, so
there is no frame logic to port.

**Checked against the harness, 2026-09-25.** The page's own A, B and output
were read back from WebGL (ANGLE on Metal, Apple M4 Max, headless Chrome), A
fed to `lntest --pipe` on stdin and B through `--pipe-src`, with the same
parameters through `--set`, at 640x360, for two clip pairs (scene/bars at
t 1.25 s, grid/detail at 3.5 s) and six settings: the defaults; Opacity 0.5
(square on); Opacity 0 (tilted to A); a detuned lens pitch with a near viewer,
a wide spot and bleed; fat unsqueezed lenses at Ridge Shine 1 with Light Angle
and Focal Length moved; a 45° range with an ideal lens at infinity. **All
twelve agree within 1/255 per channel** (at most 482 of 921,600 channel values
differ, none by more than 1; the ideal-lens case is bit-identical). The negative
controls fail as they should: the pipe at Opacity 0.97 against the page's 1.0
differs by up to 10 and 62 levels, Lens Pitch 0.57 against 0.5657 by up to
255 and 227. That covers the port at those settings; elsewhere only a reader
checks it. Repeat with the scratch `drive.py` shape (read back in an
`afterRender` hook, `window.__lenticularDemo.hooks`).

**Decisions taken without asking:**

- **Two inputs from one kit**, as wipe and relay did. A (the layer below,
  `inputTextures[0]`) is the kit's clip, relabelled `Clip A`, the only one
  "Use my own…" replaces. B (this layer) is a second `SourceRenderer` from the
  kit's `sources.js`, same raster and clock, picked by the kit's one extra
  transport dropdown (`Clip B`; `?clipb=<id>` in the URL). Both are the kit's
  generated test clips, not Resolume's demo footage. Defaults: A the synthetic
  scene, B colour bars.
- **Opacity is a slider**, in the View group where the plugin declares it, with
  the plugin's default of 1. In Arena it is the layer's opacity fader,
  measured on this plugin in Arena 7.27.1 (see "What Lenticular showed in
  Arena"), and the disclosure says so.
- **Opacity, parameter 0, is shown**, although Arena hides a mixer's parameter
  0: a browser does not, the page has no layer fader to drive it by name, and
  hiding it would be inventing a host behaviour. Disclosed. From v0.2.1 the
  page's `PARAMS` follows the plugin's new order (View first, Opacity at 0);
  up to v0.2.0 parameter 0 was Squeeze, and the page showed it although Arena
  hid it.
- **"Rock the card" is a transport checkbox, not a parameter**, on by default
  (`?rock=0` turns it off; off by default in embed mode, `?rock=1` there). It
  sets the Opacity slider to 0.5 + 0.5 cos( 2 pi t / 6 s ) of the page's clock,
  so a visitor sees the card flip without finding the slider; touching Opacity
  or unticking it stops it. The plugin has no clock; disclosed.
- **Both MaxUVs are 1**: the page's textures are unpadded. Disclosed.
- **Alpha is not shown**: the canvas draws over black. Disclosed.
- **A statistics line under the picture** reports what the port computed: the
  tilt, the lens count and pixels a lens, the viewing zone, the moiré period,
  where a near viewer's square-on flip lands. Not the plugin.
- **Presets are the page's**; the plugin declares none.
- **Absent:** the About block; `Fault` is 0 as shipped. No audio path.
- **The host is a Worker route, not a custom domain** (the zone's 100 Workers
  custom domains are used up): `lenticular-demo` is a proxied AAAA `100::`
  record made through the API plus a `[[routes]]` entry in `wrangler.toml`.
  Deleting the record takes the page dark while deploys stay green.

**Verified 2026-09-25** headlessly: no console errors, warnings or exceptions
on the local server; Opacity 1 -> 0 with the clock paused changes the canvas by
a mean 61.5 levels, 1 -> 0.5 by 26.6; moving Opacity by hand switches the rock
off. The live host shows the same, plus the one console error every `*-demo`
page has there: Cloudflare's injected `/cdn-cgi/challenge-platform` inline
script, blocked by the page's `script-src 'self'` CSP (a fleet sweep item, not
this page's). `tools/` and this README answer 404 there (`.assetsignore`).
Deploy with `cf-run npx wrangler deploy` from the repo root, or push to
main: `.github/workflows/deploy.yml` (relay's, renamed) deploys `demo/` and
checks the live `<head>` is this build.

---

## Notes

Cross-cutting fleet knowledge lives in
[fleet-notes](https://github.com/stoatworks-labs/fleet-notes). What this build
adds to the mixer account: position from `floor( uv * size )` so no check needs
the interpolator's allowance; a phase taken relative to its own period; and
predictions from the parameters asked, never from the plugin's report.
