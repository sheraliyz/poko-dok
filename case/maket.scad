// =====================================================================
//  POKO DOK - elektronika va metiz MAKETLARI (kesilmaydi): joylashuvni koʻrish va toʻqnashuvni tekshirish uchun.
//  Modul oʻlchamlari taxminiy: oʻzingiznikini oʻlchab, shu yerda oʻzgartiring.
// =====================================================================
tel_holat = "plata";                // "plata" - yalangʻoch S22 platasi, "butun" - butun telefon
s22_plata = [48, 47, 4.5];
s22_sub   = [45, 20, 1.0];          // Type-C sub-board, asosiy plataning ostida
s22_oraliq = 5;                     // plata orqasidagi silikon tagliklar
plata_y = sahna_y - s22_oraliq;     // S22 platasining orqa yuzi
rad_y   = plata_y - s22_plata[2] - 1;       // radiatorning orqa yuzi (1 mm termoprokladka)
sah_o   = sahna_y + t;              // sahnaning orqa yuzi
sub_z   = 48;                       // sub-board pastki qirrasi
hub_o  = [110, 46, 17];  hub_x0 = -66;  hub_z0 = 62;  hub_tag = 5;      // USB-C hub: sahna orqasida, 5 mm yumshoq taglikda
spl_o  = [60, 51, 14];   spl_x0 = -45;  spl_z0 = 89;                    // HDMI splitter: orqa devorda
cap_o  = [58, 26, 14];   cap_x0 = -44;  cap_z0 = 50;                    // MS2130 capture: orqa devorda
aud_o  = [19, 48, 9];    aud_x0 = 80;   aud_z = [37, 90];               // 2 ta USB audio: sahna orqasida
vilka_l = 30;  vilka_tel = 18;      // telefonga burchakli (90°) USB-C vilka
oyoq_h = 10;

module u_quti(x, y, z) translate([x[0], y[0], z[0]]) cube([x[1] - x[0], y[1] - y[0], z[1] - z[0]]);
module u_fan() translate([fan_x0, 0, fan_z]) rotate([90, 0, 90]) children();
// Vint: kallagi osti (0, 0, 0) da, tanasi -z tomonga; g - gayka osti (0 - gaykasiz)
module u_mvint(l, g = 0, d = 2.95, kd = 5.7, kh = 2.4, gd = 5.5, gh = 2.4, gb = 0) { translate([0, 0, -l]) cylinder(d = d, h = l + eps, $fn = 20);  difference() { cylinder(d = kd, h = kh, $fn = 32);  translate([0, 0, kh - 1.4]) cylinder(d = kd*0.42, h = 3, $fn = 6); }  if (g > 0) translate([0, 0, -g - gh]) rotate(gb) cylinder(d = gd/cos(30), h = gh, $fn = 6); }
module u_x(x, y, z, s) translate([x, y, z]) rotate([0, s*90, 0]) children();          // s = 1: kallagi +x tomonda
module u_y(x, y, z, s) translate([x, y, z]) rotate([-s*90, 0, 0]) children();         // s = 1: kallagi +y tomonda
module u_z(x, y, z, s) translate([x, y, z]) rotate([s > 0 ? 0 : 180, 0, 0]) children();   // s = 1: kallagi tepada
module u_ustuncha(p, z0, z1, d = 5.5) translate([p[0], p[1], z0]) cylinder(d = d/cos(30), h = z1 - z0, $fn = 6);

module m_ventilyator() u_fan() {
    difference() {
        linear_extrude(fan_t) u_turt([fan, fan], 7);
        translate([0, 0, -1]) cylinder(d = fan_ichki_d, h = fan_t + 2, $fn = 120);
        u_burchak4() translate([fan_teshik/2, fan_teshik/2, -1]) cylinder(d = 4.4, h = fan_t + 2, $fn = 24);
    }
    translate([0, 0, 3]) cylinder(d = fan_hub_d, h = fan_t - 5, $fn = 64);
    for (i = [0:3]) rotate(45 + i*90) translate([fan_hub_d/2 - 2, -2, fan_t - 3]) cube([46, 4, 2.6]);
}
function _kr(k) = fan_hub_d/2 - 1 + k*(fan_ichki_d/2 - 1.4 - fan_hub_d/2 + 1);
module m_parrak() u_fan() translate([0, 0, 5]) for (i = [0:6]) rotate(i*360/7) linear_extrude(fan_t - 10, twist = 30, slices = 12, convexity = 6)
    polygon(concat([for (k = [0:0.05:1.001]) _kr(k)*[cos(26*pow(k, 1.6)), sin(26*pow(k, 1.6))]], [for (k = [1:-0.05:-0.001]) _kr(k)*[cos(26*pow(k, 1.6) + 3.2), sin(26*pow(k, 1.6) + 3.2)]]));
module m_vint_fan() for (a = [-1, 1], b = [-1, 1]) u_x(-xw, a*fan_teshik/2, fan_z + b*fan_teshik/2, -1) u_mvint(40, 2*t + fan_t, 3.9, 7.6, 2.4, 7, 3.2);

// M4 shpilkalar (170 mm): asos ostida gayka, asos ustida va hoshiya ostida tirgak gaykalar, tepada qalpoqli gayka
module m_shpilka() for (p = ustun4) translate([p[0], p[1], 0]) {
    translate([0, 0, -t - 4.5]) cylinder(d = 3.9, h = z_tom + t + 4.5 + 5, $fn = 24);
    translate([0, 0, -t]) mirror([0, 0, 1]) { cylinder(d = 9, h = 0.8, $fn = 32);  cylinder(d = 7/cos(30), h = 4, $fn = 6); }
    cylinder(d = 9, h = 0.8, $fn = 32);  cylinder(d = 7/cos(30), h = 4, $fn = 6);
    translate([0, 0, H]) mirror([0, 0, 1]) { cylinder(d = 9, h = 0.8, $fn = 32);  cylinder(d = 7/cos(30), h = 4, $fn = 6); }
}
module m_gayka() for (p = ustun4) translate([p[0], p[1], z_tom]) { cylinder(d = 9, h = 0.8, $fn = 40);  cylinder(d = 7/cos(30), h = 4.6, $fn = 6);  translate([0, 0, 4.6]) sphere(d = 6.6, $fn = 32); }
module m_oyoq()  for (x = [-1, 1], y = [-1, 1]) translate([x*118, y*57, -t]) mirror([0, 0, 1]) cylinder(d1 = 18, d2 = 15, h = oyoq_h, $fn = 48);      // yopishqoq rezina oyoq

// M3 ustunchalar: PCB ostida 8 mm, chapdagi ikkitasining ustida yana 15 mm; oʻngda 25 mm
module m_ustuncha() {
    for (p = pcb_teshik) u_ustuncha(p, 0, pcb_tirgak);
    for (p = [pcb_teshik[0], pcb_teshik[1]]) { u_ustuncha(p, pcb_ust, supa_z);  translate([p[0], p[1], pcb_tirgak - 1]) cylinder(d = 2.95, h = pcb[2] + 2, $fn = 20); }
    for (p = ustun) u_ustuncha(p, 0, supa_z);
}
module m_vint() {
    for (p = concat(pcb_teshik, ustun)) u_z(p[0], p[1], -t, -1) u_mvint(6);
    for (p = [pcb_teshik[2], pcb_teshik[3]]) u_z(p[0], p[1], pcb_ust, 1) u_mvint(6);
    for (p = concat([pcb_teshik[0], pcb_teshik[1]], ustun)) u_z(p[0], p[1], supa_ust, 1) u_mvint(6);
    for (x = sah_v) u_z(x, sahna_y + t/2, supa_z, -1) u_mvint(12, t + 5.25, gb = 30);                            // supa ostidan sahnaga
    for (x = supa_v) u_y(x, yw, supa_z + t/2, 1) u_mvint(12, t + 0.4 + 5.25, gb = 30);                                    // orqa devordan supaga
    for (i = [-1, 1], z = plast_z) u_y(oyna_x + i*plast_dx, yw + t, z, 1) u_mvint(12, 2*t);
    for (u = ulagich, s = [-1, 1]) u_y(oyna_x + s*(u[3] + u[4])/4, yw + t, u[0], 1) u_mvint(12, t + 3);          // uzaytirgichlar vinti
    if (tel_holat != "butun") for (k = [-1, 1], s = [-1, 1]) {          // radiator vintlari: kallagi sahna ortida, bir gaykasi sahna oldida, biri koʻprik ustida
        yk = rad_y - radiator[2] - t;
        u_y(sah_cx + s*kopr_dx, sah_o, sah_cz + k*kopr_dz, 1) { u_mvint(40, t);  translate([0, 0, yk - sah_o - 2.4]) cylinder(d = 5.5/cos(30), h = 2.4, $fn = 6); }
    }
}
module m_vint_old() for (s = [-1, 1]) {
    u_y(modul_x + s*vint_dx, -yw, oled_z, -1) u_mvint(12, t + 1.42 + oled_plata[2] + t);
    u_y(modul_x + s*vint_dx, -yw, port_z, -1) u_mvint(12, t + 5.25);
}

module m_pcb() {
    difference() {
        translate([pcb_x0, pcb_y0, pcb_tirgak]) cube(pcb);
        for (h = pcb_teshik) translate([h[0], h[1], pcb_tirgak - 1]) cylinder(d = 3.2, h = 4, $fn = 24);
    }
    x = pcb_x0;  y = pcb_y1;  z = pcb_ust;
    u_quti([x + dc_x - 4.5, x + dc_x + 4.5], [y - 14, y + 0.5], [z, z + 11]);                     // DC jack
    u_quti([x + host_x - 4.5, x + host_x + 4.5], [y - 7, y + 0.5], [z, z + 3.3]);                 // HOST USB-C
    for (a = tugma_x) {                                                                           // yon taktil tugmalar
        u_quti([x + a - 3, x + a + 3], [y - 5.5, y - 0.5], [z, z + 7]);
        translate([x + a, y - 0.6, z + tugma_h]) rotate([-90, 0, 0]) cylinder(d = 3.5, h = 6.45, $fn = 24);
    }
    u_quti([x + 66, x + 91.5], [pcb_y0 + 6, pcb_y0 + 24], [z, z + 3.2]);                          // ESP32-S3
    for (a = [16, 34]) u_quti([x + a, x + a + 11], [pcb_y0 + 44, pcb_y0 + 55], [z, z + 4]);       // drossellar
    u_quti([x + 10, x + 26], [pcb_y0 + 4, pcb_y0 + 18], [z, z + 11]);                             // XT30
    u_quti([x + 84, x + 93], [pcb_y0 + 28, pcb_y0 + 38], [z, z + 12]);                            // VH3.96
}
module m_kond() for (x = kond_x, y = kond_y) translate([x, y, kond_d/2]) rotate([-90, 0, 0]) { cylinder(d = kond_d, h = kond_l, $fn = 48);  for (s = [-1, 1]) translate([s*5, 0, -4]) cylinder(d = 1.2, h = 4.5, $fn = 12); }

module m_telefon() {
    if (tel_holat == "butun") translate([sah_cx, sahna_y - tel_taglik, supa_ust + 4 + tel[1]/2]) rotate([90, 0, 0]) linear_extrude(tel[2]) u_turt([tel[0], tel[1]], 9);
    else {
        translate([sah_cx, plata_y, sah_cz]) rotate([90, 0, 0]) linear_extrude(1.2) u_turt([s22_plata[0], s22_plata[1]], 2);
        translate([sah_cx, plata_y, sub_z + s22_sub[1]/2]) rotate([90, 0, 0]) linear_extrude(s22_sub[2]) u_turt([s22_sub[0], s22_sub[1]], 2);
    }
}
module m_ekran() if (tel_holat != "butun") {     // S22 platasidagi metall ekranlar va Type-C
    translate([sah_cx, plata_y - 1.2, sah_cz]) rotate([90, 0, 0]) linear_extrude(s22_plata[2] - 1.2) u_turt([s22_plata[0] - 3, s22_plata[1] - 3], 1.5);
    u_quti([sah_cx - 4.5, sah_cx + 4.5], [plata_y - 4.2, plata_y - 1], [sub_z - 1.5, sub_z + 6]);
}
module m_radiator() if (tel_holat != "butun") translate([sah_cx, rad_y, sah_cz]) rotate([90, 0, 0]) {      // qanotlari yotiq: havo chapdan oʻngga oʻtadi
    translate([-radiator[0]/2, -radiator[1]/2, 0]) cube([radiator[0], radiator[1], 3.6]);
    for (i = [0:10]) translate([-radiator[0]/2, -radiator[1]/2 + i*(radiator[1] - 1.3)/10, 0]) cube([radiator[0], 1.3, radiator[2]]);
}
module m_modullar() {
    u_quti([hub_x0, hub_x0 + hub_o[0]], [sah_o + hub_tag, sah_o + hub_tag + hub_o[2]], [hub_z0, hub_z0 + hub_o[1]]);
    for (z = aud_z) u_quti([aud_x0, aud_x0 + aud_o[0]], [sah_o + 1, sah_o + 1 + aud_o[2]], [z, z + aud_o[1]]);
}
module m_orqa_modul() {
    u_quti([spl_x0, spl_x0 + spl_o[0]], [yi - 1 - spl_o[2], yi - 1], [spl_z0, spl_z0 + spl_o[1]]);
    u_quti([cap_x0, cap_x0 + cap_o[0]], [yi - 1 - cap_o[2], yi - 1], [cap_z0, cap_z0 + cap_o[1]]);
}
// Orqa plastinadagi uzaytirgichlar: flanes plastinaning ichki tomonida (devor oynasi ichida), tanasi 31 mm
module m_ulagich() for (i = [0:len(ulagich)-1]) translate([oyna_x, yw, ulagich[i][0]]) rotate([90, 0, 0]) {
    f = ulagich_flanes[i];
    difference() { linear_extrude(3) u_turt(f, min(f)/2 - 0.1);  for (s = [-1, 1]) translate([s*(ulagich[i][3] + ulagich[i][4])/4, 0, -1]) cylinder(d = 3.1, h = 5, $fn = 20); }
    linear_extrude(31) square([min(22, f[0] - 14), min(f[1], 14)], center = true);
}
// Vilkalar uchun kerakli boʻsh joy
module m_vilka() {
    y0 = sah_o + hub_tag + 2.5;
    for (z = [hub_z0 - 29.5, hub_z0 + hub_o[1]]) u_quti([hub_x0 + 8, hub_x0 + hub_o[0] - 8], [y0, y0 + 12], [z, z + 29.5]);
    u_quti([hub_x0 + hub_o[0], hub_x0 + hub_o[0] + 24], [y0, y0 + 12], [hub_z0 + 14, hub_z0 + 32]);
    for (x = [spl_x0 - vilka_l, spl_x0 + spl_o[0]]) u_quti([x, x + vilka_l], [yi - 14, yi - 2], [spl_z0 + 2, spl_z0 + spl_o[1] - 2]);
    for (x = [cap_x0 - vilka_l, cap_x0 + cap_o[0]]) u_quti([x, x + vilka_l], [yi - 14, yi - 2], [cap_z0 + 2, cap_z0 + cap_o[1] - 2]);
    if (tel_holat != "butun") u_quti([sah_cx - 6.5, sah_cx + 6.5], [plata_y - 6.5, plata_y + 1.5], [sub_z - 1.5 - vilka_tel, sub_z - 1.5]);
}
// OLED moduli: shishasi old panelning ichki yuzida
module m_old() {
    dz = oled_z - oled_oyna_dy;
    u_quti([modul_x - oled_shisha[0]/2, modul_x + oled_shisha[0]/2], [-yi, -yi + 1.4], [oled_z - oled_shisha[1]/2, oled_z + oled_shisha[1]/2]);
    difference() {
        u_quti([modul_x - oled_plata[0]/2, modul_x + oled_plata[0]/2], [-yi + 1.4, -yi + 1.4 + oled_plata[2]], [dz - oled_plata[1]/2, dz + oled_plata[1]/2]);
        for (i = [-1, 1], k = [-1, 1]) translate([modul_x + i*(oled_plata[0]/2 - 2.4), -yi, dz + k*(oled_plata[1]/2 - 2.5)]) rotate([-90, 0, 0]) cylinder(d = 2.6, h = 5, $fn = 20);
    }
}
// TRRS + Type-C kichik platasi: ikki yon qulogʻi "quloq" detallariga kiradi. Detallari pastga qaraydi, shunda TRRS chapda, Type-C oʻngda chiqadi
module m_oldplata() translate([0, 0, 2*port_z]) mirror([0, 0, 1]) {
    y = -yi + 0.3;
    difference() {
        translate([modul_x - old_plata[0]/2, y, old_plata_z]) cube(old_plata);
        for (s = [-1, 1]) {
            translate([modul_x + s*(old_plata[0]/2 - 1) - 4, y - 1, old_plata_z - 1]) cube([8, old_quloq[0] - y + 1, 4]);
            translate([modul_x + s*(old_plata[0]/2 - 1) - 4, old_quloq[1], old_plata_z - 1]) cube([8, 10, 4]);
        }
    }
    translate([old_usbc_x - 4.5, y - 0.2, old_plata_z + old_plata[2]]) cube([9, 7.5, 3.3]);
    translate([old_trrs_x - 3, y, old_plata_z + old_plata[2]]) cube([6, 12.5, 5]);
    translate([old_trrs_x, y + 0.1, old_plata_z + old_plata[2] + old_trrs_h]) rotate([90, 0, 0]) cylinder(d = 5, h = 2.4, $fn = 28);
}
m_rang = [["ventilyator", "#24272c"], ["parrak", "#30343a"], ["vint_fan", "#c9a24a"], ["shpilka", "#aeb4bc"], ["gayka", "#c9a24a"], ["oyoq", "#1b1c1f"], ["ustuncha", "#c9a24a"], ["vint", "#8d939b"], ["vint_old", "#c9a24a"], ["pcb", "#17694a"], ["kond", "#2d4ea3"],
          ["telefon", "#1d5f80"], ["ekran", "#b9bec7"], ["radiator", "#8d939b"], ["modullar", "#55514b"], ["orqa_modul", "#4a5560"], ["ulagich", "#2b2e33"], ["old", "#0b1020"], ["oldplata", "#17694a"]];
module maket(n) {
    if (n == "ventilyator") m_ventilyator();  if (n == "parrak") m_parrak();      if (n == "vint_fan") m_vint_fan();  if (n == "shpilka") m_shpilka();  if (n == "gayka") m_gayka();  if (n == "oyoq") m_oyoq();
    if (n == "ustuncha") m_ustuncha();        if (n == "vint") m_vint();          if (n == "vint_old") m_vint_old();  if (n == "pcb") m_pcb();          if (n == "kond") m_kond();
    if (n == "telefon") m_telefon();          if (n == "ekran") m_ekran();        if (n == "radiator") m_radiator();  if (n == "modullar") m_modullar();  if (n == "orqa_modul") m_orqa_modul();
    if (n == "ulagich") m_ulagich();          if (n == "old") m_old();            if (n == "oldplata") m_oldplata();  if (n == "vilka") m_vilka();
}
