# Integrated 1SCL

A Geode mod that integrates the **1 Second Challenge List** into Geometry Dash.
This is a fork of [Integrated Demonlist](https://github.com/hiimjasmine00/IntegratedDemonlist)
by hiimjasmine00 (MIT), with AREDL/Pemonlist/packs removed and the 1SCL data source added.

## Features

- Button in the level search screen that opens the 1SCL browser
- Search by level name, pagination (prev/next/first/last/random/go-to-page)
- `#N 1SCL` rank text on level cells (toggleable in settings)
- Legacy list support (toggleable in settings)

## Data source

The 1SCL website has no single API endpoint, so (like the website itself in
`js/content.js`) the mod loads:

1. `data/_list.json` (and `data/_legacylist.json`) from
   https://github.com/IconicTails/1SCL-Website
2. Each `data/<Level>.json` for its level ID and name

from `raw.githubusercontent.com/IconicTails/1SCL-Website/main/...`.

Points use the website's formula (`js/score.js`):
`500 * (1 - log83(rank))`, 0 past rank 150.

## Building

Requires the Geode SDK (see https://docs.geode-sdk.org/getting-started/setup/).

```shell
# Assuming you have the Geode CLI set up already
geode build
```

Then install the resulting `.geode` file from the build folder (or drop it into
your Geode `mods` folder).

> Change the `id` and `developer` in `mod.json` to your own before publishing.

## License

MIT. Original mod: https://github.com/hiimjasmine00/IntegratedDemonlist
