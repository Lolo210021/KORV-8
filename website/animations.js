(() => {
  'use strict';

  const reducedMotion = window.matchMedia('(prefers-reduced-motion: reduce)');
  // Pixel sequence gallery: CSS supplies the stepped wipe, JS only changes state.
  document.querySelectorAll('[data-animation-gallery]').forEach((gallery) => {
    const slides = Array.from(gallery.querySelectorAll('.plugin-slide'));
    const slideNames = slides.map((slide, index) => slide.dataset.name || `IMAGE / 0${index + 1}`);
    const label = gallery.querySelector('[data-gallery-label]');
    const previous = gallery.querySelector('[data-gallery-prev]');
    const next = gallery.querySelector('[data-gallery-next]');
    let current = 0;

    if (slides.length < 2) return;

    function showSlide(index) {
      current = (index + slides.length) % slides.length;
      slides.forEach((slide, slideIndex) => {
        const selected = slideIndex === current;
        slide.classList.toggle('is-active', selected);
        slide.setAttribute('aria-hidden', String(!selected));
      });
      if (label) label.textContent = slideNames[current] || `IMAGE / 0${current + 1}`;
    }

    showSlide(0);
    if (previous) previous.addEventListener('click', () => showSlide(current - 1));
    if (next) next.addEventListener('click', () => showSlide(current + 1));
    gallery.addEventListener('keydown', (event) => {
      if (event.key === 'ArrowLeft') showSlide(current - 1);
      if (event.key === 'ArrowRight') showSlide(current + 1);
    });
  });

  // Reveal the real product imagery and feature cards only when they enter view.
  const revealItems = document.querySelectorAll('[data-reveal], .feature-card, .download-panel');
  if (!reducedMotion.matches && 'IntersectionObserver' in window) {
    revealItems.forEach((item) => item.classList.add('animation-ready'));
    const observer = new IntersectionObserver((entries) => {
      entries.forEach((entry) => {
        if (!entry.isIntersecting) return;
        entry.target.classList.add('is-visible');
        observer.unobserve(entry.target);
      });
    }, { threshold: 0.12, rootMargin: '0px 0px -30px' });
    revealItems.forEach((item) => observer.observe(item));
  }

  reducedMotion.addEventListener('change', (event) => {
    if (!event.matches) return;
    revealItems.forEach((item) => item.classList.remove('animation-ready', 'is-visible'));
  });
})();
