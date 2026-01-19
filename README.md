# C-Schiffe-versenken

Konsolen-Battleship in C++17 mit mehreren Modi, KI-Schwierigkeitsgraden, Replay und anpassbaren Flotten.

## Build & Run

```bash
# Build
g++ -std=c++17 -O2 -Isrc -o battleship main.cpp src/*.cpp

# Start
./battleship
```

## Spielmodi und Optionen

- Modi: Classic, Blitz, Armada, Custom (freie Flotte).
- Boardgrößen: 8x8, 10x10, 12x12.
- Flotten: vordefiniert je Modus oder eigene Zusammenstellung (Plausi-Check zur Feldgröße).
- Platzierung: automatisch oder manuell (bei Länge 1 keine Richtung nötig).
- Regel: Optional “Treffer behält den Zug”.
- KI: 3 Stufen (zufällig, Zielsuche, Zielsuche+Parität).
- Dev: Versteckter Autoplay-Modus (Eingabe “777” bei Modus).

## Bedienung im Spiel

- Zugformat: `A1`, `C7`, `J10`.
- Hilfe: `?` zeigt Legende, aktive Regel und Feldgröße.
- Anzeige: Links eigenes Feld (inkl. gegnerischer Schüsse), rechts Gegnerfeld mit eigenen Schüssen. Symbole: `S` eigenes Schiff, `X` Treffer, `o` verfehlt, `.` unbekannt. Treffer farbig + kurzer Beep.

## Replay

- Beim Start: “Replay abspielen?” lädt und spielt eine Datei (Move-Liste mit zwei Schuss-Grids).
- Nach dem Spiel: “Replay speichern?” schreibt Meta-Daten, Flotte und Züge in Klartext.

## Dateien

- Einstieg: [main.cpp](main.cpp)
- Kernmodule: [src/board.cpp](src/board.cpp), [src/ai.cpp](src/ai.cpp), [src/game.cpp](src/game.cpp), [src/ui.cpp](src/ui.cpp), [src/replay.cpp](src/replay.cpp), [src/types.cpp](src/types.cpp)

## Kurzablauf

1. Programm starten.
2. Modus und Boardgröße wählen.
3. (Optional) Flotte definieren im Custom-Modus.
4. Schnellspiel oder manuelle Platzierung wählen.
5. Treffer-Regel und KI-Schwierigkeit wählen.
6. Schießen, bis eine Seite alle Schiffe verliert; optional Replay speichern.

Viel Spaß beim Versenken!
