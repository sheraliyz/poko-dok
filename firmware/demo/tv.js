'use strict';
/* Namuna: haqiqiy qurilma oʻrnida ishlaydigan soxta Poko Dok va televizor.
   Pult kodi oʻzgarmagan, u shu yerga WebSocket oʻrniga ulanadi. */
{
const q = s => document.querySelector(s), esc = s => s.replace(/[&<>"']/g, c => `&#${c.charCodeAt(0)};`);
const cfg = CFG_JSON;
const sv = (ich, fon) => `<svg viewBox="0 0 160 90" preserveAspectRatio="xMidYMid slice"><defs><linearGradient id="g${++sv.n}" x1="0" y1="0" x2="0" y2="1"><stop offset="0" stop-color="${fon[0]}"/><stop offset="1" stop-color="${fon[1]}"/></linearGradient></defs><path fill="url(#g${sv.n})" d="M0 0h160v90H0z"/>${ich}</svg>`;
sv.n = 0;
const uy = (x, y, w, r) => `<path fill="${r}" d="M${x} ${y}h${w}v90h-${w}z"/>` + Array.from({ length: Math.floor((86 - y) / 8) }, (_, i) => Array.from({ length: Math.floor(w / 6) }, (_, j) => (i * 7 + j * 5 + x) % 3 ? `<path fill="#ffd98a" d="M${x + 2 + j * 6} ${y + 4 + i * 8}h3v4h-3z"/>` : '').join('')).join('');
const SAHNA = {
  tog: () => sv('<circle cx="112" cy="34" r="11" fill="#fff3c9"/><path fill="#8d86b8" d="M0 62l26-24 20 15 28-31 30 30 22-17 34 27v28H0z"/><path fill="#f7f3ff" d="M74 22l11 11-6 1-4-3-5 5-4-5z"/><path fill="#51588d" d="M0 74l34-22 26 17 30-24 34 26 36-15v34H0z"/><path fill="#273257" d="M0 84l40-14 44 12 42-13 34 11v10H0z"/>', ['#f7b27a', '#f6dcc0']),
  dengiz: () => sv('<circle cx="80" cy="42" r="14" fill="#fff0b8"/><path fill="#0f7d92" d="M0 48h160v42H0z"/><path fill="#ffe9a8" opacity=".75" d="M70 50h20l3 5H67zM64 60h32l4 5H60zM56 72h48l6 7H50z"/><path fill="#0b5f73" d="M0 66q20-6 40 0t40 0 40 0 40 0v24H0z" opacity=".6"/><path fill="#f7f7f0" d="M118 47l3-20 13 17zM114 47h24l-4 6h-16z"/>', ['#3bb6c9', '#ffd9a0']),
  shahar: () => sv('<circle cx="128" cy="18" r="8" fill="#f3ecd2"/>' + uy(4, 42, 22, '#1d2750') + uy(30, 26, 18, '#26326a') + uy(52, 50, 26, '#1a2348') + uy(82, 18, 20, '#2b3876') + uy(106, 40, 24, '#1d2750') + uy(134, 32, 20, '#232f62'), ['#141c44', '#6a4a86']),
  palov: () => sv('<circle cx="80" cy="47" r="40" fill="#5b2f1b" opacity=".35"/><circle cx="80" cy="45" r="39" fill="#f4f1e8"/><circle cx="80" cy="45" r="33" fill="#2f6db0"/><circle cx="80" cy="45" r="30" fill="#f4f1e8"/><path fill="#e9b949" d="M54 47q2-24 27-24t26 24q-3 20-27 20T54 47z"/><path stroke="#e8772e" stroke-width="2.6" stroke-linecap="round" d="M64 40l8 3M76 33l9 1M92 38l6 6M68 54l9-2M84 58l9-3M88 47l7 2M71 47l6-4"/><path fill="#7a3f22" d="M74 38q8-6 14 0t-2 10q-9 3-13-3zM88 52q6-3 8 2t-6 6-6-4z"/><circle cx="66" cy="60" r="3.4" fill="#f7efe0"/>', ['#b0623a', '#8b4526']),
  futbol: () => sv(Array.from({ length: 5 }, (_, i) => `<path fill="#2f9d4b" d="M${i * 32} 0h16v90h-16z"/>`).join('') + '<path fill="none" stroke="#fff" stroke-width="1.6" d="M80 0v90M80 25a20 20 0 1 0 .1 0M0 20h24v50H0M160 20h-24v50h24"/><circle cx="103" cy="52" r="6" fill="#fff"/><path fill="#1b1b1b" d="M103 49l3 2-1 3.4h-4L100 51z"/>', ['#278a40', '#278a40']),
  gitara: () => sv('<path fill="#7b3f1d" d="M42 90q-20-18-4-38 11-13 26-6 10 4 18-2 14-10 24 6 9 16-6 27-5 4-6 13z"/><path fill="#d98d43" d="M46 90q-17-16-3-34 9-11 21-5 12 5 21-1 11-7 18 5 7 13-6 22-6 5-7 13z"/><circle cx="74" cy="65" r="9" fill="#3a1c0c"/><path fill="#3a1c0c" d="M76 60L142 6l6 7-67 55z"/><path stroke="#f7e3bf" stroke-width=".7" d="M60 78L143 8M62 80L145 10M64 82L147 12"/>', ['#f0c27a', '#c9743c']),
  registon: () => sv([12, 60, 108].map((x, i) => `<path fill="#c99a5b" d="M${x} ${i === 1 ? 26 : 32}h40v60h-40z"/><path fill="#1f7fa8" d="M${x + 4} ${i === 1 ? 30 : 36}h32v54h-32z"/><path fill="#5d3f22" d="M${x + 10} 90V${i === 1 ? 56 : 58}q0-13 10-18 10 5 10 18v32z"/>`).join('') + '<path fill="#22a0bd" d="M4 40q4-9 8 0v50H4zM148 40q4-9 8 0v50h-8zM52 44q4-8 8 0v46h-8zM100 44q4-8 8 0v46h-8z"/>', ['#7cc0ea', '#f3e3c3']),
  yomgir: () => sv('<path fill="#27434a" d="M0 60q30-22 60-6t60-8 40 6v38H0z"/><path fill="#182c33" d="M0 74q40-14 80-2t80-4v22H0z"/>' + Array.from({ length: 34 }, (_, i) => `<path stroke="#bfe0e6" stroke-width=".8" opacity=".7" d="M${(i * 37) % 160} ${(i * 23) % 84}l-2.5 8"/>`).join('') + '<path fill="none" stroke="#0e1a1f" stroke-width="5" d="M2 2h156v86H2zM80 2v86"/>', ['#5f8790', '#365560']),
  kosmos: () => sv(Array.from({ length: 40 }, (_, i) => `<circle cx="${(i * 47) % 160}" cy="${(i * 29) % 90}" r="${i % 3 ? .6 : 1}" fill="#fff"/>`).join('') + '<circle cx="98" cy="48" r="24" fill="#e39a5b"/><path fill="#c9753f" d="M75 42q22 8 46-3l1 7q-24 10-48 3zM78 59q20 6 41-3l-4 8q-17 6-33 1z"/><path fill="none" stroke="#f3d9a6" stroke-width="3" d="M62 60q30 6 74-24"/>', ['#0a0d24', '#28164a']),
};
const VIDEO = [['Chimyon togʻlarida bir kun', '24:10', 'tog'], ['Dengiz toʻlqini, uyqu uchun', '58:00', 'dengiz'], ['Tungi shahar sayri', '31:42', 'shahar'], ['Toʻy oshi, toʻliq retsept', '18:25', 'palov'], ['Oyning eng chiroyli gollari', '9:06', 'futbol'], ['Gitara darsi, 1-qism', '14:33', 'gitara'], ['Registon maydoni tarixi', '27:51', 'registon'], ['Yomgʻir ovozi, 1 soat', '60:00', 'yomgir'], ['Quyosh tizimiga sayohat', '42:17', 'kosmos']];
const RANG = { tog: '246,190,140', dengiz: '60,182,201', shahar: '106,74,134', palov: '176,98,58', futbol: '60,180,90', gitara: '224,160,90', registon: '124,192,234', yomgir: '95,135,144', kosmos: '90,60,150' };
const I = { yt: 'M7 4l13 8-13 8z', br: 'M12 2a10 10 0 1 0 0 20 10 10 0 0 0 0-20zm0 3a7 7 0 0 1 6 3.4h-6A3.6 3.6 0 0 0 8.7 10L6.9 7.2A7 7 0 0 1 12 5zm0 4.9a2.1 2.1 0 1 1 0 4.2 2.1 2.1 0 0 1 0-4.2zM5.6 9.2L8.9 14a3.6 3.6 0 0 0 3.4 1.6L10.600 18.900A7 7 0 0 1 5.600 9.200z', fl: 'M3 5h7l2 3h9v11H3z' };
const ik = (k, g) => `<div class="ilova ${k}" data-g="${g}"><svg viewBox="0 0 24 24"><path d="${I[k]}"/></svg></div>`;

let x = 50, y = 60, ovoz = 40, ovozT, band = false, tanl = -1, siljish = 0;
let app = 'stol', bet = { t: 'bosh' }, manzil = '', fokus = false, izla = null, tarix = [], ochilgan = [];
const ek = q('#ekran'), kur = q('#kursor');

function sahifa() {
  if (bet.t === 'vid') return kino();
  if (bet.t === 'bosh') return '';
  const r = bet.t === 'nat' ? [...VIDEO].sort((a, b) => mos(b, bet.q) - mos(a, bet.q)) : VIDEO;
  return `<div class="tarkib" style="transform:translateY(${-siljish}cqw)">${bet.t === 'nat' ? `<h3>«${esc(bet.q)}» boʻyicha topildi</h3>` : ''}<div class="tur">${r.map(v => `<div data-g="v${VIDEO.indexOf(v)}"><div class="rasm">${SAHNA[v[2]]()}<i>${v[1]}</i></div><p>${v[0]}</p></div>`).join('')}</div></div>`;
}
const mos = (v, s) => s.toLowerCase().split(/\s+/).filter(z => z.length > 2 && v[0].toLowerCase().includes(z)).length;
const vaqt = s => `${Math.floor(s / 60)}:${String(Math.floor(s % 60)).padStart(2, '0')}`;
const uzun = v => { const [m, s] = v[1].split(':').map(Number); return m * 60 + s; };
function kino() {
  const v = VIDEO[bet.i];
  return `<div class="film ${bet.on ? 'on' : ''}" data-g="ijro">${SAHNA[v[2]]()}<div class="toxta"><svg viewBox="0 0 24 24"><path d="${I.yt}"/></svg></div><div class="past"><b><span>${v[0]}</span><span id="vq"></span></b><div class="chiziqcha"><i id="chq"></i></div></div></div>`;
}
function chiz() {
  const v = bet.t === 'vid' && app === 'br' ? VIDEO[bet.i][2] : '';
  q('#tv').style.setProperty('--shu', RANG[v] || '60,90,140');
  const dok = `<div class="dok">${ik('yt', 'yt')}${ik('br', 'br')}${ik('fl', 'fl')}<time>${new Date().toLocaleTimeString('uz', { hour: '2-digit', minute: '2-digit', hour12: false })}</time></div>`;
  let h = `<div class="stol"><svg viewBox="0 0 160 90" preserveAspectRatio="none"><path fill="#fff" opacity=".07" d="M0 70Q50 30 90 52t70-34v72H0z"/><path fill="#0d1730" opacity=".35" d="M0 84q44-26 84-10t76-18v34H0z"/></svg>${dok}</div>`;
  if (app === 'br' && bet.t === 'vid' && bet.full) h = `<div>${kino()}</div>`;
  else if (app === 'br') h += `<div><div class="oynacha"><div class="manzilq"><div class="${fokus ? 'fokus' : ''}">${esc(manzil) || (fokus ? '' : 'Manzil yoki qidiruv')}</div></div><div class="tana">${sahifa()}</div></div></div>`;
  else if (app === 'fl') h += `<div><div class="oynacha"><div class="manzilq"><span>Fayllar</span></div><div class="papka">${['Rasmlar', 'Videolar', 'Musiqa', 'Yuklamalar'].map(n => `<div><svg viewBox="0 0 24 24"><path d="${I.fl}"/></svg>${n}</div>`).join('')}</div></div></div>`;
  if (app === 'oyna') h += `<div class="kartalar">${ochilgan.length ? ochilgan.map(a => `<div data-g="${a === 'br' ? 'davom' : 'fl'}"><div class="rasm">${a === 'br' ? (bet.t === 'vid' ? SAHNA[VIDEO[bet.i][2]]() : ik('br', 'davom')) : ik('fl', 'fl')}</div>${a === 'br' ? 'Brauzer' : 'Fayllar'}</div>`).join('') : 'Ochiq ilova yoʻq'}</div>`;
  if (izla !== null) h += `<div class="izla"><div>${esc(izla)}</div></div>`;
  ek.innerHTML = h;
  vaqtChiz(); ustida();
}
function vaqtChiz() {
  const a = q('#vq'), v = VIDEO[bet.i];
  if (!a) return;
  a.textContent = `${vaqt(bet.s)} / ${v[1]}`; q('#chq').style.width = bet.s / uzun(v) * 100 + '%';
}
const tagida = () => { const r = ek.getBoundingClientRect(); for (const e of document.elementsFromPoint(r.left + r.width * x / 100, r.top + r.height * y / 100)) { const g = e.closest('#ekran [data-g]'); if (g) return g; } return null; };
function ustida() {
  for (const e of ek.querySelectorAll('.ust')) e.classList.remove('ust');
  const g = tanl >= 0 ? ek.querySelectorAll('.tur [data-g]')[tanl] : tagida();
  if (g && g.dataset.g !== 'ijro') g.classList.add('ust');
}
function yur(dx, dy) {
  const r = ek.getBoundingClientRect(), k = 1920 / r.width;   // televizorda 1920 nuqta
  x = Math.min(99.5, Math.max(0, x + dx * 1.6 / k / r.width * 100)); y = Math.min(99, Math.max(0, y + dy * 1.6 / k / r.height * 100));
  kur.style.left = x + '%'; kur.style.top = y + '%'; tanl = -1; ustida();
}
function ochilsin(a) { app = a; izla = null; if (a === 'br' || a === 'fl') ochilgan = [a, ...ochilgan.filter(z => z !== a)]; }
function ot(b, m) { tarix.push([bet, manzil]); bet = b; manzil = m; siljish = 0; tanl = -1; fokus = false; }
function harakat(g) {
  if (g === 'yt') { ochilsin('br'); ot({ t: 'yt' }, 'youtube.com'); } else if (g === 'br') { ochilsin('br'); ot({ t: 'bosh' }, ''); } else if (g === 'fl') ochilsin('fl'); else if (g === 'davom') ochilsin('br');
  else if (g === 'ijro') bet.on = !bet.on;
  else if (g[0] === 'v') ot({ t: 'vid', i: +g.slice(1), s: 0, on: true, full: false }, 'youtube.com/watch');
}
function bos(b) {
  if (b === 2) return;
  if (b === 4) return tugma('ENTER');
  const g = tagida();
  if (izla !== null && !g) izla = null; else if (g) harakat(g.dataset.g);
  chiz();
}
function kir(m) {
  const s = m.trim(), n = s.match(/^youtube\.com\/results\?search_query=(.*)$/);
  if (n) ot({ t: 'nat', q: n[1] }, s); else if (/youtube\.com/.test(s)) ot({ t: 'yt' }, s); else if (s) ot({ t: 'nat', q: s }, s);
}
function tugma(k) {
  const kino = app === 'br' && bet.t === 'vid' && !fokus && izla === null, tur = ek.querySelectorAll('.tur [data-g]').length;
  if (k === 'META+B') { ochilsin('br'); ot({ t: 'bosh' }, ''); }
  else if (k === 'META') izla = izla === null ? '' : null;
  else if (k === 'META+ENTER') { izla = null; app = 'stol'; }
  else if (k === 'META+TAB') { izla = null; app = 'oyna'; }
  else if (k === 'CTRL+L') { if (app === 'br') { fokus = true; manzil = ''; if (bet.full) bet.full = false; } }
  else if (k === 'ENTER') {
    if (izla !== null) { const s = izla.toLowerCase(); izla = null; if (/you/.test(s)) harakat('yt'); else if (/file|fayl/.test(s)) harakat('fl'); else if (/bra|chrome|internet/.test(s)) harakat('br'); }
    else if (fokus) kir(manzil); else if (tanl >= 0) harakat(ek.querySelectorAll('.tur [data-g]')[tanl].dataset.g);
  }
  else if (k === 'BACKSPACE') { if (izla) izla = izla.slice(0, -1); else if (fokus) manzil = manzil.slice(0, -1); }
  else if (k === 'ESC') { if (izla !== null) izla = null; else if (bet.full) bet.full = false; }
  else if (kino && k === 'F') bet.full = !bet.full;
  else if (kino && (k === 'J' || k === 'L' || k === 'LEFT' || k === 'RIGHT')) bet.s = Math.min(uzun(VIDEO[bet.i]), Math.max(0, bet.s + (k === 'J' ? -10 : k === 'L' ? 10 : k === 'LEFT' ? -5 : 5)));
  else if (kino && (k === 'SPACE' || k === 'K')) bet.on = !bet.on;
  else if (kino && (k === 'UP' || k === 'DOWN')) media(k === 'UP' ? 'VOL_UP' : 'VOL_DOWN');
  else if (tur && /^(UP|DOWN|LEFT|RIGHT)$/.test(k)) { tanl = tanl < 0 ? 0 : Math.min(tur - 1, Math.max(0, tanl + { UP: -3, DOWN: 3, LEFT: -1, RIGHT: 1 }[k])); siljish = Math.max(0, Math.floor(tanl / 3) - 1) * 26; }
  chiz();
}
function media(k) {
  if (k === 'VOL_UP' || k === 'VOL_DOWN' || k === 'MUTE') {
    ovoz = k === 'MUTE' ? 0 : Math.min(100, Math.max(0, ovoz + (k === 'VOL_UP' ? 6 : -6)));
    q('#ovoz i').style.height = ovoz + '%'; q('#ovoz').className = 'bor'; clearTimeout(ovozT); ovozT = setTimeout(() => { q('#ovoz').className = ''; }, 1400); return;
  }
  if (k === 'PLAY' && bet.t === 'vid') bet.on = !bet.on;
  else if (k === 'HOME') { app = 'stol'; izla = null; }
  else if (k === 'BACK') { if (izla !== null) izla = null; else if (app === 'oyna') app = 'stol'; else if (bet.full) bet.full = false; else if (app === 'br' && tarix.length && tarix.at(-1)[0].t !== 'bosh') [bet, manzil] = tarix.pop(); else app = 'stol'; siljish = 0; }
  chiz();
}
function yoz(s) { if (izla !== null) izla += s; else if (fokus) manzil += s; chiz(); }
function aylan(n) { if (app !== 'br' || bet.t === 'vid' || bet.t === 'bosh') return; siljish = Math.min(38, Math.max(0, siljish - n * 5)); const t = ek.querySelector('.tarkib'); if (t) t.style.transform = `translateY(${-siljish}cqw)`; setTimeout(ustida, 180); }

/* Tugma qadamlari: haqiqiy qurilmadagi kabi navbat bilan bajariladi */
const uyqu = ms => new Promise(r => setTimeout(r, ms));
async function bajar(qadamlar, savol) {
  for (const s of qadamlar) {
    const [b, ...r] = s.split(' '), a = r.join(' ').replaceAll('{q}', savol || '');
    if (b === 'wait') await uyqu(Math.min(+a, 10000));
    else if (b === 'key') { tugma(a.toUpperCase()); await uyqu(40); }
    else if (b === 'text' || b === 'url') for (const h of a) { yoz(h); await uyqu(22); }
    else if (b === 'media') media(a.toUpperCase());
    else if (b === 'tap' || b === 'hold') { [x, y] = a.split(' ').map(Number); kur.style.left = x + '%'; kur.style.top = y + '%'; bos(1); await uyqu(80); }
    else if (b === 'click') bos(1);
    else if (b === 'wheel') aylan(+a);
    else if (b === 'move') yur(...a.split(' ').map(Number));
  }
}
const QADAM = /^(key|text|url|media|system|wait|tap|hold|swipe|move|click|wheel)( |$)/;

window.POKO_DEMO = () => {
  const ber = m => setTimeout(() => { if (s.readyState === 1 && s.onmessage) s.onmessage({ data: JSON.stringify(m) }); }, 25);
  const holat = () => ber({ t: 'st', usb: 1, busy: band, rssi: -51, ip: '192.168.1.57' });
  const ish = async (id, qadamlar, savol) => { if (band) return ber({ t: 'err', id, err: 'Oldingi buyruq hali tugamadi.' }); band = true; if (qadamlar.length > 1) holat(); await bajar(qadamlar, savol); band = false; ber({ t: 'done', id }); holat(); };
  const s = { readyState: 0, close() { s.readyState = 3; clearInterval(soat); }, send(j) {
    const m = JSON.parse(j), { id } = m;
    if (m.t === 'hello') { ber({ t: 'hello', ok: true, ver: '1.0.0', board: 'devkit', relays: false, cfg }); holat(); }
    else if (m.t === 'mv') yur(m.x, m.y);
    else if (m.t === 'wh') aylan(m.y);
    else if (m.t === 'ck') { bos(m.b); ber({ t: 'done', id }); }
    else if (m.t === 'key') { tugma(m.k); ber({ t: 'done', id }); }
    else if (m.t === 'med') { media(m.k); ber({ t: 'done', id }); }
    else if (m.t === 'txt') { yoz(m.s); if (m.enter) tugma('ENTER'); ber({ t: 'done', id }); }
    else if (m.t === 'run') ish(id, (cfg.actions.find(a => a.id === m.a) || { steps: [] }).steps, m.q);
    else if (m.t === 'try') { const i = m.steps.findIndex(z => !QADAM.test(z)); if (i < 0) ish(id, m.steps, m.q); else ber({ t: 'err', id, err: `${i + 1}-qator tushunarsiz: ${m.steps[i]}` }); }
    else if (m.t === 'cfg') { for (const a of m.cfg.actions) { const i = a.steps.findIndex(z => !QADAM.test(z)); if (i >= 0) return ber({ t: 'err', id, err: `«${a.name}», ${i + 1}-qator tushunarsiz: ${a.steps[i]}` }); } Object.assign(cfg, JSON.parse(JSON.stringify(m.cfg))); ber({ t: 'ok', id }); ber({ t: 'hello', ok: true, ver: '1.0.0', board: 'devkit', relays: false, cfg }); }
    else ber({ t: 'ok', id });
  } };
  const soat = setInterval(holat, 2000);
  setTimeout(() => { s.readyState = 1; if (s.onopen) s.onopen(); }, 200);
  return s;
};
window.fetch = async () => ({ ok: false, status: 0, json: async () => ({ err: 'Bu namuna, haqiqiy qurilma ulanmagan.' }) });
setInterval(() => { if (bet.t === 'vid' && bet.on && (app === 'br')) { bet.s = Math.min(uzun(VIDEO[bet.i]), bet.s + .5); vaqtChiz(); } }, 500);
new ResizeObserver(ustida).observe(ek);
chiz();
}
