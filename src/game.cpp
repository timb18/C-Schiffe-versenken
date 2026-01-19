#include "game.h"

#include <iostream>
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

int RunGame(std::mt19937 &rng) {
  std::cout << "Willkommen zu Schiffe versenken!" << '\n';
  std::cout << "Gib Zuege im Format A5 ein." << '\n';
  if (AskYesNo("Replay abspielen?")) {
    std::cout << "Datei: ";
    std::string path;
    if (std::cin >> path) {
      PlayReplay(path);
    }
    return 0;
  }

  bool dev_autoplay = false;
  Mode mode = AskMode(dev_autoplay);
  int board_size = AskBoardSize();
  std::vector<int> fleet = mode == Mode::Custom ? AskCustomFleet(board_size)
                                                : FleetForMode(mode);

  bool quick = AskYesNo("Schnelles Spiel? (Schiffe automatisch platzieren)");
  bool extra_turn_on_hit = AskExtraTurnRule();
  Difficulty difficulty = AskDifficulty();

  Board player_board(rng, true, fleet, board_size, quick);
  Board ai_board(rng, false, fleet, board_size, true);
  AiShooter ai_shooter(difficulty);

  GameMeta meta;
  meta.mode = mode;
  meta.board_size = board_size;
  meta.extra_turn_on_hit = extra_turn_on_hit;
  meta.difficulty = difficulty;
  meta.fleet = fleet;

  int player_shots = 0, player_hits = 0;
  int ai_shots = 0, ai_hits = 0;
  std::vector<MoveLog> move_log;

  if (dev_autoplay) {
    AutoPlay(player_board, ai_board, ai_shooter, rng, extra_turn_on_hit, player_shots,
             player_hits, ai_shots, ai_hits, move_log);
    return 0;
  }

  if (!quick) {
    PlaceFleetManual(player_board);
  }

  int round = 1;
  while (true) {
    std::cout << "\nRunde " << round << "" << '\n';
    std::cout << "Spielfeld-Ansicht:" << '\n';
    PrintBoardsSideBySide(player_board, ai_board);

    std::string move;
    int row = -1, col = -1;
    while (true) {
      std::cout << "Dein Schuss: ";
      if (!(std::cin >> move)) return 0;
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
      std::cout << "\nDu hast gewonnen!" << '\n';
      PrintBoardsSideBySide(player_board, ai_board);
      PrintStats(player_shots, player_hits, ai_shots, ai_hits);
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
      if (player_board.AllSunk()) {
        std::cout << "\nAlle deine Schiffe sind versenkt. Niederlage." << '\n';
        PrintBoardsSideBySide(player_board, ai_board);
        PrintStats(player_shots, player_hits, ai_shots, ai_hits);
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
        ai_hits++;
        continue;
      }
      if (ai_result.hit) ai_hits++;
      ai_continues = false;
    }

    round++;
  }

  return 0;
}
