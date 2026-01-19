#include "board.h"

#include <algorithm>
#include <iomanip>
#include <iostream>
#include <map>
#include <random>

#include "types.h"

namespace {
constexpr int kCellWidth = 3;  // spacing per cell for aligned headers (room for "10")
}

Board::Board(std::mt19937 &rng, bool reveal_ships, const std::vector<int> &fleet, int board_size,
             bool auto_place)
    : rng_(&rng), reveal_ships_(reveal_ships), board_size_(board_size) {
  ship_id_.assign(board_size_, std::vector<int>(board_size_, kEmpty));
  fired_.assign(board_size_, std::vector<bool>(board_size_, false));
  InitFleet(fleet);
  if (auto_place) PlaceFleetRandom();
}

ShotResult Board::FireAt(int row, int col) {
  if (!InBounds(row, col)) return {};
  if (fired_[row][col]) return {.repeat = true};

  fired_[row][col] = true;
  if (ship_id_[row][col] == kEmpty) {
    return {.repeat = false, .hit = false, .sunk = false};
  }

  const int id = ship_id_[row][col];
  ship_hits_[id]++;
  const bool sunk = ship_hits_[id] == ship_sizes_[id];
  return {.repeat = false, .hit = true, .sunk = sunk};
}

bool Board::IsFired(int row, int col) const {
  return InBounds(row, col) ? fired_[row][col] : false;
}

char Board::OwnCellChar(int row, int col) const {
  if (!InBounds(row, col)) return '?';
  char ch = '.';
  if (ship_id_[row][col] != kEmpty) ch = reveal_ships_ ? 'S' : '.';
  if (fired_[row][col]) ch = ship_id_[row][col] == kEmpty ? 'o' : 'X';
  return ch;
}

char Board::OpponentViewChar(int row, int col) const {
  if (!InBounds(row, col)) return '?';
  char ch = '.';
  if (fired_[row][col]) ch = ship_id_[row][col] == kEmpty ? 'o' : 'X';
  return ch;
}

bool Board::AllSunk() const {
  for (size_t i = 0; i < ship_hits_.size(); ++i) {
    if (ship_hits_[i] < ship_sizes_[i]) return false;
  }
  return true;
}

std::vector<std::pair<int, int>> Board::RemainingShipsBySize() const {
  std::map<int, int, std::greater<int>> counts;  // size -> alive count, sorted desc
  for (size_t i = 0; i < ship_sizes_.size(); ++i) {
    if (ship_hits_[i] < ship_sizes_[i]) {
      counts[ship_sizes_[i]]++;
    }
  }
  std::vector<std::pair<int, int>> result;
  result.reserve(counts.size());
  for (auto &kv : counts) result.emplace_back(kv.first, kv.second);
  return result;
}

bool Board::PlaceShipManual(int row, int col, int id, bool horizontal) {
  if (id < 0 || id >= static_cast<int>(ship_sizes_.size())) return false;
  if (placed_[id]) return false;
  int len = ship_sizes_[id];
  if (!CanPlace(row, col, len, horizontal)) return false;
  for (int i = 0; i < len; ++i) {
    if (horizontal) {
      ship_id_[row][col + i] = id;
    } else {
      ship_id_[row + i][col] = id;
    }
  }
  placed_[id] = true;
  return true;
}

bool Board::AllShipsPlaced() const {
  return std::all_of(placed_.begin(), placed_.end(), [](bool p) { return p; });
}

void Board::PrintForOpponent() const {
  PrintHeader();
  for (int r = 0; r < board_size_; ++r) {
    std::cout << static_cast<char>('A' + r) << ' ';
    for (int c = 0; c < board_size_; ++c) {
      char ch = '.';
      if (fired_[r][c]) {
        ch = ship_id_[r][c] == kEmpty ? 'o' : 'X';
      }
      std::cout << std::setw(kCellWidth) << ch;
    }
    std::cout << '\n';
  }
}

void Board::PrintOwnBoard() const {
  PrintHeader();
  for (int r = 0; r < board_size_; ++r) {
    std::cout << static_cast<char>('A' + r) << ' ';
    for (int c = 0; c < board_size_; ++c) {
      std::cout << std::setw(kCellWidth) << OwnCellChar(r, c);
    }
    std::cout << '\n';
  }
}

std::pair<int, int> Board::RandomUntouchedCell(std::mt19937 &rng) const {
  const int total = board_size_ * board_size_;
  std::uniform_int_distribution<int> dist(0, total - 1);
  for (int attempts = 0; attempts < total * 2; ++attempts) {
    int idx = dist(rng);
    int r = idx / board_size_;
    int c = idx % board_size_;
    if (!fired_[r][c]) return {r, c};
  }

  // Fallback (unlikely): scan for an unfired cell.
  for (int r = 0; r < board_size_; ++r) {
    for (int c = 0; c < board_size_; ++c) {
      if (!fired_[r][c]) return {r, c};
    }
  }
  return {0, 0};
}

bool Board::FindUnhitShipCell(int &row, int &col) const {
  for (int r = 0; r < board_size_; ++r) {
    for (int c = 0; c < board_size_; ++c) {
      if (ship_id_[r][c] != kEmpty && !fired_[r][c]) {
        row = r;
        col = c;
        return true;
      }
    }
  }
  return false;
}

bool Board::InBounds(int r, int c) const { return r >= 0 && r < board_size_ && c >= 0 && c < board_size_; }

bool Board::WasHit(int row, int col) const {
  if (!InBounds(row, col)) return false;
  return fired_[row][col] && ship_id_[row][col] != kEmpty;
}

bool Board::WasSunkAt(int row, int col) const {
  if (!WasHit(row, col)) return false;
  int id = ship_id_[row][col];
  return ship_hits_[id] == ship_sizes_[id];
}

bool Board::CanPlace(int r, int c, int len, bool horizontal) const {
  if (horizontal) {
    if (c + len > board_size_) return false;
    for (int i = 0; i < len; ++i) {
      if (ship_id_[r][c + i] != kEmpty) return false;
    }
  } else {
    if (r + len > board_size_) return false;
    for (int i = 0; i < len; ++i) {
      if (ship_id_[r + i][c] != kEmpty) return false;
    }
  }
  return true;
}

void Board::InitFleet(const std::vector<int> &fleet) {
  ship_sizes_ = fleet;
  ship_hits_.assign(ship_sizes_.size(), 0);
  placed_.assign(ship_sizes_.size(), false);
}

void Board::PlaceShipRandom(int len, int id) {
  std::uniform_int_distribution<int> bool_dist(0, 1);
  std::uniform_int_distribution<int> row_dist(0, board_size_ - 1);
  std::uniform_int_distribution<int> col_dist(0, board_size_ - 1);

  while (true) {
    bool horizontal = bool_dist(*rng_) == 1;
    int r = row_dist(*rng_);
    int c = col_dist(*rng_);
    if (!CanPlace(r, c, len, horizontal)) continue;
    for (int i = 0; i < len; ++i) {
      if (horizontal) {
        ship_id_[r][c + i] = id;
      } else {
        ship_id_[r + i][c] = id;
      }
    }
    placed_[id] = true;
    break;
  }
}

void Board::PlaceFleetRandom() {
  for (int i = 0; i < static_cast<int>(ship_sizes_.size()); ++i) {
    PlaceShipRandom(ship_sizes_[i], i);
  }
}

Board Board::FromState(std::mt19937 &rng, bool reveal_ships, int board_size,
                       const std::vector<int> &fleet,
                       const std::vector<std::vector<int>> &ship_ids,
                       const std::vector<std::vector<bool>> &fired) {
  Board b(rng, reveal_ships, fleet, board_size, false);
  b.ship_id_ = ship_ids;
  b.fired_ = fired;

  b.ship_hits_.assign(b.ship_sizes_.size(), 0);
  b.placed_.assign(b.ship_sizes_.size(), false);
  for (int r = 0; r < board_size; ++r) {
    for (int c = 0; c < board_size; ++c) {
      int id = b.ship_id_[r][c];
      if (id != kEmpty) {
        if (id >= 0 && id < static_cast<int>(b.placed_.size())) b.placed_[id] = true;
        if (b.fired_[r][c] && id >= 0 && id < static_cast<int>(b.ship_hits_.size())) {
          b.ship_hits_[id]++;
        }
      }
    }
  }
  return b;
}

void Board::PrintHeader() const {
  std::cout << "  ";
  for (int c = 1; c <= board_size_; ++c) {
    std::cout << std::setw(kCellWidth) << c;
  }
  std::cout << '\n';
}
