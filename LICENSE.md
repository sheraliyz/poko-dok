# Licences

Copyright 2026 sheraliyz

Poko Dok uses three licences. The full texts are in the folder [LICENSES](LICENSES).

| What | Where | Licence |
|---|---|---|
| Hardware: case drawings (`.scad`, `.dxf`), later the board files | `case/`, later `hardware/` | [CERN-OHL-S-2.0](LICENSES/CERN-OHL-S-2.0.txt) |
| Firmware, software and scripts | `firmware/`, `case/*.py` | [MIT](LICENSES/MIT.txt) |
| Documents and pictures | `*.md`, `docs/`, `media/` | [CC-BY-SA-4.0](LICENSES/CC-BY-SA-4.0.txt) |

If a file carries its own licence notice, that notice counts.

## Notice for the hardware

This source describes Open Hardware and is licensed under the CERN-OHL-S v2.

You may redistribute and modify this source and make products using it under the terms of the CERN-OHL-S v2 (https://ohwr.org/cern_ohl_s_v2.txt).

This source is distributed WITHOUT ANY EXPRESS OR IMPLIED WARRANTY, INCLUDING OF MERCHANTABILITY, SATISFACTORY QUALITY AND FITNESS FOR A PARTICULAR PURPOSE. Please see the CERN-OHL-S v2 for applicable conditions.

Source location: https://github.com/sheraliyz/poko-dok

As per CERN-OHL-S v2 section 4, should You produce hardware based on this source, You must where practicable maintain the Source Location visible on the board, on the case or in the documentation of the product.

In short, and without replacing the licence text: you may build, change and sell this hardware. If you pass on a board, a case or changed design files, you have to offer the complete source, including your changes, under the same licence. List your changes with their date, for example in [CHANGELOG.md](CHANGELOG.md).

## Parts made by others

- The firmware build downloads ESP-IDF and three components of Espressif (`esp_tinyusb`, `mdns`, `led_strip`). They are not part of this repository and keep their own licences.
- Samsung, Galaxy and DeX are trademarks of Samsung Electronics, YouTube is a trademark of Google LLC. The licences above give no rights to trademarks. This project is not affiliated with or endorsed by either company.
