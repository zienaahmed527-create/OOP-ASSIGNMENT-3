#include "BoardGame_Framework.h"
#include "4x4tictactoe.h"
#include <memory>

int main() {
	auto board = std::make_shared<TicTacToe4x4Board>();
	auto ui = std::make_shared<TicTacToe4x4ConsoleUI>();
	auto players = ui->setup_players();
	bgf::GameEngine<char> game(board, players, ui);

	ui->display_message("\n=== 4x4 Tic Tac Toe ===";
	ui->display_message("Each player places 4 pieces, then moves one piece per turn");
	ui->display_message("Movement: one empty adjacent cell (up/down/left/right only)");
	ui->display_message("Make 3 in a row horizontally, vertically, or diagonally to win");
	ui->display_message("Coordinates are 0 to 3\n");
	game.run();
	return 0;
}