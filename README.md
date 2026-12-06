# Pocket City: Crime Stories

An original, lightweight pseudo-3D arcade driving game for Rockbox on the
iPod Classic 6th generation.

## Build

A GitHub Actions workflow builds the plugin online for the Rockbox
`ipod6g` target. It installs the Rockbox ARM cross-toolchain on the
temporary GitHub runner; nothing needs to be installed on your Windows PC.

After a push or manual run, open the repository's **Actions** tab, select
**Build Pocket City for iPod Classic 6G**, open the successful run, and
download the `pocket-city-ipod6g` artifact. Extract the ZIP and copy
`pocket_city.rock` to:

`.rockbox/rocks/games/pocket_city.rock`

Then safely eject the iPod and open **Plugins → Games → Pocket City**
(or browse to the file in Rockbox).

## Controls

- Click Wheel left/right: steer
- Click Wheel up: accelerate
- Click Wheel down: brake
- Center/select: getaway boost and raises wanted level
- Menu: quit
- Center/select after getting busted: restart

## Limitations

This is a small pseudo-3D driving game, not GTA V. The iPod Classic does
not have the hardware or memory to run GTA V. The plugin has not yet been
validated on physical hardware; test it as a homebrew plugin and keep a
backup of your iPod's .rockbox folder.
