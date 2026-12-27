# Firmware and remote control

This firmware turns an ESP32-S3 board into a USB keyboard, mouse and touch screen for a Galaxy S22 running Samsung DeX. The board also serves a remote control page over Wi-Fi. You open the page on your phone, press YouTube, and it opens on the TV. Neither phone needs an app.

![The remote control on the right, a simulated TV on the left](../media/remote-demo.jpg)

*Screenshot of the [demo](demo/index.html). The remote is the real page from the firmware, the TV and the S22 are simulated.*

**Version 1.0.0 has only run in an emulator so far.** I have not tested it on a real ESP32-S3 board, with real Wi-Fi, with an S22 or with a TV. The texts on the remote and the comments in the code are in Uzbek.

## What you need

- An ESP32-S3 board with at least 4 MB of flash, for example an ESP32-S3-DevKitC-1. A plain ESP32, an ESP32-C3 or an ESP32-S2 will not work. Boards with two USB ports are the easiest: `UART` is for flashing, `USB` goes to the S22.
- A USB-C hub with HDMI, USB ports and a charging input (PD).
- A USB cable that carries data, from the hub to the board.
- A Samsung phone with DeX. I chose the keys for the S22.

## Build and flash

The project uses ESP-IDF 5.5.7. With Docker, from this folder:

```
docker run --rm -v "$PWD:/project" -w /project espressif/idf:v5.5.7 idf.py build
```

With ESP-IDF installed, `idf.py build` is enough. Then connect the `UART` port and flash:

```
cd build
python -m esptool --chip esp32s3 write_flash @flash_args
```

There is no ready-made file to download yet. I will add one after the first test on a real board.

## First start

1. The board opens a Wi-Fi network called `Poko-Dok` with the password `pokodok1`. Join it with your phone. The setup page opens by itself; if not, go to `http://192.168.4.1`.
2. Choose your own Wi-Fi (2.4 GHz), type its password and choose a PIN of 4 to 8 digits.
3. Go back to your own Wi-Fi and open `http://pokodok.local`. You can add the page to the home screen.
4. Connect the `USB` port of the board to the hub, and the hub to the S22.

| LED | Meaning |
|---|---|
| Blue, blinking | waiting for setup |
| Yellow, blinking | connecting to Wi-Fi |
| Green, blinking | Wi-Fi is fine, no S22 connected |
| Green | ready |
| Red | the BOOT button is held, or the settings are being erased |

Hold BOOT for 5 seconds to erase the Wi-Fi settings and the PIN. Your buttons stay.

## Buttons are small scripts

Every button on the remote runs a list of steps. You can change them in the settings of the remote. This is the default for YouTube:

```
key META+B
wait 1800
key CTRL+L
wait 300
text youtube.com
key ENTER
```

| Step | What it does |
|---|---|
| `key CTRL+L` | presses a key, with CTRL, SHIFT, ALT or META |
| `text hello` | types text, Latin letters only |
| `url {q}` | types text encoded for a web address, in any script. `{q}` is what you typed in the search box |
| `media PLAY` | PLAY, NEXT, PREV, STOP, MUTE, VOL_UP, VOL_DOWN, HOME, BACK, SEARCH |
| `system WAKE` | POWER, SLEEP, WAKE |
| `wait 500` | waits, in milliseconds |
| `tap 50 90`, `hold 50 90` | touches the screen at x and y, in percent |
| `swipe 50 80 50 20` | swipes from one point to another |
| `move 10 -5`, `click`, `wheel -3` | mouse |

I do not know yet which way of opening YouTube works best on the S22, so the settings offer three: through the browser, by its name in the app search, or by tapping its icon.

## Protocol

Programs can use the same connection as the remote. Messages are JSON, sent over the WebSocket `/ws` or, one per line, over the UART at 115200 baud. The UART needs no PIN. It also prints log lines and empty lines, so ignore everything that does not start with `{`.

| Send | Effect |
|---|---|
| `{"t":"hello","key":"..."}` | log in with a key. The answer holds the version and the settings |
| `{"t":"pin","pin":"1234"}` | get the key |
| `{"t":"key","k":"META+B"}` | press a key |
| `{"t":"med","k":"PLAY"}`, `{"t":"sys","k":"WAKE"}` | media key, system key |
| `{"t":"txt","s":"hello","enter":true}` | type text |
| `{"t":"tap","x":0.5,"y":0.9}` | touch, from 0 to 1. With `"hold":true` a long touch |
| `{"t":"swipe","x":0.5,"y":0.8,"x2":0.5,"y2":0.2,"ms":300}` | swipe |
| `{"t":"mv","x":10,"y":-5}`, `{"t":"wh","y":-1}`, `{"t":"ck","b":1}` | mouse movement, wheel, click |
| `{"t":"run","a":"youtube"}` | run a button |
| `{"t":"try","steps":["key META+B"]}` | run steps without saving them |
| `{"t":"stop"}` | stop everything |

Add a number as `"id"` and the board answers `done` when the command has finished, or `err` with the reason. Every 2 seconds it sends its state: `{"t":"st","usb":1,"busy":false,...}`, where `usb` is 0 without a phone, 1 with one and 2 when the phone sleeps.

## Security

- Every connection over Wi-Fi needs the PIN. After five wrong attempts the board waits 1 minute, then 2, 4 and so on up to 16.
- Pages from other websites cannot connect, because the board checks the `Host` and `Origin` headers.
- The connection is plain HTTP without encryption. Use it only in a Wi-Fi you trust and never forward its port to the internet: whoever controls the board controls the phone.

## What was tested

| What | How | Result on 2026-12-27 |
|---|---|---|
| Commands, PIN, scripts | on a PC, with address and undefined behaviour checks | 5,087 checks passed |
| Connecting and reconnecting to Wi-Fi | on a PC, with a simulated router in 2,400 random scenarios | passed |
| The whole firmware | in the ESP32-S3 emulator (QEMU) | 62 checks passed |
| The remote control page | in WebKit, the engine of Safari, at iPhone size | 39 checks passed |
| USB descriptors | with a Linux 5.10 kernel, the version family the S22 uses | keyboard, mouse, media keys and touch screen recognised |
| Real board, real Wi-Fi, S22, TV | | **not tested** |

The tests are in `sinov` (Uzbek for "test"):

```
IDF_PATH=/path/to/esp-idf sinov/ishga-tushir.sh          # on a PC, about a minute

idf.py -B build-sim -DSDKCONFIG=build-sim/sdkconfig -DSDKCONFIG_DEFAULTS="sdkconfig.defaults;sdkconfig.sim" build
(cd build-sim && python -m esptool --chip esp32s3 merge_bin --fill-flash-size 4MB -o sim.bin @flash_args)
SIM=build-sim/sim.bin python3 sinov/emulyator.py sinov/qemu.sh 18081 e2e build-sim/poko-dok.bin
```

`pult.py` checks the remote with Playwright, `tavsif.py` and `linux-hid.c` check the USB descriptors.

## Folders

| Folder | Contents |
|---|---|
| `components/core` | everything that does not depend on the hardware: keys, scripts, PIN, protocol, Wi-Fi logic |
| `main` | USB, Wi-Fi, web server, UART, LED |
| `web` | the remote control page |
| `sinov` | tests |
| `demo` | the remote with a simulated TV. Open `index.html` in a browser |

The same firmware is meant to run on the Poko Dok main board later. Its power, fan, sensor and button functions are not written yet.
