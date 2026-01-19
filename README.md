# C-Schiffe-versenken

Konsolen-Battleship in C++17 mit mehreren Modi, KI-Schwierigkeitsgraden, Replay und anpassbaren Flotten.

## Build & Run

Voraussetzung: g++ mit C++17-Unterstützung (z.B. `build-essential` unter Debian/Ubuntu/WSL).

```bash
# Build
g++ -std=c++17 -O2 -Isrc main.cpp src/*.cpp -o battleship

# Start
./battleship
```

## Spielmodi und Optionen

- Modi: Classic, Blitz, Armada, Custom (freie Flotte).
- Boardgrößen: 8x8, 10x10, 12x12.
- Flotten: vordefiniert je Modus oder eigene Zusammenstellung (Plausi-Check zur Feldgröße).
- Platzierung: automatisch oder manuell (bei Länge 1 keine Richtung nötig).
- Regel: Optional “Treffer behält den Zug”.
- KI: 3 Stufen (zufällig, Zielsuche, Zielsuche+Parität) oder Hot-Seat (2 Spieler ohne KI).
- Dev: Versteckter Autoplay-Modus (Eingabe “777” bei Modus).

## Mehrere Runden & Scoreboard

- Nach jedem Spiel kannst du direkt eine weitere Runde mit denselben Regeln starten.
- Das Scoreboard zählt die Siege (P1/P2 im Hot-Seat, sonst Du/KI) über die laufende Sitzung.

## Bedienung im Spiel

- Zugformat: `A1`, `C7`, `J10`.
- Hilfe: `?` zeigt Legende, aktive Regel und Feldgröße.
- Anzeige: Links eigenes Feld (inkl. gegnerischer Schüsse), rechts Gegnerfeld mit eigenen Schüssen. Symbole: `S` eigenes Schiff, `X` Treffer, `o` verfehlt, `.` unbekannt. Treffer farbig + kurzer Beep.
- Speichern: `save` oder `s` während der Eingabe sichert den aktuellen Stand und beendet.

## Replay & Savegame

- Start-Option: “Replay/Spielstand laden?” liest Datei. Ist es ein Spielstand, wird direkt weitergespielt; ist es ein reines Replay, wird es angezeigt.
- Im Spiel: Eingabe `save` bei der Schuss-Eingabe speichert den aktuellen Stand und beendet.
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
7. Auf Wunsch mit denselben Regeln direkt die nächste Runde spielen (Scoreboard läuft mit).

Viel Spaß beim Versenken!
