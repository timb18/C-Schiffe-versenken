#include "game.h"

#include <iostream>
#include <limits>
#include <random>
#include <string>
#include <vector>

#include "ai.h"
#include "board.h"
#include "replay.h"
#include "types.h"
#include "ui.h"

namespace {

void AutoPlay(Board &player_board, Board &ai_board, AiShooter &ai_shooter, std::mt19937 &rng,
              bool extra_turn_on_hit, int &player_shots, int &player_hits, int &ai_shots,
              int &ai_hits, std::vector<MoveLog> &log) {
  std::cout << "Autoplay laeuft..." << '\n';
  while (true) {
    bool player_continue = true;
    while (player_continue) {
      auto [row, col] = ai_board.RandomUntouchedCell(rng);
      ShotResult result = ai_board.FireAt(row, col);
      player_shots++;
      if (!result.repeat) {
        log.push_back({"Du", CoordToString(row, col), result.hit, result.sunk});
      }
      if (result.hit) player_hits++;
      if (ai_board.AllSunk()) {
        std::cout << "Autoplay: Spieler gewinnt." << '\n';
        PrintBoardsSideBySide(player_board, ai_board);
        PrintStats(player_shots, player_hits, ai_shots, ai_hits);
        PrintMoveLog(log);
        return;
      }
      if (extra_turn_on_hit && result.hit) {
        continue;
      }
      player_continue = false;
    }

    bool ai_continue = true;
    while (ai_continue) {
      auto [ai_row, ai_col] = ai_shooter.NextShot(player_board, rng);
      ShotResult ai_result = player_board.FireAt(ai_row, ai_col);
      ai_shots++;
      if (!ai_result.repeat) {
        log.push_back({"KI", CoordToString(ai_row, ai_col), ai_result.hit, ai_result.sunk});
      }
      if (ai_result.hit) ai_hits++;
      ai_shooter.NotifyResult(ai_row, ai_col, ai_result, player_board);
      if (player_board.AllSunk()) {
        std::cout << "Autoplay: KI gewinnt." << '\n';
        PrintBoardsSideBySide(player_board, ai_board);
        PrintStats(player_shots, player_hits, ai_shots, ai_hits);
        PrintMoveLog(log);
        return;
      }
      if (extra_turn_on_hit && ai_result.hit) {
        continue;
      }
      ai_continue = false;
    }
  }
}

}  // namespace

void WaitForEnter(const std::string &prompt) {
  std::cout << prompt;
  std::cout.flush();
  if (std::cin.peek() == '\n') {
    std::cin.get();
  }
  std::string line;
  std::getline(std::cin, line);
}

void HandOffPause() {
  WaitForEnter("Weitergabe: Enter druecken, Blick abwenden.");
  std::cout << std::string(40, '\n');
  WaitForEnter("Naechster Spieler bereit? Enter fuer Ansicht.");
}

int RunGame(std::mt19937 &rng) {
  std::cout << "Willkommen zu Schiffe versenken!" << '\n';
  std::cout << "Gib Zuege im Format A5 ein." << '\n';

  GameMeta meta;
  bool player1_turn = true;
  int round = 1;
  int player_shots = 0, player_hits = 0;
  int ai_shots = 0, ai_hits = 0;
  std::vector<MoveLog> move_log;

  Board player_board(rng, true, std::vector<int>{1}, 1);
  Board opponent_board(rng, true, std::vector<int>{1}, 1);
  bool loaded_game = false;

  if (AskYesNo("Replay/Spielstand laden?")) {
    std::cout << "Datei: ";
    std::string path;
    if (std::cin >> path) {
      if (LoadGameState(path, meta, player_board, opponent_board, player1_turn, round,
                        player_shots, player_hits, ai_shots, ai_hits, move_log, rng)) {
        std::cout << "Spielstand geladen. Fortsetzen..." << '\n';
        loaded_game = true;
      } else {
        PlayReplay(path);
        return 0;
      }
    } else {
      return 0;
    }
  }

  bool hot_seat = loaded_game ? meta.hot_seat : AskYesNo("Hot-Seat (2 Spieler)?");

  bool dev_autoplay = false;
  Mode mode = loaded_game ? meta.mode : AskMode(dev_autoplay);
  int board_size = loaded_game ? meta.board_size : AskBoardSize();
  std::vector<int> fleet = loaded_game ? meta.fleet
                                       : (mode == Mode::Custom ? AskCustomFleet(board_size)
                                                               : FleetForMode(mode));

  bool quick = loaded_game ? true : AskYesNo("Schnelles Spiel Spieler 1? (Schiffe automatisch platzieren)");
  bool quick_p2 = hot_seat ? (loaded_game ? true : AskYesNo("Schnelles Spiel Spieler 2? (Schiffe automatisch platzieren)")) : true;
  bool extra_turn_on_hit = loaded_game ? meta.extra_turn_on_hit : AskExtraTurnRule();
  Difficulty difficulty = loaded_game ? meta.difficulty : (hot_seat ? Difficulty::Easy : AskDifficulty());

  if (!loaded_game) {
    player_board = Board(rng, true, fleet, board_size, quick);
    opponent_board = Board(rng, hot_seat ? true : false, fleet, board_size,
                           hot_seat ? quick_p2 : true);
    meta.mode = mode;
    meta.board_size = board_size;
    meta.extra_turn_on_hit = extra_turn_on_hit;
    meta.difficulty = difficulty;
    meta.hot_seat = hot_seat;
    meta.fleet = fleet;
    round = 1;
    player_shots = player_hits = ai_shots = ai_hits = 0;
    move_log.clear();
  }

  int wins_player1 = 0;
  int wins_player2 = 0;

  while (true) {
    player1_turn = true;
    round = 1;
    player_shots = player_hits = ai_shots = ai_hits = 0;
    move_log.clear();

    if (!loaded_game) {
      player_board = Board(rng, true, meta.fleet, meta.board_size, quick);
      opponent_board = Board(rng, hot_seat ? true : false, meta.fleet, meta.board_size,
                             hot_seat ? quick_p2 : true);
    }

    Board &ai_board = opponent_board;  // Alias fuer KI-Fall
    AiShooter ai_shooter(difficulty);
    if (!hot_seat && loaded_game) {
      for (const auto &m : move_log) {
        if (m.who == "KI") {
          int r = -1, c = -1;
          if (ParseMove(m.coord, r, c, player_board.Size())) {
            ShotResult sr{.repeat = false, .hit = player_board.WasHit(r, c), .sunk = player_board.WasSunkAt(r, c)};
            ai_shooter.NotifyResult(r, c, sr, player_board);
          }
        }
      }
    }

    auto MaybeSave = [&](const std::string &cmd) {
      if (cmd == "save" || cmd == "SAVE" || cmd == "s") {
        std::cout << "Dateiname zum Speichern: ";
        std::string path;
        if (std::cin >> path) {
          if (SaveGameState(path, meta, player_board, opponent_board, player1_turn, round,
                           player_shots, player_hits, ai_shots, ai_hits, move_log)) {
            std::cout << "Gespeichert. Spiel wird beendet." << '\n';
            return true;
          }
          std::cout << "Speichern fehlgeschlagen." << '\n';
        }
      }
      return false;
    };

    if (dev_autoplay && !hot_seat) {
      AutoPlay(player_board, ai_board, ai_shooter, rng, extra_turn_on_hit, player_shots,
               player_hits, ai_shots, ai_hits, move_log);
      return 0;
    }

    if (!quick) {
      PlaceFleetManual(player_board);
    }

    if (hot_seat && !quick_p2) {
      PlaceFleetManual(opponent_board);
    }

    enum class Winner { None, Player, Opponent, Player1, Player2 };
    Winner winner = Winner::None;

    while (winner == Winner::None) {
      std::cout << "\nRunde " << round << "" << '\n';
      if (hot_seat) {
        const char *current = player1_turn ? "Spieler 1" : "Spieler 2";
        std::cout << current << " ist dran." << '\n';
        Board &current_board = player1_turn ? player_board : opponent_board;
        Board &target_board = player1_turn ? opponent_board : player_board;

        std::cout << "Spielfeld-Ansicht:" << '\n';
        PrintBoardsSideBySide(current_board, target_board);

        std::string move;
        int row = -1, col = -1;
        while (true) {
          std::cout << "Schuss " << current << " (Runde " << round << "): ";
          if (!(std::cin >> move)) return 0;
          if (MaybeSave(move)) return 0;
          if (move == "?") {
            PrintHelp(current_board, extra_turn_on_hit);
            continue;
          }
          if (ParseMove(move, row, col, current_board.Size())) break;
          std::cout << "Ungueltig. Beispiel: B7" << '\n';
        }

        ShotResult result = target_board.FireAt(row, col);
        if (player1_turn) {
          player_shots++;
        } else {
          ai_shots++;
        }
        if (result.repeat) {
          std::cout << "Dort wurde schon geschossen." << '\n';
          continue;
        }
        move_log.push_back({player1_turn ? "P1" : "P2", CoordToString(row, col), result.hit, result.sunk});
        if (result.hit) {
          if (player1_turn) player_hits++; else ai_hits++;
          std::cout << Colorize(result.sunk ? "Treffer und versenkt!" : "Treffer!", kColRed)
                    << "\a" << '\n';
        } else {
          std::cout << Colorize("Daneben.", kColYellow) << '\n';
        }
        if (target_board.AllSunk()) {
          winner = player1_turn ? Winner::Player1 : Winner::Player2;
          std::cout << "\n" << current << " gewinnt!" << '\n';
          PrintBoardsSideBySide(current_board, target_board);
          PrintStats(player_shots, player_hits, ai_shots, ai_hits, "Spieler 1", "Spieler 2");
          PrintMoveLog(move_log);
          if (AskYesNo("Replay speichern?")) {
            std::string path;
            std::cout << "Dateiname: ";
            if (std::cin >> path) {
              if (!SaveReplay(path, meta, move_log)) {
                std::cout << "Speichern fehlgeschlagen." << '\n';
              }
            }
          }
          break;
        }

        if (!(extra_turn_on_hit && result.hit)) {
          HandOffPause();
          bool was_p1 = player1_turn;
          player1_turn = !player1_turn;
          if (!was_p1 && player1_turn) {
            round++;
          }
        }
      } else {
        std::cout << "Spielfeld-Ansicht:" << '\n';
        PrintBoardsSideBySide(player_board, ai_board);

        std::string move;
        int row = -1, col = -1;
        while (true) {
          std::cout << "Dein Schuss (Runde " << round << "): ";
          if (!(std::cin >> move)) return 0;
          if (MaybeSave(move)) return 0;
          if (move == "?") {
            PrintHelp(player_board, extra_turn_on_hit);
            continue;
          }
          if (ParseMove(move, row, col, player_board.Size())) break;
          std::cout << "Ungueltig. Beispiel: B7" << '\n';
        }

        ShotResult result = ai_board.FireAt(row, col);
        player_shots++;
        if (result.repeat) {
          std::cout << "Dort hast du schon geschossen." << '\n';
          continue;
        }
        move_log.push_back({"Du", CoordToString(row, col), result.hit, result.sunk});
        if (result.hit) {
          player_hits++;
          std::cout << Colorize(result.sunk ? "Treffer und versenkt!" : "Treffer!", kColRed)
                    << "\a" << '\n';
        } else {
          std::cout << Colorize("Daneben.", kColYellow) << '\n';
        }
        if (ai_board.AllSunk()) {
          winner = Winner::Player;
          std::cout << "\nDu hast gewonnen!" << '\n';
          PrintBoardsSideBySide(player_board, ai_board);
          PrintStats(player_shots, player_hits, ai_shots, ai_hits, "Deine Schuesse", "Gegner Schuesse");
          PrintMoveLog(move_log);
          if (AskYesNo("Replay speichern?")) {
            std::string path;
            std::cout << "Dateiname: ";
            if (std::cin >> path) {
              if (!SaveReplay(path, meta, move_log)) {
                std::cout << "Speichern fehlgeschlagen." << '\n';
              }
            }
          }
          break;
        }

        if (extra_turn_on_hit && result.hit) {
          continue;
        }

        bool ai_continues = true;
        while (ai_continues) {
          auto [ai_row, ai_col] = ai_shooter.NextShot(player_board, rng);
          ShotResult ai_result = player_board.FireAt(ai_row, ai_col);
          ai_shots++;
          if (!ai_result.repeat) {
            move_log.push_back({"KI", CoordToString(ai_row, ai_col), ai_result.hit, ai_result.sunk});
          }
          ai_shooter.NotifyResult(ai_row, ai_col, ai_result, player_board);
          std::string ai_msg = "Gegner schiesst auf " + CoordToString(ai_row, ai_col) + ": " +
                                (ai_result.hit ? (ai_result.sunk ? "Treffer, versenkt." : "Treffer.")
                                                : "Daneben.");
          const char *ai_color = ai_result.hit ? kColRed : kColYellow;
          std::cout << Colorize(ai_msg, ai_color);
          if (ai_result.hit) std::cout << "\a";
          std::cout << '\n';
          if (ai_result.hit) ai_hits++;
          if (player_board.AllSunk()) {
            winner = Winner::Opponent;
            std::cout << "\nAlle deine Schiffe sind versenkt. Niederlage." << '\n';
            PrintBoardsSideBySide(player_board, ai_board);
            PrintStats(player_shots, player_hits, ai_shots, ai_hits, "Deine Schuesse", "Gegner Schuesse");
            PrintMoveLog(move_log);
            if (AskYesNo("Replay speichern?")) {
              std::string path;
              std::cout << "Dateiname: ";
              if (std::cin >> path) {
                if (!SaveReplay(path, meta, move_log)) {
                  std::cout << "Speichern fehlgeschlagen." << '\n';
                }
              }
            }
            ai_continues = false;
            break;
          }
          if (extra_turn_on_hit && ai_result.hit) {
            continue;
          }
          ai_continues = false;
        }
        // Nach Spieler- und KI-Zug ist eine Runde voll.
        round++;
      }
    }

    if (hot_seat) {
      if (winner == Winner::Player1) {
        wins_player1++;
      } else if (winner == Winner::Player2) {
        wins_player2++;
      }
      std::cout << "Scoreboard: P1 " << wins_player1 << " : " << wins_player2 << " P2" << '\n';
    } else {
      if (winner == Winner::Player) {
        wins_player1++;
      } else if (winner == Winner::Opponent) {
        wins_player2++;
      }
      std::cout << "Scoreboard: Du " << wins_player1 << " : " << wins_player2 << " KI" << '\n';
    }

    loaded_game = false;  // ab Runde 2 immer frisch platzieren
    if (!AskYesNo("Noch eine Runde mit denselben Regeln spielen?")) {
      break;
    }
  }

  return 0;
}
