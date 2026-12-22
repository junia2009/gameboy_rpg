// やおよろず かんぜん こうりゃくぼん: ページを めくる しくみ
//   よこながの がめん: みひらき (2ページ)。たてながの がめん (スマホ): 1ページずつ。
//   めくる: ◀ ▶ ボタン / ← → キー / ゆびで スワイプ / ページの はしを タップ
(() => {
  'use strict';
  const PW = 440, PH = 620;  // 1ページの おおきさ (book.css と おなじ)
  const store = document.getElementById('store');
  const pages = [...store.querySelectorAll(':scope > .page')];
  const N = pages.length;
  const book = document.getElementById('book');
  const stage = document.getElementById('stage');
  const slider = document.getElementById('slider');
  const pno = document.getElementById('pno');
  const where = document.getElementById('where');
  const KEY = 'uriboy.guide.page';

  let spread = false;
  let cur = 0;         // いま ひらいている ページ (0 から)
  let busy = false;

  const byId = {};
  pages.forEach((p, i) => { byId[p.id] = i; });

  // みひらきの くみあわせ: [ひょうし], [1,2], [3,4] …
  const spreadOf = (i) => (i === 0 ? 0 : Math.floor((i + 1) / 2));
  const spreadPages = (s) => (s === 0 ? [-1, 0] : [2 * s - 1, 2 * s <= N - 1 ? 2 * s : -1]);
  const lastSpread = () => spreadOf(N - 1);

  function sheet(i, side) {
    const el = document.createElement('div');
    el.className = 'slot ' + side;
    if (i >= 0 && i < N) el.appendChild(pages[i].cloneNode(true));
    else el.classList.add('blank');
    return el;
  }

  function render() {
    book.innerHTML = '';
    book.classList.toggle('spread', spread);
    if (spread) {
      const [l, r] = spreadPages(spreadOf(cur));
      book.appendChild(sheet(l, 'left'));
      book.appendChild(sheet(r, 'right'));
    } else {
      book.appendChild(sheet(cur, 'single'));
    }
    slider.max = String(N);
    slider.value = String(cur + 1);
    pno.textContent = `${cur + 1} / ${N}`;
    where.textContent = pages[cur].dataset.title || '';
    document.getElementById('prev').disabled = cur === 0;
    document.getElementById('next').disabled = spread ? spreadOf(cur) >= lastSpread() : cur >= N - 1;
    try { localStorage.setItem(KEY, pages[cur].id); } catch (e) { /* なにもしない */ }
    wire(book);
  }

  function fit() {
    const r = stage.getBoundingClientRect();
    spread = r.width >= 720 && r.width > r.height * 1.15;
    const w = spread ? PW * 2 : PW;
    const s = Math.min((r.width - 16) / w, (r.height - 12) / PH);
    book.style.setProperty('--scale', Math.max(0.3, s).toFixed(4));
    book.style.width = `${w}px`;
    book.style.height = `${PH}px`;
    render();
  }

  // ------------------------------------------------------------ めくる
  function flip(dir) {
    if (busy) return;
    let to;
    if (spread) {
      const s = spreadOf(cur) + dir;
      if (s < 0 || s > lastSpread()) return;
      const [l, r] = spreadPages(s);
      to = dir > 0 ? (l >= 0 ? l : r) : (l >= 0 ? l : r);
    } else {
      to = cur + dir;
      if (to < 0 || to >= N) return;
    }
    busy = true;
    sfx();
    const leaf = document.createElement('div');
    leaf.className = 'leaf';
    const front = document.createElement('div');
    const back = document.createElement('div');
    front.className = 'face front';
    back.className = 'face back';
    leaf.append(front, back);

    if (spread) {
      const [ol, or] = spreadPages(spreadOf(cur));
      const [nl, nr] = spreadPages(spreadOf(to));
      book.innerHTML = '';
      if (dir > 0) {
        book.append(sheet(ol, 'left'), sheet(nr, 'right'));
        front.appendChild(sheet(or, 'inner'));
        back.appendChild(sheet(nl, 'inner'));
        leaf.classList.add('at-right', 'fwd');
      } else {
        book.append(sheet(nl, 'left'), sheet(or, 'right'));
        front.appendChild(sheet(ol, 'inner'));
        back.appendChild(sheet(nr, 'inner'));
        leaf.classList.add('at-left', 'bwd');
      }
    } else {
      book.innerHTML = '';
      if (dir > 0) {
        book.append(sheet(to, 'single'));
        front.appendChild(sheet(cur, 'inner'));
        leaf.classList.add('at-single', 'fwd');
      } else {
        book.append(sheet(cur, 'single'));
        front.appendChild(sheet(to, 'inner'));
        leaf.classList.add('at-single', 'in');
      }
    }
    book.appendChild(leaf);
    // つぎの フレームで うごかす
    requestAnimationFrame(() => requestAnimationFrame(() => leaf.classList.add('go')));
    const done = () => {
      cur = to;
      busy = false;
      render();
    };
    leaf.addEventListener('transitionend', done, { once: true });
    setTimeout(() => { if (busy) done(); }, 900);
  }

  function jump(i) {
    if (i < 0 || i >= N || busy) return;
    cur = i;
    render();
  }

  // かみの おと (WebAudio の ノイズ。おとが だせなくても きにしない)
  let ac = null;
  function sfx() {
    try {
      ac = ac || new (window.AudioContext || window.webkitAudioContext)();
      const len = ac.sampleRate * 0.22;
      const buf = ac.createBuffer(1, len, ac.sampleRate);
      const d = buf.getChannelData(0);
      for (let k = 0; k < len; k++) d[k] = (Math.random() * 2 - 1) * Math.pow(1 - k / len, 2) * 0.5;
      const src = ac.createBufferSource();
      const f = ac.createBiquadFilter();
      f.type = 'bandpass';
      f.frequency.value = 2400;
      const g = ac.createGain();
      g.gain.value = 0.25;
      src.buffer = buf;
      src.connect(f).connect(g).connect(ac.destination);
      src.start();
    } catch (e) { /* なにもしない */ }
  }

  // ------------------------------------------------------------ そうさ
  function wire(root) {
    root.querySelectorAll('[data-goto]').forEach((a) => {
      a.addEventListener('click', (e) => {
        e.preventDefault();
        e.stopPropagation();
        const i = byId[a.dataset.goto];
        if (i !== undefined) jump(i);
      });
    });
    root.querySelectorAll('figure.map').forEach((f) => {
      f.addEventListener('click', (e) => {
        e.stopPropagation();
        openZoom(f);
      });
    });
  }

  document.getElementById('prev').addEventListener('click', () => flip(-1));
  document.getElementById('next').addEventListener('click', () => flip(1));
  slider.addEventListener('input', () => jump(Number(slider.value) - 1));
  document.getElementById('tocbtn').addEventListener('click', () => jump(byId.toc));
  document.getElementById('close').addEventListener('click', () => {
    if (window.parent !== window) window.parent.postMessage({ type: 'uriboy-guide-close' }, '*');
    else location.href = '../';
  });
  window.addEventListener('keydown', (e) => {
    if (!zoom.hidden) { if (e.key === 'Escape') closeZoom(); return; }
    if (e.key === 'ArrowRight' || e.key === 'PageDown') flip(1);
    if (e.key === 'ArrowLeft' || e.key === 'PageUp') flip(-1);
    if (e.key === 'Escape') document.getElementById('close').click();
  });

  // スワイプ と はしの タップ
  let sx = 0, sy = 0, st = 0;
  stage.addEventListener('pointerdown', (e) => { sx = e.clientX; sy = e.clientY; st = Date.now(); });
  stage.addEventListener('pointerup', (e) => {
    const dx = e.clientX - sx, dy = e.clientY - sy;
    if (Math.abs(dx) > 40 && Math.abs(dx) > Math.abs(dy) * 1.2) { flip(dx < 0 ? 1 : -1); return; }
    if (Math.abs(dx) < 8 && Math.abs(dy) < 8 && Date.now() - st < 400) {
      if (e.target.closest('a,button,figure')) return;
      const r = book.getBoundingClientRect();
      const x = (e.clientX - r.left) / r.width;
      if (x > 0.82) flip(1);
      else if (x < 0.18) flip(-1);
    }
  });

  // ------------------------------------------------------------ マップを おおきく
  const zoom = document.getElementById('zoom');
  function openZoom(f) {
    const zin = zoom.querySelector('.zin');
    zin.innerHTML = '';
    const c = f.cloneNode(true);
    const img = f.querySelector('.mapimg');
    const w = img.naturalWidth || 400, h = img.naturalHeight || 400;
    const k = Math.max(1, Math.min(3, Math.floor(Math.min(window.innerWidth * 1.6 / w, 2.5) * 2) / 2));
    c.style.width = `${w * k}px`;
    c.style.height = `${h * k}px`;
    c.classList.add('zoomed');
    zin.appendChild(c);
    zoom.hidden = false;
  }
  function closeZoom() { zoom.hidden = true; }
  zoom.querySelector('.zclose').addEventListener('click', closeZoom);
  zoom.addEventListener('click', (e) => { if (e.target === zoom) closeZoom(); });

  // ------------------------------------------------------------ はじめ
  try {
    const hash = location.hash.slice(1);
    const saved = localStorage.getItem(KEY);
    if (hash && byId[hash] !== undefined) cur = byId[hash];
    else if (saved && byId[saved] !== undefined) cur = byId[saved];
  } catch (e) { /* なにもしない */ }
  window.addEventListener('resize', fit);
  if (window.ResizeObserver) new ResizeObserver(fit).observe(stage);
  fit();
})();
