// うりぼーい SP 外装: 画面表示・ボタン入力・音・電源スイッチ・ライト。
// ゲームのロジックはすべて C++ (WebAssembly) 側にある。
(() => {
  'use strict';

  const BTN = { RIGHT: 1, LEFT: 2, UP: 4, DOWN: 8, A: 16, B: 32, SELECT: 64, START: 128, R: 256, L: 512 };
  const FPS = 59.7275;
  const FRAME_MS = 1000 / FPS;

  const device = document.getElementById('device');
  const canvas = document.getElementById('lcd');
  const ctx = canvas.getContext('2d', { alpha: false });
  const powerBtn = document.getElementById('power');
  const led = document.getElementById('led');
  const hint = document.getElementById('power-hint');
  const dpad = document.querySelector('[data-dpad]');
  const controls = document.getElementById('controls');
  const loadingEl = document.getElementById('loading');
  const lightBtn = document.getElementById('light');

  // ---------------------------------------------------------------- 画面サイズ
  // iOS のホーム画面アプリ (PWA) は起動直後に innerWidth/innerHeight が正しくないことがあるので、
  // 実際に画面いっぱいに広がっている #stage の大きさを測り、変化するたびに合わせ直す。
  const stage = document.getElementById('stage');
  function fit() {
    // 測り方によって値がずれることがあるので、見えている範囲として一番小さい値を使う
    const r = stage.getBoundingClientRect();
    const vv = window.visualViewport;
    const pick = (...xs) => Math.min(...xs.filter((x) => x > 0));
    const cs = getComputedStyle(stage);
    const insetY = (parseFloat(cs.paddingTop) || 0) + (parseFloat(cs.paddingBottom) || 0);
    const vw = pick(r.width, window.innerWidth, vv ? vv.width : 0, document.documentElement.clientWidth);
    const vh = pick(r.height, window.innerHeight, vv ? vv.height : 0, document.documentElement.clientHeight) - insetY;
    // 上画面 (446) + 下画面 (最低 238) が入る大きさにし、余った高さは下画面を伸ばして使う
    const LID = 446, BASE_MIN = 238, BASE_MAX = 360;
    const s = Math.min(vw / 360, vh / (LID + BASE_MIN)) * 0.98;
    const baseH = Math.max(BASE_MIN, Math.min(BASE_MAX, vh / s / 1.005 - LID));
    document.documentElement.style.setProperty('--s', s.toFixed(4));
    document.documentElement.style.setProperty('--base-h', baseH.toFixed(1) + 'px');
  }
  window.addEventListener('resize', fit);
  window.addEventListener('orientationchange', () => setTimeout(fit, 300));
  window.addEventListener('pageshow', fit);
  if (window.visualViewport) window.visualViewport.addEventListener('resize', fit);
  if (window.ResizeObserver) new ResizeObserver(fit).observe(stage);
  fit();
  setTimeout(fit, 100);
  setTimeout(fit, 600);

  // ---------------------------------------------------------------- 音 (WebAudio)
  let audio = null;
  let master = null;
  const pulseWaves = [];
  const voices = [null, null, null, null, null, null]; // 0-2 効果音, 3-5 BGM
  let musicBus = null;
  let noiseBuf = null;

  function initAudio() {
    if (audio) { if (audio.state === 'suspended') audio.resume(); return; }
    const AC = window.AudioContext || window.webkitAudioContext;
    if (!AC) return;
    audio = new AC();
    master = audio.createGain();
    master.gain.value = 0.16;
    master.connect(audio.destination);
    // BGM は 効果音より すこし ひかえめに
    musicBus = audio.createGain();
    musicBus.gain.value = 0.7;
    musicBus.connect(master);
    // デューティ比 12.5 / 25 / 50 / 75% の矩形波をフーリエ級数で作る
    [0.125, 0.25, 0.5, 0.75].forEach((d) => {
      const n = 64, re = new Float32Array(n), im = new Float32Array(n);
      for (let k = 1; k < n; k++) {
        re[k] = (2 / (k * Math.PI)) * Math.sin(2 * Math.PI * k * d);
        im[k] = (2 / (k * Math.PI)) * (1 - Math.cos(2 * Math.PI * k * d));
      }
      pulseWaves.push(audio.createPeriodicWave(re, im));
    });
    // ノイズ (LFSR 風のざらざら音)
    noiseBuf = audio.createBuffer(1, audio.sampleRate, audio.sampleRate);
    const data = noiseBuf.getChannelData(0);
    let lfsr = 0x7fff, hold = 0;
    for (let i = 0; i < data.length; i++) {
      if (i % 6 === 0) {
        const bit = (lfsr ^ (lfsr >> 1)) & 1;
        lfsr = (lfsr >> 1) | (bit << 14);
        hold = (lfsr & 1) ? 1 : -1;
      }
      data[i] = hold;
    }
  }

  function playTone(ch, freq, freqEnd, dur, vol, wave) {
    if (!audio || audio.state !== 'running') return;
    const t = audio.currentTime;
    const prev = voices[ch];
    if (prev) { try { prev.stop(t); } catch (e) { /* 既に停止 */ } }
    let src;
    if (wave === 4) {
      src = audio.createBufferSource();
      src.buffer = noiseBuf;
      src.loop = true;
      src.playbackRate.value = Math.max(0.1, freq / 4000);
    } else {
      src = audio.createOscillator();
      if (wave === 5) src.type = 'triangle';
      else src.setPeriodicWave(pulseWaves[wave] || pulseWaves[2]);
      src.frequency.setValueAtTime(freq, t);
      if (freqEnd > 0) src.frequency.linearRampToValueAtTime(freqEnd, t + dur);
    }
    const g = audio.createGain();
    if (ch >= 3 && wave !== 4) {
      // BGM の おと: すこし へってから のばし、さいごに すっと きる
      g.gain.setValueAtTime(vol, t);
      g.gain.setTargetAtTime(vol * 0.65, t, Math.min(0.08, dur / 3));
      g.gain.setValueAtTime(vol * 0.65, t + dur * 0.9);
      g.gain.linearRampToValueAtTime(0, t + dur);
    } else {
      // 音をなめらかに減衰させる
      g.gain.setValueAtTime(vol, t);
      g.gain.setTargetAtTime(0, t + dur * 0.25, dur / 3);
    }
    src.connect(g).connect(ch >= 3 ? musicBus : master);
    src.start(t);
    src.stop(t + dur + 0.05);
    voices[ch] = src;
  }

  // ---------------------------------------------------------------- 入力
  const pointerMasks = new Map(); // pointerId -> そのタッチで押しているボタン
  const stickPointers = new Map(); // pointerId -> スティックの状態 (スティックの上で触り始めたタッチだけ)
  let keyMask = 0;
  let lastMask = 0;
  let tapLatch = 0; // 一瞬のタップでも最低 1 フレームは押された扱いにする
  let Module = null;
  const stickKnob = dpad.querySelector('.stick-knob');

  // ---- ジョイスティック
  // 触ったところが中心になる (フローティング)。中心から指をずらした向きで 4 方向を決める。
  // 指を大きく動かしたら中心もついてくるので、反対向きへの切りかえが すぐできる。
  function stickGeom() {
    const r = dpad.getBoundingClientRect();
    return { cx: r.left + r.width / 2, cy: r.top + r.height / 2, w: r.width };
  }
  // スティックを触り始めたと みなす範囲 (土台の円 + 少し)
  function onStick(x, y) {
    const g = stickGeom();
    return Math.hypot(x - g.cx, y - g.cy) <= g.w * 0.6;
  }
  function stickStart(id, x, y) {
    stickPointers.set(id, { ox: x, oy: y, x, y, dir: 0 });
    dpad.classList.add('active');
  }
  function stickMove(st, x, y) {
    const g = stickGeom();
    const maxR = g.w * 0.26;    // つまみが動ける はんい
    const dead = g.w * 0.07;    // この距離までは 入力なし
    let dx = x - st.ox, dy = y - st.oy;
    let d = Math.hypot(dx, dy);
    if (d > maxR) {             // 中心が 指を追いかける
      st.ox = x - (dx / d) * maxR;
      st.oy = y - (dy / d) * maxR;
      dx = x - st.ox; dy = y - st.oy; d = maxR;
    }
    st.x = dx; st.y = dy;
    if (d < (st.dir ? dead * 0.6 : dead)) { st.dir = 0; return; }
    const ax = Math.abs(dx), ay = Math.abs(dy);
    // 斜め 45° 付近で ちらつかないよう、今の向きを少し優先する
    const keepH = st.dir === BTN.LEFT || st.dir === BTN.RIGHT;
    const keepV = st.dir === BTN.UP || st.dir === BTN.DOWN;
    let horiz = ax > ay;
    if (keepH && ay < ax * 1.25) horiz = true;
    if (keepV && ax < ay * 1.25) horiz = false;
    st.dir = horiz ? (dx > 0 ? BTN.RIGHT : BTN.LEFT) : (dy > 0 ? BTN.DOWN : BTN.UP);
  }
  function stickMask() {
    let m = 0;
    for (const st of stickPointers.values()) m |= st.dir;
    return m;
  }
  function drawStick(mask) {
    let vx = 0, vy = 0;
    const scale = dpad.getBoundingClientRect().width / 132 || 1;
    const touch = [...stickPointers.values()].pop();
    if (touch) {
      vx = touch.x / scale; vy = touch.y / scale;
    } else {  // キーボードで動かしたとき
      const k = 30;
      if (mask & BTN.LEFT) vx = -k; else if (mask & BTN.RIGHT) vx = k;
      if (mask & BTN.UP) vy = -k; else if (mask & BTN.DOWN) vy = k;
    }
    stickKnob.style.transform = `translate(${vx.toFixed(1)}px, ${vy.toFixed(1)}px)`;
    if (!stickPointers.size) dpad.classList.remove('active');
  }

  function maskAt(x, y) {
    const el = document.elementFromPoint(x, y);
    if (!el) return 0;
    const b = el.closest('[data-btn]');
    return b ? Number(b.dataset.btn) : 0;
  }

  function currentMask() {
    let m = keyMask | stickMask();
    for (const v of pointerMasks.values()) m |= v;
    return m;
  }

  function updateVisuals(mask) {
    document.querySelectorAll('[data-btn]').forEach((b) => {
      b.classList.toggle('pressed', (mask & Number(b.dataset.btn)) !== 0);
    });
    dpad.classList.toggle('p-up', !!(mask & BTN.UP));
    dpad.classList.toggle('p-down', !!(mask & BTN.DOWN));
    dpad.classList.toggle('p-left', !!(mask & BTN.LEFT));
    dpad.classList.toggle('p-right', !!(mask & BTN.RIGHT));
    drawStick(mask);
  }

  function pushInput() {
    const mask = currentMask();
    if (mask === lastMask) { drawStick(mask); return; }
    const newly = mask & ~lastMask;
    if (newly && navigator.vibrate) navigator.vibrate(8);
    tapLatch |= newly;
    lastMask = mask;
    updateVisuals(mask);
    if (Module) Module._uri_set_buttons(mask | tapLatch);
  }

  controls.addEventListener('pointerdown', (e) => {
    // 電源スイッチとライトは普通のボタンとして扱う (ゲームの入力にしない)
    if (e.target.closest('#power, #light')) return;
    e.preventDefault();
    initAudio();
    if (onStick(e.clientX, e.clientY)) {
      stickStart(e.pointerId, e.clientX, e.clientY);
    } else {
      pointerMasks.set(e.pointerId, maskAt(e.clientX, e.clientY));
    }
    pushInput();
  });
  window.addEventListener('pointermove', (e) => {
    const st = stickPointers.get(e.pointerId);
    if (st) {
      stickMove(st, e.clientX, e.clientY);
      pushInput();
      return;
    }
    if (!pointerMasks.has(e.pointerId)) return;
    // 指をすべらせて B→A のように押しかえられる
    pointerMasks.set(e.pointerId, maskAt(e.clientX, e.clientY));
    pushInput();
  }, { passive: true });
  const release = (e) => {
    const hadStick = stickPointers.delete(e.pointerId);
    if (pointerMasks.delete(e.pointerId) || hadStick) pushInput();
  };
  window.addEventListener('pointerup', release);
  window.addEventListener('pointercancel', release);
  window.addEventListener('blur', () => { pointerMasks.clear(); stickPointers.clear(); keyMask = 0; pushInput(); });
  document.addEventListener('contextmenu', (e) => e.preventDefault());
  document.addEventListener('gesturestart', (e) => e.preventDefault());
  document.addEventListener('dblclick', (e) => e.preventDefault());

  const KEYS = {
    ArrowRight: BTN.RIGHT, ArrowLeft: BTN.LEFT, ArrowUp: BTN.UP, ArrowDown: BTN.DOWN,
    KeyD: BTN.RIGHT, KeyA: BTN.LEFT, KeyW: BTN.UP, KeyS: BTN.DOWN,
    KeyX: BTN.A, KeyK: BTN.A, KeyZ: BTN.B, KeyJ: BTN.B, KeyQ: BTN.L, KeyE: BTN.R,
    Enter: BTN.START, ShiftLeft: BTN.SELECT, ShiftRight: BTN.SELECT, Backspace: BTN.SELECT,
  };
  window.addEventListener('keydown', (e) => {
    if (guideOpen()) return;
    if (e.code === 'KeyP') { togglePower(); e.preventDefault(); return; }
    if (e.code === 'KeyL') { toggleLight(); e.preventDefault(); return; }
    const b = KEYS[e.code];
    if (!b) return;
    e.preventDefault();
    initAudio();
    keyMask |= b;
    pushInput();
  });
  window.addEventListener('keyup', (e) => {
    const b = KEYS[e.code];
    if (!b) return;
    keyMask &= ~b;
    pushInput();
  });

  // iPhone でも確実に反応するよう、指を離した瞬間に実行する (click は使わない。マウス/キーボード用に残す)
  function tapButton(el, action) {
    let downId = null;
    let lastTap = 0;
    el.addEventListener('pointerdown', (e) => {
      e.preventDefault();
      downId = e.pointerId;
      try { el.setPointerCapture(e.pointerId); } catch (err) { /* 古いブラウザ */ }
      el.classList.add('pressed');
    });
    el.addEventListener('pointerup', (e) => {
      el.classList.remove('pressed');
      if (downId !== e.pointerId) return;
      downId = null;
      lastTap = performance.now();
      action();
    });
    el.addEventListener('pointercancel', () => { downId = null; el.classList.remove('pressed'); });
    el.addEventListener('click', (e) => {
      e.preventDefault();
      if (performance.now() - lastTap > 500) action();
    });
  }

  // ---------------------------------------------------------------- 電源
  let powered = false;
  function setPower(on) {
    powered = on;
    powerBtn.classList.toggle('on', on);
    powerBtn.setAttribute('aria-pressed', String(on));
    led.classList.toggle('on', on);
    hint.classList.toggle('hidden', on);
    if (on) initAudio();
    if (Module) { Module._uri_set_power(on ? 1 : 0); draw(); }
    if (navigator.vibrate) navigator.vibrate(on ? [12, 40, 12] : 20);
  }
  function togglePower() { setPower(!powered); }

  // ---------------------------------------------------------------- ライト
  function syncLight() {
    if (Module) lightBtn.classList.toggle('off', !Module._uri_light());
  }
  function toggleLight() {
    if (!Module || !powered) return;
    Module._uri_toggle_light();
    syncLight();
    draw();
    if (navigator.vibrate) navigator.vibrate(10);
  }
  tapButton(lightBtn, toggleLight);
  tapButton(powerBtn, togglePower);

  // ---------------------------------------------------------------- 描画ループ
  let image = null;
  function draw() {
    const ptr = Module._uri_lcd_buffer();
    const w = Module._uri_lcd_width(), h = Module._uri_lcd_height();
    if (!image) image = new ImageData(w, h);
    image.data.set(Module.HEAPU8.subarray(ptr, ptr + w * h * 4));
    ctx.putImageData(image, 0, 0);
  }

  let last = 0;
  let syncTick = 0;
  let acc = 0;
  function loop(now) {
    requestAnimationFrame(loop);
    if (!last) last = now;
    acc += Math.min(250, now - last);
    last = now;
    let frames = 0;
    while (acc >= FRAME_MS) { acc -= FRAME_MS; frames++; }
    if (frames > 0 && powered) {
      if (tapLatch) {
        Module._uri_set_buttons(currentMask() | tapLatch);
        Module._uri_step(1);
        frames--;
        tapLatch = 0;
        Module._uri_set_buttons(currentMask());
      }
      if (frames > 0) Module._uri_step(frames);
      draw();
      if ((++syncTick & 31) === 0) syncLight();
    }
  }

  document.addEventListener('visibilitychange', () => {
    last = 0; acc = 0;
    if (document.hidden && audio) audio.suspend();
    else if (!document.hidden && audio && powered) audio.resume();
  });

  // ---------------------------------------------------------------- こうりゃくぼん
  // ホームがめんの「こうりゃくぼん」を えらぶと、ぜんがめんで ほんを ひらく
  let guideEl = null;
  function releaseAll() {
    pointerMasks.clear(); stickPointers.clear(); keyMask = 0; tapLatch = 0;
    pushInput();
    if (Module) Module._uri_set_buttons(0);
  }
  function openGuide() {
    releaseAll();
    if (!guideEl) {
      guideEl = document.createElement('div');
      guideEl.id = 'guide';
      guideEl.innerHTML = '<iframe src="guide/index.html" title="やおよろず こうりゃくぼん" allow="autoplay"></iframe>';
      document.body.appendChild(guideEl);
    }
    guideEl.classList.remove('hidden');
    document.body.classList.add('guide-open');
    const f = guideEl.querySelector('iframe');
    setTimeout(() => { try { f.focus(); } catch (e) { /* なにもしない */ } }, 50);
  }
  function closeGuide() {
    if (!guideEl) return;
    guideEl.classList.add('hidden');
    document.body.classList.remove('guide-open');
    releaseAll();
    window.focus();
  }
  window.addEventListener('message', (e) => {
    // こうりゃくぼんの iframe からの あいずだけ うけとる
    if (!guideEl || e.source !== guideEl.querySelector('iframe').contentWindow) return;
    if (e.data && e.data.type === 'uriboy-guide-close') closeGuide();
  });
  const guideOpen = () => guideEl && !guideEl.classList.contains('hidden');

  // ---------------------------------------------------------------- 起動
  createUriboy({
    uriTone: (ch, f, f2, dur, vol, wave) => playTone(ch, f, f2, dur, vol, wave),
  }).then((mod) => {
    Module = mod;
    mod.uriTone = (ch, f, f2, dur, vol, wave) => playTone(ch, f, f2, dur, vol, wave);
    mod.uriOpenGuide = () => setTimeout(openGuide, 120);  // けっていおんを ならしてから ひらく
    mod._uri_init();
    syncLight();
    draw();
    loadingEl.classList.add('hidden');
    requestAnimationFrame(loop);
  }).catch((err) => {
    loadingEl.textContent = 'よみこみに しっぱいしました: ' + err;
  });

  if ('serviceWorker' in navigator && location.protocol === 'https:') {
    navigator.serviceWorker.register('sw.js').catch(() => {});
  }

  // テストから操作できるように
  window.uriboy = { setPower, toggleLight, BTN, get mask() { return lastMask; }, get powered() { return powered; } };
})();
