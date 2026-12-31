# How the sound is made

Nothing is recorded. The program works out how loud each part of the engine is in each third-octave band, turns that into
noise and tones, and sends both along the path to two ears.

## Sources
| Part | Method | Status |
|---|---|---|
| Jet | Stone and others, NASA/TM-2009-215524, coaxial nozzle, three components | from the report, table sums checked |
| Core (combustor, low notes) | NASA/TM-2012-217671, three humps | from the report; at power 6 dB lower, up to 10 dB above 1 kHz, because flight tests of this engine found it too loud; 2 dB or more higher at idle [EST] |
| Fan | Heidmann, NASA TM X-71763, as revised for GE engines in NASA CR-195480; liner from CR-202309 | from the reports; extra trims [EST] |
| Buzz-saw | weak-shock march up the inlet for 22 slightly unequal blades | physics; the blade set is invented, so the pattern of notes is typical, not GE's |
| Growl of the start | flame pulsing in a cold, low-pressure combustor: 95 to 130 Hz between light-off and about 58% N2 | range from GE patents (60 to 200 Hz) and a combustor study; level [EST, +-8 dB] |
| Compressor and turbine rush at idle | shape fitted to a measured CF6-50 idle, 3 dB lower | [EST] |
| Fan hum at idle, 155 and 311 Hz | raised to stand out as on a measured CF6-50 | [EST] |
| Booster and turbine tones | shaft orders seen in the GE90-115B flight test; turbine counts from GE's E3 test engine | the real counts are not published |
| Starter, sparks, light-off thump, gears, tail generator, loose blades | speeds from patents and data sheets where known | levels [EST]; sparks, gears and the closing valve are drowned by louder things at the normal places |

Tuned to: levels of one GE90-115B at take-off (ICAS 2006-745, brought to standstill, +-4 dB) and a CF6-50 at ground idle
(NASA CR-159598). `TurbofanRT.exe sound table` prints the differences; `sound check` runs all tests.

## Why it wavers
Fan tones on a real engine on the ground swing by about 45% in strength [NASA, 22-blade engine], because the blades chop long
gusts again and again. Jet noise swells and fades by about 2 dB in all bands together. Both are built in: without them the
listening tests in the literature call the result artificial.

## The way to the ears
Distance, air absorption (ISO 9613-1), the echo off concrete (Delany-Bazley, Chien-Soroka) blurred by the size of the engine and by
gusts, Doppler when you move, and a hard-ball head (Brown and Duda 1998). The jet's low notes come from far behind the engine.

The number shown is the true level at your place. What you hear is brought down to a safe level: 10 dB of real difference
is played as 5 dB, with the bass lifted because quiet playback loses it (ISO 226). The volume follows a louder sound at once and a
softer one slowly, so nothing begins with a blast; `sound check` tests this from every view.

## Not modelled
The other engine, echoes from buildings and the aircraft's skin, wind noise in the microphone, crackle (none expected at these jet speeds).

## How it was checked
Tones, noise, wavering, stereo and loudness were measured in rendered files, by the author's tests and by four separate automated reviews. Take-off is on average 0.7 dB from
the measured levels, spread 3 dB; idle 2 dB below the CF6-50. No recording of a real GE90 was compared.
