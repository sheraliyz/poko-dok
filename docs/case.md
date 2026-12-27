# Case

A black acrylic box with fluorescent green edges, 262 x 178 x 158 mm, or 176 mm high with feet and cap nuts. It is made of 21 laser-cut parts (19 needed, 2 spare washers) held by screws and four threaded rods. No 3D printer and no glue are needed; only the green plate behind the lettering is held by double-sided tape.

The case exists as a 3D model. Collisions and the assembly order were checked in that model by script. No sheet has been cut yet.

## Cutting files

| File | Sheet | Parts | Sheet size | Cut length |
|---|---|---|---|---|
| [`case/dxf/1-qora.dxf`](../case/dxf/1-qora.dxf) | black, opaque | 17 | 541 x 482 mm | 17.5 m |
| [`case/dxf/2-neon-yashil.dxf`](../case/dxf/2-neon-yashil.dxf) | fluorescent green, transparent | 4 | 274 x 372 mm | 7.9 m |

`case/poko-dok-dxf-v2.zip` holds the same two files under English names, ready to send to a cutting service. Units are millimetres, and every line is a through cut on the layer `CUT`.

The material is cast acrylic sold as "3 mm". Such sheets are usually thinner than their name, 2.6 to 2.9 mm. The slots are 3.1 mm wide, which fits sheets from 2.6 to 3.0 mm.

- If a tab is loose in a thin spot, wrap one layer of clear tape around it.
- If your sheet is thicker than 3.0 mm, make new files. This needs OpenSCAD and the Python packages ezdxf, shapely and numpy:

```
cd case
OPENSCAD=openscad python3 dxf_chiqar.py new -D 't=3.1'
```

`params.scad` holds all dimensions. `k2d.py`, `k3d.py` and `k3d_qalin.py` check for thin spots, collisions and the assembly path; the last one checks other sheet thicknesses, for example `python3 k3d_qalin.py 2.6,2.9,3.0`.

## Part names

The names in the files are Uzbek:

| Name | Part | Count | Colour |
|---|---|---|---|
| `asos` | base | 1 | green |
| `hoshiya` | top frame | 1 | green |
| `panjara` | fan grille | 1 | green |
| `yozuv_orqa` | plate behind the lettering | 1 | green |
| `qopqoq` | lid | 1 | black |
| `old_devor` | front wall | 1 | black |
| `orqa_devor` | rear wall | 1 | black |
| `chap_devor`, `ong_devor` | left wall, right wall | 1 each | black |
| `supa` | deck above the main board | 1 | black |
| `sahna` | upright mounting plate for the phone and the hub module | 1 | black |
| `ulagich_plastina` | replaceable connector plate on the back | 1 | black |
| `koprik` | clamp bar for the heatsink | 2 | black |
| `oled_planka` | bar that holds the OLED | 1 | black |
| `quloq` | bracket for the front board | 2 | black |
| `shayba` | washer (2 needed, 2 spare) | 4 | black |

## Hardware

| Item | Count | Where |
|---|---|---|
| M4 threaded rod, 170 mm | 4 | corners. 160 mm is too short and 180 mm too long; cut them from a 1 m rod if needed |
| M4 cap nut | 4 | on top of the lid |
| M4 nut | 16 | 12 on the rods, 4 on the fan |
| M4 washer | 16 | rods |
| M4 x 40 screw | 4 | fan |
| M3 standoff, 8 mm with 6 mm thread | 4 | under the main board |
| M3 standoff, 15 mm, female on both ends | 2 | on the left holes of the main board, with a 0.5 mm washer |
| M3 standoff, 25 mm, female on both ends | 2 | right side of the deck |
| M3 x 6 screw | 10 | 6 under the base, 4 on the deck |
| M3 x 12 screw | 20 | mounting plate 2, rear wall 2, connector plate 4, OLED 2, front ports 2, extension connectors 8 |
| M3 x 40 screw | 4 | phone heatsink |
| M3 nut | 30 | |
| Adhesive rubber foot, 10 mm high | 4 | under the base |
| 5 mm silicone pad, 3 mm cable ties, double-sided tape, white paper | | phone, modules, lettering |

The fan is an ARCTIC P14 Pro (140 mm). The model has room for a 40 x 40 x 20 mm heatsink on the phone and for six 22 x 45 mm supercapacitors on the base.

## Assembly

1. Base: fit the four threaded rods with a nut below and a nut above, the standoffs for the main board, the two 25 mm standoffs and the rubber feet. Mount the main board and the supercapacitors.
2. On the table: pull the mounting plate to the deck with two screws from below. Put the phone and its heatsink on the front of the plate and the hub module on the back.
3. Lower this assembly onto the standoffs and fix it with four screws.
4. Slide in the rear wall from behind, with the connectors, the splitter and the capture module already on it. Two screws pull it to the deck.
5. Join the left wall, the green grille and the fan with four M4 x 40 screws and lower them from above. The fan has to blow into the case.
6. Front wall: put white paper and the green plate behind the lettering, fit the OLED and the front board, and lower the wall into the slots of the base. The front board goes in with its parts facing down and the text "THIS SIDE UP" on top; turn its two `quloq` brackets so that their slots are above the middle. The headset jack is then on the left and USB-C on the right.
7. Lower the right wall from above.
8. Turn the support nuts on the rods until they are level with the top of the walls. Fit the green frame, the lid and the cap nuts. Do not overtighten, acrylic cracks.

Air enters through the fan on the left, passes the phone's heatsink and leaves through the slots in the lid, the front and the back.

## Limits for the boards

- Main board: 100 x 100 x 1.6 mm, M3 holes 4 mm from the edges, parts not higher than 12 mm.
- Positions on the rear edge, measured from the left side of the board as seen from the front of the case: DC jack 12 mm (axis 6.5 mm above the board), HOST USB-C 34 mm, buttons 58 mm (Power), 72 mm (Volume down) and 86 mm (Volume up). The button stems are 8.35 mm long.
- Front board: 55 x 23.6 x 1.6 mm, parts facing down. Seen from the front of the case, the headset jack is 10 mm left of the centre and USB-C is 10 mm right of it.
