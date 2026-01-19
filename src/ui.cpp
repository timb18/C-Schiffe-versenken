#include "ui.h"

#include <algorithm>
#include <cctype>
#include <iomanip>
#include <iostream>
#include <random>
#include <sstream>

#include "types.h"

const char *kColReset = "\033[0m";
const char *kColGreen = "\033[32m";
const char *kColRed = "\033[31m";
const char *kColYellow = "\033[33m";
constexpr bool kUseColor = true;
namespace {
constexpr int kCellWidth = 3;  // spacing per cell for aligned headers (room for "10")
}

std::string Colorize(const std::string &text, const char *color) {
  if (!kUseColor) return text;
  return std::string(color) + text + kColReset;
}

bool AskYesNo(const std::string &prompt) {
  while (true) {
    std::cout << prompt << " (j/n): ";
    std::string ans;
    if (!(std::cin >> ans)) return false;
    if (ans == "j" || ans == "J" || ans == "y" || ans == "Y") return true;
    if (ans == "n" || ans == "N") return false;
    std::cout << "Bitte j oder n eingeben." << '\n';
  }
}

void PrintStats(int player_shots, int player_hits, int ai_shots, int ai_hits,
                const std::string &label_you, const std::string &label_opp) {
  auto rate = [](int shots, int hits) {
    if (shots == 0) return 0.0;
    return 100.0 * static_cast<double>(hits) / static_cast<double>(shots);
  };
  std::cout << "\nStatistik:" << '\n';
  std::cout << "  " << label_you << ":  " << player_shots << ", Treffer: " << player_hits
            << " (" << std::fixed << std::setprecision(1) << rate(player_shots, player_hits)
            << "%)" << '\n';
  std::cout << "  " << label_opp << ": " << ai_shots << ", Treffer: " << ai_hits
            << " (" << std::fixed << std::setprecision(1) << rate(ai_shots, ai_hits) << "%)"
            << '\n';
  std::cout.unsetf(std::ios::floatfield);
}

bool AskExtraTurnRule() {
  while (true) {
    std::cout << "Regel fuer Treffer: 1 = Treffer behaelt Zug, 2 = immer abwechselnd: ";
    std::string input;
    if (!(std::cin >> input)) return false;
    if (input == "1") return true;
    if (input == "2") return false;
    std::cout << "Ungueltig. 1 oder 2 eingeben." << '\n';
  }
}

Difficulty AskDifficulty() {
  while (true) {
    std::cout
        << "Schwierigkeit waehlen: 1 = leicht (zufaellig), 2 = mittel (zielsuche), 3 = schwer (zielsuche+ Paritaet): ";
    std::string input;
    if (!(std::cin >> input)) return Difficulty::Easy;
    if (input == "1") return Difficulty::Easy;
    if (input == "2") return Difficulty::Smart;
    if (input == "3") return Difficulty::Perfect;
    std::cout << "Ungueltig. 1, 2 oder 3 eingeben." << '\n';
  }
}

void PrintHelp(const Board &player_board, bool extra_turn_on_hit) {
  std::cout << "\nHilfe:" << '\n';
  std::cout << "  Eingabe Zug: Buchstabe+Zahl, z.B. A1, C7" << '\n';
  std::cout << "  Sonderbefehl: ? zeigt diese Hilfe" << '\n';
  std::cout << "  Speichern: save oder s speichert und beendet" << '\n';
  std::cout << "  Regel: "
            << (extra_turn_on_hit ? "Treffer behaelt den Zug" : "immer abwechselnd") << '\n';
  std::cout << "  Legende: S eigenes Schiff, X Treffer, o verfehlt, . unbekannt" << '\n';
  std::cout << "  Feldgroesse: " << player_board.Size() << "x" << player_board.Size() << '\n';
  std::cout << '\n';
}

Mode AskMode(bool &dev_autoplay) {
  while (true) {
    std::cout << "Modus waehlen: 1 = Klassisch, 2 = Blitz, 3 = Armada, 4 = Eigene Flotte: ";
    std::string input;
    if (!(std::cin >> input)) return Mode::Classic;
    if (input == "777") {
      dev_autoplay = true;
      std::cout << "Dev Autoplay aktiviert." << '\n';
      return Mode::Classic;
    }
    if (input == "1") return Mode::Classic;
    if (input == "2") return Mode::Blitz;
    if (input == "3") return Mode::Armada;
    if (input == "4") return Mode::Custom;
    std::cout << "Ungueltig. 1, 2, 3 oder 4 eingeben." << '\n';
  }
}

int AskBoardSize() {
  while (true) {
    std::cout << "Spielfeldgroesse waehlen (8, 10, 12): ";
    std::string input;
    if (!(std::cin >> input)) return 10;
    if (input == "8") return 8;
    if (input == "10") return 10;
    if (input == "12") return 12;
    std::cout << "Ungueltig. 8, 10 oder 12 eingeben." << '\n';
  }
}

std::vector<int> FleetForMode(Mode mode) {
  switch (mode) {
    case Mode::Classic:
      return {5, 4, 4, 3, 3, 3, 2, 2, 2, 2};
    case Mode::Blitz:
      return {4, 3, 3, 2, 2, 1, 1, 1};
    case Mode::Armada:
      return {5, 5, 4, 4, 4, 3, 3, 3, 3, 2, 2, 2, 2, 2, 1, 1, 1, 1, 1, 1};
    case Mode::Custom:
      return {};
  }
  return {5, 4, 3, 3, 2};
}

static bool AskOrientation(bool &horizontal) {
  std::string dir;
  if (!(std::cin >> dir)) return false;
  if (dir == "h" || dir == "H") {
    horizontal = true;
    return true;
  }
  if (dir == "v" || dir == "V") {
    horizontal = false;
    return true;
  }
  return false;
}

std::vector<int> AskCustomFleet(int board_size) {
  auto ask_count = [](const std::string &prompt) {
    int val = -1;
    while (val < 0) {
      std::cout << prompt << " (>=0): ";
      if (!(std::cin >> val)) return 0;
      if (val < 0) std::cout << "Ungueltig. Zahl >= 0." << '\n';
    }
    return val;
  };

  while (true) {
    std::vector<int> fleet;
    int total_cells = 0;
    for (int len = 5; len >= 1; --len) {
      if (len > board_size) continue;
      int count = ask_count(std::string("Anzahl ") + ShipName(len) + " (Laenge " +
                            std::to_string(len) + ")");
      for (int i = 0; i < count; ++i) fleet.push_back(len);
      total_cells += count * len;
    }

    if (fleet.empty()) {
      std::cout << "Mindestens ein Schiff noetig." << '\n';
      continue;
    }
    if (total_cells > board_size * board_size) {
      std::cout << "Zu viele Felder belegt fuer " << board_size << "x" << board_size
                << ". Versuche kleinere Flotte." << '\n';
      continue;
    }
    return fleet;
  }
}

bool ParseMove(const std::string &input, int &row, int &col, int board_size) {
  if (input.size() < 2 || input.size() > 3) return false;
  char row_char = std::toupper(static_cast<unsigned char>(input[0]));
  if (row_char < 'A' || row_char >= 'A' + board_size) return false;
  std::string col_part = input.substr(1);
  for (char ch : col_part) {
    if (!std::isdigit(static_cast<unsigned char>(ch))) return false;
  }
  int col_value = std::stoi(col_part);
  if (col_value < 1 || col_value > board_size) return false;
  row = row_char - 'A';
  col = col_value - 1;
  return true;
}

void PlaceFleetManual(Board &board) {
  std::cout << "Manuelle Platzierung: gib Feld (z.B. A1); Richtung nur bei Laenge >1 (h/v)." << '\n';
  for (int id = 0; id < static_cast<int>(board.ShipSizes().size()); ++id) {
    int len = board.ShipSizes()[id];
    while (true) {
      std::cout << ShipName(len) << " (" << len << "): Position";
      if (len > 1) std::cout << " und Richtung";
      std::cout << ": ";
      std::string pos;
      int row = -1, col = -1;
      if (!(std::cin >> pos)) return;
      if (!ParseMove(pos, row, col, board.Size())) {
        std::cout << "Position ungueltig." << '\n';
        continue;
      }
      bool horizontal = true;
      if (len > 1) {
        if (!AskOrientation(horizontal)) {
          std::cout << "Richtung ungueltig (h oder v)." << '\n';
          continue;
        }
      }
      if (!board.PlaceShipManual(row, col, id, horizontal)) {
        std::cout << "Passt dort nicht. Versuche es erneut." << '\n';
        continue;
      }
      std::cout << "Aktuelles Feld:" << '\n';
      board.PrintOwnBoard();
      break;
    }
  }
}

static std::string MakeHeader(int board_size) {
  std::ostringstream oss;
  oss << "  ";
  for (int c = 1; c <= board_size; ++c) {
    oss << std::setw(kCellWidth) << c;
  }
  return oss.str();
}

static std::vector<std::string> BuildRemainingSummary(const Board &opponent) {
  std::vector<std::string> lines;
  lines.push_back("Verbleibend Gegner:");
  auto counts = opponent.RemainingShipsBySize();
  if (counts.empty()) {
    lines.push_back("  keine");
  } else {
    for (auto [size, cnt] : counts) {
      lines.push_back("  " + std::string{ShipName(size)} + ": " + std::to_string(cnt));
    }
  }
  return lines;
}

void PrintBoardsSideBySide(const Board &own, const Board &opponent) {
  const int board_size = own.Size();
  const std::string header = MakeHeader(board_size);
  const std::vector<std::string> summary = BuildRemainingSummary(opponent);
  const int start_second = 3 + static_cast<int>(header.size()) + 3;  // spaces + header + gap
  std::string line = std::string(3, ' ') + "Dein Feld";
  int current = static_cast<int>(line.size());
  if (current < start_second) line.append(start_second - current, ' ');
  line += "Gegnerfeld (deine Schuesse)";
  std::cout << line << '\n';
  std::cout << "   " << header << "   " << header;
  if (!summary.empty()) std::cout << "   " << summary[0];
  std::cout << '\n';

  for (int r = 0; r < board_size; ++r) {
    std::cout << "   " << static_cast<char>('A' + r) << ' ';
    for (int c = 0; c < board_size; ++c) {
      std::cout << std::setw(kCellWidth) << own.OwnCellChar(r, c);
    }
    std::cout << "   " << static_cast<char>('A' + r) << ' ';
    for (int c = 0; c < board_size; ++c) {
      std::cout << std::setw(kCellWidth) << opponent.OpponentViewChar(r, c);
    }
    if (r + 1 < static_cast<int>(summary.size())) {
      std::cout << "   " << summary[r + 1];
    }
    std::cout << '\n';
  }
}

void PrintMoveLog(const std::vector<MoveLog> &log) {
  std::cout << "\nZugliste:" << '\n';
  int turn = 1;
  for (const auto &entry : log) {
    std::cout << "  " << turn++ << ". " << entry.who << " " << entry.coord << " -> "
              << (entry.hit ? (entry.sunk ? "Treffer, versenkt" : "Treffer") : "Daneben")
              << '\n';
  }
}
