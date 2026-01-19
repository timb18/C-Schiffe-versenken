#include "types.h"

#include <sstream>

std::string ModeName(Mode mode) {
  switch (mode) {
    case Mode::Classic:
      return "Classic";
    case Mode::Blitz:
      return "Blitz";
    case Mode::Armada:
      return "Armada";
    case Mode::Custom:
      return "Custom";
  }
  return "Classic";
}

const char *ShipName(int size) {
  switch (size) {
    case 5:
      return "Schlachtschiff";
    case 4:
      return "Kreuzer";
    case 3:
      return "Zerstoerer";
    case 2:
      return "U-Boot";
    case 1:
      return "Drohne";
    default:
      return "Schiff";
  }
}

std::string CoordToString(int row, int col) {
  std::ostringstream oss;
  oss << static_cast<char>('A' + row) << (col + 1);
  return oss.str();
}
