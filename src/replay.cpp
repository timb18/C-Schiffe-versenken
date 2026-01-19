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
  out << "HOTSEAT " << (meta.hot_seat ? 1 : 0) << '\n';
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
    } else if (tag == "HOTSEAT") {
      int v; in >> v; meta.hot_seat = (v != 0);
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

static void WriteBoardState(std::ofstream &out, const Board &b, int id) {
  out << "BOARDSTATE " << id << ' ' << (b.RevealShips() ? 1 : 0) << '\n';
  out << "SHIPS" << '\n';
  for (const auto &row : b.ShipIds()) {
    for (size_t i = 0; i < row.size(); ++i) {
      if (i) out << ' ';
      out << row[i];
    }
    out << '\n';
  }
  out << "FIRED" << '\n';
  for (const auto &row : b.FiredGrid()) {
    for (size_t i = 0; i < row.size(); ++i) {
      if (i) out << ' ';
      out << (row[i] ? 1 : 0);
    }
    out << '\n';
  }
}

bool SaveGameState(const std::string &path, const GameMeta &meta, const Board &player_board,
                   const Board &opponent_board, bool player1_turn, int round, int player_shots,
                   int player_hits, int ai_shots, int ai_hits,
                   const std::vector<MoveLog> &log) {
  std::ofstream out(path);
  if (!out) return false;
  out << "SAVE 1" << '\n';
  out << "BOARD " << meta.board_size << '\n';
  out << "MODE " << ModeName(meta.mode) << '\n';
  out << "EXTRATURN " << (meta.extra_turn_on_hit ? 1 : 0) << '\n';
  out << "DIFF " << static_cast<int>(meta.difficulty) << '\n';
  out << "HOTSEAT " << (meta.hot_seat ? 1 : 0) << '\n';
  out << "TURN " << (player1_turn ? 1 : 0) << '\n';
  out << "ROUND " << round << '\n';
  out << "STATS " << player_shots << ' ' << player_hits << ' ' << ai_shots << ' ' << ai_hits
      << '\n';
  out << "FLEET";
  for (int s : meta.fleet) out << ' ' << s;
  out << '\n';

  WriteBoardState(out, player_board, 1);
  WriteBoardState(out, opponent_board, 2);

  for (const auto &m : log) {
    out << "MOVE " << m.who << ' ' << m.coord << ' ' << (m.hit ? 1 : 0) << ' '
        << (m.sunk ? 1 : 0) << '\n';
  }
  return true;
}

static bool ReadBoardState(std::ifstream &in, int board_size, std::mt19937 &rng,
                           const std::vector<int> &fleet, Board &out_board) {
  int board_id = 0;
  int reveal = 0;
  if (!(in >> board_id >> reveal)) return false;

  std::string tag;
  if (!(in >> tag)) return false;
  if (tag != "SHIPS") return false;
  std::vector<std::vector<int>> ship_ids(board_size, std::vector<int>(board_size, -1));
  for (int r = 0; r < board_size; ++r) {
    for (int c = 0; c < board_size; ++c) {
      if (!(in >> ship_ids[r][c])) return false;
    }
  }
  if (!(in >> tag)) return false;
  if (tag != "FIRED") return false;
  std::vector<std::vector<bool>> fired(board_size, std::vector<bool>(board_size, false));
  for (int r = 0; r < board_size; ++r) {
    for (int c = 0; c < board_size; ++c) {
      int v = 0;
      if (!(in >> v)) return false;
      fired[r][c] = (v != 0);
    }
  }

  out_board = Board::FromState(rng, reveal != 0, board_size, fleet, ship_ids, fired);
  return true;
}

bool LoadGameState(const std::string &path, GameMeta &meta, Board &player_board,
                   Board &opponent_board, bool &player1_turn, int &round, int &player_shots,
                   int &player_hits, int &ai_shots, int &ai_hits, std::vector<MoveLog> &log,
                   std::mt19937 &rng) {
  std::ifstream in(path);
  if (!in) return false;
  std::string tag;
  if (!(in >> tag)) return false;
  if (tag != "SAVE") return false;
  int version = 0;
  in >> version;
  if (version != 1) return false;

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
    } else if (tag == "HOTSEAT") {
      int v; in >> v; meta.hot_seat = (v != 0);
    } else if (tag == "TURN") {
      int v; in >> v; player1_turn = (v != 0);
    } else if (tag == "ROUND") {
      in >> round;
    } else if (tag == "STATS") {
      in >> player_shots >> player_hits >> ai_shots >> ai_hits;
    } else if (tag == "FLEET") {
      meta.fleet.clear();
      std::string line;
      std::getline(in, line);
      std::istringstream iss(line);
      int s;
      while (iss >> s) meta.fleet.push_back(s);
    } else if (tag == "BOARDSTATE") {
      if (!ReadBoardState(in, meta.board_size, rng, meta.fleet, player_board)) return false;
      std::string next_tag;
      if (!(in >> next_tag) || next_tag != "BOARDSTATE") return false;
      if (!ReadBoardState(in, meta.board_size, rng, meta.fleet, opponent_board)) return false;
    } else if (tag == "MOVE") {
      MoveLog m;
      int h = 0, s = 0;
      in >> m.who >> m.coord >> h >> s;
      m.hit = h != 0;
      m.sunk = s != 0;
      log.push_back(m);
    } else {
      std::string rest; std::getline(in, rest);
    }
  }

  if (meta.fleet.empty()) return false;
  if (meta.board_size <= 0) return false;
  if (player_board.Size() == 0 || opponent_board.Size() == 0) return false;
  return true;
}
