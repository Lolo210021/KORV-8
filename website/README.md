# KORV-8 website

A self-contained, monochrome pixel-art website for KORV-8. It uses plain HTML, CSS and JavaScript; there is no build step or package dependency.

## Run locally

From the repository root:

```bash
python3 -m http.server 4173
```

Open `http://127.0.0.1:4173/website/`. Serving the repository root keeps the build-guide and changelog links working.

You can also open `website/index.html` directly, although a local HTTP server gives the most consistent font and link behavior.

## Real plugin imagery and logo

The site uses real 1180 × 700 px plugin renders plus the supplied detail captures:

- `assets/korv-8-synth-v0.4.0.png` and `assets/korv-8-presets-v0.4.0.png`
- `assets/oscillator-v0.4.0.png`, `assets/filter-v0.4.0.png`, `assets/output-v0.4.0.png`
- `assets/envelope-v0.4.0.png` and `assets/categories-v0.4.0.png`
- `assets/korv-8-logo.png` is a transparent pixel-perfect crop of the logo drawn by the plugin's `PixelFont` renderer.

The hero, INTERFACE, PRESETS and the dedicated PANELS section use these images. Every detail panel links to its full-resolution PNG for mobile readability.

The site palette is sampled from the plugin renders: `#080808`, `#111111`, `#191919`, `#2A2A2A`, `#444444`, `#6A6A6A`, `#AAAAAA` and `#FFFFFF`.

## Animation banks and options menu

- `animations.css` and `animations.js` provide the local pixel sequence gallery, scroll reveals and reduced-motion support.
- `vendor/animate.min.css` is **Animate.css 4.1.1**, by Daniel Eden, licensed under the **MIT License**. The license is included at `vendor/animate.css-LICENSE`.
- `options.js` uses Animate.css `fadeInDown`/`fadeOut` classes for the accessible OPTIONS menu, including keyboard navigation, Escape handling and outside-click closing.
- OPTIONS includes working MOTION and PIXEL GRID toggles. MOTION also pauses the JavaScript waveform preview.
- `options.css` and `panels.css` provide the desktop/mobile alignment and responsive panel layouts.

Additional screenshots can be added as `.plugin-slide` elements with `data-name` attributes; the hero gallery controller will include them automatically.

## Content status

The product copy follows `docs/CHANGELOG.md`: v0.4.0 includes the analog synthesis core, the pixel UI component library, live waveform/envelope displays, host BPM/sync status, output metering, the integrated preset browser with 24 factory presets, and local AU/VST3/Standalone builds. FM, wavetable, drums, sampler, sequencer and effects remain labeled as roadmap items rather than released features.

The download section links to the repository's real build documentation and does not point to an unpublished binary.

## Files

- `index.html` — page structure, real plugin imagery, logo, options menu and product content
- `styles.css` — responsive monochrome visual system
- `animations.css` / `animations.js` — local pixel animation bank and gallery controller
- `options.css` / `options.js` — animated options menu and website preferences
- `panels.css` — real panel gallery and mobile layouts
- `script.js` — waveform preview, oscillator tabs and mobile navigation
- `assets/` — real KORV-8 plugin renders and logo
- `vendor/` — vendored Animate.css and its MIT license
