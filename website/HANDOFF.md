# KORV-8 website — resume checkpoint

## Saved work

- Real plugin renders and the five supplied detail captures are in `assets/`.
- `assets/korv-8-logo.png` is a transparent pixel-perfect crop of the plugin's PixelFont logo.
- The hero has a real-image sequence with PREV/NEXT and arrow-key controls.
- The dedicated `PANELS` section contains OSCILLATOR, FILTER, AMPLIFIER ENVELOPE, OUTPUT and CATEGORIES, with full-resolution links.
- The OPTIONS menu uses vendored **Animate.css 4.1.1 (MIT)** for fadeInDown/fadeOut animations, keyboard navigation, Escape and outside-click closing.
- OPTIONS includes working MOTION and PIXEL GRID toggles; MOTION also pauses the JavaScript waveform.
- Desktop/mobile CSS, readable full-size image links and horizontal scrolling for the wide envelope panel are included.
- The site palette is sampled from the plugin: `#080808`, `#111111`, `#191919`, `#2A2A2A`, `#444444`, `#6A6A6A`, `#AAAAAA`, `#FFFFFF`.

## Verification completed

- `node --check` passed for `script.js`, `animations.js` and `options.js`.
- HTML structure, local links, 13 image placements and full-size links passed audit.
- Options menu animation, keyboard, mobile coordination, MOTION and GRID mock interaction tests passed.
- All website assets, Animate.css and its license returned HTTP 200 from a local server.
- A desktop browser preview was unavailable in the previous session; perform a visual browser check on resume.

## Run

```bash
cd /Users/loic/Documents/GitHub/KORV-8
python3 -m http.server 4173
```

Open `http://127.0.0.1:4173/website/`.

## Next session

1. Visually review desktop and mobile layouts in a browser.
2. The website copy and supplied captures are based on **v0.4.0**. The repository HEAD has since advanced to **v0.5.0**; sync product copy only if requested.
3. Unrelated C++ changes were present during this checkpoint and were deliberately not included. Do not overwrite them.
