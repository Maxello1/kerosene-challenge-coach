# Landmark credits

The eight approximate XY coordinates in `src/coach.hpp` come from [GTA VI Landmarks Data](https://map.gtadb.org/) by gtadb.org and contributors, distributed under [CC BY 4.0](https://creativecommons.org/licenses/by/4.0/). They were selected from [Kerosene's location table](https://github.com/ACDevkit/Kerosene/blob/v0.14.0-alpha/data/locations.txt). The route retains source IDs in comments, omits unrelated fields and shortens the Mount Kalaga stop name. The visit radius, order of suggestions and scoring are specific to Challenge Coach.

The ViceHook SDK draws on the GTA VI NativeDB. See [ViceHook's notice](ViceHook-NOTICE.md). The mod uses a subset of read-only native IDs and passes the player index for the wanted-level query, as in [Kerosene's player display](https://github.com/ACDevkit/Kerosene/blob/v0.14.0-alpha/src/engine_vicehook.cpp).
