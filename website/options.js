(() => {
  'use strict';

  const toggle = document.querySelector('.options-toggle');
  const menu = document.querySelector('#options-menu');
  const reducedMotion = window.matchMedia('(prefers-reduced-motion: reduce)');
  let closeTimer;

  function clearMenuAnimation() {
    if (!menu) return;
    menu.classList.remove('animate__animated', 'animate__fadeInDown', 'animate__fadeOut');
  }

  function openMenu() {
    if (!toggle || !menu) return;
    window.clearTimeout(closeTimer);
    const mobileNav = document.querySelector('#mobile-nav');
    const mobileToggle = document.querySelector('.menu-toggle');
    if (mobileNav && !mobileNav.hidden) {
      mobileNav.hidden = true;
      if (mobileToggle) {
        mobileToggle.setAttribute('aria-expanded', 'false');
        mobileToggle.setAttribute('aria-label', 'Open navigation');
      }
    }
    menu.hidden = false;
    toggle.setAttribute('aria-expanded', 'true');
    toggle.setAttribute('aria-label', 'Close website options');
    menu.classList.remove('animate__fadeOut');
    menu.classList.add('animate__animated', 'animate__fadeInDown');
    const firstItem = menu.querySelector('a, button');
    if (firstItem) firstItem.focus({ preventScroll: true });
  }

  function closeMenu(returnFocus = false) {
    if (!toggle || !menu || menu.hidden) return;
    window.clearTimeout(closeTimer);
    toggle.setAttribute('aria-expanded', 'false');
    toggle.setAttribute('aria-label', 'Open website options');
    if (reducedMotion.matches) {
      menu.hidden = true;
      clearMenuAnimation();
      if (returnFocus) toggle.focus({ preventScroll: true });
      return;
    }
    menu.classList.remove('animate__fadeInDown');
    menu.classList.add('animate__animated', 'animate__fadeOut');
    closeTimer = window.setTimeout(() => {
      menu.hidden = true;
      clearMenuAnimation();
      if (returnFocus) toggle.focus({ preventScroll: true });
    }, 180);
  }

  if (toggle && menu) {
    toggle.addEventListener('click', () => {
      if (toggle.getAttribute('aria-expanded') === 'true') closeMenu();
      else openMenu();
    });
    toggle.addEventListener('keydown', (event) => {
      if (event.key === 'ArrowDown') {
        event.preventDefault();
        openMenu();
      }
    });
    menu.querySelectorAll('a').forEach((link) => link.addEventListener('click', () => closeMenu()));
    document.addEventListener('keydown', (event) => {
      if (event.key === 'Escape' && !menu.hidden) closeMenu(true);
    });
    document.addEventListener('click', (event) => {
      if (!menu.hidden && !menu.contains(event.target) && !toggle.contains(event.target)) closeMenu();
    });
    menu.addEventListener('keydown', (event) => {
      if (event.key !== 'ArrowDown' && event.key !== 'ArrowUp') return;
      const items = Array.from(menu.querySelectorAll('a, button'));
      const index = items.indexOf(document.activeElement);
      if (index < 0) return;
      event.preventDefault();
      const direction = event.key === 'ArrowDown' ? 1 : -1;
      items[(index + direction + items.length) % items.length].focus();
    });
  }

  const motionButton = document.querySelector('[data-motion-toggle]');
  const motionLabel = document.querySelector('[data-motion-label]');
  let motionEnabled = !reducedMotion.matches;

  function setMotion(enabled) {
    motionEnabled = enabled;
    document.documentElement.classList.toggle('motion-off', !enabled);
    if (motionButton) motionButton.setAttribute('aria-pressed', String(enabled));
    if (motionLabel) motionLabel.textContent = enabled ? 'ON' : 'OFF';
    window.dispatchEvent(new CustomEvent('korv:motionchange', { detail: { enabled } }));
  }

  if (motionButton) {
    setMotion(motionEnabled);
    motionButton.addEventListener('click', () => setMotion(!motionEnabled));
  }

  const gridButton = document.querySelector('[data-grid-toggle]');
  const gridLabel = document.querySelector('[data-grid-label]');
  let gridEnabled = true;

  function setGrid(enabled) {
    gridEnabled = enabled;
    document.body.classList.toggle('grid-off', !enabled);
    if (gridButton) gridButton.setAttribute('aria-pressed', String(enabled));
    if (gridLabel) gridLabel.textContent = enabled ? 'ON' : 'OFF';
  }

  if (gridButton) {
    setGrid(gridEnabled);
    gridButton.addEventListener('click', () => setGrid(!gridEnabled));
  }
})();
