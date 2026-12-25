# CPU tools for the Paris Vulkan caches

The two source subsets below are compiled only into build tools. Neither tool is loaded or invoked by the game. Both can run without a display or network access. Retain the copyright and license notices when updating the sources.

* [bc7enc_rdo](https://github.com/richgel999/bc7enc_rdo), Richard Geldreich, Jr., [MIT option](bc7enc/LICENSE). Only the portable encoder is used. The upstream Git blob IDs are `2ff358a4574bdc4112cac53cd712d5a38887727d` for `bc7enc.cpp` and `8794c15d5cd928d9ab9040dee39f18382d461f63` for `bc7enc.h`.
* [meshoptimizer v0.22](https://github.com/zeux/meshoptimizer/tree/v0.22/src), Arseny Kapoulkine, MIT. Only `meshoptimizer.h`, `vcacheoptimizer.cpp` and `vcacheanalyzer.cpp` are needed. See the [license at the end of the header](meshoptimizer/meshoptimizer.h).

[Build and validation notes](../../docs/v64/README.md)
