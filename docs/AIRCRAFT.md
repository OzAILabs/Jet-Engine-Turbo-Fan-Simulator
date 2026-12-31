# The aircraft

The engine hangs on a Boeing 777-300ER built entirely in code (`src/aircraft.cpp`, `src/aircraft_data.inl`, `shaders/aircraft.hlsli`).
No model, texture or picture is loaded. The paint is our own; it is no airline's.

## Where the shape comes from

| What | From | Kind |
|---|---|---|
| Body, wing, fin, stabiliser, belly fairing, pylon, flap fairings, doors, windows, wheel positions | [Boeing's CAD three-view of the 777-300ER](https://www.boeing.com/content/dam/boeing/v2/airports/dwgs/7773er.zip), published for airport planners; some lines from the [777F drawing](https://www.boeing.com/content/dam/boeing/v2/airports/dwgs/777f.zip) | measured in the drawing |
| Length 73.86 m, span 64.80 m, stabiliser span 21.53 m, door sizes and heights, ground clearances | [Boeing D6-58329-2, Rev G](https://www.boeing.com/content/dam/boeing/v2/airports/acaps/777-200LR-300ER-F_Rev_G.pdf) | printed |
| Weights, tyre sizes | [EASA type certificate data sheet A.003](https://www.easa.europa.eu/sites/default/files/dfu/TCDS_EASA_IM_A_003_B777__Iss_20_0_2026-05-13.pdf), tyre makers' tables | printed |
| Cockpit windows, landing gear, small probes and aerials, panel joints, finishes | the three-view where it shows them, otherwise photographs on Wikimedia Commons, looked at for proportions only | measured or estimated |

Of the 102 dimensions collected, 15 are printed, 62 measured in the drawing and 25 estimated. Boeing gives the drawing an accuracy of about 0.15 m.

## What is estimated

- The wing's sections. The drawing has only its outlines; the sections are a general modern airliner shape, fattened until the outlines from the front match.
- How far the wing bends in flight: 2.2 m at the tip, and how it gives a little in the air.
- Tail colours. The parked neighbours are the same aircraft again.
- The upper edge of the belly fairing above the wing, after photographs.
- The landing gear's braces, links and hoses: right in place and size, simplified in detail.
- Every colour, gloss, rivet row, stain and streak.
- The aircraft stands half a degree nose-down and the engines point 1.7 degrees inwards.

## What is left out

Flaps and slats do not move. The wheels do not fold: in flight they are simply gone. There is no cabin or cockpit behind the windows.
Slices and the cutaway open the engine only, never the aircraft. The aircraft leaves the picture when the eye is inside it or looks at the engine through it.

## Coordinates

Data: X aft of the nose, Y up from the main tyres' contact, Z to the right, in metres. `homeOf()` moves the aircraft so that its right-hand
engine is the engine of this program; `secondEngine()` places a copy of the engine's outside on the left wing. The copy turns with the fan but
is not taken apart, cut or broken with the other.
