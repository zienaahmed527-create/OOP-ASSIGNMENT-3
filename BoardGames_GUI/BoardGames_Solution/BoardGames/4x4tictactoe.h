#pragma once
#include "BoardGame_Framework.h"
#include <memory>
#include <vector>
#include <array>
#include <optional>
#include <string>

class TicTacToe4x4Board : public bgf::Board<char> {
private:
	static constexpr int Pieces_Per_Player = 4;
	int count_pieces(char sympbol) const;
	bool has_three_in_a_row(char symbol) const;
	bool is_adjacent(int x1, int y1, int x2, int y2) const;

public:
	TicTacToe4x4Board();
	bool update_board(const bgf::Move<char>& move) override;
	bool is_win(const bgf::Player<char>& player) const override;
	bool is_draw(const bgf::Player<char>& player) const override;
	bool undo_move(const bgf::Move<char>& move) override;
	std::unique_ptr <bgf::Board<char>> clone() const override;
	std::vector<bgf::Move<char>> get_valid_moves(char symbol) const override;
	bool is_placement_phase(char symbol) const;
	int get_piece_count(char symbol) const;
};

class TicTacToe4x4ConsoleUI : public bgf::ConsoleUI<char> {
public:
	TicTacToe4x4ConsoleUI();
	std::array <std::shared_ptr <bgf::Player<char>>, 2> setup_players() override;
	std::optional<bgf::Move<char>> get_human_move(const bgf::Player<char>& player) override;
};

// Smart (minimax) player - lets the GUI create it without seeing the class
std::shared_ptr<bgf::Player<char>> make_4x4_smart_ai(const std::string& name, char symbol);
