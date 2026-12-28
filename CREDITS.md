# Credits & Herkunft

## Mitwirkende

**Mine the Asteroids · Ein Projekt von Luis D. (LMC Studio)**

**LMC Studio**

- Luis D. – Founder
- Eliah Z. – Co-Founder
- Leander H. – Co-Founder

**Original:** Browser-Spiel mit Three.js/WebGL, MIT-Lizenz –
[github.com/luistico12/mine-the-asteroids](https://github.com/luistico12/mine-the-asteroids)

**Diese Version:** Unreal-Engine-5-Portierung als eigenständiges C++-Projekt
(`luistico12/mta-unreal-5`). Das alte Repository bleibt unverändert. Diese Portierung enthält
keine Dateien aus dem Original; alle 3D-Modelle, Oberflächen, UI-Elemente und Sounds werden
in C++ zur Laufzeit erzeugt.

**Studio-Website:** [luistico12.github.io/lmc-studio](https://luistico12.github.io/lmc-studio)

**Ermöglicht durch Freebuff von Codebuff** – kostenlos, ohne Tracking, Open Source.

## Umsetzung der Portierung

- **3D:** Asteroid als prozedurale Cube-Sphere (96 Chunks, `UProceduralMeshComponent`), Lander,
  Raumstation NA-1 mit 27 Geschützmontagen, Stationsinneres, Erde und Sternenfeld – gebaut aus
  den Engine-BasicShapes und dynamischen Materialinstanzen.
- **UI:** Slate, vollständig in C++ aufgebaut (HUD, Menüs, Terminals, Overlays).
- **Sound:** prozedurale PCM-Synthese (22.050 Hz, Mono, 16 Bit) über `USoundWaveProcedural`,
  ohne Audiodateien.
- **Schriften:** Unreal-Standardschriften.
- **Spiellogik:** Formeln, Preise, Freischaltketten und Speicherverhalten wurden aus dem
  Original (MIT-Lizenz) übernommen und in `Source/MTAUnreal/Core/` als reines C++ neu
  implementiert.

## Original-Assets und Bibliotheken (nur im Browser-Original verwendet)

Diese Assets sind **nicht** Teil dieses Unreal-Projekts; die Nennung würdigt das Original:

| Asset / Bibliothek | Verwendung im Original | Lizenz | Quelle |
| --- | --- | --- | --- |
| **three.js** (0.180) | 3D-Rendering | MIT | https://threejs.org/ |
| **Baloo 2** (Ek Type) | UI-Display-Schrift | SIL Open Font License 1.1 | https://fonts.google.com/specimen/Baloo+2 |
| **Nunito** (Vernon Adams et al.) | UI-/HUD-Schrift | SIL Open Font License 1.1 | https://fonts.google.com/specimen/Nunito |
| **Kenney Space Kit / Rock Assets** | CC0-Deko-Modelle | CC0 1.0 Universal | https://kenney.nl/assets |
| **Kenney Planets** (`planet00.png`) | Erde im Original | CC0 1.0 Universal | https://kenney.nl/assets/planets |

## Referenz

Die Steam-Seite zu **No Asteroids** (https://store.steampowered.com/app/5527800/No_Asteroids/)
diente im Original nur als Analyse-Referenz für UI-Aufbau, Freischaltketten und Stil. Es wurden
keine Grafik-, Audio- oder sonstigen Dateien aus diesem Spiel übernommen.

## Lizenz

Dieser Port steht unter der MIT-Lizenz (siehe [LICENSE](LICENSE)).
