<h1 align="center">Roaming cat toy</h1>

<p align="center">A little robot that finds my lazy cat, starts a game, and learns what my cat likes.<br>No camera. No cloud. It drives itself home to charge.<br>Made by <a href="https://github.com/Sohaib-Z">Sohaib-Z</a></p>

<p align="center"><img src="images/playing.gif" alt="The toy playing with a cat in the simulator, then drawing its own map of the house" width="680"></p>

<p align="center">
  <a href="https://sohaib-z.github.io/cat-toy-robot/"><b>Play with it in your browser</b></a> &nbsp;&nbsp;|&nbsp;&nbsp;
  <a href="https://sohaib-z.github.io/cat-toy-robot/build.html"><b>Build it, step by step in 3D</b></a>
</p>

<p align="center">
  <a href="https://github.com/Sohaib-Z/cat-toy-robot/actions/workflows/check.yml"><img src="https://github.com/Sohaib-Z/cat-toy-robot/actions/workflows/check.yml/badge.svg" alt="Whether the tests pass and the program compiles"></a>
</p>

That's the toy's real program in the picture, running in a pretend house. The dots on the floor are the map it draws for itself as it goes. The red ring is where it *thinks* it is.

## What it does

- **Finds the cat by warmth.** It sees 768 warm or cool dots, not a picture. That's enough to say "something cat-sized is over there".
- **Learns what's fun.** It has 84 moves, from a slow creep to a fast zigzag with a squeak. After each one it sits still and watches. Three small neural networks work out what this cat likes.
- **Draws its own map** of walls, clear floor, and where the cat likes to be. It never forgets a ledge.
- **Goes home by itself.** The dock shines three invisible lights, and the toy follows them onto a wireless charging pad.
- **Keeps to itself.** Everything it learns stays on the toy. Wi-Fi and Bluetooth are both optional.

## Is it real?

Not yet. **Nobody has built one.** The shape, the wiring and the program are all done, and I've tested them on a computer as hard as I could:

| What I tried | What happened |
|---|---|
| Let it roam beside open stairs | 0 falls in 997 tries. It backed away from 1,257 edges |
| Ten minutes in a house with stairs and a cat | 0 of 100 fell |
| Find the cat within ten minutes | 81 of 100, usually in 40 seconds |
| Learn what the cat likes | 41% of its moves were ones the cat likes, against 16% when guessing |
| Get a lazy cat to play for 50 minutes | 377 swats, against 60 when guessing |
| Drive home on a low battery | 96 of 100 made it, usually in 75 seconds |
| The real wiring code on a pretend circuit board | The readings matched the house, and 22 of 24 toys got home |
| Pick it up, or jam a wheel | Motors off within 0.02 s and 0.42 s |

<p align="center"><img src="images/its-own-map.jpg" alt="The website, with the map the toy drew laid over the real rooms" width="720"></p>

<p align="center"><i>Dots and squares are the map it drew. It never gets to see the real one.</i></p>

In 1,000 longer runs, one toy went down the stairs. The cat swatted it over the edge. That's cats for you, so gate your stairs.

[All the test results](code/simulator/RESULTS.md). GitHub runs them again every time the code changes, and compiles the program for the real boards too.

A pretend house is kinder than a real one. Expect to fix things.

## Look inside

<p align="center"><img src="images/pulled-apart.jpg" alt="The toy pulled apart into its shell, battery, boards, wheels and bumper" width="720"></p>

It's a smooth 15 cm puck, low and hard to tip over. The bumper and tail are soft.

| | |
|---|---|
| **Brain** | ESP32-S3 |
| **Sees** | Heat sensor (MLX90640), 3 distance sensors ahead, 5 looking down for ledges |
| **Feels** | Motion sensor, so it knows a paw from a wall |
| **Moves** | 2 motors that count their own turns, and a tail servo |
| **Power** | 2500 mAh lithium battery, wireless charging, and a USB-C socket for backup |
| **Dock** | ESP32-C3, 3 infrared lights, a charging coil |
| **Costs** | About CA$495 in parts, plus tax and shipping |

## Download it and try it

You don't need the toy, an account or any soldering. Press the green **Code** button, choose **Download ZIP** and unzip it, or:

```
git clone https://github.com/Sohaib-Z/cat-toy-robot
cd cat-toy-robot
```

| To do this | Run this | You need |
|---|---|---|
| Open the website on your own computer | `python3 -m http.server -d docs`, then go to `http://localhost:8000` | [Python](https://www.python.org/downloads/) |
| Test the program in the pretend house | `./code/simulator/run_tests.sh` | `g++` or `clang++`. On Windows, use [WSL](https://learn.microsoft.com/windows/wsl/install) |
| Put the program on a real toy | [Follow this guide](guide/programs.md) | Arduino IDE and the boards |

On Windows, type `py` instead of `python3`. Opening `index.html` with a double-click won't work, because browsers block 3D files loaded that way.

## Build your own

<p align="center"><a href="https://sohaib-z.github.io/cat-toy-robot/build.html"><img src="images/build-guide.jpg" alt="The Build it page, showing the wiring step in 3D" width="720"></a></p>

1. **Buy the parts.** [Parts list with prices and shops](parts-list/README.md)
2. **Print the plastic.** [Files are in `3d-model`](3d-model/README.md). A library or makerspace can do it if you have no printer
3. **Put it together.** [In 3D](https://sohaib-z.github.io/cat-toy-robot/build.html), or [as text](guide/assembly.md), with a [wiring guide](guide/wiring.md)
4. **Load the programs.** [How to do it, and how to test each part](guide/programs.md)

> [!WARNING]
> This has a lithium battery that charges on its own, and it's made for an animal that bites things.
> - Get someone who knows electronics to check your wiring before you connect the battery.
> - Stay with it for the whole first charge, and keep a smoke alarm in the room.
> - Keep stairs gated. Very dark or shiny floors can fool its drop sensors, and a cat can always swat it over the edge.
> - Look for bite marks every week, and replace a chewed tail or bumper.

## What's in here

| Folder | What's in it |
|---|---|
| [`code`](code/README.md) | The program, the simulator and the tests |
| [`docs`](docs) | The website |
| [`guide`](guide) | Assembly, wiring and loading the programs, as text |
| [`3d-model`](3d-model/README.md) | Files to print or change |
| [`parts-list`](parts-list/README.md) | What to buy |

## License

Made by [Sohaib-Z](https://github.com/Sohaib-Z). [MIT license](LICENSE): build it, change it and share it, as long as you keep the credit in the `LICENSE` file.
