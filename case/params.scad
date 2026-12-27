// =====================================================================
//  POKO DOK "KENG" (3-variant: qora quti, yashil qirralar).  PARAMETRLAR
//  Hamma detal bitta qalinlikdagi akrildan lazerda kesiladi: qora (shaffof emas) va neon yashil (shaffof).
//  Oʻlchamlar mm da.  X - chap/oʻng, Y - old(-)/orqa(+), Z - tepaga;  z = 0 - ichki pol (yashil asosning usti).
//  Havo chap devordagi ventilyatordan kirib, S22 radiatori ustidan oʻtadi, qopqoq, old va orqa tirqishlardan chiqadi.
// =====================================================================

/* [List] */
t      = 2.7;       // listning HAQIQIY qalinligi (sotuvchi: "3 mm" quyma list aslida 2.6-2.9 mm, oʻrtacha 2.7 mm)
bosh_t = 0.4;       // tish uyasining ortiqcha eni: uya 3.1 mm, sotuvchining listi joyiga qarab 2.6-2.9 mm
bosh_l = 0.3;       // tish uyasining ortiqcha uzunligi
tish_l = t - 0.4;   // tish uzunligi: narigi yuzdan chiqib qolmaydi

/* [Shakl] */
W = 262;  D = 178;  R = 5;          // asos, hoshiya va qopqoq
chiq = 4.5;                         // plitalar devorlardan shuncha chiqib turadi
xw = W/2 - chiq;  yw = D/2 - chiq;  // devorlarning tashqi yuzi
H  = 150;                           // devor balandligi
xi = xw - t;  yi = yw - t;          // devorlarning ichki yuzi
old_tish = 80;  old_tish_w = 24;    // old va orqa devor tishlari: markazi va eni
yon_tish = 45;  yon_tish_w = 20;    // yon devor tishlari
m4_ustun = [118.5, 76.5];           // toʻrt burchakda M4 shpilka, 170 mm (yoki 150 mm li ichi rezbali ustun)
halqa_i  = [106, 73.5];             // yashil hoshiyaning ichki oʻyigʻi (yarmi)

/* [Metiz] */
m3_d = 3.2;  m4_d = 4.5;

/* [Ventilyator: ARCTIC P14 Pro, chap devorda] */
fan = 140;  fan_t = 27;  fan_teshik = 125;  fan_ichki_d = 136;  fan_hub_d = 54.5;
fan_z  = H/2;
fan_oyna_d = 134;                   // chap devordagi oyna
panj_r = 66;                        // yashil panjaraning ochiq radiusi
fan_x0 = -xi + t;                   // devor va ventilyator orasida yashil panjara turadi
fan_x1 = fan_x0 + fan_t;

/* [Carrier PCB: polda yotadi, orqa qirrasidagi ulagichlar orqa devordan chiqadi] */
pcb = [100, 100, 1.6];  pcb_chet = 4;  pcb_tirgak = 8;
pcb_x0 = -80;  pcb_y1 = yi - 1;  pcb_y0 = pcb_y1 - pcb[1];
pcb_ust = pcb_tirgak + pcb[2];      // plataning ustki yuzi
dc_x = 12;      dc_h = 6.5;   dc_teshik = 12;
host_x = 34;    host_h = 1.65;
tugma_x = [58, 72, 86];  tugma_h = 4.0;  tugma_teshik = 5;      // Power, Vol-, Vol+  (dastasi 8.35 mm li yon taktil tugma)
usbc_vilka = [13.2, 7.3];           // USB-C vilka tanasi devorni toʻliq kesib oʻtadi

/* [Supa: elektronika ustidagi ikkinchi qavat] */
supa_x = [-82, 113];  supa_y = [-36, yi - 0.4];  supa_z = 25;       // M3 x 25 ustunchalar ustida
supa_ust = supa_z + t;
ustun  = [[107, -28], [107, 73]];   // oʻngdagi ikki ustuncha (chapdagisi PCB teshiklari ustida)
supa_v = [-38, 48];                 // orqa devorni tortadigan M3 x 12 vintlar

/* [Sahna: oldida S22, orqasida USB-C hub] */
sah_x = [-72, xi - 0.9];  sah_cx = 16;  sah_cz = 95;
sahna_y = -8;                       // sahnaning old yuzi
sah_tish = [-44, 76];  sah_tish_w = 14;
sah_v    = [-57, 91];               // sahnani supaga tortadigan M3 x 12
sah_top  = 116;  sah_top_w = 9;     // tepadagi tish yashil hoshiyaga kiradi

/* [Old panel] */
yoz_x = -104;  yoz_z = 118;         // "/// POKO DOK" yozuvining chap cheti va oʻrtasi
modul_x = 62;  vint_dx = 25;        // OLED va portlar bitta oʻqda, toʻrt vint toʻgʻri toʻrtburchakda
oled_z = 105;  port_z = 62;
havo_old = [-102, 6, 17, 33];       // tirqishlar: birinchi va oxirgi markaz, soni, balandligi
oled_tur   = "1.3";                 // "1.3" - SH1106, "0.96" - SSD1306
oled_plata = oled_tur == "1.3" ? [35.6, 33.6, 1.6] : [27.5, 27.8, 1.2];
oled_shisha = oled_tur == "1.3" ? [35.4, 24.0] : [27.6, 20.0];
oled_oyna  = oled_tur == "1.3" ? [33.0, 17.5] : [25.0, 13.5];
oled_oyna_dy = oled_tur == "1.3" ? 1.9 : 2.1;
old_plata  = [55, 23.6, 1.6];       // TRRS + Type-C kichik platasi
old_quloq  = [-yi + 16.8, -yi + 23.8];          // quloqlarining y oraligʻi
old_usbc_x = modul_x + 10;  old_trrs_x = modul_x - 10;
old_usbc_h = 1.65;  old_trrs_h = 2.5;  trrs_teshik = 7;
old_plata_z = port_z - old_usbc_h - old_plata[2];

/* [Orqa devor: almashtiriladigan ulagich plastinasi, tashqi tomonda] */
oyna_x = 89;  oyna_w = 39.6;  oyna_z = [29, 125];
ulagich = [                         // [z, teshik eni, boʻyi, vint oraligʻi (eng kichik, eng katta)]
    [ 42, 20.2, 12.4, 26.8, 28.4],  // HDMI
    [ 68, 16.4, 14.3, 25.0, 27.4],  // RJ45
    [ 93, 17.4,  9.0, 29.2, 30.4],  // USB-A
    [112, 17.4,  9.0, 29.2, 30.4],  // USB-A
];
ulagich_flanes = [[34.6, 11.7], [33.5, 20.7], [38.3, 11.9], [38.3, 11.9]];
plast_dx = 14;  plast_z = [oyna_z[0] - 8.7, oyna_z[1] + 5.5];     // pastki gaykalar supaning ostida qoladi
plast_chet = [oyna_z[0] - 14, oyna_z[1] + 10];
panj_x = [for (i = [0:8]) -64 + 14*i];      // havo va xomut tirqishlari
panj_z = [[40, 82], [94, 136]];

/* [Qopqoq: 3 guruh, har birida 7 x 4 tirqish] */
havo_g = [-74, 0, 74];  havo_n = [7, 4];  havo_q = [8.4, 32];  havo_s = [5, 26];

/* [Telefon va radiator] */
tel = [168, 80, 17];  tel_taglik = 3;       // eng katta butun telefon, yotiq holda
radiator = [40, 40, 20];
kopr_l = 78;  kopr_dx = 28;  kopr_dz = 11.2;

/* [Superkondensatorlar: 6 x 2.7 V 100 F, polda, xomut bilan] */
kond_d = 22;  kond_l = 45;
kond_x = [40, 63.5, 87];  kond_y = [-26, 30];  xomut_x = [26.5, 101];  xomut_y = [-4, 52];

// ------------------------------------------------------------------- hosila qiymatlar
eps = 0.01;
ustun4 = [for (x = [-1, 1], y = [-1, 1]) [x*m4_ustun[0], y*m4_ustun[1]]];
pcb_teshik = [for (x = [pcb_x0 + pcb_chet, pcb_x0 + pcb[0] - pcb_chet], y = [pcb_y0 + pcb_chet, pcb_y1 - pcb_chet]) [x, y]];
z_tom = H + 2*t;                    // qopqoq usti
