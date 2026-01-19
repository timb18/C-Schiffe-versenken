#pragma once

#include <string>
#include <vector>

#include "types.h"
#include "board.h"

bool SaveReplay(const std::string &path, const GameMeta &meta, const std::vector<MoveLog> &log);
bool LoadReplay(const std::string &path, GameMeta &meta, std::vector<MoveLog> &log);
void PlayReplay(const std::string &path);

bool SaveGameState(const std::string &path, const GameMeta &meta, const Board &player_board,
				   const Board &opponent_board, bool player1_turn, int round, int player_shots,
				   int player_hits, int ai_shots, int ai_hits,
				   const std::vector<MoveLog> &log);

bool LoadGameState(const std::string &path, GameMeta &meta, Board &player_board,
				   Board &opponent_board, bool &player1_turn, int &round, int &player_shots,
				   int &player_hits, int &ai_shots, int &ai_hits, std::vector<MoveLog> &log,
				   std::mt19937 &rng);
