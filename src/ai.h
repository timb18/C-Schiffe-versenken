#pragma once

#include <random>
#include <utility>
#include <vector>

#include "board.h"
#include "types.h"

class AiShooter {
 public:
  explicit AiShooter(Difficulty difficulty);
  std::pair<int, int> NextShot(const Board &target, std::mt19937 &rng);
  void NotifyResult(int row, int col, const ShotResult &result, const Board &target);

 private:
  Difficulty difficulty_;
  std::vector<std::pair<int, int>> targets_;
    std::vector<std::pair<int, int>> parity_cells_;
};
