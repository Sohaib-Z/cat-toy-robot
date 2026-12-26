# Wiring

> **Nobody has built this circuit yet.** Get someone who knows electronics to check it before you connect the battery.

**"Right" and "left" on this page are as you see them with the toy's face toward you.** The program thinks the other way round, from inside the toy. `code/cat_toy/pins.h` does the swap, so follow this page and don't worry about it.

## Power

```mermaid
flowchart LR
  pad[Charging coil, 5 V] -->|1N5819 diode| vbus[Charger VBUS]
  usb[USB-C socket] --> dc[Charger DC jack pads]
  vbus --- ch((Charger<br>bq24074))
  dc --- ch
  bat[Battery] <--> ch
  therm[Battery heat sensor] --> ch
  ch -->|OUT, 1.5 A fuse| sw[Power switch] --> boost[5 V booster]
  boost --> main[Main board]
  boost --> drv[Motor driver] -->|0.25 A fuse each| mot[Two motors]
  boost -->|0.25 A fuse| srv[Tail servo]
  boost --> amp[Sound amplifier]
  main -->|3.3 V| sens[All the sensors and wheel counters]
```

- The diode's striped end faces the charger. It's meant to keep cable power out of the coil.
- The USB-C socket goes to the DC jack pads, never to VBUS. The charger has to keep the two supplies apart.
- Set the charger to 500 mA. That's all the wireless coil can give.
- Sensors and wheel counters run on 3.3 V, never 5 V.
- A 470 µF capacitor sits across 5 V and GND on the join board.

## The toy's pins (ESP32-S3)

| What | Pin |
|---|---|
| Sensor bus, SDA and SCL | 8, 9 |
| Right motor, AIN1 and AIN2 | 10, 11 |
| Left motor, BIN1 and BIN2 | 12, 13 |
| Right wheel counter, C1 and C2 | 42, 41 |
| Left wheel counter, C1 and C2 | 40, 39 |
| Front distance sensors, wake: middle, right, left | 5, 6, 7 |
| Front drop sensors, wake: right, left | 4, 15 |
| Rear drop sensors, wake: right, left | 38, 48 |
| Front middle drop sensor, wake | none, leave it unconnected |
| Tail servo | 14 |
| Sound: BCLK, LRC, DIN | 47, 21, 3 |
| Dock finders: middle, right, left | 16, 17, 18 |
| Battery gauge | 1 |
| Parked gauge | 2 |

Each gauge is two 100 kΩ resistors in a row, with the pin in the middle. Never join the battery or the coil to a pin without them.

One of pins 38 and 48 also drives the little light on some main boards, so it may flicker. That's fine.

## The sensor bus

Ten sensors share the same two wires. All eight distance sensors wake up with the same address, so the program wakes them one at a time and gives each its own.

| Sensor | Address |
|---|---|
| Ahead: its own left, middle, right | 0x30, 0x31, 0x32 |
| Down: its own front left, front right, rear left, rear right | 0x34, 0x35, 0x36, 0x37 |
| Down: front middle, always awake, so it's renamed first | 0x38 |
| Heat sensor | 0x33 |
| Motion sensor | 0x68 |

## The dock's pins (ESP32-C3)

| What | Pin |
|---|---|
| Left eye | 4 |
| Right eye | 5 |
| Nose | 6 |

- Each light has its own 100 Ω resistor.
- Wrap the nose light in foil tape. The plastic lets infrared through, and the nose must only shine down its tunnel.
- Power the dock from a USB-A adapter, 5 V and at least 2.5 A.
