# Cursed Realm

A small original PSP homebrew prototype for PPSSPP. This first build is a playable arena prototype while the larger 3D adventure is developed.

## Build

GitHub Actions builds the game automatically whenever code is pushed to `main`.

1. Open the **Actions** tab.
2. Open the latest **Build Cursed Realm for PSP** run.
3. Under **Artifacts**, download `Cursed-Realm-EBOOT`.
4. Extract the ZIP. It contains `EBOOT.PBP`.
5. In PPSSPP, open the file from the extracted folder, or place it in `PSP/GAME/CursedRealm/EBOOT.PBP`.

## Controls

- D-pad: move around the arena.
- Cross (X): use the space pulse to banish nearby curses.
- Start: restart after winning or losing.
- Home: exit.

## Goal

Banish 10 curses while avoiding contact. Barriers block movement and enemy paths.

## Notes

This is an early, text-rendered gameplay prototype. It is not yet the planned third-person 3D adventure. All characters and names in this prototype are original.
