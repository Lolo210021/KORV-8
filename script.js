(() => {
  'use strict';

  const reducedMotion = window.matchMedia('(prefers-reduced-motion: reduce)');
  let motionEnabled = !reducedMotion.matches;
  const waveState = {
    type: 'saw',
    phase: 0,
    playing: !reducedMotion.matches,
    lastTime: 0,
  };

  const waveLabels = {
    saw: 'POLYBLEP SAW',
    square: 'POLYBLEP SQUARE',
    triangle: 'BAND-LIMITED TRIANGLE',
    sine: 'SINE',
  };

  const heroWave = document.querySelector('#hero-wave');
  const soundWave = document.querySelector('#sound-wave');
  const heroWaveLabel = document.querySelector('#hero-wave-label');
  const oscMode = document.querySelector('#osc-mode');
  const waveToggle = document.querySelector('#wave-toggle');

  function fractional(value) {
    return value - Math.floor(value);
  }

  function waveValue(type, position) {
    const cycle = fractional(position);

    if (type === 'square') return cycle < 0.5 ? 1 : -1;
    if (type === 'triangle') return 1 - 4 * Math.abs(Math.round(cycle) - cycle);
    if (type === 'sine') return Math.sin(cycle * Math.PI * 2);
    return cycle * 2 - 1;
  }

  // Quantized points keep the oscilloscope trace crisp and pixel-like.
  function makeWavePath(type, width, height, phase, cycles) {
    const points = 180;
    const amplitude = height * 0.34;
    const center = height / 2;
    let path = '';
    let previousCycle = null;

    for (let index = 0; index < points; index += 1) {
      const position = index / (points - 1);
      const cyclePosition = position * cycles + phase;
      const cycle = fractional(cyclePosition);
      const value = waveValue(type, cyclePosition);
      const x = Math.round(position * width);
      const y = Math.round((center - value * amplitude) / 3) * 3;
      const wrapped = previousCycle !== null && cycle < previousCycle;

      if (index === 0 || wrapped) path += ` M${x} ${y}`;
      else path += ` L${x} ${y}`;
      previousCycle = cycle;
    }

    return path.trim();
  }

  function renderWaves() {
    if (heroWave) {
      heroWave.setAttribute('d', makeWavePath(waveState.type, 720, 190, waveState.phase, 3));
    }
    if (soundWave) {
      soundWave.setAttribute('d', makeWavePath(waveState.type, 900, 300, waveState.phase, 4));
    }
  }

  function updateWaveLabels() {
    const label = waveLabels[waveState.type];
    if (heroWaveLabel) heroWaveLabel.textContent = label;
    if (oscMode) oscMode.textContent = label;
  }

  function updateWaveToggle() {
    if (!waveToggle) return;
    waveToggle.setAttribute('aria-pressed', String(waveState.playing));
    waveToggle.innerHTML = waveState.playing ? 'PAUSE <span aria-hidden="true">Ⅱ</span>' : 'PLAY <span aria-hidden="true">▶</span>';
  }

  function animateWaves(time) {
    if (!waveState.lastTime) waveState.lastTime = time;
    const elapsed = Math.min(time - waveState.lastTime, 50);
    waveState.lastTime = time;

    if (waveState.playing && motionEnabled && !reducedMotion.matches && !document.hidden) {
      waveState.phase = fractional(waveState.phase + elapsed * 0.00035);
      renderWaves();
    }

    window.requestAnimationFrame(animateWaves);
  }

  renderWaves();
  updateWaveLabels();
  updateWaveToggle();
  window.requestAnimationFrame(animateWaves);

  document.addEventListener('korv:motionchange', (event) => {
    motionEnabled = event.detail.enabled;
    waveState.lastTime = 0;
  });

  reducedMotion.addEventListener('change', (event) => {
    waveState.playing = !event.matches;
    waveState.lastTime = 0;
    updateWaveToggle();
  });

  if (waveToggle) {
    waveToggle.addEventListener('click', () => {
      waveState.playing = !waveState.playing;
      waveState.lastTime = 0;
      updateWaveToggle();
    });
  }

  document.querySelectorAll('.osc-button').forEach((button) => {
    button.addEventListener('click', () => {
      waveState.type = button.dataset.wave;
      document.querySelectorAll('.osc-button').forEach((option) => {
        const selected = option === button;
        option.classList.toggle('is-active', selected);
        option.setAttribute('aria-pressed', String(selected));
      });
      updateWaveLabels();
      renderWaves();
    });
  });

  const menuToggle = document.querySelector('.menu-toggle');
  const mobileNav = document.querySelector('#mobile-nav');

  function setMenu(open) {
    if (!menuToggle || !mobileNav) return;
    menuToggle.setAttribute('aria-expanded', String(open));
    menuToggle.setAttribute('aria-label', open ? 'Close navigation' : 'Open navigation');
    mobileNav.hidden = !open;
    if (open) {
      const optionsMenu = document.querySelector('#options-menu');
      const optionsToggle = document.querySelector('.options-toggle');
      if (optionsMenu && !optionsMenu.hidden) {
        optionsMenu.hidden = true;
        optionsMenu.classList.remove('animate__animated', 'animate__fadeInDown', 'animate__fadeOut');
        if (optionsToggle) {
          optionsToggle.setAttribute('aria-expanded', 'false');
          optionsToggle.setAttribute('aria-label', 'Open website options');
        }
      }
    }
  }

  if (menuToggle && mobileNav) {
    menuToggle.addEventListener('click', () => {
      setMenu(menuToggle.getAttribute('aria-expanded') !== 'true');
    });

    mobileNav.querySelectorAll('a').forEach((link) => {
      link.addEventListener('click', () => setMenu(false));
    });

    document.addEventListener('keydown', (event) => {
      if (event.key === 'Escape') setMenu(false);
    });

    window.addEventListener('resize', () => {
      if (window.innerWidth > 980) setMenu(false);
    });
  }
})();
