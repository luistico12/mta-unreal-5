# Architektur

Ziel-Engine: **Unreal Engine 5.9** (`BuildSettingsVersion.V8`, `EngineIncludeOrderVersion.Unreal5_9`).
Die Engine-Schicht nutzt bewusst nur stabile C++-APIs und kommt ohne Blueprints, UMG-Assets oder
Level-Dateien aus.

## Schichten

1. **`Source/MTAUnreal/Core/`** – reines C++17 ohne Unreal-Header und in SI-Einheiten
   (Meter, Sekunden, m³, kg, Credits). Diese Schicht enthält Daten, Formeln, Wirtschaft,
   Fortschritt und die Asteroiden-Geometrie. Sie wird von `Tests/test_core.cpp` auf dem Host
   geprüft und von der UE-Schicht nur aufgerufen.
2. **Weltdarstellung** – `AMTAAsteroid`, `AMTASpaceBackdrop`, `AMTAStation`,
   `AMTAStationInterior`. Alles wird in `Initialize*()` zur Laufzeit aus Komponenten und
   `/Engine/BasicShapes/*` gebaut. Materialien sind `UMaterialInstanceDynamic` auf Basis des
   `BasicShapeMaterial` (Parameter `Color`, `Roughness`).
3. **Gameplay** – `AMTAPawn` (Bewegung, Kamera, Werkzeuge, Abbau, Anzug), `AMTAPlayerController`
   (Tastatur/Maus ohne Input-Assets) und `AMTAGameMode` (Zustandsautomat, Menüs, Station,
   Bordgeschütze, Speichern).
4. **UI** – `FMTAGameUI` baut HUD, Toasts und alle Overlays mit Slate-Widgets in C++.

## Koordinaten

- Kernlogik: Meter relativ zum Asteroidenmittelpunkt, Nordpol = +Z.
- Unreal: Zentimeter. Der Asteroiden-Actor sitzt bei `(0, 0, -5800)`; die Oberfläche am Pol
  liegt damit nahe Welt-Z = 0, die Lander-Plattform (Deckenhöhe 59,5 m) bei Welt-Z = 150 cm.
- Das Stationsinnere liegt bei `(0, 0, 20000)` cm, 1000 m über dem Asteroiden, und hat ein
  eigenes lokales Koordinatensystem (Boden bei Z = 0).
- Die Erde steht bei `(2500, 56000→39000, 24500)` cm und nähert sich am ersten Asteroiden
  während der 90 Tage dem Spieler.

## Zustandsautomat (`AMTAGameMode`)

`EMTAMode`: `Menu`, `Playing`, `Inside`, `Respawning`, `Sleeping`, `Wormhole`, `Won`, `Failed`.

`EMTAOverlay` beschreibt die sichtbare Ebene: `None`, `MainMenu`, `Slots`, `NewGame`, `Custom`,
`Credits`, `Settings`, `Pause`, `Trade`, `Warehouse`, `Workshop`, `Suit`, `Shipyard`, `Win`,
`Fail`, `Sleep`, `Respawn`, `Wormhole`.

- Eingaben (Spiel) nur bei `(Playing | Inside) && Overlay == None`.
- Pause und Einstellungen frieren Spielzeit, Autosave, Bordgeschütze und Deadline ein.
- Stationsterminals laufen im Modus `Inside` weiter (Spielzeit, Bordgeschütze, Deadline).
- `Respawning` (2,2 s): nach 0,9 s wird der Spieler an der Luke platziert und der Stand
  gespeichert, nach 2,2 s geht es im Modus `Playing` weiter.
- `Sleeping` (3,4 s): danach ein Ruhetag, Prüfung auf abgelaufene Deadline, ggf. `Failed`.
- `Wormhole` (3,6 s): nach 1,8 s wird der nächste Asteroid aufgesetzt (`ResetForNextAsteroid`,
  Terrain neu, Bordgeschütze aktualisiert), nach 3,6 s Rückkehr in `Playing` mit Speicherung.
- `Won`/`Failed` sind Endzustände bis zur Rückkehr ins Menü; `Failed` wird nie gespeichert,
  `Won` wird vor dem Umschalten gespeichert.

## Speicherung

`Saved/SaveGames/mta_slot_<1..5>.json` (UTF-8):

```json
{
  "version": 1,
  "slot": 1,
  "savedAt": 1790000000,
  "credits": 0,
  "asteroidLevel": 0,
  "progress": 0.0,
  "restDays": 0,
  "tool": 0,
  "upgrades": [ ... 45 Werte ... ],
  "cargo": [ ... 10 Werte ... ],
  "shipCargo": [ ... 10 Werte ... ],
  "stats": { "playtime": 0.0, "sold": 0.0, "mined": 0.0, "dug": 0.0,
             "shipDug": 0.0, "lostCargo": 0.0, "deaths": 0, "earned": 0.0 },
  "custom": null,
  "terrain": "v2:<seed-hex>:<adern-base64>:<vertices-base64>"
}
```

- `terrain` ist das eigenständige Format aus `mta::Terrain::Serialize()`: Asteroiden-Seed
  (8 Hex-Zeichen), je Erzader der verbleibende Bruchteil (16 Bit) und die abgebauten
  Vertices (Index + Höhendelta in cm), jeweils base64-kodiert. `Restore` setzt das Terrain
  zuerst mit dem gespeicherten Seed zurück und stellt danach Adernstand und Höhen wieder
  her; so bleibt die Erzader-Geometrie auch nach einem Neustart erhalten.
- `mta_settings.json` enthält Grafik-, Audio- und Steuerungseinstellungen sowie den letzten
  Spielstand-Slot.
- Beim Laden werden Zustand und Einstellungen über `SanitizedState`/`SanitizedSettings`
  begrenzt; beschädigte Dateien werden ignoriert.

## Eingabe

`AMTAPlayerController::PlayerTick` liest Tastatur und Maus direkt (`IsInputKeyDown`,
`WasInputKeyJustPressed`, `GetInputMouseDelta`) und füllt pro Frame einen
`FMTAPlayerInput`-Schnappschuss. Der GameMode entscheidet, ob der Schnappschuss an den Pawn
weitergegeben wird. Dadurch funktioniert das Spiel ohne Input-Action-/Mapping-Assets in
`DefaultInput.ini`.

## Rendering und Klang

- Asteroid: 6 Würfelflächen × 4×4 Chunks = 96 `UProceduralMeshComponent`-Sektionen, je
  (192/4+1)² = 2401 Vertices. Gebuddelt wird in der Kernlogik; betroffene Chunks werden neu
  aufgebaut, Erzadern als leuchtende BasicShapes markiert.
- Bordgeschütze: 9 Familien × 3 Montagen an der Station; Schüsse nutzen gepoolte Tracer/Beams
  und Blitze am Asteroiden.
- Sound: `MTAAudio` erzeugt für jeden Effekt einen kurzen PCM-Puffer (22.050 Hz, Mono, 16 Bit)
  und spielt ihn über `USoundWaveProcedural` aus einem Pool im GameMode ab.
