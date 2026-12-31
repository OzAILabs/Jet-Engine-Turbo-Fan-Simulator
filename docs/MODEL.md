# How it is built

**Parts** (`src/mesh.*`, `engine.cpp`, `nacelle.cpp`, `core.cpp`, `externals.cpp`). The engine is a list of named parts, each a closed solid made by code:
turned outlines with rounded edges, thin sheets, aerofoil rows between two walls, pipes along smooth curves, gears, bolts. Axis: x runs aft from the
fan blade root, y up, z to the viewer's right when looking into the inlet; metres. The lines the air follows (`flowO`, `flowI`, `ductR`, `coreCowlR`,
`outerR`, `innerR`) are in `engine.cpp` and shared by geometry and air specks. Overall length, fan size and stage counts are published; the rest is
estimated so that the passages have the areas the cycle needs. [EST]

**Picture** (`src/render.*`, `shaders/pt.hlsl`). Normally one ray-tracing scene with everything at its angle of the moment. For motion blur worked out by the
rays themselves (sliced engines, and stills with `--rpm`) there are three: what stands still, what turns with N1, what turns with N2; the rays are turned, not the parts.
- *Light* is worked out for about 3 million dots a frame, 1 to 5 paths each, as many as the time allows, then cleaned by the noise filter (`denoise.hlsl`, passes 0 to 2).
- *Sharpness* (pass 3, `gather`): every frame looks at a slightly different spot inside its dots. The results are gathered at the full size of the window,
  following whatever moves, so after a few frames each dot of the window has its own samples. Old samples are dropped where something new comes into view.
- When nothing moves at all, full-size paths pile up and take over (pass 4). A lone dot far brighter than its neighbours is held back.
- While the view moves, the smoothing is stronger and old light may not outshine what is there now, so no glare is left behind.
- *Speed:* parts cut the same way share a bit in the instance mask, and rays are traced only along the stretches that are still there (`stretch`, `untouched`).

**Spools** turn at their true speed (`App::frame`, `Renderer::whirl`). Each frame is drawn with sharp blades, which keeps it quick and clean. Then every
ring of blades, gear teeth or bearing balls (`rungs`, noted while the parts are built) is smeared along its own circle by what it turned while the frame is
on the screen, at most from one blade to the next (`spunPass` in `denoise.hlsl`): single blades at a crawl, a blur at idle, a disc at take-off. What stands
still behind the blades keeps its sharpness and only shows through; fire and smoke between the blades are smeared with them. Once a row is
smeared that far, where it stands can no longer be seen, so it only creeps underneath and the noise filter can follow it. The fan keeps its true angle for
the spiral on the spinner, which is smeared where it is painted (`mSpinner`). A sliced engine is blurred by the rays themselves, as its cut faces change
with every blade. "Slow-motion blades" holds the spools to a fraction of a turn a second instead, like a strobe light.

**Cutaway.** Each kind of part has a wedge that is taken away. Hits inside it do not count. If the ray then meets the inside of a solid, it must have
entered through the cut, so the cut face is drawn there: blue for parts that stand still, red for parts that turn. That is why solids must be closed.
Slices work the same way with one flat plane.

**Fire, smoke, exhaust, fog** (`shaders/fx.hlsl`) are marched along each line of sight after the noise filter and stop at whatever stands in front.
Fire also lights the engine through a few lamps in the path tracer. **Specks** (`shaders/flow.hlsl`) ride paths computed in `effects.cpp`;
oil and fuel follow the middle lines of the real pipes (`courses`, filled by `externals.cpp`), so moving a pipe moves what flows in it.

**Airport** (`src/world.cpp`, `shaders/outside.hlsli`, `mField` and `airfieldPaint` in `materials.hlsli`). Each thing is built once and stood in many places (`Scene::props`).
Rooms behind the terminal's glass are worked out per ray, not built. Distance pales with the colour of the horizon (`haze`).
The terminal and each neighbour are left out while the eye is inside them (`Prop::group`).

**Flight** (`shaders/clouds.hlsli`): heaped clouds between 640 and 2,050 m below the aircraft, thin wisps at its own height, and land 10.4 km down, all moving at the
true air speed. Vapour trails appear above about 26,000 ft. The view comes from another aircraft and drifts a little; the wings give a little. [EST]
Our own trail needs a burning engine. The sway runs on simulated time, so stopping time gives a still, sharp picture.

**The whirl under the inlet** drinks its puddle dry in 4 to 9 seconds and fades; the spot stays dry and takes minutes to get wet again. [EST]

**Hot metal** glows with the colour and strength of its temperature, which follows the simulated gas (`metalK` in `materials.hlsli`). [EST]

**Failures** (`Wreckage` in `effects.cpp`): panels cut into ragged pieces lie hidden in place until they are needed, then fly with gravity, drag and bounces.

**Film** (`Film` in `src/app.cpp`): `uishot` can move the camera along a path, step at an exact pace and hand frames and sound to ffmpeg. The promotional video was shot this way.

**Panels** (`src/ui.*`, `src/app.cpp`): Direct2D on the same graphics card. **Physics:** `cycle.cpp`, `enginesim.cpp`. **Sound:** `docs/SOUND.md`.
