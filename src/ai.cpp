#include "ai.h"

#include <random>
#include <vector>

AiShooter::AiShooter(Difficulty difficulty) : difficulty_(difficulty) {}

std::pair<int, int> AiShooter::NextShot(const Board &target, std::mt19937 &rng) {
  if (difficulty_ == Difficulty::Perfect) {
    if (!targets_.empty()) {
      auto [r, c] = targets_.back();
      targets_.pop_back();
      if (!target.IsFired(r, c)) return {r, c};
    }

    const int size = target.Size();
    if (parity_cells_.empty()) {
      parity_cells_.reserve((size * size + 1) / 2);
      for (int r = 0; r < size; ++r) {
        for (int c = 0; c < size; ++c) {
          if ((r + c) % 2 != 0) continue;
          parity_cells_.emplace_back(r, c);
        }
      }
    }

    auto prune_fired = [&]() {
      while (!parity_cells_.empty()) {
        auto [r, c] = parity_cells_.back();
        if (!target.IsFired(r, c)) break;
        parity_cells_.pop_back();
      }
    };

    prune_fired();
    while (!parity_cells_.empty()) {
      std::uniform_int_distribution<int> dist(0, static_cast<int>(parity_cells_.size()) - 1);
      int idx = dist(rng);
      auto [r, c] = parity_cells_[idx];
      if (target.IsFired(r, c)) {
        parity_cells_[idx] = parity_cells_.back();
        parity_cells_.pop_back();
        prune_fired();
        continue;
      }
      parity_cells_[idx] = parity_cells_.back();
      parity_cells_.pop_back();
      return {r, c};
    }

    return target.RandomUntouchedCell(rng);
  }
  if (difficulty_ == Difficulty::Smart) {
    while (!targets_.empty()) {
      auto [r, c] = targets_.back();
      targets_.pop_back();
      if (!target.IsFired(r, c)) return {r, c};
    }
  }
  return target.RandomUntouchedCell(rng);
}

void AiShooter::NotifyResult(int row, int col, const ShotResult &result, const Board &target) {
  if (difficulty_ != Difficulty::Smart && difficulty_ != Difficulty::Perfect) return;
  if (!result.hit) return;
  static const int dr[4] = {-1, 1, 0, 0};
  static const int dc[4] = {0, 0, -1, 1};
  for (int i = 0; i < 4; ++i) {
    int nr = row + dr[i];
    int nc = col + dc[i];
    if (nr < 0 || nr >= target.Size() || nc < 0 || nc >= target.Size()) continue;
    if (target.IsFired(nr, nc)) continue;
    targets_.emplace_back(nr, nc);
  }
}
