#pragma once

#include <string>
#include <vector>

#include "types.h"

bool SaveReplay(const std::string &path, const GameMeta &meta, const std::vector<MoveLog> &log);
bool LoadReplay(const std::string &path, GameMeta &meta, std::vector<MoveLog> &log);
void PlayReplay(const std::string &path);
