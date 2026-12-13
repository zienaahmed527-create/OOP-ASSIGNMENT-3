#include "4x4tictactoe.h"
#include "BoardGame_Framework.h"
#include <iostream>
#include <cstdlib>
#include <limits>

TicTacToe4x4Board::TicTacToe4x4Board()
	: bgf::Board<char>(4, 4, '.') {
}

int TicTacToe4x4Board::count_pieces(char symbol) const {
	int count = 0;
	for (const auto& row : board) {
		for (char cell : row) {
			if (cell == symbol)
				++count;
		}
	}
	return count;
}
int TicTacToe4x4Board::get_piece_count(char symbol) const {
	return count_pieces(symbol);
}
bool TicTacToe4x4Board::is_placement_phase(char symbol) const {
	return count_pieces(symbol) < Pieces_Per_Player;
}
bool TicTacToe4x4Board::is_adjacent(int x1, int y1, int x2, int y2) const {
	return (std::abs(x1 - x2) + std::abs(y1 - y2)) == 1;
}
bool TicTacToe4x4Board::has_three_in_a_row(char symbol) const {
	for (int r = 0; r < 4; ++r)
		for (int c = 0; c <= 1; ++c)
			if (board[r][c] == symbol && board[r][c + 1] == symbol && board[r][c + 2] == symbol)
				return true;
	for (int c = 0; c < 4; ++c)
		for (int r = 0; r <= 1; ++r)
			if (board[r][c] == symbol && board[r + 1][c] == symbol && board[r + 2][c] == symbol)
				return true;
	for (int r = 0; r <= 1; ++r) {
		for (int c = 0; c <= 1; ++c)
			if (board[r][c] == symbol && board[r + 1][c + 1] == symbol && board[r + 2][c + 2] == symbol)
				return true;
		for (int c = 2; c < 4; ++c)
			if (board[r][c] == symbol && board[r + 1][c - 1] == symbol && board[r + 2][c - 2] == symbol)
				return true;
	}
	return false;
}

bool TicTacToe4x4Board::update_board(const bgf::Move<char>& move) {
	const int to_x = move.get_x();
	const int to_y = move.get_y();
	const char symbol = move.get_symbol();
	if ((symbol != 'X' && symbol != 'O') || !in_bounds(to_x, to_y))
		return false;
	if (board[to_x][to_y] != '.')
		return false;

	if (is_placement_phase(symbol)) {
		if (move.has_origin()) return false;
		board[to_x][to_y] = symbol;
		++n_moves;
		return true;
	}
	if (!move.has_origin()) return false;
	const auto from = move.get_origin();
	const int from_x = from->first;
	const int from_y = from->second;

	if (!in_bounds(from_x, from_y))
		return false;

	if (board[from_x][from_y] != symbol)
		return false;

	if (!is_adjacent(from_x, from_y, to_x, to_y))
		return false;

	board[from_x][from_y] = '.';
	board[to_x][to_y] = symbol;

	++n_moves;

	return true;
}
bool TicTacToe4x4Board::is_win(const bgf::Player<char>& player) const {
	return has_three_in_a_row(player.get_symbol());
}
bool TicTacToe4x4Board::is_draw(const bgf::Player<char>& player) const {
	return get_valid_moves(player.get_symbol()).empty();
}
std::vector<bgf::Move<char>> TicTacToe4x4Board::get_valid_moves(char symbol) const {
	std::vector<bgf::Move<char>> moves;
	if (symbol != 'X' && symbol != 'O') return moves;
	if (is_placement_phase(symbol)) {
		for (int r = 0; r < 4; ++r)
			for (int c = 0; c < 4; ++c)
				if (board[r][c] == '.')
					moves.emplace_back(r, c, symbol);
		return moves;
	}
	for (int r = 0; r < 4; ++r) {
		for (int c = 0; c < 4; ++c) {
			if (board[r][c] != symbol) continue;
			const int dr[] = { -1, 1, 0, 0 };
			const int dc[] = { 0, 0, -1, 1 };
			for (int k = 0; k < 4; ++k) {
				int nr = r + dr[k];
				int nc = c + dc[k];
				if (in_bounds(nr, nc) && board[nr][nc] == '.')
					moves.emplace_back(nr, nc, symbol, r, c);
			}
		}
	}
	return moves;
}
bool TicTacToe4x4Board::undo_move(const bgf::Move<char>& move) {
	const int to_x = move.get_x();
	const int to_y = move.get_y();
	const char symbol = move.get_symbol();
	if (!in_bounds(to_x, to_y) || board[to_x][to_y] != symbol)
		return false;

	if (move.has_origin()) {
		auto from = move.get_origin();
		int from_x = from->first;
		int from_y = from->second;
		if (!in_bounds(from_x, from_y) || board[from_x][from_y] != '.')
			return false;
		board[to_x][to_y] = '.';
		board[from_x][from_y] = symbol;
	}b
	else {
		board[to_x][to_y] = '.';
	}
	if (n_moves > 0) --n_moves;
	return true;
}
std::unique_ptr<bgf::Board<char>> TicTacToe4x4Board::clone() const {
	auto copy = std::make_unique<TicTacToe4x4Board>();
	copy->board = board;
	copy->n_moves = n_moves;
	return copy;
}
TicTacToe4x4ConsoleUI::TicTacToe4x4ConsoleUI() :bgf::ConsoleUI<char>(3) {}

std::array<std::shared_ptr<bgf::Player<char>>, 2>
TicTacToe4x4ConsoleUI::setup_players() {
	std::string first, second;
	std::cout << "Enter player 1 name (X): ";
	std::getline(std::cin >> std::ws, first);
	std::cout << "Enter player 2 name (O): ";
	std::getline(std::cin >> std::ws, second);

	return{
		std::make_shared<bgf::Player<char>>(first, 'X', bgf::PlayerType::HUMAN),
		std::make_shared<bgf::Player<char>>(second, 'O', bgf::PlayerType::HUMAN)
	};
}
std::optional<bgf::Move<char>>
TicTacToe4x4ConsoleUI::get_human_move(const bgf::Player<char>& player) {
	const auto* game_board = dynamic_cast<const TicTacToe4x4Board*>(player.get_board_ptr());
	if (!game_board) return std::nullopt;
	int to_row, to_col;
	if (game_board->is_placement_phase(player.get_symbol())) {
		std::cout << player.get_name() << "(" << player.get_symbol() << "), place piece" <<
			(game_board->get_piece_count(player.get_symbol()) + 1) << "/4. Enter row and column(0-3): ";
		if (!(std::cin >> to_row >> to_col)) {
			std::cin.clear();
			std::cin.ignore(std::numeric_limits<std::streamsize>::max(), '\n');
		}
		return bgf::Move<char>(to_row, to_col, player.get_symbol());
	}
	int from_row, from_col;
	std::cout << player.get_name() << "(" << player.get_symbol() << "), enter from row and column, then to row and column(0-3): ";
	if (!(std::cin >> from_row >> from_col >> to_row >> to_col)) {
		std::cin.clear();
		std::cin.ignore(std::numeric_limits<std::streamsize>::max(), '\n');
		return std::nullopt;
	}
	return bgf::Move<char>(to_row, to_col, player.get_symbol(), from_row, from_col);
}

