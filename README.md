# Mine the Asteroids – Unreal Engine 5.9 Port

Unreal-Engine-5-Neufassung des Browser-Spiels **Mine the Asteroids** von LMC Studio
(Original: [luistico12/mine-the-asteroids](https://github.com/luistico12/mine-the-asteroids)).
Das alte Repository bleibt unverändert; dieses Projekt ist ein eigenständiger C++-Port.

Das Projekt ist **code-only**: Es gibt keine `.uasset`- oder `.umap`-Dateien. Asteroid, Lander,
Raumstation, Stationsinneres, Erde, Sternenfeld, Waffen, Werkzeuge, UI und Sounds werden zur
Laufzeit vollständig in C++ erzeugt.

## Voraussetzungen

- Unreal Engine **5.9** (Windows, macOS oder Linux)
- C++-Toolchain: Visual Studio 2022 ab 17.14 (empfohlen: Visual Studio 2026) mit „Desktop development with C++“, Xcode 26.1.1 oder neuer bzw. unter Linux Clang 20.1.8
- Das Plugin `ProceduralMeshComponent` (liegt bei UE bei und ist in `MTAUnreal.uproject` aktiviert)

Die Target-Dateien sind auf UE 5.9 eingestellt (`EngineAssociation: 5.9`, `BuildSettingsVersion.V8`,
`EngineIncludeOrderVersion.Unreal5_9`). Die verwendeten Engine-APIs (Slate, `ProceduralMeshComponent`,
`USoundWaveProcedural`, JSON, Datei-E/A, Eingabe) wurden gegen die UE-5.9-Dokumentation geprüft.

## Starten

1. `MTAUnreal.uproject` mit Unreal Engine 5.9 öffnen (Rechtsklick → *Switch Unreal Engine version* falls nötig).
2. Auf Nachfrage das Modul `MTAUnreal` kompilieren lassen (erscheint bei C++-Projekten ohne Binaries automatisch).
3. Im Editor **Play** drücken (PIE) oder über *Platforms → Windows/macOS/Linux* ein Standalone-Build starten.

Die Startmap ist `/Engine/Maps/Entry`; als Standard-GameMode ist `/Script/MTAUnreal.MTAGameMode`
gesetzt. Der GameMode spawnt die Welt, den Spieler und die komplette Slate-Oberfläche selbst.

> Hinweis: In der Entwicklungsumgebung dieses Repositorys war keine Unreal-Engine-Installation
> verfügbar. Die reine Spiellogik (`Source/MTAUnreal/Core`) wird per Host-Compiler getestet,
> die UE-Schicht ist statisch geprüft, aber **nicht mit der Unreal-Toolchain kompiliert** worden.

## Steuerung

| Eingabe | Funktion |
| --- | --- |
| `W` `A` `S` `D` / Pfeiltasten | Laufen |
| Maus | Umsehen |
| Linke Umschalttaste | Sprinten |
| Leertaste | Springen / (halten) Jetpack |
| Linke Maustaste | Abbauen |
| `Q` / Mausrad | Werkzeug wechseln |
| `1` – `6` | Werkzeug direkt wählen |
| `E` | Interagieren (Lander-Luke, Terminals, Bett) |
| `F` | Helmlampe an/aus |
| `Esc` / `P` | Pause bzw. Menü schließen |

## Spielprinzip

- **Asteroid 2037 XK**: 5.000.000 m³ Gestein, Abbau mit der Spitzhacke. Der Fortschritt hängt am
  abgebauten Volumen; Erzadern (Raumeis, Meteoreisen, Gold, Amethyst, Rubin, Plasmit …) landen
  im Frachtraum, Gestein zählt als Regolith.
- **Raumstation NA-1**: Über die Lander-Luke (`E` an der Plattform) geht es an Bord. Dort gibt es
  Handelsterminal (Tagespreise, Handelsrakete), Lagerterminal, Werkstatt (Werkzeuge, Tanks,
  Upgrades), Anzugterminal (Sauerstoff, Jetpack, Schubdüsen …), Schiffswerft (Bordgeschütze,
  Schiffslager, Crew-Upgrades) und die Schlafkabine.
- **Bordgeschütze**: 9 Geschützfamilien mit je 3 Stufen (27 Montagen) fördern automatisch
  Gestein und Erz, während du auf dem Asteroiden oder an Bord bist.
- **Tage & Deadline**: Der erste Asteroid schlägt nach 90 Tagen auf der Erde ein, danach läuft
  ein Vertrag über 120 Tage pro Asteroid. Schlafen in der Koje füllt Luft und Jetpack auf und
  kostet einen Tag. Läuft die Deadline ab, ist der Vertrag gescheitert (der Ausgang wird nicht
  gespeichert).
- **Sauerstoff**: Ist er leer, verlierst du einen Teil der Fracht (weniger mit Sicherungsnetz)
  und wachst an der Lander-Luke mit vollem Tank wieder auf.
- **Nächster Asteroid**: Nach dem Abbau folgt der Wurmlochsprung. Credits, Upgrades, Waren und
  Fortschritt werden zurückgesetzt; der Geld-Multiplikator steigt pro Asteroid um ×0,25 und der
  nächste Asteroid hat mehr Gestein (Basis + 50 % pro Stufe).
- **Eigenes Spiel**: Deadline (an/aus, 30–365 Tage), Größe (100.000–25.000.000 m³) und
  Schwierigkeit (Leicht, Normal, Schwer, Extrem) frei wählbar.
- **Speichern**: 5 Spielstand-Slots als JSON in `Saved/SaveGames/mta_slot_1.json` … `mta_slot_5.json`
  (plus `mta_settings.json`). Autosave alle 20 Sekunden (abschaltbar), zusätzlich beim Betreten
  und Verlassen der Station, nach dem Schlafen, nach dem Wurmlochsprung, beim Pausieren-Menü
  „Speichern & Hauptmenü“ und nach dem Sieg. Im Editor liegen die Dateien unter
  `<Projektordner>/Saved/SaveGames/`.

## Projektstruktur

```
MTAUnreal.uproject          Projektdatei (UE 5.9, BuildSettings V8, Include-Order Unreal5_9, ProceduralMeshComponent)
Config/                     Engine-, Spiel- und Input-Konfiguration (ohne Input-Assets)
Source/
  MTAUnreal.Target.cs       Game-Target
  MTAUnrealEditor.Target.cs Editor-Target
  MTAUnreal/
    MTAUnreal.Build.cs      Modulabhängigkeiten
    Core/                   Reine C++-Spiellogik (keine UE-Header, per g++ testbar)
      MTAMath.h             Vektoren, Clamp, RNG-Helfer
      MTAData.h/.cpp        Daten, Preise, Upgrades, Formeln, Zustand, Save-Sanitizing
      MTASim.h/.cpp         Kaufen, Sammeln, Verkaufen, Fortschritt, Sauerstoffverlust
      MTATerrain.h/.cpp     Cube-Sphere-Asteroid, Erzadern, Buddeln, Raycast, Serialisierung
      MTABase64.h/.cpp      Sparse-Terrain-Speicherformat
    MTATypes.h              Gemeinsame Typen (Modi, Overlays, Eingaben, UI-Zeilen)
    MTAVisuals.h/.cpp       BasicShapes, Materialien, Text, Farbhelfer
    MTAAsteroid.h/.cpp      Asteroid (96 ProzeduralMesh-Chunks), Plattform, Lander, FX-Pools
    MTASpaceBackdrop.h/.cpp Sonne, Sternenfeld, Erde (Annäherung bis zum Einschlag)
    MTAStation.h/.cpp       Raumstation NA-1, Orbit, 27 Geschützmontagen, Handelsrakete
    MTAStationInterior.h/.cpp Stationsinneres mit Terminals, Koje, Holo-Tisch, Fenster
    MTAPawn.h/.cpp          First-Person-Miner: Kamera, Tools, Bewegung, Abbau, Anzug
    MTAPlayerController.h/.cpp Tastatur-/Mausabfrage ohne Input-Assets
    MTAGameMode.h/.cpp      Kompletter Spielfluss, Menüs, Station, Schlafen, Sieg/Niederlage
    MTAStorage.h/.cpp       JSON-Speicherstände und Einstellungen
    MTAAudio.h/.cpp         Prozedurale PCM-Soundeffekte (USoundWaveProcedural)
    UI/MTAGameUI.h/.cpp     Slate-HUD, Toasts, alle Overlays
Tests/test_core.cpp         Host-Tests der Kernlogik (1971 Prüfungen)
Tools/verify_project.py     Statische Projektprüfung (ohne Unreal)
Docs/ARCHITECTURE.md        Aufbau, Zustandsautomat, Speicherformat
.github/workflows/checks.yml Host-Prüfungen in CI
```

## Tests und Prüfungen

```bash
# Statische Projektprüfung (uproject, Includes, Klammern, ASCII, Config)
python3 Tools/verify_project.py

# Kernlogik mit dem Host-Compiler bauen und testen
g++ -std=c++17 -O2 -Wall -Wextra -Werror -pedantic \
  Tests/test_core.cpp \
  Source/MTAUnreal/Core/MTABase64.cpp \
  Source/MTAUnreal/Core/MTAData.cpp \
  Source/MTAUnreal/Core/MTASim.cpp \
  Source/MTAUnreal/Core/MTATerrain.cpp \
  -o /tmp/mta_core_tests && /tmp/mta_core_tests
```

Die GitHub-Actions-Pipeline führt genau diese beiden Schritte aus. Ein Unreal-Build ist in CI
nicht enthalten, weil dafür eine Engine-Installation nötig wäre.

## Bekannte Einschränkungen

- Die UE-Schicht wurde ohne Engine-Toolchain geschrieben und nur statisch geprüft; der erste
  echte Compile-/Laufdurchlauf muss in UE 5.9 erfolgen.
- Die Oberfläche nutzt die Unreal-Standardschriften (das Original nutzte Baloo 2 und Nunito).
- Die 3D-Modelle sind aus Engine-BasicShapes zusammengesetzt (das Original nutzte detaillierte
  Prozedural-Meshes, Three.js-Shader und eine Erdtextur).
- Der Ton wird prozedural als PCM synthetisiert und nicht wie im Original per WebAudio.

## Lizenz

MIT – siehe [LICENSE](LICENSE). Credits und Herkunft: [CREDITS.md](CREDITS.md).
