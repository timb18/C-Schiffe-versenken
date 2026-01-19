#include "replay.h"

#include <cctype>
#include <fstream>
#include <iomanip>
#include <iostream>
#include <sstream>
#include <string>
#include <vector>

#include "types.h"

namespace {
constexpr int kCellWidth = 3;

bool ParseCoordString(const std::string &coord, int board_size, int &row, int &col) {
  if (coord.size() < 2 || coord.size() > 3) return false;
  char rch = std::toupper(static_cast<unsigned char>(coord[0]));
  if (rch < 'A' || rch >= 'A' + board_size) return false;
  std::string col_part = coord.substr(1);
  for (char ch : col_part) {
    if (!std::isdigit(static_cast<unsigned char>(ch))) return false;
  }
  int cval = std::stoi(col_part);
  if (cval < 1 || cval > board_size) return false;
  row = rch - 'A';
  col = cval - 1;
  return true;
}

std::string MakeHeader(int board_size) {
  std::ostringstream oss;
  oss << "  ";
  for (int c = 1; c <= board_size; ++c) {
    oss << std::setw(kCellWidth) << c;
  }
  return oss.str();
}
}

bool SaveReplay(const std::string &path, const GameMeta &meta, const std::vector<MoveLog> &log) {
  std::ofstream out(path);
  if (!out) return false;
  out << "BOARD " << meta.board_size << '\n';
  out << "MODE " << ModeName(meta.mode) << '\n';
  out << "EXTRATURN " << (meta.extra_turn_on_hit ? 1 : 0) << '\n';
  out << "DIFF " << static_cast<int>(meta.difficulty) << '\n';
  out << "FLEET";
  for (int s : meta.fleet) out << ' ' << s;
  out << '\n';
  for (const auto &m : log) {
    out << "MOVE " << m.who << ' ' << m.coord << ' ' << (m.hit ? 1 : 0) << ' '
        << (m.sunk ? 1 : 0) << '\n';
  }
  return true;
}

bool LoadReplay(const std::string &path, GameMeta &meta, std::vector<MoveLog> &log) {
  std::ifstream in(path);
  if (!in) return false;
  std::string tag;
  meta.fleet.clear();
  while (in >> tag) {
    if (tag == "BOARD") {
      in >> meta.board_size;
    } else if (tag == "MODE") {
      std::string m; in >> m;
      if (m == "Classic") meta.mode = Mode::Classic;
      else if (m == "Blitz") meta.mode = Mode::Blitz;
      else if (m == "Armada") meta.mode = Mode::Armada;
      else meta.mode = Mode::Custom;
    } else if (tag == "EXTRATURN") {
      int v; in >> v; meta.extra_turn_on_hit = (v != 0);
    } else if (tag == "DIFF") {
      int v; in >> v;
      if (v == 2) meta.difficulty = Difficulty::Smart;
      else if (v == 3) meta.difficulty = Difficulty::Perfect;
      else meta.difficulty = Difficulty::Easy;
    } else if (tag == "FLEET") {
      meta.fleet.clear();
      std::string line;
      std::getline(in, line);
      std::istringstream iss(line);
      int s;
      while (iss >> s) meta.fleet.push_back(s);
    } else if (tag == "MOVE") {
      MoveLog m;
      int h = 0, s = 0;
      in >> m.who >> m.coord >> h >> s;
      m.hit = h != 0;
      m.sunk = s != 0;
      log.push_back(m);
    } else {
      std::string rest;
      std::getline(in, rest);
    }
  }
  return !log.empty();
}

void PlayReplay(const std::string &path) {
  GameMeta meta;
  std::vector<MoveLog> log;
  if (!LoadReplay(path, meta, log)) {
    std::cout << "Replay konnte nicht geladen werden." << '\n';
    return;
  }
  std::cout << "Replay: Mode=" << ModeName(meta.mode) << ", Board=" << meta.board_size
            << "x" << meta.board_size
            << ", Extra-Turn-Regel=" << (meta.extra_turn_on_hit ? "Treffer behaelt Zug"
                                                                 : "immer abwechselnd")
            << '\n';

  std::vector<std::vector<char>> player(meta.board_size,
                                        std::vector<char>(meta.board_size, '.'));
  std::vector<std::vector<char>> opponent(meta.board_size,
                                          std::vector<char>(meta.board_size, '.'));

  for (const auto &m : log) {
    int r = -1, c = -1;
    if (!ParseCoordString(m.coord, meta.board_size, r, c)) continue;
    char mark = m.hit ? 'X' : 'o';
    if (m.who == "Du") {
      opponent[r][c] = mark;
    } else {
      player[r][c] = mark;
    }
  }

  const std::string header = MakeHeader(meta.board_size);
  std::cout << "   Dein Feld (KI-Schuesse)     Gegnerfeld (deine Schuesse)" << '\n';
  std::cout << "   " << header << "   " << header << '\n';
  for (int r = 0; r < meta.board_size; ++r) {
    std::cout << "   " << static_cast<char>('A' + r) << ' ';
    for (int c = 0; c < meta.board_size; ++c) {
      std::cout << std::setw(kCellWidth) << player[r][c];
    }
    std::cout << "   " << static_cast<char>('A' + r) << ' ';
    for (int c = 0; c < meta.board_size; ++c) {
      std::cout << std::setw(kCellWidth) << opponent[r][c];
    }
    std::cout << '\n';
  }

  std::cout << "\nZuege:" << '\n';
  int turn = 1;
  for (const auto &m : log) {
    std::cout << "  " << turn++ << ". " << m.who << " " << m.coord << " -> "
              << (m.hit ? (m.sunk ? "Treffer, versenkt" : "Treffer") : "Daneben") << '\n';
  }
}
