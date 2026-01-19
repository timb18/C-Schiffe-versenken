#pragma once

#include <random>
#include <utility>
#include <vector>

#include "types.h"

class Board {
 public:
  Board(std::mt19937 &rng, bool reveal_ships, const std::vector<int> &fleet, int board_size,
        bool auto_place = true);

  ShotResult FireAt(int row, int col);
  bool IsFired(int row, int col) const;
  char OwnCellChar(int row, int col) const;
  char OpponentViewChar(int row, int col) const;
  bool AllSunk() const;
  const std::vector<int> &ShipSizes() const { return ship_sizes_; }
  int Size() const { return board_size_; }
  std::vector<std::pair<int, int>> RemainingShipsBySize() const;
      bool RevealShips() const { return reveal_ships_; }

      // Serialization helpers
      const std::vector<std::vector<int>> &ShipIds() const { return ship_id_; }
      const std::vector<std::vector<bool>> &FiredGrid() const { return fired_; }
      bool WasHit(int row, int col) const;
      bool WasSunkAt(int row, int col) const;
      static Board FromState(std::mt19937 &rng, bool reveal_ships, int board_size,
                                                                         const std::vector<int> &fleet,
                                                                         const std::vector<std::vector<int>> &ship_ids,
                                                                         const std::vector<std::vector<bool>> &fired);

  bool PlaceShipManual(int row, int col, int id, bool horizontal);
  bool AllShipsPlaced() const;
  void PrintForOpponent() const;
  void PrintOwnBoard() const;
  std::pair<int, int> RandomUntouchedCell(std::mt19937 &rng) const;
  bool FindUnhitShipCell(int &row, int &col) const;

 private:
  bool InBounds(int r, int c) const;
  bool CanPlace(int r, int c, int len, bool horizontal) const;
  void InitFleet(const std::vector<int> &fleet);
  void PlaceShipRandom(int len, int id);
  void PlaceFleetRandom();
  void PrintHeader() const;

  static constexpr int kEmpty = -1;
      std::mt19937 *rng_;
  bool reveal_ships_ = false;
  std::vector<std::vector<int>> ship_id_;
  std::vector<std::vector<bool>> fired_;
  std::vector<int> ship_sizes_;
  std::vector<int> ship_hits_;
  std::vector<bool> placed_;
  int board_size_ = 10;
};
