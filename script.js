(() => {
  'use strict';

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
