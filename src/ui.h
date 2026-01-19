#pragma once

#include <string>
#include <vector>

#include "board.h"
#include "types.h"

extern const char *kColReset;
extern const char *kColGreen;
extern const char *kColRed;
extern const char *kColYellow;

std::string Colorize(const std::string &text, const char *color);

bool AskYesNo(const std::string &prompt);
void PrintStats(int player_shots, int player_hits, int ai_shots, int ai_hits,
				const std::string &label_you = "Deine Schuesse",
				const std::string &label_opp = "Gegner Schuesse");
bool AskExtraTurnRule();
Difficulty AskDifficulty();
Mode AskMode(bool &dev_autoplay);
int AskBoardSize();
std::vector<int> FleetForMode(Mode mode);
std::vector<int> AskCustomFleet(int board_size);
bool ParseMove(const std::string &input, int &row, int &col, int board_size);
void PlaceFleetManual(Board &board);
void PrintHelp(const Board &player_board, bool extra_turn_on_hit);
void PrintMoveLog(const std::vector<MoveLog> &log);
void PrintBoardsSideBySide(const Board &own, const Board &opponent);
