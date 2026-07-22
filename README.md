# AchUnlocker

**AchUnlocker** is a lightweight tool that allows you to unlock achievements in Steam and Epic Games. It works directly from the running game, enabling seamless achievement synchronization with remote platform servers.

<p align="center">
  <img width="800" alt="Screenshot" src="https://i.imgur.com/ysOrGhA.png" />
</p>

### Usage

**DO NOT USE THIS TOOL IN GAMES WITH ACTIVE ANTI-CHEAT SYSTEMS!**

* [Download latest release](https://github.com/Sacracia/AchUnlocker/releases/latest)

* Place the `winmm.dll` file in the same directory as the game executable. The file must be placed next to the actual game application (`.exe`), not the game launcher.
  
* If the game folder contains multiple `.exe` files (like Unity games), create a `config.ini` file in the same directory and explicitly specify which process the tool should hook into. Example `config.ini`:
```ini
[Settings]
Process=TaskBarHero.exe
```

### TODO
- [ ] Achievement unlocking support for Ubisoft Connect
- [ ] Achievement unlocking support for GOG Galaxy
- [ ] DLC Unlocker integration for Steam
- [ ] DLC Unlocker integration for Epic Games Store
- [ ] Implement automatic game name detection for EGS
- [ ] Implement achievement icon fetching for EGS

### Known issues
- The window background may occasionally turn solid black instead of rendering the intended glass/blur effect.

