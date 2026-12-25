/* HIT SPEED v5.19 — Minimal UI Enhancements (Mobile Nav, Gallery Filter, Lightbox) */
(() => {
  "use strict";

  /* 1. Mobile Navigation Toggle */
  const navToggle = document.querySelector(".nav-toggle");
  const primaryNav = document.getElementById("primary-nav");

  if (navToggle && primaryNav) {
    navToggle.addEventListener("click", () => {
      const open = primaryNav.classList.toggle("is-open");
      navToggle.setAttribute("aria-expanded", String(open));
    });

    primaryNav.querySelectorAll("a").forEach((link) => {
      link.addEventListener("click", () => {
        primaryNav.classList.remove("is-open");
        navToggle.setAttribute("aria-expanded", "false");
      });
    });
  }

  /* 2. Authentic 320x240 Gallery Filter */
  const filterButtons = Array.from(document.querySelectorAll(".filter-btn"));
  const captureCards = Array.from(document.querySelectorAll(".capture-card"));

  filterButtons.forEach((btn) => {
    btn.addEventListener("click", () => {
      const category = btn.dataset.filter || "all";
      filterButtons.forEach((b) => b.classList.toggle("is-active", b === btn));
      captureCards.forEach((card) => {
        const show = category === "all" || card.dataset.category === category;
        card.classList.toggle("is-hidden", !show);
      });
    });
  });

  /* 3. Full-Image Lightbox (Preserves Original Files & Crisp Pixel Rendering) */
  const lightbox = document.getElementById("lightbox");
  if (!lightbox) return;

  const lbImg = document.getElementById("lightbox-img");
  const lbTitle = document.getElementById("lightbox-title");
  const lbKind = document.getElementById("lightbox-kind");
  const lbMeta = document.getElementById("lightbox-meta");
  const lbRaw = document.getElementById("lightbox-raw");
  const lbScaleBtn = document.getElementById("lightbox-scale-btn");
  const lbPrev = document.getElementById("lightbox-prev");
  const lbNext = document.getElementById("lightbox-next");
  const lbClose = document.getElementById("lightbox-close");

  // Build deduplicated ordered list of all lightboxable images on the page
  const triggers = Array.from(document.querySelectorAll("[data-lightbox]"));
  const items = [];
  const srcToIndex = new Map();

  triggers.forEach((el) => {
    const src = el.dataset.src;
    if (!src) return;
    if (!srcToIndex.has(src)) {
      srcToIndex.set(src, items.length);
      items.push({
        src,
        title: el.dataset.title || "",
        kind: el.dataset.kind || "",
        meta: el.dataset.meta || "",
        pixel: el.dataset.pixel === "true"
      });
    }
  });

  let currentIndex = 0;
  let native1x = false;
  let lastFocused = null;

  function renderSlide() {
    const item = items[currentIndex];
    if (!item) return;

    lbImg.src = item.src;
    lbImg.alt = item.title;
    lbTitle.textContent = item.title;
    lbMeta.textContent = `${item.meta}  (${currentIndex + 1} / ${items.length})`;
    lbRaw.href = item.src;

    lbKind.textContent = item.kind;
    lbKind.className = "media-tag " + (item.pixel ? "media-tag--native" : "media-tag--promo");

    lbImg.classList.remove("pixel-art", "is-pixel-fit", "is-native-1x");
    if (item.pixel) {
      lbImg.classList.add("pixel-art", native1x ? "is-native-1x" : "is-pixel-fit");
      lbScaleBtn.hidden = false;
      lbScaleBtn.textContent = native1x ? "Fit Screen (Crisp Pixel)" : "1× Native (320×240)";
    } else {
      lbScaleBtn.hidden = true;
    }
  }

  function openLightbox(index) {
    lastFocused = document.activeElement;
    currentIndex = index;
    native1x = false;
    renderSlide();
    lightbox.hidden = false;
    document.body.style.overflow = "hidden";
    lbClose.focus();
  }

  function closeLightbox() {
    lightbox.hidden = true;
    document.body.style.overflow = "";
    lbImg.src = "";
    if (lastFocused && typeof lastFocused.focus === "function") {
      lastFocused.focus();
    }
  }

  function step(delta) {
    currentIndex = (currentIndex + delta + items.length) % items.length;
    native1x = false;
    renderSlide();
  }

  triggers.forEach((el) => {
    el.addEventListener("click", (e) => {
      e.preventDefault();
      const idx = srcToIndex.get(el.dataset.src);
      if (typeof idx === "number") {
        openLightbox(idx);
      }
    });
  });

  lbPrev.addEventListener("click", () => step(-1));
  lbNext.addEventListener("click", () => step(1));

  lbScaleBtn.addEventListener("click", () => {
    native1x = !native1x;
    renderSlide();
  });

  lightbox.querySelectorAll("[data-lightbox-close]").forEach((el) => {
    el.addEventListener("click", closeLightbox);
  });

  document.addEventListener("keydown", (e) => {
    if (lightbox.hidden) return;
    if (e.key === "Escape") closeLightbox();
    else if (e.key === "ArrowLeft") step(-1);
    else if (e.key === "ArrowRight") step(1);
  });
})();
