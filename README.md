# Space Enhancer

**One knob that makes a vocal thick, upfront and bright.** A free VST3 (and AU, and standalone) from
[SixStarAudio](https://sixstaraudio.com), and the same C++ compiled to WebAssembly for the browser.

[![Build](https://github.com/6ix-star/space-enhancer/actions/workflows/build.yml/badge.svg)](https://github.com/6ix-star/space-enhancer/actions/workflows/build.yml)
[![License: MIT](https://img.shields.io/badge/license-MIT-7c9cff.svg)](LICENSE)

**[Try it in your browser →](https://6ix-star.github.io/space-enhancer/)** · **[Get the signed installer →](https://sixstaraudio.com/free-vst-plugins)**

<img src="docs/ui.png" width="720" alt="Space Enhancer: the plugin window">

And the same chain in the browser, at [6ix-star.github.io/space-enhancer](https://6ix-star.github.io/space-enhancer/):

<a href="https://6ix-star.github.io/space-enhancer/"><img src="docs/web.png" width="720" alt="Space Enhancer running in a web page"></a>

This is the source of the Space Enhancer that ships with the [PULSTAR](https://sixstaraudio.com/pulstar) DAW and in
the SixStarAudio plugin pack. It is null-tested against that build: the same audio and settings through both give a
difference of exactly zero.

## What the knob does

INTENSITY drives one fixed chain:

1. **Three-band glue compression**, Linkwitz-Riley crossovers. Each band is blended with a compressed and made-up copy
   of itself, so turning the knob deepens the curve without changing its shape, and the crossover never combs against
   an unsplit dry signal.
2. **A gentle, symmetric saturation on the low band**: odd harmonics only, so a bass note reads on small speakers
   without the boom of a second harmonic.
3. **Parallel saturation on the mids and highs**, kept off the lows: even harmonics of 80–200 Hz land exactly where a
   voice turns muddy.
4. **An upper-mid shelf from 2–4 kHz** for presence, then **an air shelf at 10–12 kHz**, both growing with the knob.
5. **A soft ceiling at −0.3 dBFS**, linear below −6 dBFS and joining the curve with a slope of exactly one, so the
   limiter itself adds no harmonics to quiet material.

TYPE picks the character:

| | compression | saturation | top |
|---|---|---|---|
| **A** | lifts what is quiet in the lows and highs, leaves the body alone | triode, even harmonics | presence at 3 kHz, air at 10 kHz |
| **B** | slow, leaning on the body | tape: soft, odd, its top rolled off | gentle |
| **C** | a fast grip on the mids | pentode, odd grit | presence at 4 kHz, hard air |

MIX blends with the dry signal, OUTPUT trims the level.

## Layout

```
dsp/      the algorithm: space_enhancer.h / .cpp, no dependencies
plugin/   the JUCE wrapper and editor (VST3, AU, standalone)
web/      the WebAssembly build and the browser demo (AudioWorklet)
```

The DSP is plain C++17 with no allocation and no dependencies, so it drops into any host:

```cpp
space_enhancer::SpaceEnhancer fx;
fx.setSampleRate(48000);
fx.setType(space_enhancer::Type::A);
fx.setIntensity(0.5f);
fx.process(left, right, numSamples);
```

## Building

```sh
cmake -S . -B build              # fetches JUCE 8; or -DFETCHCONTENT_SOURCE_DIR_JUCE=/path/to/JUCE
cmake --build build --config Release
```

The plugin lands in `build/SpaceEnhancer_artefacts/Release/` as "Space Enhancer OSS", with its own plugin ID so it
sits next to the official build without clashing.

The web build needs [Emscripten](https://emscripten.org): `sh web/build.sh`, then serve `web/`. The module is 22 KB,
standalone, and the AudioWorklet instantiates it itself.

## License

MIT © 2026 Timur Maisuradze, SIA SixStarAudio. See [LICENSE](LICENSE). The plugin wrapper is built with JUCE under
JUCE's own licence (AGPLv3 or commercial). The fonts are Orbitron and Geist under the SIL Open Font License
(`plugin/fonts`, `web/fonts`). VST is a trademark of Steinberg Media Technologies GmbH.

More from SixStarAudio: the [PULSTAR](https://sixstaraudio.com/pulstar) DAW, [free VST3 plugins](https://sixstaraudio.com/free-vst-plugins)
and [free online audio tools](https://sixstaraudio.com/tools).
