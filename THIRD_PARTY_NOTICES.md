# Third-party notices

## FruitBasket

On 2026-12-28 I adapted three FruitBasket fixes in the Sunshine runtime and build tools. The bundled SDK snapshot remains unchanged.

- [ab1f404](https://github.com/hadobedo/FruitBasket/commit/ab1f40486e640516786c51d2cde3efb85e8a7b5a) — Copy bounds and graphics memory checks, including the updated client copy wrapper.
- [f866683](https://github.com/hadobedo/FruitBasket/commit/f86668377ee3ec2a41052b5dc561067ad210f83d) — Session checks for persistent runtime records.
- [2529571](https://github.com/hadobedo/FruitBasket/commit/25295716da34df91b35b0a5bb38a3e61bb4b2ea8) — Stack alignment for text notifications, applied by `tools/abi388.py` during the build.

[Upstream revision](https://github.com/hadobedo/FruitBasket/tree/0c8a9ddfac64b8f23188441e62ca8ecd320bfde1) · GNU General Public License v3. See [LICENSE](LICENSE). Retain any file-specific permission to use later versions. This repository includes the SDK subset used for this build under upstream/FruitBasket, with the original license. React Native and unused social logos are omitted.

SunshineGarage contributors modified the runtime in `sdk/runtime` on 2026-12-26 and 2026-12-27. SunshineGarage adapts the app host, client scheduling, picture handling, startup notifications, embedded client and vehicle UI. The build applies additional changes in the temporary SDK tree using `tools/build.sh` and `tools/abi388.py`. Preserve the original notices when preparing a source distribution.

The build extracts two dictionary helpers from FruitBasket owntex.c and picture key code from fbstation.c. The latter uses Austin Appleby's public-domain MurmurHash3. Keep the upstream notices with the corresponding sources.

## Compatibility metadata

Local verification of the external profile uses [gta6-native-db](https://github.com/OnlyMoisties/gta6-native-db), [VISE](https://github.com/letilav0/VISE) and [save-garage](https://github.com/NotHGM/save-garage). The build uses prepared constants. Review the applicable terms for each source before distributing them.

## Build dependencies

The [PS5 Payload SDK](https://github.com/ps5-payload-dev/sdk/tree/v0.50) is external. FruitBasket's build tools include a port of Google CityHash (MIT). This repository includes the port and its license in upstream/CityHash-LICENSE.txt. Artwork generators use Pillow and NumPy. No font files are supplied. Regenerating the wordmark requires a separately licensed font.

## Game content and marks

The GPL grant for the code does not cover Rockstar Games, Take-Two or PlayStation trademarks, the underlying gameplay imagery in the screenshots, animation, trailer and interactive demo, or the trailer soundtrack. Check applicable rights before republication. No endorsement is implied.
