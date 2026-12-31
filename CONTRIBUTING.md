# Contributing

Thanks for your interest. This is a personal educational project, looked after casually: answers can take a while, and a proposal may be
turned down without a long explanation. Forking is welcome for anything noncommercial, see the [LICENSE](LICENSE).

## The one hard rule: numbers have sources

Thrust, stage counts, shaft speeds and temperature limits come from the EASA type certificate data sheet, pressure and bypass ratio from the
ICAO emissions databank, sound levels from published measurements. In the code they carry a tag:

- `[TCDS]`, `[ICAO]`, or the name of a report: published. Please do not change these without naming a better source.
- `[EST]`: an estimate. Improve it freely, and say why.

The checks listed in the README pin the model to those numbers. If a change turns one red, find out why before touching the check.

## The other rule: nothing is loaded

Shapes, surfaces, sky, fire, lettering and sound are made by code while the program starts or runs. Please do not add model files, picture
files, recordings or libraries that need downloading.

## Good proposals

- Fixes for something that looks, sounds or behaves wrong, with a picture or the steps to see it
- Better sources for something marked `[EST]`
- Reports from graphics cards other than NVIDIA: what works, what does not, how fast
- Clearer teaching texts

For anything large, open an issue first.
