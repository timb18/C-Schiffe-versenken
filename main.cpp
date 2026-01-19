#include <chrono>
#include <random>

#include "game.h"

int main() {
  std::mt19937 rng(static_cast<unsigned int>(
      std::chrono::high_resolution_clock::now().time_since_epoch().count()));
  return RunGame(rng);
}
