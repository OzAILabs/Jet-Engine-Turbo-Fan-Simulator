<div align="center">

# GE90‑115B Live Engine Simulator

**The most powerful jet engine ever to carry passengers. Start it, fly it, cut it open, take it apart, break it.**

[![Download](https://img.shields.io/badge/⬇_download_for_Windows-ff2bd6)](https://github.com/OzAILabs/Jet-Engine-Turbo-Fan-Simulator/releases/latest)
![Windows 11](https://img.shields.io/badge/Windows-11-0078d4)
![C++20](https://img.shields.io/badge/C%2B%2B-20-00599c?logo=cplusplus&logoColor=white)
![Direct3D 12 ray tracing](https://img.shields.io/badge/Direct3D_12-ray_traced-76b900)
![No asset files](https://img.shields.io/badge/asset_files-0-blueviolet)
[![License: PolyForm Noncommercial](https://img.shields.io/badge/license-PolyForm_Noncommercial-blue)](LICENSE)

![The engine at take-off power in low evening sun, hanging under the wing of a Boeing 777-300ER](docs/images/hero-sunset.jpg)

</div>

A GE90‑115B under the wing of a Boeing 777‑300ER, drawn by following rays of light on your graphics card and heard through sound that is worked out
as it plays. It boots cold and dark. You bring in the starter air and the fuel, the sparks catch, and 22 fan blades begin to turn.

**Nothing in it is a file from somewhere else.** There are no 3D models, no texture pictures, no recordings and no downloads. The engine, the aircraft, the
airport, the clouds, the fire and the roar are all made by about 700 KB of C++ and shader code. The whole program takes up 2 MB, less than many a phone photo.

| | |
|---|---|
| **Take-off thrust** | 513.9 kN (115,540 lbf) |
| **Fan** | 3.25 m across, 22 blades, 2,355 rpm at 100 % |
| **Core** | 4 booster + 9 compressor stages, 30 fuel nozzles, 2 + 6 turbine stages |
| **At take-off** | pressure ratio 42, bypass ratio 7.1, about 1,500 kg of air a second (estimated) |
| **On screen** | 17 million triangles, built in code while the program starts, at true shaft speeds |

## Look inside

![The engine cut open at take-off power: fan, booster, compressor, glowing burner and turbines, with the air shown as moving specks](docs/images/cutaway.jpg)

| X-ray | Pulled apart |
|---|---|
| ![The engine with glass cowls, the core and its pipes visible inside](docs/images/xray.jpg) | ![The engine taken apart along its axis into eleven sections](docs/images/apart.jpg) |
| Glass cowls over the real machinery. Air specks go from blue (cold) to red (hot), oil is yellow, fuel is red. | Eleven sections slide apart while the engine keeps running. |

| The burner at full power | The gearbox and its pumps |
|---|---|
| ![Close view of the burner in flames and the first turbine stages glowing orange](docs/images/burner.jpg) | ![The accessory gearbox with its gears behind a window, pumps and oil lines](docs/images/gearbox.jpg) |
| Metal glows with the colour its temperature gives it, and lights up what is around it. | Seven gears that really mesh. Every pipe ends somewhere, and the oil runs inside it. |

## Fly it

![A Boeing 777-300ER in cruise above broken clouds, farmland and a coast far below](docs/images/flight.jpg)

At 35,000 feet and Mach 0.85 the clouds and the land stream past at true speed, and the engines draw their vapour trails.

| At the airport | At night |
|---|---|
| ![The aircraft on the apron in evening sun with tower, hangars and other aircraft](docs/images/airport.jpg) | ![The aircraft at night with lit windows and reflections in puddles](docs/images/night.jpg) |
| **After rain** | **Straight into the fan** |
| ![The engine after rain, with a whirlwind of mist reaching up from a puddle into the inlet](docs/images/rain.jpg) | ![The engine seen from the front, all 22 blades and the white spiral on the spinner](docs/images/fan.jpg) |

## Break it

![A turbine disk bursting at night: cowl panels fly, fire pours out of the engine](docs/images/burst.jpg)

A fan blade lets go and the case holds it. A turbine disk bursts, and nothing holds that. You can also send in a bird, choke the compressor until it bangs,
start with dead igniters, or wear the engine out. Failed starts and compressor bangs come out of the physics model; how the big failures unfold is an estimate. They are locked
behind a switch, as they should be.

## Get it running

1. Download the zip from the [latest release](https://github.com/OzAILabs/Jet-Engine-Turbo-Fan-Simulator/releases/latest) and unpack it anywhere.
2. Turn your volume down. Take-off is far louder than the start.
3. Double-click **`GE90 Viewer.cmd`**.

Windows may warn that it does not know the program, because it is not signed: choose *More info*, then *Run anyway*. Or build it yourself, see below.

**You need** Windows 11, a graphics card with hardware ray tracing (DirectX Raytracing 1.1) and an up-to-date driver: GeForce RTX, Radeon RX 6000 or
newer, or Intel Arc. The processor must support AVX2, as almost all since about 2015 do. Nothing else has to be installed. It has only been tested on one computer, a laptop with an NVIDIA RTX PRO 5000. There it draws about 27 to 45 pictures a second in a window of
3600 × 2030. It uses about 3 GB of graphics memory at that size.

**If it stutters,** make the window smaller, choose *Fast* under SHOW → Picture, or close other programs that use the graphics card.

### Controls

| Do this | To |
|---|---|
| Drag, right-drag, wheel | look around, move, zoom |
| Click a part | read what it does |
| `1` to `6` | complete, X-ray, cutaway, pulled apart, moving parts, no cowls |
| `E`, up and down arrows | start or shut down, thrust lever |
| `Space` | stop time and let it run again |
| `M`, `S`, `H`, `F11` | sound, save a picture, hide the panels, full screen |

## What you can do

![The program with its panels: thrust and flight controls on the left, gauges and live data on the right](docs/images/panels.jpg)

- **Start it** with one button, or by hand with starter air, START and fuel. Switch off the computer's guard and bring the fuel in too early, and you cook it.
- **See it** six ways, in six places and from sixteen camera positions, or drag to go anywhere. Switch eleven systems on and off. Slice straight through it in three directions.
- **Follow** the air, oil, fuel and cooling air as moving specks. The air is coloured by temperature, pressure or speed.
- **Fly it** up to 40,000 feet and Mach 0.85, in air up to 20 °C warmer or colder than normal.
- **Learn** with live data, four charts, five guided tours, three challenges judged by the physics, and a list of terms.
- **Slow it down:** one fifth, one fiftieth, or stop.

## How it works

**Picture.** A path tracer on Direct3D 12: every dot follows light backwards through the scene, bouncing off metal, paint and wet concrete; clouds, fire
and smoke are walked through step by step. Only one to five paths a dot fit into a frame, so a filter cleans the noise, and many small, slightly shifted frames are gathered into one picture as sharp as your window. Blades are drawn sharp and
then smeared along their circle by exactly what they turned, so you see the true speed. More in [docs/MODEL.md](docs/MODEL.md).

**Sound.** No recording. Jet, fan and burner noise are computed from NASA's published prediction methods, band by band. The buzz-saw, the gears and the start-up growl have models of
their own, partly estimated. All of it is then sent through distance, air, the echo of the concrete and a model of your head to two ears. It is tuned to published measurements of this engine at take-off. More in [docs/SOUND.md](docs/SOUND.md).

**Physics.** A gas cycle worked out stage by stage, with two shafts. Air is squeezed, heated and expanded; what the turbines give, the compressors and the fan take. Below idle, starter, flame and
drag fight over the speed of the shaft, so a hot start or a hung start happens to you and is not a film clip.

**Aircraft.** The outline of the 777‑300ER is measured from Boeing's public three-view drawing for airport planners. More in [docs/AIRCRAFT.md](docs/AIRCRAFT.md).

### What is fact and what is estimated

This is a teaching model. It is **not** manufacturer data, **not** flow simulation, and **not** for design, maintenance or operation.

- **Published:** thrust, stage counts, fan size and blade count, shaft speeds, temperature limits, pressure and bypass ratio (EASA type certificate, ICAO databank); the aircraft's outline.
- **Worked out by the model:** the amount of air, and the temperatures and pressures inside the engine.
- **Estimated from public photographs and cutaway pictures:** the shape and finish of the engine's parts, the number of blades behind the fan, the start-up growl and the small noises, and how the failures unfold.
- **Bent on purpose:** air specks move about 60 times slower than real air, or you could not see them. "Stronger glow and exhaust" exaggerates the hot parts; switch it off for a truer look.
- **Made up:** the airport and the aircraft's paint.
- **Missing:** flaps, wheels and thrust reversers do not move, and there is no cockpit or cabin.

## Build it yourself

You need the C++ tools of Visual Studio 2022 or newer and the Windows SDK (10.0.26100). Nothing is downloaded.

```powershell
./build.ps1
```

The checks, none of which opens a window or makes a sound:

| Command | Makes sure that |
|---|---|
| `bin\TurbofanRT.exe simcheck tests\reference-timeline.txt` | start, run-up and shutdown match the reference, second by second |
| `bin\TurbofanRT.exe cyclecheck tests\reference-cycle.txt` | thrust, temperatures and flows match at 13 operating points |
| `bin\TurbofanRT.exe faultcheck` | failed starts, surge, bird strike and bursts play out as they should |
| `bin\TurbofanRT.exe partcheck` | every part is closed, every pipe ends at something and none runs through another |
| `bin\TurbofanRT.exe sound check` | the sound stays within a few decibels of published levels |
| `bin\TurbofanRT.exe uishot "--do=<contents of tests\tour.txt>"` | dozens of views, failures and tour steps give a proper picture (also `tour2.txt` and `tour3.txt`; the last one also checks that the fan turns as fast as the gauge says) |

```
src/       shapes, physics, sound, picture and panels in C++20
shaders/   light, materials, noise filter, fire, clouds and blade blur
tests/     reference numbers and automatic picture tours
docs/      how it is built, where the numbers come from
tools/     small Python helpers used during development
```

## License

**Open to everyone, except for commercial use.** Use it, study it, change it, share it and build on it, for any noncommercial purpose. Pass the license terms and the copyright line along with it.
**No commercial use** without permission; the contact is in the [LICENSE](LICENSE) file.

The exact terms are the [PolyForm Noncommercial License 1.0.0](LICENSE). Because it rules out commercial use, it is not an "open source" license in the strict sense of the Open Source Initiative.
One short piece of code comes from others: [THIRD_PARTY_NOTICES.md](THIRD_PARTY_NOTICES.md).

Ideas and fixes are welcome, see [CONTRIBUTING.md](CONTRIBUTING.md).

## Trademarks

Not affiliated with, endorsed by or sponsored by GE Aerospace or Boeing. "GE90" and "777" are trademarks of their owners and are used only to say which engine and aircraft this
teaching model is based on. All shapes were made from public photographs, data and drawings. No manufacturer models, textures or recordings are included.
