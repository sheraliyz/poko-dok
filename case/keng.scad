// =====================================================================
//  POKO DOK "KENG" (ARCTIC P14 Pro + istalgan telefon platasi)
//  Qora quti, yashil asos, hoshiya va panjara.  Toʻrtta M4 shpilka hammasini ushlaydi: 3D printer kerak emas.
//    qism = "yigma" - yigʻilgan,  "portlash" - ajratilgan,  "d2:sahna" - bitta detalning kesish chizigʻi
// =====================================================================
qism     = "yigma";
maketlar = true;
include <params.scad>
include <umumiy.scad>
include <maket.scad>
$fn = 96;

// ------------------------------------------------------------------- yordamchilar (2D)
module d_teshik(p, d) translate(p) circle(d = d);
module d_tirqish(p, s, tik = true) translate(p) rotate(tik ? 90 : 0) hull() for (i = [-1, 1]) translate([i*(s[1] - s[0])/2, 0]) circle(d = s[0], $fn = 40);
module d_uya(w) square([w + bosh_l, t + bosh_t], center = true);       // tish uyasi, uzun tomoni x boʻylab
// Vint va gayka uyasi (T shaklida): ogʻzi (0, 0) da, -x tomonga.  g - gayka chuqurligi, l - vint uchi chuqurligi
module d_t_uya(g = 5.2, l = 9) { translate([-l - 1.4, -1.65]) square([l + 1.5, 3.3]);  translate([-g - 2.7, -2.85]) square([2.7, 5.7]); }
module d_plita() u_turt([W, D], R);
module d_ustun4() for (p = ustun4) d_teshik(p, m4_d);
module d_devor_uya(orqa = true) {
    for (s = [-1, 1]) { translate([s*old_tish, -(yw + yi)/2]) d_uya(old_tish_w);  if (orqa) translate([s*old_tish, (yw + yi)/2]) d_uya(old_tish_w); }
    for (s = [-1, 1], k = [-1, 1]) translate([s*(xw + xi)/2, k*yon_tish]) rotate(90) d_uya(yon_tish_w);
}
module d_chiziqlar(m = 1) for (j = [-1:1]) translate([j*6*m, 0]) rotate(-24) u_turt([3.15*m, 13*m], 0.7*m);      // "///" belgisi

// ------------------------------------------------------------------- YASHIL: asos, hoshiya, panjara, yozuv ortidagi plastina
module d_asos() difference() {
    d_plita();  d_ustun4();  d_devor_uya(false);
    for (p = concat(pcb_teshik, ustun)) d_teshik(p, m3_d);
    for (x = xomut_x, y = xomut_y) d_tirqish([x, y], [3.4, 10]);
}
module d_hoshiya() difference() { d_plita();  u_turt(2*halqa_i, 6);  d_ustun4();  d_devor_uya();  translate([sah_top, sahna_y + t/2]) d_uya(sah_top_w); }
panj_h = [5, 2.7];                                                      // halqalar soni va eni
module d_panjara() translate([0, fan_z]) difference() {
    u_turt([139, 139], 8);
    difference() {
        circle(r = panj_r, $fn = 180);
        circle(r = 20, $fn = 112);
        for (i = [1:panj_h[0]]) { r = 20 + (panj_r - 20)*i/(panj_h[0] + 1);  difference() { circle(r = r + panj_h[1]/2, $fn = 168);  circle(r = r - panj_h[1]/2, $fn = 168); } }
        for (a = [0:45:315]) rotate(a + 12) hull() { translate([14, -8]) circle(d = 3.4, $fn = 24);  translate([panj_r + 0.8, 7]) circle(d = 3.2, $fn = 24); }
    }
    for (a = [-1, 1], b = [-1, 1]) d_teshik([a, b]*fan_teshik/2, m4_d);
    mirror([1, 0]) d_chiziqlar(1.4);
}
module d_yozuv_orqa() translate([yoz_x + 55.5, yoz_z]) u_turt([121, 21], 3);

// ------------------------------------------------------------------- QORA: qopqoq va devorlar
module d_qopqoq() difference() {
    d_plita();  d_ustun4();
    for (g = havo_g, i = [0:havo_n[0]-1], j = [0:havo_n[1]-1]) d_tirqish([g + (i - (havo_n[0]-1)/2)*havo_q[0], (j - (havo_n[1]-1)/2)*havo_q[1]], havo_s);
}
module d_yon() { translate([-(yi - 0.2), 0]) square([2*(yi - 0.2), H]);  for (s = [-1, 1]) translate([s*yon_tish - yon_tish_w/2, -tish_l]) square([yon_tish_w, H + 2*tish_l]); }
module d_chap_devor() difference() { d_yon();  translate([0, fan_z]) { circle(d = fan_oyna_d, $fn = 180);  for (a = [-1, 1], b = [-1, 1]) d_teshik([a, b]*fan_teshik/2, m4_d); } }
module d_ong_devor() d_yon();

// Trafaret harflar: 1.6 mm li koʻpriklar tufayli harf ichi tushib qolmaydi.  Balandligi 10, chizigʻi 2.4
hh = 10;  hq = 2.4;  hw = 8.8;  hk = 1.6;
module h_yarim(y0, y1, r) intersection() { translate([hq + hk, y0]) square([hw, y1 - y0]);  difference() { translate([hw - 20, y0]) offset(r) offset(-r) square([20, y1 - y0]);  translate([hw - 20 - hq, y0 + hq]) offset(r - hq + 0.6) offset(-r + hq - 0.6) square([20, y1 - y0 - 2*hq]); } }
module h_P() { square([hq, hh]);  h_yarim(hh*0.36, hh, 3); }
module h_D() { square([hq, hh]);  h_yarim(0, hh, 3.6); }
module h_K() { square([hq, hh]);  intersection() { translate([hq + hk, 0]) square([hw - hq - hk + 0.6, hh]);  for (s = [0, 1]) translate([0, s*hh]) mirror([0, s]) polygon([[hq + hk - 1.6, hh/2 - 0.9], [hq + hk - 1.6, hh/2 + 2.2], [hw + 0.6, 0], [hw + 0.6 - 3.1, 0]]); } }
module h_O() difference() { translate([hw/2, hh/2]) difference() { u_turt([hw, hh], 3.6);  u_turt([hw - 2*hq, hh - 2*hq], 1.6); }  translate([hw/2 - hk/2, -1]) square([hk, hh + 2]); }
module d_yozuv() translate([yoz_x, yoz_z]) {
    translate([9.6, 0]) d_chiziqlar(1.05);
    qad = hw + 2.7;
    translate([25.5, -hh/2]) { h_P();  translate([qad, 0]) h_O();  translate([2*qad, 0]) h_K();  translate([3*qad, 0]) h_O();  translate([4*qad + 5, 0]) h_D();  translate([5*qad + 5, 0]) h_O();  translate([6*qad + 5, 0]) h_K(); }
}
module d_old_devor() difference() {
    union() { translate([-xw, 0]) square([2*xw, H]);  for (s = [-1, 1]) translate([s*old_tish - old_tish_w/2, -tish_l]) square([old_tish_w, H + 2*tish_l]); }
    d_yozuv();
    for (i = [0:havo_old[2]-1]) d_tirqish([havo_old[0] + i*(havo_old[1] - havo_old[0])/(havo_old[2]-1), havo_old[3]], [3.9, 24]);
    translate([modul_x, oled_z]) u_turt(oled_oyna, 1.2);
    for (s = [-1, 1], z = [oled_z, port_z]) d_teshik([modul_x + s*vint_dx, z], m3_d);
    d_teshik([old_trrs_x, port_z], trrs_teshik);
    translate([old_usbc_x, port_z]) u_turt(usbc_vilka, 2.6);
}

// ------------------------------------------------------------------- ORQA DEVOR va ULAGICH PLASTINASI.  Pastda tishi yoʻq: orqadan suriladi, ikki vint uni supaga tortadi
module d_plast_vint() for (i = [-1, 1], z = plast_z) d_teshik([oyna_x + i*plast_dx, z], m3_d);
module d_belgi(i) {                                                     // tugma belgilari: yoqish, minus, plyus
    if (i == 0) { translate([-0.7, 0.8]) square([1.4, 4.6]);  difference() { circle(d = 9.6); circle(d = 6.8); translate([-2.9, 0]) square([5.8, 6]); } }
    else { square([7, 1.5], center = true);  if (i == 2) square([1.5, 7], center = true); }
}
module d_orqa_devor() difference() {
    union() { translate([-xw, 0]) square([2*xw, H]);  for (s = [-1, 1]) translate([s*old_tish - old_tish_w/2, H - 1]) square([old_tish_w, 1 + tish_l]); }
    d_teshik([pcb_x0 + dc_x, pcb_ust + dc_h], dc_teshik);
    translate([pcb_x0 + host_x, pcb_ust + host_h]) u_turt(usbc_vilka, 2.6);
    for (i = [0:2]) { d_teshik([pcb_x0 + tugma_x[i], pcb_ust + tugma_h], tugma_teshik);  translate([pcb_x0 + tugma_x[i], pcb_ust + tugma_h + 10.5]) d_belgi(i); }
    for (x = supa_v) d_teshik([x, supa_z + t/2], m3_d);
    translate([oyna_x, (oyna_z[0] + oyna_z[1])/2]) u_turt([oyna_w, oyna_z[1] - oyna_z[0]], 2.5);
    d_plast_vint();
    for (x = panj_x, z = panj_z) d_tirqish([x, (z[0] + z[1])/2], [4, z[1] - z[0]]);
    for (i = [0:4]) d_tirqish([22 + 9*i, 12], [4, 15]);                  // supa ostidagi havo
}
module d_ulagich_plastina() difference() {
    translate([oyna_x, (plast_chet[0] + plast_chet[1])/2]) u_turt([oyna_w + 8, plast_chet[1] - plast_chet[0]], 5);
    d_plast_vint();
    for (u = ulagich) translate([oyna_x, u[0]]) { u_turt([u[1], u[2]], 0.8);  for (s = [-1, 1]) hull() for (k = [3, 4]) translate([s*u[k]/2, 0]) circle(d = m3_d); }
}

// ------------------------------------------------------------------- SUPA: PCB va kondensatorlar ustidagi qavat
module d_supa() difference() {
    translate([(supa_x[0] + supa_x[1])/2, (supa_y[0] + supa_y[1])/2]) u_turt([supa_x[1] - supa_x[0], supa_y[1] - supa_y[0]], 4);
    for (p = concat(pcb_teshik, ustun)) if (p != pcb_teshik[2] && p != pcb_teshik[3]) d_teshik(p, m3_d);
    for (x = sah_tish) translate([x, sahna_y + t/2]) d_uya(sah_tish_w);
    for (x = sah_v) d_teshik([x, sahna_y + t/2], m3_d);
    for (x = supa_v) translate([x, supa_y[1]]) rotate(90) d_t_uya();
    translate([sah_cx, -21]) u_turt([36, 10], 4);                       // S22 simlari: 4.2 V, tugmalar, DS18B20
    for (q = [[-64, -2], [32, 98]]) translate([(q[0] + q[1])/2, 35]) u_turt([q[1] - q[0], 46], 6);     // kabellar va havo yoʻli
}

// ------------------------------------------------------------------- SAHNA: oldida S22 va radiator, orqasida hub
module d_sahna() difference() {
    union() {
        translate([(sah_x[0] + sah_x[1])/2, (supa_ust + H - 0.5)/2]) u_turt([sah_x[1] - sah_x[0], H - 0.5 - supa_ust], 4);
        for (x = sah_tish) translate([x - sah_tish_w/2, supa_ust - tish_l]) square([sah_tish_w, tish_l + 5]);
        translate([sah_top - sah_top_w/2, H - 5]) square([sah_top_w, 5 + tish_l]);
    }
    for (x = sah_v) translate([x, supa_ust]) rotate(-90) d_t_uya();
    translate([sah_cx, supa_ust]) u_turt([34, 32], 7);                  // telefon kabeli shu ravoqdan orqaga oʻtadi
    for (s = [-1, 1], k = [-1, 1]) {
        d_tirqish([sah_cx + s*kopr_dx, sah_cz + k*kopr_dz], [3.4, 18], false);          // radiator vintlari
        d_tirqish([sah_cx + s*62, sah_cz + k*46], [3.4, 22], false);                    // butun telefon tasmalari
    }
    for (x = [-52, -20, 30], z = [57, 113]) d_tirqish([x, z], [3.4, 16], false);        // hub tasmalari
    for (x = [71, 108], z = [63, 113]) d_tirqish([x, z], [3.4, 16]);                    // audio modullar
}

// ------------------------------------------------------------------- MAYDA DETALLAR
module d_koprik() difference() { u_turt([kopr_l, 11], 5.4);  for (s = [-1, 1]) d_tirqish([s*28.5, 0], [3.4, 12], false); }
module d_oled_planka() difference() { translate([modul_x, oled_z]) u_turt([2*vint_dx + 11, 11], 5.4);  for (s = [-1, 1]) d_teshik([modul_x + s*vint_dx, oled_z], m3_d); }
module d_shayba() difference() { circle(d = 11, $fn = 48);  circle(d = m3_d, $fn = 32); }
// Port platasining qulogʻi (2 dona): bitta vint old panelga tortadi.  2D da x = Y, y = Z
module d_quloq() difference() {
    translate([-yi + 13.5, port_z]) u_turt([27, 22.6], 2);
    translate([-yi, port_z]) mirror([1, 0]) d_t_uya();
    translate([old_quloq[0] - 0.2, old_plata_z - 0.1]) square([old_quloq[1] - old_quloq[0] + 0.4, old_plata[2] + 0.2]);
}

// =====================================================================  YIGʻMA
module x_plita(x0) translate([x0, 0, 0]) rotate([90, 0, 90]) linear_extrude(t, convexity = 10) children();     // 2D (y, z)
module y_plita(y0) translate([0, y0 + t, 0]) rotate([90, 0, 0]) linear_extrude(t, convexity = 10) children();   // 2D (x, z)
module z_plita(z0) translate([0, 0, z0]) linear_extrude(t, convexity = 10) children();
module joyida(n) {
    if (n == "asos")        z_plita(-t) d_asos();
    if (n == "hoshiya")     z_plita(H) d_hoshiya();
    if (n == "qopqoq")      z_plita(H + t) d_qopqoq();
    if (n == "chap_devor")  x_plita(-xw) d_chap_devor();
    if (n == "panjara")     x_plita(-xi) d_panjara();
    if (n == "ong_devor")   x_plita(xi) d_ong_devor();
    if (n == "old_devor")   y_plita(-yw) d_old_devor();
    if (n == "yozuv_orqa")  y_plita(-yi) d_yozuv_orqa();
    if (n == "oled_planka") y_plita(-yi + 1.42 + oled_plata[2]) d_oled_planka();
    if (n == "shayba")      for (s = [-1, 1]) y_plita(-yi) translate([modul_x + s*vint_dx, oled_z]) d_shayba();
    if (n == "quloq")       for (s = [-1, 1]) x_plita(modul_x + s*vint_dx - t/2) translate([0, 2*port_z]) mirror([0, 1]) d_quloq();     // agʻdarilgan: port platasining detallari pastga qaraydi
    if (n == "orqa_devor")  y_plita(yi) d_orqa_devor();
    if (n == "ulagich_plastina") y_plita(yw) d_ulagich_plastina();
    if (n == "sahna")       y_plita(sahna_y) d_sahna();
    if (n == "supa")        z_plita(supa_z) d_supa();
    if (n == "koprik" && tel_holat != "butun") for (k = [-1, 1]) y_plita(rad_y - radiator[2] - t) translate([sah_cx, sah_cz + k*kopr_dz]) d_koprik();
}
module d2(n) {
    if (n == "asos") d_asos();              if (n == "hoshiya") d_hoshiya();        if (n == "panjara") d_panjara();    if (n == "yozuv_orqa") d_yozuv_orqa();
    if (n == "qopqoq") d_qopqoq();          if (n == "chap_devor") d_chap_devor();  if (n == "ong_devor") d_ong_devor();
    if (n == "old_devor") d_old_devor();    if (n == "orqa_devor") d_orqa_devor();  if (n == "ulagich_plastina") d_ulagich_plastina();
    if (n == "sahna") d_sahna();            if (n == "supa") d_supa();              if (n == "koprik") d_koprik();
    if (n == "oled_planka") d_oled_planka();  if (n == "shayba") d_shayba();        if (n == "quloq") d_quloq();
}
// [detal, rang]: bir xil rangdagilar bitta listdan kesiladi
rangi = [for (n = ["asos", "hoshiya", "panjara", "yozuv_orqa"]) [n, "yashil"],
         for (n = ["qopqoq", "old_devor", "orqa_devor", "chap_devor", "ong_devor", "supa", "sahna", "ulagich_plastina", "koprik", "oled_planka", "quloq", "shayba"]) [n, "qora"]];
rang_kodi = [["qora", [0.1, 0.11, 0.13]], ["yashil", [0.62, 0.95, 0.15, 0.75]]];
function topil(j, n) = [for (e = j) if (e[0] == n) e[1]][0];
siljishi = [["qopqoq", [0, 0, 110]], ["hoshiya", [0, 0, 75]], ["gayka", [0, 0, 130]], ["old_devor", [0, -110, 0]], ["yozuv_orqa", [0, -85, 0]], ["vint_old", [0, -135, 0]], ["old", [0, -80, 0]], ["oled_planka", [0, -65, 0]], ["shayba", [0, -72, 0]], ["quloq", [0, -65, 0]], ["oldplata", [0, -65, 0]],
    ["chap_devor", [-130, 0, 0]], ["panjara", [-105, 0, 0]], ["ventilyator", [-60, 0, 0]], ["parrak", [-60, 0, 0]], ["vint_fan", [-150, 0, 0]], ["ong_devor", [70, 0, 0]], ["orqa_devor", [0, 90, 0]], ["ulagich_plastina", [0, 125, 0]], ["ulagich", [0, 90, 0]], ["asos", [0, 0, -45]], ["oyoq", [0, 0, -70]]];
module yigma(k = 0) {
    for (e = rangi) translate(k*(topil(siljishi, e[0]) == undef ? [0, 0, 0] : topil(siljishi, e[0]))) color(topil(rang_kodi, e[1])) joyida(e[0]);
    if (maketlar) for (m = m_rang) translate(k*(topil(siljishi, m[0]) == undef ? [0, 0, 0] : topil(siljishi, m[0]))) color(m[1]) maket(m[0]);
}
function _bosh(s, p) = len(s) > len(p) && [for (i = [0:len(p)-1]) s[i]] == [for (i = [0:len(p)-1]) p[i]];
function _qoldi(s, n, i = 0) = n + i >= len(s) ? "" : str(s[n + i], _qoldi(s, n, i + 1));
if (qism == "yigma") yigma();
else if (qism == "portlash") yigma(1);
else if (_bosh(qism, "d2:"))    d2(_qoldi(qism, 3));
else if (_bosh(qism, "joy:"))   joyida(_qoldi(qism, 4));
else if (_bosh(qism, "maket:")) maket(_qoldi(qism, 6));
