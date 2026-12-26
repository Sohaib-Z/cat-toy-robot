# 3D files

| File | What it's for |
|---|---|
| `cat-toy-print-plates-plate-*.3mf` | Everything laid out on four plates, ready for a slicer. Plate 4 is the soft plastic |
| `stl/` | Each part on its own, already the right way up |
| `cat-toy-full.step` | The whole thing, to open and change in a CAD program such as Fusion or FreeCAD |

It all fits on a 220 × 220 mm printer.

## Settings

| Part | Material | Walls | Infill |
|---|---|---|---|
| Shell | PETG | 5 | **100%** |
| Base | PETG | 4 | 30% |
| Face, in a dark color | PETG | 4 | 80% |
| Deck and battery lid | PETG | 3 | 25% |
| Motor pods, print 2 | PETG | 4 | 60% |
| Rear glide, front glides (print 2) and tail hub | PETG | 4 | 100% |
| Dock | PETG | 3 | 20% |
| Dock bottom and tower back | PETG | 3 | 25% |
| Bumper | TPU 95A | 3 | 15% |
| Tail | TPU 95A | 4 | **100%** |

- The shell is solid because it has to take a cat jumping on it. On a computer it held 834 N, about an adult standing on it with one foot, with a safety factor of 1.6. A badly printed one wouldn't.
- The tail is solid so a cat can't bite pieces off easily. Throw it out if any layer splits.
- Print one motor pod first, and try a motor in it.
- Pick out every support, above all from the sensor holes and the tail's hole.
