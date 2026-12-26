# Load the programs

There are two: one for the toy and a tiny one for the dock. You need a computer, a USB data cable and about half an hour.

## 1. Get the Arduino IDE ready

1. Install the [Arduino IDE](https://www.arduino.cc/en/software).
2. Open File > Preferences. In "Additional boards manager URLs", paste `https://espressif.github.io/arduino-esp32/package_esp32_index.json`
3. Open the Boards Manager, search for **esp32** by Espressif, pick version **3.0.7** and install it. That's the version I checked the program against.
4. Open the Library Manager and install these. If it offers to add others, choose **Install without dependencies**:
   - Adafruit MLX90640
   - Adafruit BusIO
   - VL53L0X by Pololu

## 2. The toy

1. Open `code/cat_toy/cat_toy.ino`. It's ready to load as it is, with no phone connection.
2. Want a phone connection? In the `settings.h` tab, change `CONNECT`:

   | Setting | What you get |
   |---|---|
   | `WIFI` | A page at `http://cat-toy.local` with its map, and updates without a cable. If it can't find your Wi-Fi, it makes its own hotspot |
   | `BLUETOOTH` | The [remote page](https://sohaib-z.github.io/cat-toy-robot/remote/) in Chrome on Android, Windows or a Mac. It doesn't work on an iPhone |
   | `OFFLINE` | Nothing at all. It still plays, learns and charges, but it can't know when it's night |

3. For Wi-Fi or Bluetooth, also copy `secrets.example.h`, call the copy `secrets.h`, and fill in your Wi-Fi, a password and a PIN of your own. Git ignores that file, so your passwords stay on your computer.
4. Under Tools, set:
   - Board: **ESP32S3 Dev Module**
   - Flash Size: **8MB**
   - Partition Scheme: **8M with spiffs (3MB APP/1.5MB SPIFFS)**
5. Plug the cable into the port marked **UART** or **COM**, pick that port, and press Upload.

## 3. The dock

Open `code/cat_toy_dock/cat_toy_dock.ino`, choose the board **ESP32C3 Dev Module**, and upload. Point a phone camera at the dock. You should see three faint purple lights.

## 4. Bench tests

Prop the toy up so its wheels are in the air. Open Tools > Serial Monitor, set it to **115200** and **New Line**, and send one word at a time:

| Send | What should happen |
|---|---|
| `test` | It prints every sensor twice a second. Wave a hand in front of each one |
| `left`, `right` | That wheel rolls forward for a moment, and its count goes up. These are the toy's own left and right |
| `tail` | The tail wags for five seconds |
| `sound` | Six sounds |
| `heat` | It says where the warmest spot is. Try it with your hand |
| `dock` | Which lights each finder sees |
| `forget` | Forgets your cat and its map |
| `go` | The program takes over |

If a wheel turns the wrong way, a count goes down, or the heat picture is mirrored, flip it in `settings.h`. No need to resolder.

Then hold the toy and move each drop sensor over a table edge. The wheels have to stop every time. Don't let it drive until they do.

## If something's wrong

| What you see | Try this |
|---|---|
| `NOT FOUND` beside a sensor | Check its four wires, then its green one |
| It won't drive at all | It needs every drop sensor and the motion sensor. Send `test` and look for the missing one |
| It thinks it's always at a ledge | The film may still be on a drop sensor, or the floor is very dark or shiny |
| It can't find the dock from across the room | Raise `kBrightness` in the dock's program from 4 to 8 |
| It drives at the wall opposite the dock | Lower `kBrightness` to 3. The light is bouncing off the wall |
| Distances on its map are off | Send `test`, mark a wheel, roll it one full turn and see how much its count changes. Put that number in `kCountsPerTurn` in `src/brain/tuning.h` |

## Change the program and test it without a toy

```
./code/simulator/run_tests.sh
```

That builds the pretend house and runs every test. It needs `g++` or `clang++`. If you change the phone page, run `python3 code/make_page.py`. If you change the brain, run `code/web/build.sh` so the website gets the new one too.
