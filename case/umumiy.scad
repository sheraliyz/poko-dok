// =====================================================================
//  POKO DOK - umumiy yordamchi modullar (hamma fayl ishlatadi)
// =====================================================================

// Burchaklari yumaloq kvadrat (2D), markazda
module u_kvadrat(a, r) { offset(r) square(a - 2*r, center = true); }

// Burchaklari yumaloq toʻrtburchak (2D), markazda.  s = [en, boʻy]
module u_turt(s, r) { offset(r) square([s[0] - 2*r, s[1] - 2*r], center = true); }

// Toʻrt burchakda takrorlash (90 gradusdan burib)
module u_burchak4() { for (a = [0, 90, 180, 270]) rotate(a) children(); }

// Yotqizilgan plata maketi: X ga perpendikulyar, x0 dan +x tomonga qalinlashadi.  s = [y, z, qalinlik]
module u_yon_plata(x0, y0, z0, s) { translate([min(x0, x0 + s[2]), y0, z0]) cube([abs(s[2]), s[0], s[1]]); }
