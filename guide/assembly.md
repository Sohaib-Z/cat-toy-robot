# Put it together

> The [Build it page](https://sohaib-z.github.io/cat-toy-robot/build.html) shows every one of these steps in 3D. This is the same text, for reading or printing.

> **Before you start:** nobody has built one yet. Lithium batteries can catch fire if they're wired wrong, so get someone who knows electronics to check your work before step 41.

## Before you print

### Measure your parts before printing

- Makers vary, so check the parts you bought.
- Battery: at most 65 mm × 51 mm × 8 mm. It needs built-in protection, and ideally a mark for IEC 62133 or UL 1642.
- Speaker: 30 × 20 × 5 mm.
- Distance sensors: 25 × 12 mm. Heat sensor: 19 × 19 mm.
- Switch: made for an 8.5 × 13.5 mm hole.
- Charging socket: for a 12 mm hole, with a rim up to 15.2 mm.
- If one is bigger, change the design before you print.

### Test both ESP32 boards

- Plug each one into your computer.
- Load the Blink example from the Arduino IDE.
- Swap a dead board now, while it's easy.

### Print the hard parts

- Print one motor pod first and try a motor in it.
- Let the slicer add supports. The shell, face and dock need them inside.
- Pick out every support, above all from the sensor holes and the tail's hole.

### Print the soft bumper and tail

- This filament bends, so print it slowly and dry it first.
- Print the tail solid, at 100% infill. It is thick on purpose. Throw it out if any layer splits.

## Get the parts ready

### 1. Melt the inserts into the shell

- Set the iron to about 240 °C, and open a window.
- Rest an insert on the hole and let it sink under light pressure.
- Stop when it's level. Let it cool before you touch it.

*You need: soldering iron*

### 2. Add inserts to the base

- Four in the deck's posts and one in the post at the back.
- Then turn it over. The two short ones go in from below, beside the front of the wheel openings.

*You need: soldering iron*

### 3. Add inserts to the pods and face

- The pods take the short inserts, two in each.
- The face takes two in the bottom of its foot.

*You need: soldering iron*

### 4. Screw each motor into its pod

- Plug the cable into the motor first.
- Drop the shaft into the slot and push the gearbox against the end wall.
- Turn the M1.6 screws with two fingers only. They strip easily.

*You need: hex key*

### 5. Push the wheels on

- Line up the flat on the shaft.
- Hold the gearbox, never the small circuit board at the other end.
- Stop 2 mm from the pod, so the wheel clears the screw heads.
- Do this now. There's no room once the pods are in the base.

### 6. Fit the switch and speaker

- Solder a 200 mm lead to each tab of both, and cover the tabs with heat shrink.
- Snap the switch in from below.
- Glue the speaker's edge into its rim, facing the slots.

*You need: hot glue*

### 7. Fit the charging socket

- Measure yours before you print the base. Its hole is a named size in the base, so it's easy to change.
- Push it in from below, and tighten its nut by hand.
- Its rim must sit inside the belly, clear of the floor.
- It's for charging by cable, with the toy on its side.

### 8. Stick the charging coil down

- Copper side down, flat in its recess, with thin double-sided tape.
- Keep screws and wires out from under it. Metal there gets hot.

### 9. Solder leads to the sensors

- Do this on all eight distance sensors, the heat sensor and the motion sensor.
- 200 mm each: red 3.3 V, black ground, blue SDA, yellow SCL.
- Add a green lead to XSHUT on seven of the distance sensors. The eighth is the front middle drop sensor, which needs none.
- Label each green lead with where its sensor goes.

## Fill the base

### 10. Glue in the five drop sensors

- Four have sloped seats, two ahead of the wheels and two behind. Their chips look down and outward, through the windows in the belly's edge.
- The fifth, with no green lead, lies flat on two rails at the front middle. Its chip looks straight down through the round hole.
- Peel off the films. Put a dab of hot glue at each end of a board, and none on a chip.

*You need: hot glue*

### 11. Drop in the drive units

- Lower each pod straight down, wheel through its opening.
- Screw it from below with two flat-head M3 × 6 screws.
- Spin both wheels. They must not rub.

*You need: hex key*

### 12. Screw on the three glides

- The tall one goes at the back, with the M3 × 12 screw.
- The two short ones go at the front, with M3 × 6 screws. They stay off the floor until it tips.
- Each screw head must sit deep inside, clear of the floor.

*You need: hex key*

### 13. Set the main board on its ledges

- Pins down, with the USB ends on your right when the toy's front faces you. The power switch is in the way on the left.
- Hold it with a dab of hot glue on each ledge.

*You need: hot glue*

### 14. Set the charger to 500 mA

- The wireless coil can only give 500 mA. This is for the Adafruit board, so follow the maker's guide for another.
- With a sharp knife, cut the trace on the 1.0A jumper. Bridge the 0.5A jumper with solder.
- Cut the trace on the THERM jumper too. The battery's heat sensor goes there.

## Boards and face

### 15. Tape the boards to the deck

- Use thin foam tape, so no solder joint touches the plastic hard.
- The charger hangs under the front shelf, parts down.
- The motor driver and 5 V boost board go on top of it.

### 16. Screw in the servo

- Its shaft goes on the toy's center line, with its body to the right, seen from the front.
- Use the two M2 × 6 screws, just until snug.

*You need: screwdriver*

### 17. Center the servo, then fit its arm

- Send the servo to 90° with the Arduino Servo example.
- Trim the two-ended arm to 19 mm long, tip to tip.
- Press it on, pointing left and right, and add its center screw.

### 18. Make the join board

- Cut stripboard to 5 strips × 18 holes, about 15 × 46 mm.
- Mark the strips 5V, GND, 3V3, SDA and SCL. Every hole in a strip is joined.
- Solder the 470 µF capacitor across 5V and GND, with its striped leg to GND.
- Tape it to the front of the battery lid, 5V strip nearest the front edge.

### 19. Tape two boards to the lid

- The sound amplifier goes left and the motion sensor right, seen from the front.
- Press the motion sensor down flat, so it feels every paw.

*You need: hot glue*

### 20. Fit the sensors in the face

- All go in from behind and look out of the front.
- Peel off their films, then slide each board straight in.
- Hot glue the board edges only, never a lens.
- The three black dock finders push into the small round holes.

*You need: hot glue*

## Wire it up

### 21. Lay it out like an open book

- Put the base, deck, lid and face side by side.
- Cut each lead to reach while they lie open. Then they can fold shut, and open again for a new battery.
- Solder to the pin ends on top of the main board.

### 22. Wire the coil to the charger

- Coil 5 V to the charger's VBUS, through the 1N5819 diode. Its striped end goes to the charger.
- Coil ground to GND.
- The diode is meant to keep cable power out of the coil.
- The battery stays unplugged until the checks.

*You need: soldering iron*

### 23. Wire the charging socket

- Socket red to the + pad of the charger's DC jack, and black to its − pad.
- Don't join it to VBUS, where the coil goes. The charger must keep the two supplies apart.
- Check red and black with a multimeter first.

*You need: soldering iron*

### 24. Wire the switch and boost board

- Charger OUT, through the 1.5 A fuse, to one switch tab. The other tab goes to the boost board's VIN.
- Cover the fuse and its legs with heat shrink.
- Charger GND to the boost board's GND.
- Off cuts the toy's power, but it can still charge.

*You need: soldering iron*

### 25. Run 5 V to the boards

- Boost VOUT and GND to the 5V and GND strips.
- From those strips, run a pair to:
  - the main board's 5V and G pins
  - the motor driver's VIN and GND

*You need: soldering iron*

### 26. Run 3.3 V and data

- Main board 3V3 to the 3V3 strip.
- Pin 8 to the SDA strip, and pin 9 to the SCL strip.
- Only 3.3 V parts go on these strips.

*You need: soldering iron*

### 27. Wire the motors to the driver

- Seen from the front:
  - right motor, M1 and M2 to AOUT1 and AOUT2
  - left motor, M1 and M2 to BOUT1 and BOUT2
- If a wheel later turns backward, swap its two wires.
- Put a 0.25 A fuse in each motor's M1 wire, in heat shrink. It's meant to cut a jammed motor before it gets hot.

*You need: soldering iron*

### 28. Wire the wheel counters

- These are the motors' other four wires.
- VCC to the 3V3 strip, never to 5 V. Main board pins can't take 5 V.
- GND to the GND strip.
- Right motor C1 and C2 to pins 42 and 41.
- Left motor C1 and C2 to pins 40 and 39.

*You need: soldering iron*

### 29. Wire the driver's controls

- AIN1, AIN2, BIN1 and BIN2 to pins 10, 11, 12 and 13.
- Join a pin marked SLP, EEP or STBY to the 3V3 strip.
- On a TB6612 board, join PWMA and PWMB to 3V3 as well.

*You need: soldering iron*

### 30. Wire the five drop sensors

- Red, black, blue and yellow of all five go to the 3V3, GND, SDA and SCL strips. The picture shows them for the front middle one only.
- Green, with right and left as seen from the front:
  - front right to pin 4, front left to pin 15
  - rear right to pin 38, rear left to pin 48
- The front middle one has no green wire.
- The main board's own light may flicker, as it shares one of these pins.

*You need: soldering iron*

### 31. Wire the motion sensor

- Red, black, blue and yellow go to the same four strips.

*You need: soldering iron*

### 32. Wire the servo and sound

- Servo: red to 5V through the last 0.25 A fuse, brown to GND, orange to pin 14.
- Amplifier: VIN to 5V and GND to GND.
- BCLK to pin 47, LRC to pin 21, DIN to pin 3.
- Speaker: bring its two leads up past the charging socket, beside the servo, to the amplifier's + and −.

*You need: soldering iron*

### 33. Wire the face's four sensors

- Lay the face in front of the base.
- Red, black, blue and yellow of all four go to the 3V3, GND, SDA and SCL strips.
- Green: middle to pin 5, right to pin 6, left to pin 7.

*You need: soldering iron*

### 34. Wire the three dock finders

- With the dome facing you, the legs are OUT, GND, VS from left to right.
- GND and VS go to the GND and 3V3 strips.
- OUT: middle to pin 16, right to pin 17, left to pin 18.

*You need: soldering iron*

### 35. Add the two battery gauges

- Each is two 100 kΩ resistors in a row, in heat shrink, with a wire from the middle.
- Charger LIPO, resistor, pin 1, resistor, GND: tells it when to go home.
- Coil 5 V, on the coil's side of the diode, resistor, pin 2, resistor, GND: tells it that it's parked.
- The program must read both pins as analog values. Half of 5 V is too close to the edge for a plain on or off.
- Never join these to a pin without the resistors.

*You need: soldering iron*

### 36. Look for shorts

- Battery out. Set a multimeter to beep.
- Touch 5V to GND, 3V3 to GND, then 5V to 3V3.
- None may beep steadily. Fix it before you go on.

### 37. Check every sensor by USB

- Lift the wheels off the table and turn the toy's switch off.
- Plug USB into the main board and load the toy's program, code/cat_toy. The guide in that folder shows how.
- Open the Serial Monitor at 115200. It lists all ten sensors as ok or NOT FOUND.
- Send test, and wave your hand in front of each sensor to see its number change.
- Fix anything that's missing now, while you can still reach it.
- Unplug USB before you turn the switch on.

### 38. Tape the heat sensor to the battery

- Keep the battery well away for now. Solder the sensor's two leads to 150 mm of wire, then to the charger's THERM and GND. Either way around works.
- Let it cool, and put the iron away.
- Then lay the sensor flat near the battery's leads, under heatproof tape. Don't press hard.
- It's meant to stop charging if the battery gets too hot or cold.

*You need: soldering iron*

## Close it up

### 39. Set the deck on its posts

- Stick 1 mm foam tape on top of each motor, so the deck holds it down.
- Fold the deck over the base. Lead the wires around its front corners, clear of the wheels.
- The servo hangs down behind the main board.

### 40. Lay the battery in its box

- Its lead comes out at the front, through the notch.
- It should sit loose. Never press, bend or glue it, and use no metal tools near it.

### 41. Check the plug, then connect it

- Some makers swap red and black.
- Match the battery's red wire to + on the charger before you push the plug in. If it's reversed, buy a matching battery or have the plug re-pinned.
- Turn the switch on and measure 5 V between the 5V and GND strips.

*You need: soldering iron*

### 42. Screw down the lid and deck

- Turn the switch off. Keep the wires inside the four tall guards beside the wheels, and tie each bundle to a deck post, clear of the servo.
- Four M3 × 20 screws go through the lid and deck into the base.
- Check that no wire is trapped above or below the battery.

*You need: hex key*

### 43. Stand the face in place

- Lower it straight down, until its foot stands flat on the base.

### 44. Screw the face down

- Two flat-head M3 × 8 screws go in from below. They must end up level with the belly.

*You need: hex key*

### 45. Slip the bumper on

- It drops over the base and rests on the lip. No glue.

### 46. Pull the tail through the shell

- From inside, feed the tip up through the hole and pull until its wide foot stops.
- It must turn freely.

### 47. Screw the hub to the tail

- Two M2 × 5 screws cut their own thread in the soft foot.
- Turn the hub so its slot runs left to right while the tail curves to the back.
- Tug the tail hard. Nothing may come loose.

*You need: hex key*

### 48. Close the shell

- Point the tail straight back and lower the shell until the hub drops over the servo's arm.
- Four M3 × 12 screws go in from below.
- Check that the bumper is held all round.

*You need: hex key*

## The dock

### 49. Add inserts to the dock

- The four short ones go in from below.
- The other two go in the back of the tower.

*You need: soldering iron*

### 50. Push in the three beacons

- Wrap the nose light's body once in foil tape, clear of its legs and the tip of its dome. The plastic lets infrared through, and the nose must shine only down its tunnel.
- Push all three in from inside the tower, until the collar stops them. Hold each with a dab of hot glue at the back.
- Their light is invisible, but a phone camera shows it.

### 51. Tape the dock's boards to the back

- The charging board goes low and the ESP32-C3 above it.
- Foam tape them to the inside of the back panel.

### 52. Lay the charging coil in

- Copper side up, under the raised pad.
- Lead its wires into the tower.

### 53. Close the bottom

- Hook the cover's tongue in at the front, then swing it shut.
- Use the four flat-head M3 × 6 screws.

*You need: hex key*

### 54. Wire the dock's power

- Use a USB-A cable. A cut USB-C to USB-C cable gives no power without extra resistors.
- Cut off its far end. Keep red and black, and trim the others short.
- Solder red and black to the charging board's 5 V input and ground.
- From there, run a pair to 5V and G on the ESP32-C3.
- If the coil's own leads are loose, solder them back to the charging board.
- Plug it into a USB-A adapter, 5 V and at least 2.5 A.

*You need: soldering iron*

### 55. Wire the three beacons

- Long leg: through a 100 Ω resistor to its own pin.
- Seen from the front: left eye to pin 4, right eye to pin 5, nose to pin 6.
- All three short legs go to G.
- Cover every bare leg with heat shrink.

*You need: soldering iron*

### 56. Close the back of the tower

- Lay the cable in the notch and tie it down through the two slits.
- Pull the cable. Nothing inside may move.
- Fit the back with two M3 × 8 screws.

*You need: hex key*

### 57. Stick on the six feet

- Press each into its shallow bed, on clean plastic.

*You need: hot glue*

### 58. Set the dock against a wall

- Use bare hard floor, clear of curtains, bedding and furniture, in a room with a working smoke alarm.
- Leave 1 m free in front, out of sunlight. Sun blinds the dock finders.
- Plug it into its USB-A adapter, and push the toy in by hand. The charger's light should come on.
- Stay for the whole first charge. Unplug it if anything smells or feels hot.
- Keep foil toys and metal tags off the pad.

## Wake it up

### 59. Load both programs

- The dock's board gets code/cat_toy_dock. Point a phone camera at the dock: you should see three faint purple lights.
- The toy got its program in step 37. Choose Wi-Fi, Bluetooth or offline in settings.h.
- Then run the bench tests, with the wheels in the air. Send one word at a time:
  - left, then right: that wheel rolls forward and its count goes up
  - tail, sound, heat and dock
- If something runs backward, flip it in settings.h. No need to resolder.

### 60. First drive

- Keep stairs gated. A very dark or shiny floor can fool the drop sensors.
- Hold it and move each drop sensor over a table edge. The wheels must stop.
- Hold each wheel still. It should give up within half a second, and nothing should get too hot to touch.
- Then let it drive on the floor with you there. Stay for its first games with the cat.
- Every week, look for bite marks. Print a new tail before a piece can come off.

## Tools

- Soldering iron
- 1.5, 2 and 2.5 mm hex keys
- Small Phillips screwdriver
- Wire strippers and flush cutters
- Multimeter
- Hot glue gun
- Sharp knife
- Calipers
- Computer with the Arduino IDE
