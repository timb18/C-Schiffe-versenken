#pragma once

#include <string>
#include <vector>

enum class Difficulty { Easy = 1, Smart = 2, Perfect = 3 };

enum class Mode { Classic = 1, Blitz = 2, Armada = 3, Custom = 4 };

struct ShotResult {
  bool repeat = false;
  bool hit = false;
  bool sunk = false;
};

struct MoveLog {
  std::string who;
  std::string coord;
  bool hit = false;
  bool sunk = false;
};

struct GameMeta {
  Mode mode = Mode::Classic;
  int board_size = 10;
  bool extra_turn_on_hit = true;
  Difficulty difficulty = Difficulty::Easy;
  bool hot_seat = false;
  std::vector<int> fleet;
};

std::string ModeName(Mode mode);
const char *ShipName(int size);
std::string CoordToString(int row, int col);
