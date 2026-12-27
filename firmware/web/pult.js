'use strict';
const $ = (s, o = document) => o.querySelector(s);
const kut = ms => new Promise(r => setTimeout(r, ms));

function h(teg, xos = {}, ...ichi) {
  const e = document.createElement(teg);
  for (const [k, v] of Object.entries(xos)) {
    if (k.startsWith('on')) e.addEventListener(k.slice(2), v);
    else if (k === 'value') e.value = v;
    else if (v === true) e.setAttribute(k, '');
    else if (v !== false && v != null) e.setAttribute(k, v);
  }
  e.append(...ichi.flat(Infinity).filter(x => x != null && x !== false));
  return e;
}
function svg(d) {
  const s = document.createElementNS('http://www.w3.org/2000/svg', 'svg'), p = document.createElementNS('http://www.w3.org/2000/svg', 'path');
  s.setAttribute('viewBox', '0 0 24 24'); s.setAttribute('aria-hidden', 'true'); p.setAttribute('d', d); s.append(p);
  return s;
}
const IKON = {
  ong: 'M9 5l7 7-7 7', chap: 'M15 5l-7 7 7 7', qulf: 'M6 11h12v9H6zM8.5 11V8a3.5 3.5 0 0 1 7 0v3',
  strelka: 'M12 3v18M3 12h18M12 3L9 6M12 3l3 3M12 21l-3-3M12 21l3-3M3 12l3-3M3 12l3 3M21 12l-3-3M21 12l-3 3',
  kursor: 'M6 3.5l12.5 9-5.6 1.2L10 19z', ochir: 'M9 6h11v12H9l-6-6zM12 9.5l5 5M17 9.5l-5 5', enter: 'M20 5v8H5M9 9l-4 4 4 4',
};
function xotira(k, v) {
  try {
    if (v === undefined) return localStorage.getItem('poko.' + k);
    if (v === null) localStorage.removeItem('poko.' + k); else localStorage.setItem('poko.' + k, v);
  } catch { /* yopiq oynada xotira boʻlmaydi */ }
  return null;
}

let xabarT;
function xabar(matn) {
  const x = $('#xabar');
  x.firstElementChild.textContent = matn;
  x.className = 'bor';
  clearTimeout(xabarT);
  xabarT = setTimeout(() => { x.className = ''; }, Math.max(2600, matn.length * 55));
}

/* ---------------- Aloqa */
let ws = null, kalit = xotira('kalit') || '', ulangan = false, oxirgi = 0, qayta = 400, ulanT = 0, raqam = 1, uzilganda = performance.now();
let soz = null;
const kutish = new Map(), holat = { usb: 0, busy: false, rssi: 0, ip: '' }, info = {};

const yubor = m => { if (ulangan && ws && ws.readyState === 1) ws.send(JSON.stringify(m)); };

function sora(m, ms = 8000) {
  return new Promise((hal, rad) => {
    if (!ulangan) return rad(new Error('Poko Dok bilan aloqa yoʻq.'));
    const id = raqam++;
    kutish.set(id, { hal, rad, t: setTimeout(() => { kutish.delete(id); rad(new Error('Javob kelmadi, qayta urinib koʻring.')); }, ms) });
    yubor({ ...m, id });
  });
}

function ulan() {
  clearTimeout(ulanT);
  const s = ws = window.POKO_DEMO ? window.POKO_DEMO() : new WebSocket('ws://' + location.host + '/ws');
  s.onopen = () => { oxirgi = performance.now(); s.send(JSON.stringify({ t: 'hello', key: kalit })); };
  s.onmessage = e => {
    if (s !== ws) return;
    oxirgi = performance.now();
    let m;
    try { m = JSON.parse(e.data); } catch { return; }
    qabul(m);
  };
  s.onclose = () => { if (s === ws) uzildi(); };
  // Router yoʻq joyda ulanish uzoq osilib qolmasin
  setTimeout(() => { if (s === ws && s.readyState === 0) { s.onclose = null; s.close(); uzildi(); } }, 5000);
}

function uzildi() {
  if (ulangan) uzilganda = performance.now();
  ws = null;
  ulangan = false;
  for (const k of kutish.values()) { clearTimeout(k.t); k.rad(new Error('Aloqa uzildi, qayta ulanyapti.')); }
  kutish.clear();
  chiz();
  clearTimeout(ulanT);
  ulanT = setTimeout(ulan, qayta);
  qayta = Math.min(qayta * 1.6, 4000);
}

function qaytaUlan() {
  const s = ws;
  if (s) { s.onclose = null; try { s.close(); } catch { /* allaqachon yopilgan */ } }
  qayta = 100;
  uzildi();
}

function qabul(m) {
  if (m.t === 'hello') {
    if (m.ok) {
      soz = m.cfg;
      Object.assign(info, { ver: m.ver, board: m.board, relays: m.relays });
      ulangan = true;
      qayta = 400;
      if (pinVaraq) { yop(pinVaraq); pinVaraq = null; }
      tugmalarChiz();
      chiz();
    } else {
      kalit = '';
      xotira('kalit', null);
      pinSora();
    }
  } else if (m.t === 'pin') {
    if (m.key) { kalit = m.key; xotira('kalit', kalit); }
    if (!ulangan) { if (m.ok) ws.send(JSON.stringify({ t: 'hello', key: kalit })); else if (pinVaraq) pinVaraq.xato(m); }
  } else if (m.t === 'st') {
    Object.assign(holat, m);
    chiz();
  } else {
    const k = kutish.get(m.id);
    if (k) {
      clearTimeout(k.t);
      kutish.delete(m.id);
      if (m.t === 'err') k.rad(new Error(m.err)); else k.hal(m);
    } else if (m.t === 'err') xabar(m.err);
  }
}

setInterval(() => {
  if (ulangan && performance.now() - oxirgi > 6500) qaytaUlan();
  if (!ulangan) chiz();
}, 1000);
document.addEventListener('visibilitychange', () => {
  if (!document.hidden && !$('#pult').hidden && performance.now() - oxirgi > 2500) qaytaUlan();
});

/* ---------------- Holat va tugmalar */
function chiz() {
  const uzoq = performance.now() - uzilganda > 8000;
  const s = !ulangan ? (uzoq ? 'Poko Dok topilmadi' : 'Ulanyapti…')
    : holat.usb === 0 ? 'S22 ulanmagan'
    : holat.busy ? 'Bajarilyapti'
    : holat.usb === 2 ? 'S22 uxlayapti' : 'S22 ulangan';
  document.body.classList.toggle('yoniq', ulangan && holat.usb === 1);
  document.body.classList.toggle('uyqu', ulangan && holat.usb === 2);
  const x = $('#holat span');
  if (x.textContent !== s) x.textContent = s;
}

function holatYordami() {
  if (ulangan && holat.busy) { sora({ t: 'stop' }).then(() => xabar('Toʻxtatildi'), e => xabar(e.message)); return; }
  const [sarlavha, matn] = !ulangan
    ? ['Poko Dok topilmadi', 'Telefon Poko Dok bilan bitta Wi-Fi da boʻlishi kerak. Poko Dok chirogʻi yonmayotgan boʻlsa, unga quvvat kelmayapti.']
    : holat.usb === 0
      ? ['S22 ulanmagan', 'ESP32 platasining «USB» porti hubga, hub esa S22 ga ulangan boʻlsin. «UART» porti S22 uchun ishlamaydi.']
      : holat.usb === 2
        ? ['S22 uxlayapti', 'Istalgan tugmani bossangiz, uygʻonadi.']
        : ['Hammasi joyida', 'Poko Dok va S22 ulangan.'];
  pastki(sarlavha, matn, [['Yopish']]);
}

async function bajar(m, tugma) {
  const t = tugma && setTimeout(() => tugma.setAttribute('aria-busy', 'true'), 220);
  try {
    const r = await sora(m, 45000);
    if (r.skip) xabar(`${r.skip} ta harf yozilmadi. Televizorga faqat lotin harflari yoziladi.`);
    return true;
  } catch (e) {
    xabar(e.message);
    return false;
  } finally {
    clearTimeout(t);
    if (tugma) tugma.removeAttribute('aria-busy');
  }
}

function buyruq(s) {
  const i = s.indexOf(':'), t = s.slice(0, i), k = s.slice(i + 1);
  return t === 'run' ? { t, a: k } : { t, k };
}

for (const b of document.querySelectorAll('[data-t]')) {
  const m = buyruq(b.dataset.t);
  if (!('q' in b.dataset)) { b.addEventListener('click', () => bajar(m, b)); continue; }
  // Bosib turilsa takrorlanadi
  let t = 0;
  const tugat = () => { clearTimeout(t); t = 0; };
  b.addEventListener('pointerdown', e => {
    if (e.button) return;
    bajar(m, null);
    const yana = () => { yubor(m); t = setTimeout(yana, m.t === 'run' ? 420 : 130); };
    tugat();
    t = setTimeout(yana, 450);
  });
  for (const n of ['pointerup', 'pointercancel', 'pointerleave']) b.addEventListener(n, tugat);
  b.addEventListener('click', e => { if (e.detail === 0) bajar(m, null); });   // klaviatura va VoiceOver uchun
}

function tugmalarChiz() {
  const q = $('#qoshimcha'), bor = soz.actions.filter(a => a.show && a.id !== 'youtube');
  q.replaceChildren(...bor.map(a => h('button', { class: 'k', onclick: e => bajar({ t: 'run', a: a.id }, e.currentTarget) }, a.name)));
  q.hidden = !bor.length;
}
$('#k-yt').onclick = e => bajar({ t: 'run', a: 'youtube' }, e.currentTarget);
$('#k-qidir').onclick = () => qidirVaraq();
$('#k-sozlama').onclick = () => sozlamaVaraq();
$('#holat').onclick = holatYordami;
$('#k-quvvat').onclick = () => pastki('S22 quvvati', holat.usb === 0 && !info.relays ? 'S22 hozir ulanmagan, shuning uchun buyruq yetib bormaydi.' : 'Uxlagan S22 istalgan tugmadan ham uygʻonadi.', [
  ['Uygʻotish', () => bajar({ t: 'sys', k: 'WAKE' })],
  ['Uxlatish', () => bajar({ t: 'sys', k: 'SLEEP' })],
  info.relays && ['Quvvat tugmasini bosish', () => bajar({ t: 'pwr', k: 'press' })],
  info.relays && ['Majburan oʻchirish', () => bajar({ t: 'pwr', k: 'hold' })],
  ['Bekor qilish'],
].filter(Boolean));

/* ---------------- Sensorli maydon */
{
  const pad = $('#pad'), m = $('#maydon'), barmoq = new Map();
  let sx = 0, sy = 0, gx = 0, gy = 0, raf = 0, boshi = 0, yurdi = 0, kop = 0, oldingi = 0, sudra = false, tayyor = false, uzoqT = 0, uzoq = false;

  const jonat = () => {
    raf = 0;
    const x = Math.trunc(sx), y = Math.trunc(sy);
    if (x || y) { sx -= x; sy -= y; yubor({ t: 'mv', x, y }); }
    const a = Math.trunc(gx), b = Math.trunc(gy);
    if (a || b) { gx -= a; gy -= b; yubor({ t: 'wh', x: a, y: b }); }
  };
  const rejala = () => { if (!raf) raf = requestAnimationFrame(jonat); };
  const nur = e => { const r = pad.getBoundingClientRect(); pad.style.setProperty('--gx', (e.clientX - r.left) + 'px'); };

  m.addEventListener('touchstart', e => e.preventDefault(), { passive: false });
  m.addEventListener('contextmenu', e => e.preventDefault());
  m.addEventListener('pointerdown', e => {
    if (e.pointerType === 'mouse' && e.button) return;
    try { m.setPointerCapture(e.pointerId); } catch { /* sinovdagi sunʼiy barmoq */ }
    barmoq.set(e.pointerId, { x: e.clientX, y: e.clientY, t: e.timeStamp });
    nur(e);
    pad.classList.add('teg');
    if (barmoq.size === 1) {
      boshi = e.timeStamp; yurdi = sx = sy = 0; kop = 1; uzoq = false;
      tayyor = boshi - oldingi < 280;             // tegib, darrov yana bosib surish = sudrash
      if (!tayyor) uzoqT = setTimeout(() => { if (barmoq.size === 1 && yurdi < 8) { uzoq = true; bajar({ t: 'ck', b: 2 }); } }, 520);
    } else {
      kop = Math.max(kop, barmoq.size); sx = sy = 0;
      clearTimeout(uzoqT);
    }
  });
  m.addEventListener('pointermove', e => {
    const p = barmoq.get(e.pointerId);
    if (!p) return;
    const dx = e.clientX - p.x, dy = e.clientY - p.y, dt = Math.max(e.timeStamp - p.t, 4);
    Object.assign(p, { x: e.clientX, y: e.clientY, t: e.timeStamp });
    yurdi += Math.hypot(dx, dy);
    if (yurdi > 8) clearTimeout(uzoqT);
    nur(e);
    if (uzoq) return;
    if (kop === 1) {
      const g = (soz ? soz.speed : 1.2) * (0.6 + 0.9 * Math.min(Math.hypot(dx, dy) / dt, 1.6));
      sx += dx * g; sy += dy * g;
      // Tegishdagi mayda titrash koʻrsatkichni qoʻzgʻatmaydi, sudrashda esa tugma siljishdan oldin bosiladi
      if (!sudra && (tayyor ? yurdi <= 8 : yurdi <= 4 && e.timeStamp - boshi < 150)) return;
      if (tayyor && !sudra) { sudra = true; yubor({ t: 'bt', b: 1, d: 1 }); }
    } else {
      const y = (soz && !soz.natural ? -1 : 1) / 22 / barmoq.size;
      gx -= dx * y; gy += dy * y;
    }
    rejala();
  });
  const tugadi = (e, bekor) => {
    if (!barmoq.delete(e.pointerId) || barmoq.size) return;
    clearTimeout(uzoqT);
    pad.classList.remove('teg');
    if (raf) { cancelAnimationFrame(raf); jonat(); }
    if (sudra) { sudra = false; yubor({ t: 'bt', b: 1, d: 0 }); }
    else if (!bekor && !uzoq && yurdi < 10 && e.timeStamp - boshi < 420) {
      bajar({ t: 'ck', b: kop === 2 ? 2 : kop > 2 ? 4 : 1 });
      if (kop === 1) oldingi = e.timeStamp;
    }
    if (!$('#ishora').classList.contains('ket') && yurdi > 40) { $('#ishora').classList.add('ket'); xotira('ishora', '1'); }
  };
  m.addEventListener('pointerup', e => tugadi(e, false));
  m.addEventListener('pointercancel', e => tugadi(e, true));
  if (xotira('ishora')) $('#ishora').classList.add('ket');

  // Oʻngdagi tirqishlar: bir barmoq bilan aylantirish, qoʻyib yuborilsa sekinlashib toʻxtaydi
  const ts = $('#tasma'), ic = ts.firstElementChild;
  let kim = null, y0 = 0, t0 = 0, v = 0, surildi = 0, inersiya = 0;
  const aylantir = d => {
    surildi += d;
    ic.style.setProperty('--ty', (surildi % 13) + 'px');
    gy += (soz && !soz.natural ? -d : d) / 16;
    rejala();
  };
  ts.addEventListener('touchstart', e => e.preventDefault(), { passive: false });
  ts.addEventListener('pointerdown', e => {
    if (kim !== null) return;
    kim = e.pointerId; y0 = e.clientY; t0 = e.timeStamp; v = 0;
    cancelAnimationFrame(inersiya);
    try { ts.setPointerCapture(kim); } catch { /* sinovdagi sunʼiy barmoq */ }
    ts.classList.add('teg');
  });
  ts.addEventListener('pointermove', e => {
    if (e.pointerId !== kim) return;
    const d = e.clientY - y0, dt = Math.max(e.timeStamp - t0, 4);
    v = v * 0.6 + d / dt * 0.4;
    y0 = e.clientY; t0 = e.timeStamp;
    aylantir(d);
  });
  const tushdi = e => {
    if (e.pointerId !== kim) return;
    kim = null;
    ts.classList.remove('teg');
    if (e.timeStamp - t0 > 90) v = 0;
    const yur = () => { v *= 0.95; if (Math.abs(v) < 0.05) return; aylantir(v * 16); inersiya = requestAnimationFrame(yur); };
    if (Math.abs(v) > 0.3) yur();
  };
  ts.addEventListener('pointerup', tushdi);
  ts.addEventListener('pointercancel', tushdi);

  // Sichqoncha yoki strelkalar
  const almash = strelka => {
    xotira('strelka', strelka ? '1' : null);
    $('#strelka').hidden = !strelka;
    m.hidden = ts.hidden = strelka;
    $('#ishora').hidden = strelka;
    pad.classList.toggle('strelkali', strelka);
    $('#k-rejim').replaceChildren(svg(strelka ? IKON.kursor : IKON.strelka), strelka ? 'Sichqoncha' : 'Strelkalar');
    $('#k-rejim').onclick = () => almash(!strelka);
  };
  almash(!!xotira('strelka'));
}

/* ---------------- Varaqlar */
const varaqlar = [];
function varaq(orqaga, ichi, markaz) {
  const e = h('section', { class: 'varaq' },
    orqaga !== null && h('div', { class: 'tepa' }, h('button', { onclick: () => yop(e) }, orqaga || 'Yopish')),
    markaz ? h('div', { class: 'markaz' }, ichi) : ichi);
  varaqlar.push(e);
  $('#varaqlar').append(e);
  $('#pult').inert = true;
  return e;
}
function yop(e) {
  const i = varaqlar.indexOf(e);
  if (i < 0) return;
  if (document.activeElement) document.activeElement.blur();
  varaqlar.splice(i, 1);
  e.remove();
  $('#pult').inert = varaqlar.length > 0;
}
function pastki(sarlavha, matn, tugmalar) {
  const ketsin = () => { p.remove(); $('#pult').inert = varaqlar.length > 0; };
  const p = h('div', { class: 'parda', onclick: e => { if (e.target === p) ketsin(); } },
    h('div', { class: 'pastki', role: 'dialog', 'aria-label': sarlavha }, h('h1', {}, sarlavha), matn && h('p', {}, matn),
      tugmalar.map(([nom, ish]) => h('button', { class: 'k', onclick: () => { ketsin(); if (ish) ish(); } }, nom))));
  $('#varaqlar').append(p);
  $('#pult').inert = true;
}
function belgi() {
  const s = document.createElementNS('http://www.w3.org/2000/svg', 'svg'), u = document.createElementNS('http://www.w3.org/2000/svg', 'use');
  s.setAttribute('class', 'yozuv'); s.setAttribute('viewBox', '0 0 165.8 20'); u.setAttribute('href', '#logo'); s.append(u);
  return s;
}
const matnXos = { autocomplete: 'off', autocapitalize: 'off', autocorrect: 'off', spellcheck: 'false' };

let pinVaraq = null;
function pinSora() {
  $('#pult').hidden = false;
  if (pinVaraq) return;
  const i = h('input', { type: 'tel', inputmode: 'numeric', class: 'pin', maxlength: 8, 'aria-label': 'PIN', ...matnXos });
  const x = h('p', { class: 'xato', role: 'alert' });
  const b = h('button', { class: 'katta' }, 'Kirish');
  const kir = () => {
    if (!/^\d{4,8}$/.test(i.value)) { x.textContent = 'PIN 4 tadan 8 tagacha raqam boʻladi.'; return; }
    if (!ws || ws.readyState !== 1) { x.textContent = 'Poko Dok bilan aloqa yoʻq, qayta ulanyapti.'; return; }
    b.disabled = true;
    ws.send(JSON.stringify({ t: 'pin', pin: i.value }));
    setTimeout(() => { b.disabled = false; }, 3000);
  };
  b.onclick = kir;
  i.onkeydown = e => { if (e.key === 'Enter') kir(); };
  pinVaraq = varaq(null, [belgi(), h('h1', {}, 'PIN ni kiriting'), h('p', { style: 'margin:8px 0 20px' }, 'Poko Dok ni birinchi sozlashda oʻzingiz tanlagan raqam.'), i, x, b], true);
  pinVaraq.xato = m => {
    b.disabled = false;
    i.value = '';
    i.focus();
    x.textContent = m.wait ? `Juda koʻp xato urinish. ${m.wait > 90 ? Math.ceil(m.wait / 60) + ' daqiqadan' : m.wait + ' soniyadan'} keyin qayta kiriting.`
      : `PIN toʻgʻri kelmadi. Yana ${m.left} ta urinish qoldi.`;
  };
  i.focus();
}

function qidirVaraq() {
  const eski = JSON.parse(xotira('qidiruv') || '[]');
  const i = h('input', { type: 'text', placeholder: 'Qoʻshiq, video yoki kanal nomi', enterkeyhint: 'search', 'aria-label': 'Matn', ...matnXos });
  const qidir = q => {
    q = q.trim();
    if (!q) { i.focus(); return; }
    xotira('qidiruv', JSON.stringify([q, ...eski.filter(x => x !== q)].slice(0, 6)));
    yop(v);
    bajar({ t: 'run', a: 'yt_search', q }, $('#k-yt'));
  };
  i.onkeydown = e => { if (e.key === 'Enter') qidir(i.value); };
  const v = varaq('', [
    i,
    h('button', { class: 'katta', style: 'margin-top:12px', onclick: () => qidir(i.value) }, 'YouTube da qidirish'),
    h('button', { class: 'k', onclick: async e => { if (i.value && await bajar({ t: 'txt', s: i.value }, e.currentTarget)) i.value = ''; } }, 'Televizorga yozish'),
    h('small', { class: 'izoh' }, 'Matn televizorda tanlangan joyga yoziladi, faqat lotin harflarida. Qidiruvda har qanday harf ishlaydi.'),
    h('div', { class: 'ikki', style: 'margin-top:14px' },
      h('button', { class: 'k', onclick: () => bajar({ t: 'key', k: 'BACKSPACE' }) }, svg(IKON.ochir), 'Oʻchirish'),
      h('button', { class: 'k', onclick: () => bajar({ t: 'key', k: 'ENTER' }) }, svg(IKON.enter), 'Enter')),
    eski.length > 0 && [h('h2', {}, 'Oldingi qidiruvlar'), h('div', { class: 'royxat' }, eski.map(q => h('button', { onclick: () => qidir(q) }, h('span', { class: 'nom' }, q), svg(IKON.ong))))],
  ]);
  for (const s of v.querySelectorAll('.ikki svg')) s.setAttribute('style', 'width:21px;height:21px');
  i.focus();
}

async function saqla() {
  try { await sora({ t: 'cfg', cfg: soz }); return true; } catch (e) { xabar(e.message); return false; }
}

function sozlamaVaraq() {
  if (!soz) { holatYordami(); return; }
  const tez = h('input', { type: 'range', min: 0.5, max: 3, step: 0.1, value: soz.speed, 'aria-label': 'Koʻrsatkich tezligi' });
  const boya = () => tez.style.setProperty('--q', (tez.value - 0.5) / 2.5 * 100 + '%');
  boya();
  tez.oninput = () => { soz.speed = +tez.value; boya(); };
  tez.onchange = saqla;
  const qator = (nom, izoh, ish, ong) => h('button', { onclick: ish }, h('span', { class: 'nom' }, nom, izoh && h('small', {}, izoh)), h('span', { class: 'ong' }, ong || svg(IKON.ong)));
  const yonalish = h('button', { role: 'switch', 'aria-checked': String(soz.natural), onclick: async e => { soz.natural = !soz.natural; e.currentTarget.setAttribute('aria-checked', String(soz.natural)); await saqla(); } },
    h('span', { class: 'nom' }, 'Sahifa barmoq bilan birga yursin', h('small', {}, 'Oʻchirilsa, teskari tomonga aylanadi')), h('i', { class: 'kalit' }));
  const ilova = matchMedia('(display-mode: standalone)').matches || navigator.standalone;
  const kuch = holat.rssi ? (holat.rssi > -60 ? 'yaxshi' : holat.rssi > -72 ? 'oʻrtacha' : 'past') + ` (${holat.rssi} dBm)` : 'nomaʼlum';
  const v = varaq('', [
    h('h1', {}, 'Sozlamalar'),
    h('h2', {}, 'Koʻrsatkich tezligi'), tez,
    h('div', { class: 'royxat' }, yonalish),
    h('h2', {}, 'Tugmalar'),
    h('div', { class: 'royxat' },
      qator('YouTube qanday ochilsin', 'Ochilmasa, boshqa usulni sinab koʻring', () => usulVaraq()),
      qator('Tugmalarni oʻzgartirish', 'Yangi tugma qoʻshish ham shu yerda', () => tugmaRoyxati())),
    !ilova && [h('h2', {}, 'Ilova qilib qoʻyish'),
      h('p', {}, 'Safari da ulashish belgisini bosing (koʻrinmasa, avval «…» ni), keyin «На экран „Домой“» yoki «Add to Home Screen» ni tanlang. Pult ekrandagi belgisidan butun ekranda ochiladi, PIN yana bir marta soʻraladi.')],
    h('h2', {}, 'Qurilma'),
    h('div', { class: 'royxat' },
      qator('PIN ni almashtirish', 'Boshqa telefonlar yangi PIN bilan qayta kiradi', () => pinAlmash()),
      qator('Wi-Fi ni almashtirish', null, () => wifiAlmash()),
      qator('Dasturni yangilash', 'Hozirgi versiya: ' + info.ver, () => yangilaVaraq()),
      h('div', {}, h('span', { class: 'nom' }, 'Manzil'), h('span', { class: 'ong' }, holat.ip || location.hostname)),
      h('div', {}, h('span', { class: 'nom' }, 'Wi-Fi signali'), h('span', { class: 'ong' }, kuch))),
  ]);
  return v;
}

const USUL = {
  brauzer: ['Brauzer orqali', 'Brauzerni ochib, youtube.com ga kiradi', () => ['key META+B', 'wait 1800', 'key CTRL+L', 'wait 300', 'text youtube.com', 'key ENTER']],
  nomi: ['Nomini yozib', 'Ilovalar roʻyxatini ochib, YouTube ni qidiradi', () => ['key META', 'wait 900', 'text youtube', 'wait 900', 'key ENTER']],
  belgi: ['Belgisini bosib', 'Belgi turgan joyni oʻzingiz koʻrsatasiz', (x, y, ikki) => ['key META+ENTER', 'wait 900', `tap ${x} ${y}`, ...(ikki ? ['wait 60', `tap ${x} ${y}`] : [])]],
};
function usulVaraq() {
  const a = soz.actions.find(q => q.id === 'youtube') || { id: 'youtube', name: 'YouTube', show: true, steps: [] };
  const taps = a.steps.filter(s => s.startsWith('tap '));
  let x = 8, y = 20, ikki = taps.length === 2;
  if (taps[0]) [x, y] = taps[0].slice(4).split(' ').map(Number);
  let tanlov = taps[0] ? 'belgi' : Object.keys(USUL).find(k => k !== 'belgi' && USUL[k][2]().join() === a.steps.join()) || '';
  const qadamlar = () => USUL[tanlov][2](+x.toFixed(1), +y.toFixed(1), ikki);

  const nuqta = h('i'), tv = h('div', { class: 'tv', 'aria-label': 'Televizor ekrani' }, nuqta);
  const qoy = () => { nuqta.style.left = x + '%'; nuqta.style.top = y + '%'; };
  const sur = e => {
    const r = tv.getBoundingClientRect(), chek = v => Math.min(99.5, Math.max(0.5, v));
    x = chek((e.clientX - r.left - 3) / (r.width - 6) * 100); y = chek((e.clientY - r.top - 3) / (r.height - 6) * 100);
    qoy();
  };
  tv.onpointerdown = e => { try { tv.setPointerCapture(e.pointerId); } catch { /* sinov */ } sur(e); };
  tv.onpointermove = e => { if (e.buttons || e.pointerType === 'touch') sur(e); };
  qoy();
  const ikkiB = h('button', { role: 'switch', 'aria-checked': String(ikki), onclick: () => { ikki = !ikki; ikkiB.setAttribute('aria-checked', String(ikki)); } },
    h('span', { class: 'nom' }, 'Ikki marta bosish', h('small', {}, 'Bir marta bosilganda belgi faqat tanlansa')), h('i', { class: 'kalit' }));
  const joy = h('div', {}, h('p', { style: 'margin-top:20px' }, 'Bu toʻrtburchak televizor ekrani. Doirani YouTube belgisi turgan joyga suring.'), tv, h('div', { class: 'royxat' }, ikkiB));

  const r = h('div', { class: 'royxat', role: 'radiogroup' }, Object.entries(USUL).map(([k, [nom, izoh]]) =>
    h('button', { role: 'radio', 'data-k': k, onclick: () => { tanlov = k; yangi(); } }, h('i', { class: 'nuqta' }), h('span', { class: 'nom' }, nom, h('small', {}, izoh)))));
  const sina = h('button', { class: 'k', onclick: e => bajar({ t: 'try', steps: qadamlar() }, e.currentTarget) }, 'Televizorda sinab koʻrish');
  const ok = h('button', { class: 'katta', onclick: async () => {
    a.steps = qadamlar();
    if (!soz.actions.includes(a)) soz.actions.unshift(a);
    if (await saqla()) { yop(v); xabar('Saqlandi'); }
  } }, 'Saqlash');
  const yangi = () => {
    for (const b of r.children) b.setAttribute('aria-checked', String(b.dataset.k === tanlov));
    joy.hidden = tanlov !== 'belgi';
    sina.disabled = ok.disabled = !tanlov;
  };
  const v = varaq('Orqaga', [h('h1', {}, 'YouTube qanday ochilsin'), h('p', { style: 'margin-top:8px' }, 'Usulni tanlab, televizorda sinang. Ishlaganini saqlang.'), r, joy, sina, ok]);
  yangi();
}

function tugmaRoyxati() {
  const r = h('div', { class: 'royxat' });
  const toldir = () => r.replaceChildren(...soz.actions.map(a => h('button', { onclick: () => tugmaTahrir(a, toldir) },
    h('span', { class: 'nom' }, a.name, h('small', {}, a.show ? 'Pultda koʻrinadi' : 'Pult ichida ishlatiladi')), svg(IKON.ong))));
  toldir();
  varaq('Orqaga', [h('h1', {}, 'Tugmalar'), h('div', { style: 'margin-top:16px' }, r),
    h('button', { class: 'k', onclick: () => tugmaTahrir(null, toldir) }, 'Yangi tugma')]);
}

const ICHKI = ['youtube', 'yt_search', 'back10', 'fwd10', 'full', 'home', 'back', 'apps'];
function tugmaTahrir(a, keyin) {
  const nom = h('input', { type: 'text', maxlength: 30, value: a ? a.name : '', ...matnXos });
  const q = h('textarea', { rows: 7, value: a ? a.steps.join('\n') : 'key META\nwait 900\ntext netflix\nwait 900\nkey ENTER', ...matnXos });
  const kor = h('button', { role: 'switch', 'aria-checked': String(a ? a.show : true), onclick: () => kor.setAttribute('aria-checked', String(kor.getAttribute('aria-checked') !== 'true')) },
    h('span', { class: 'nom' }, 'Pultda koʻrinsin'), h('i', { class: 'kalit' }));
  const qatorlar = () => q.value.split('\n').map(s => s.trim()).filter(Boolean);
  const saqlab = async yangi => {
    const eski = soz.actions;
    soz.actions = yangi;
    if (await saqla()) { yop(v); keyin(); xabar('Saqlandi'); } else soz.actions = eski;
  };
  const v = varaq('Orqaga', [
    h('h1', {}, a ? a.name : 'Yangi tugma'),
    h('label', { class: 'maydoncha' }, h('span', {}, 'Nomi'), nom),
    h('label', { class: 'maydoncha' }, h('span', {}, 'Nima qilsin'), q),
    h('small', { class: 'izoh' }, 'Har bir qatorda bitta qadam: key CTRL+L (tugma), text salom (matn), wait 500 (kutish, millisekund), tap 50 90 (ekranning shu foizini bosish), media PLAY, click, wheel -3.'),
    !ICHKI.includes(a && a.id) && h('div', { class: 'royxat', style: 'margin-top:14px' }, kor),
    h('button', { class: 'k', onclick: e => bajar({ t: 'try', steps: qatorlar() }, e.currentTarget) }, 'Televizorda sinab koʻrish'),
    h('button', { class: 'katta', onclick: () => {
      if (!nom.value.trim()) { nom.focus(); xabar('Tugmaga nom bering.'); return; }
      const t = { id: a ? a.id : 't' + Date.now().toString(36), name: nom.value.trim(), show: ICHKI.includes(a && a.id) ? a.show : kor.getAttribute('aria-checked') === 'true', steps: qatorlar() };
      saqlab(a ? soz.actions.map(z => (z === a ? t : z)) : [...soz.actions, t]);
    } }, 'Saqlash'),
    a && !ICHKI.includes(a.id) && h('button', { class: 'k', style: 'color:var(--qizil)', onclick: () => pastki(`«${a.name}» oʻchirilsinmi?`, '', [['Oʻchirish', () => saqlab(soz.actions.filter(z => z !== a))], ['Bekor qilish']]) }, 'Tugmani oʻchirish'),
  ]);
}

function pinAlmash() {
  const xos = { type: 'tel', inputmode: 'numeric', class: 'pin', maxlength: 8, ...matnXos };
  const e1 = h('input', xos), e2 = h('input', xos), x = h('p', { class: 'xato', role: 'alert' });
  const v = varaq('Orqaga', [h('h1', {}, 'PIN ni almashtirish'),
    h('label', { class: 'maydoncha' }, h('span', {}, 'Hozirgi PIN'), e1),
    h('label', { class: 'maydoncha' }, h('span', {}, 'Yangi PIN'), e2, h('small', {}, '4 tadan 8 tagacha raqam')), x,
    h('button', { class: 'katta', onclick: async () => {
      try { await sora({ t: 'pinset', old: e1.value, new: e2.value }); yop(v); xabar('PIN almashtirildi'); } catch (e) { x.textContent = e.message; }
    } }, 'Almashtirish')]);
  e1.focus();
}

async function api(manzil, ish = {}) {
  let r;
  try { r = await fetch(manzil, { cache: 'no-store', ...ish, headers: { 'X-Key': kalit } }); } catch { throw new Error('Poko Dok bilan aloqa yoʻq.'); }
  const j = await r.json().catch(() => ({}));
  if (!r.ok) throw new Error(j.err || 'Xatolik: ' + r.status);
  return j;
}

function wifiAlmash() {
  pastki('Wi-Fi almashtirilsinmi?', 'Wi-Fi va PIN oʻchadi, Poko Dok qayta yoqilib, «Poko-Dok» nomli oʻz tarmogʻini ochadi (paroli pokodok1). Tugmalar saqlanib qoladi.', [
    ['Almashtirish', async () => {
      try {
        await api('/api/reset', { method: 'POST' });
        kalit = ''; xotira('kalit', null);
        varaq(null, [h('h1', {}, 'Endi «Poko-Dok» tarmogʻiga ulaning'), h('p', { style: 'margin-top:10px' }, 'Telefon Sozlamalari, Wi-Fi boʻlimida «Poko-Dok» ni tanlang. Paroli: pokodok1. Sozlash sahifasi oʻzi ochiladi.')], true);
      } catch (e) { xabar(e.message); }
    }], ['Bekor qilish']]);
}

function yangilaVaraq() {
  const f = h('input', { type: 'file', hidden: true }), x = h('p', { class: 'xato', role: 'alert' });
  const b = h('button', { class: 'katta', onclick: () => f.click() }, 'Faylni tanlash');
  f.onchange = () => {
    const fayl = f.files[0];
    if (!fayl) return;
    const r = new XMLHttpRequest();
    const tugadi = xato => { b.disabled = false; b.textContent = 'Faylni tanlash'; f.value = ''; x.textContent = xato; };
    b.disabled = true;
    x.textContent = '';
    r.open('POST', '/api/update');
    r.setRequestHeader('X-Key', kalit);
    r.upload.onprogress = e => { b.textContent = `Yuklanyapti: ${Math.round(e.loaded / e.total * 100)}%`; };
    r.onload = () => {
      let j = {};
      try { j = JSON.parse(r.responseText); } catch { /* javobsiz uzildi */ }
      if (r.status !== 200) return tugadi(j.err || 'Yangilab boʻlmadi, qayta urinib koʻring.');
      yop(v);
      xabar('Yangilandi. Poko Dok qayta yoqilyapti, 10 soniyadan keyin ulanadi.');
    };
    r.onerror = () => tugadi('Aloqa uzilib qoldi, qayta urinib koʻring.');
    r.send(fayl);
  };
  const v = varaq('Orqaga', [h('h1', {}, 'Dasturni yangilash'), h('p', { style: 'margin-top:8px' }, `Hozirgi versiya: ${info.ver}. Nomi «yangilash» bilan tugaydigan .bin faylni tanlang. Yangi versiya ishlamasa, Poko Dok oʻzi eskisiga qaytadi.`), f, x, b]);
}

/* ---------------- Birinchi sozlash */
function sozlash(j) {
  let tarmoq = null;
  const r = h('div', { class: 'royxat' }, h('div', {}, h('span', { class: 'nom' }, 'Qidirilyapti…')));
  const par = h('input', { type: 'text', 'aria-label': 'Wi-Fi paroli', ...matnXos }), pin = h('input', { type: 'tel', inputmode: 'numeric', class: 'pin', maxlength: 8, 'aria-label': 'PIN', ...matnXos });
  const x = h('p', { class: 'xato', role: 'alert' }), b = h('button', { class: 'katta' }, 'Ulash');
  const parM = h('label', { class: 'maydoncha' }, h('span', {}, 'Wi-Fi paroli'), par);
  const nomi = h('input', { type: 'text', maxlength: 32, 'aria-label': 'Wi-Fi nomi', ...matnXos }), nomM = h('label', { class: 'maydoncha' }, h('span', {}, 'Wi-Fi nomi'), nomi);
  const pinM = h('label', { class: 'maydoncha' }, h('span', {}, 'Pult uchun PIN oʻylab toping'), pin, h('small', {}, '4 tadan 8 tagacha raqam. Begona odam televizoringizni boshqara olmasligi uchun kerak.'));
  const ikkinchi = h('div', { hidden: true }, nomM, parM, !j.pin && pinM, x, b);
  const qidir = async () => {
    try {
      const { list } = await api('/api/scan');
      const kuch = s => (s > -60 ? 3 : s > -75 ? 2 : 1);
      list.push({ boshqa: true, lock: true });
      r.replaceChildren(...list.map(t => h('button', { role: 'radio', 'aria-checked': 'false', onclick: e => {
        tarmoq = t;
        for (const q of r.children) q.setAttribute('aria-checked', String(q === e.currentTarget));
        ikkinchi.hidden = false;
        parM.hidden = !t.lock;
        nomM.hidden = !t.boshqa;
        x.textContent = '';
        (t.boshqa ? nomi : t.lock ? par : pin).focus();
      } }, h('i', { class: 'nuqta' }), t.boshqa ? h('span', { class: 'nom' }, 'Roʻyxatda yoʻq tarmoq', h('small', {}, 'Nomini oʻzingiz yozasiz')) : [h('span', { class: 'nom' }, t.ssid),
        h('span', { class: 'ong' }, t.lock && svg(IKON.qulf), h('i', { class: 'signal', 'data-n': kuch(t.rssi) }, h('i'), h('i'), h('i')))])));
      if (list.length < 2) r.firstChild.before(h('div', {}, h('span', { class: 'nom' }, 'Tarmoq topilmadi', h('small', {}, 'Router yoniq va yaqin ekanini tekshirib, qayta qidiring.'))));
    } catch (e) { r.replaceChildren(h('div', {}, h('span', { class: 'nom' }, e.message))); }
  };
  const v = varaq(null, [belgi(), h('h1', { style: 'margin-top:26px' }, 'Poko Dok ni uy Wi-Fi siga ulang'),
    h('p', { style: 'margin-top:8px' }, 'Uydagi tarmoqni tanlang. Tarmoq 2.4 GHz da ishlashi kerak, 5 GHz lisi roʻyxatda chiqmaydi.'),
    h('div', { style: 'margin-top:18px' }, r), h('button', { class: 'k', onclick: qidir }, 'Qayta qidirish'), ikkinchi]);
  $('.yozuv', v).setAttribute('style', 'position:static;fill:#8bcd22;margin-top:14px');
  b.onclick = async () => {
    x.textContent = '';
    if (!j.pin && !/^\d{4,8}$/.test(pin.value)) { x.textContent = 'PIN 4 tadan 8 tagacha raqam boʻlsin.'; pin.focus(); return; }
    const ssid = tarmoq.boshqa ? nomi.value.trim() : tarmoq.ssid;
    if (!ssid) { x.textContent = 'Wi-Fi nomini yozing.'; nomi.focus(); return; }
    if (tarmoq.lock && !tarmoq.boshqa && !par.value) { x.textContent = 'Wi-Fi parolini yozing.'; par.focus(); return; }
    b.disabled = true;
    try { await api('/api/wifi', { method: 'POST', body: JSON.stringify({ ssid, pass: tarmoq.lock ? par.value : '', pin: pin.value }) }); }
    catch (e) { x.textContent = e.message; b.disabled = false; return; }
    const w = varaq(null, [h('i', { class: 'aylana' }), h('h1', {}, `«${ssid}» ga ulanyapti`),
      h('p', { style: 'margin-top:10px' }, 'Yarim daqiqagacha ketadi. Telefon «Poko-Dok» tarmogʻidan chiqib qolsa, unga qayta ulaning.')], true);
    for (let i = 0; i < 90; ++i) {
      await kut(1000);
      let n;
      try { n = await api('/api/info'); } catch { continue; }
      if (n.phase === 'failed') { yop(w); x.textContent = n.err; b.disabled = false; x.scrollIntoView({ block: 'center' }); return; }
      if (n.phase === 'online') { yop(w); yop(v); return tayyor(ssid, n.ip); }
    }
    yop(w);
    x.textContent = 'Poko Dok dan javob kelmadi. Uni oʻchirib yoqing va qayta urinib koʻring.';
    b.disabled = false;
  };
  qidir();
}

function tayyor(ssid, ip) {
  varaq(null, [h('h1', {}, 'Poko Dok ulandi'),
    h('p', { style: 'margin-top:12px' }, `Endi telefonni «${ssid}» tarmogʻiga qaytaring va Safari da shu manzilni oching:`),
    h('span', { class: 'manzil' }, 'pokodok.local'),
    h('p', {}, 'Ochilmasa, mana buni yozing: ', h('b', { style: 'color:var(--matn);-webkit-user-select:all;user-select:all' }, ip))], true);
}

/* ---------------- Boshlanish */
async function boshla() {
  let j = { pin: true };
  if (!window.POKO_DEMO) try { j = await api('/api/info'); } catch { /* pult oʻzi qayta ulanadi */ }
  if (!j.pin) { sozlash(j); return; }
  $('#pult').hidden = false;
  if (j.setup && j.phase !== 'online') setTimeout(() => xabar('Uy Wi-Fi siga ulanmagan. Almashtirish: Sozlamalar, Wi-Fi.'), 1500);
  ulan();
}
boshla();
