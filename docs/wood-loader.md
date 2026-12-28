# Wood Loader

Wood Loader is based on [soulpower11's Wood RPG port](https://github.com/soulpower11/woodrpg). The loader itself is maintained in the [akmenu-next-woodloader](https://github.com/coderkei/akmenu-next-woodloader) repo.

Much like Pico-Loader, the ARM7 & ARM9 binaries will be separate from the menu. This allows us to keep one build of AKMenu-Next for flashcarts rather than having to build the menu for each flashcart individually.

## Loader settings

Wood Loader can be selected in Game Loader settings or on a per-game basis. It is intended for DS games running from Slot-1 flashcart storage in DS mode. Homebrew, plugins, DSiWare and games on the DSi SD card use the existing loaders. NDZ files still use Pico-Loader.

The global setting is `woodLoader` in `globalsettings.ini`. The existing `pico` setting is retained for compatibility and is used when Wood can't be used.

The per-game loader IDs are as follows:

* 0 - Pico-Loader
* 1 - nds-bootstrap
* 2 - Global
* 3 - Wood Loader

Wood uses bit 23 of `flags2` in `SAVE_INFO_EX` alongside the existing Global loader flag. This keeps the save list format the same, and means older versions of AKMenu-Next will use the Global setting for these games.

## Implementation

The menu-side implementation is in `arm9/source/launcher/WoodLauncher.cpp` and uses the same `ILauncher` interface as the other loaders. Loader selection is handled in `RetailLoader.h`.

The following still needs to be implemented once the standalone loader is ready:

* Loading and validating the ARM7 & ARM9 binaries for the correct flashcart.
* Flashcart detection, with a manual selection where the DLDI driver can't identify the cart on its own.
* Passing the ROM path, save path, cheats and game settings to the loader.
* ARM7 & ARM9 handover and returning to AKMenu-Next from games.

Please refer to the Wood Loader repo for the interface and build instructions once these are available. The launch is currently stopped in `WoodLauncher::preflight()` before any saves are prepared.

Ace3DS+ / R4iLS and DSTT-based carts are the first targets. Please be mindful of the differences between the various flashcart drivers when adding support for more carts, especially when it comes to writing saves.

## Testing

Run `sh tests/test-retail-loader.sh` on a PC with a C++ compiler to check the loader selection and save list compatibility. A BlocksDS build and testing on actual hardware are still required.
