# How the code is laid out

| Folder | What's in it |
|---|---|
| `cat_toy/` | The toy's program, for an ESP32-S3 |
| `cat_toy/src/brain/` | The clever part. It never touches a wire: numbers go in, decisions come out |
| `cat_toy_dock/` | The dock's program, for an ESP32-C3 |
| `simulator/` | A pretend house, toy and cat, and all the tests |
| `simulator/fake_board/` | A pretend circuit board, so the real driver code can be tested too |
| `web/` | Turns the brain into WebAssembly for the website |

The same brain runs in all three places:

```mermaid
flowchart TB
  brain["src/brain<br>finds, plays, learns, maps, drives home"]
  brain --> toy["The real toy<br>hardware.cpp reads the sensors"]
  brain --> tests["The tests<br>a pretend house, hundreds of times"]
  brain --> web["The website<br>one pretend house you can play with"]
```

## What the brain does, fifty times a second

1. **Reflexes.** Picked up? At a ledge? Wheel stuck? Battery empty? Then stop and deal with that. Nothing else gets a say.
2. **Look after itself.** Go home when it's low, tired, or told to.
3. **Have fun.** Look for the cat, sneak up, try a move, sit still and watch, learn.

| File | Its job |
|---|---|
| `brain.*` | Decides what to do |
| `cat_finder.*` | Finds a cat-sized warm blob in 768 heat dots |
| `learner.*` | Three small neural networks that learn which of 84 moves this cat likes |
| `house_memory.*` | Draws a map and finds the way |
| `homing.*` | Follows the dock's three lights and parks |
| `wheels.*` | Steady speeds, and knowing how far it went |
| `sounds.*` | Makes chirps and crinkles out of maths |
| `beacon.h` | How the dock's lights blink, shared with the dock |
| `tuning.h` | Every number you might want to change |

[How to load it onto the boards](../guide/programs.md)
