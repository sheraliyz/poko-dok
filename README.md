# Poko Dok

Poko Dok makes a small desktop computer and TV box out of a used Samsung Galaxy S22 running Samsung DeX. Phones with a broken screen or a worn-out battery are usually thrown away although the processor still works. I want to use one as a desk computer instead.

An ESP32-S3 is its USB keyboard, mouse and touch screen. It serves a remote control page to any phone on the same Wi-Fi, and later an AI assistant will use the same connection. The computer is operated through real hardware, with no special software on the S22.

![Render of the Poko Dok case: a black acrylic box with green edges and a large fan on the left side](media/hero.jpg)

*This picture is a render. Nothing has been built yet.* More renders and a short video are in [media](media/README.md).

This is a personal, non-commercial project. It is not affiliated with or endorsed by Samsung.

## Status

As of 2026-12-27:

| Part | Status |
|---|---|
| [Firmware and remote control](firmware/README.md) for a ready-made ESP32-S3 board | Version 1.0.0, tested in an emulator only |
| [Case](docs/case.md) design and laser cutting files | Done, not cut yet |
| Main board and front port board | Designed in KiCad, its rule checks show no errors, not ordered yet. The files are not published yet, they will be added here once the first boards are ordered |
| Galaxy S22 | Bought, not here yet |
| Running the S22 without its battery | **Untested** |
| MCP server for the AI assistant | Not started |
| Assembled computer | Not started |

Nothing here has run on real hardware. All numbers are calculated or come from data sheets.

## Two versions

### 1. With ready-made parts

The phone stays closed and keeps its battery. A USB-C hub connects it to the TV, and an ESP32-S3 board in one of the hub's USB ports makes it controllable from your phone. This is the version I will test first.

```mermaid
%%{init: {"flowchart": {"rankSpacing": 30, "nodeSpacing": 40, "padding": 9}}}%%
flowchart TB
    PHONE["Your phone<br/>remote control page"] -->|Wi-Fi| ESP["ESP32-S3 board"]
    ESP -->|"USB keyboard, mouse,<br/>touch screen"| HUB["USB-C hub"]
    HUB <-->|USB-C| S22["Galaxy S22<br/>running Samsung DeX"]
    HUB -->|HDMI| TV["TV or monitor"]
```

![The remote control on the right, a simulated TV on the left](media/remote-demo.jpg)

*Screenshot of the demo. The remote is the real page from the firmware, the TV and the S22 are simulated. The texts are in Uzbek.*

What you need and how to install it: [firmware](firmware/README.md).

### 2. With my own board

This is the goal. The mainboard of the phone moves into the acrylic case and runs without its battery. A main board of my own design supplies it with power, cools it, presses its buttons and connects it to the PC that runs the AI assistant.

```mermaid
%%{init: {"flowchart": {"rankSpacing": 26, "nodeSpacing": 40, "padding": 9}}}%%
flowchart TB
    ADP["12 V adapter"] --> PWR["Main board"]
    BANK["Backup:<br/>supercapacitors"] <--> PWR
    PWR -->|"power, no battery"| S22["Galaxy S22 mainboard<br/>running Samsung DeX"]
    S22 <-->|USB-C| DOCK["USB-C hub module<br/>HDMI, Ethernet, USB"]
    DOCK -->|HDMI| SPL["HDMI splitter"]
    DOCK <-->|"keyboard, mouse, sound"| PWR
    SPL --> MON["Monitor or TV"]
    SPL --> CAP["HDMI capture"]
    PWR <-->|"control, sound"| PC["PC with the AI assistant"]
    CAP -->|picture| PC
```

As designed, not tested:

- 12 V input. The phone gets its power from the board instead of the battery.
- Supercapacitor backup, so that the phone can shut down cleanly after a power cut.
- Relays for the phone's three buttons, and real buttons on the back that need no firmware.
- Sound both ways between phone and PC. Headset jack and USB-C on the front; HDMI, Ethernet and two USB-A ports on the back.
- 140 mm fan with speed control, temperature sensor, OLED status screen.
- Laser-cut acrylic case, 262 x 178 x 158 mm, no 3D printing and no glue.

![Animated render of the Poko Dok case](media/poko-dok.gif)

*Render.*

## Repository layout

| Folder | Contents |
|---|---|
| `firmware/` | ESP32-S3 firmware, remote control page, tests, and a demo that runs in a browser |
| `case/` | OpenSCAD sources, DXF cutting files, check scripts |
| `docs/` | Description of the case |
| `media/` | Renders and a screenshot |
| `LICENSES/` | Full licence texts |

## Roadmap

1. Test the firmware on a real ESP32-S3 board with the S22 and a TV.
2. Run the S22 from a bench supply without its battery. The second version depends on this.
3. Order the boards and publish their files.
4. Write the MCP server.
5. Cut the case, assemble the computer, replace the renders with photos and measurements.

## Safety

- The first version needs no opened phone.
- Please do not copy the second version yet. Taking the cell out of a phone battery can start a fire, and a charged supercapacitor bank can push more than 100 A through a short circuit. I will describe the steps when I have tested them.
- There is no safety certification and no warranty.

## Licence

Hardware CERN-OHL-S-2.0, firmware and software MIT, documents and pictures CC-BY-SA-4.0. [LICENSE.md](LICENSE.md) explains the split. Copyright 2026 sheraliyz.

## Credits

Made with [ESP-IDF](https://github.com/espressif/esp-idf), [OpenSCAD](https://openscad.org/), [KiCad](https://www.kicad.org/) and [Blender](https://www.blender.org/). I used an AI assistant (Claude) for calculations, drawings, code and texts. Samsung, Galaxy and DeX are trademarks of Samsung Electronics, YouTube is a trademark of Google LLC.
