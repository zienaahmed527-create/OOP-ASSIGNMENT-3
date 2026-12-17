#pragma once

#include "BoardGame_Framework.h"
#include <algorithm>
#include <iostream>
#include <limits>
#include <string>
#include <vector>

using namespace std;
using namespace bgf;

class MisereBoard : public Board<char> {
private:
    static constexpr char BLANK = '.';
    bool has_three_in_a_row(char sym) const;

public:
    MisereBoard();

    static char get_blank_symbol() { return BLANK; }

    bool update_board(const Move<char>& move) override;
    bool undo_move(const Move<char>& move) override;
    bool is_win(const Player<char>& player) const override;
    bool is_lose(const Player<char>& player) const override;
    bool is_draw(const Player<char>& player) const override;

    unique_ptr<Board<char>> clone() const override;
    vector<Move<char>> get_valid_moves(char symbol) const override;
};

class MisereAIPlayer : public Player<char> {
private:
    char opponent_symbol;

    int evaluate_heuristic(const MisereBoard& b) const;
    int minimax(MisereBoard& b, int depth, bool is_maximizing, int alpha, int beta);
    vector<Move<char>> order_moves(MisereBoard& b, char sym) const;

public:
    MisereAIPlayer(string name, char symbol, char opp_symbol);
    optional<Move<char>> choose_move() override;
};

class MisereUI : public ConsoleUI<char> {
public:
    MisereUI();

    void display_welcome() const;
    void display_board_matrix(const vector<vector<char>>& matrix) const override;
    optional<Move<char>> get_human_move(const Player<char>& player) override;
    array<shared_ptr<Player<char>>, 2> setup_players() override;
};
