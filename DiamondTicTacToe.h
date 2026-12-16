#pragma once

#include "BoardGame_Framework.h"
#include <algorithm>
#include <cmath>
#include <iostream>
#include <limits>
#include <string>
#include <utility>
#include <vector>

using namespace std;
using namespace bgf;

enum class LineDirection {
    HORIZONTAL,
    VERTICAL,
    MAIN_DIAG,
    ANTI_DIAG
};

struct CompletedLine {
    int length;
    LineDirection dir;
    vector<pair<int, int>> cells;
};

class DiamondBoard : public Board<char> {
private:
    static constexpr char BLANK = '.';
    static constexpr char OUTSIDE = ' ';

    void init_diamond();
    static bool shares_at_most_one_cell(const CompletedLine& a, const CompletedLine& b);

public:
    DiamondBoard();

    static bool is_diamond_cell(int r, int c);
    static char get_blank_symbol() { return BLANK; }
    static char get_outside_symbol() { return OUTSIDE; }

    vector<CompletedLine> find_lines_of_length(char sym, int target_len) const;

    bool update_board(const Move<char>& move) override;
    bool undo_move(const Move<char>& move) override;
    bool is_win(const Player<char>& player) const override;
    bool is_draw(const Player<char>& player) const override;

    unique_ptr<Board<char>> clone() const override;
    vector<Move<char>> get_valid_moves(char symbol) const override;
    vector<vector<char>> get_display_matrix() const override;
};

class DiamondAIPlayer : public Player<char> {
private:
    char opponent_symbol;

    int evaluate_player_potential(const DiamondBoard& b, char sym) const;
    int evaluate_board(const DiamondBoard& b) const;
    vector<Move<char>> order_moves(DiamondBoard& b, char sym) const;
    int minimax(DiamondBoard& b, int depth, int max_depth, bool is_max, int alpha, int beta);

public:
    DiamondAIPlayer(string name, char symbol, char opp_symbol);
    optional<Move<char>> choose_move() override;
};

class DiamondUI : public ConsoleUI<char> {
public:
    DiamondUI();

    void display_welcome() const;
    void display_board_matrix(const vector<vector<char>>& matrix) const override;
    optional<Move<char>> get_human_move(const Player<char>& player) override;
    array<shared_ptr<Player<char>>, 2> setup_players() override;
};
