#pragma once

#include "BoardGame_Framework.h" 
#include <array>
#include <memory>
#include <optional>
#include <random>
#include <string>
#include <vector>

using namespace std;
using namespace bgf;

class ObstaclesBoard : public Board<char> {
private:
    int moves_in_round = 0;
    mt19937 rng;
    void add_random_obstacles();
    bool has_four(char symbol) const;

public:
    ObstaclesBoard();
    bool update_board(const Move<char>& move) override;
    bool is_win(const Player<char>& player) const override;
    bool is_draw(const Player<char>& player) const override;
    bool undo_move(const Move<char>& move) override;
    unique_ptr<Board<char>> clone() const override;
    vector<Move<char>> get_valid_moves(char symbol) const override;
};

class ObstaclesSmartAI : public Player<char> {
public:
    ObstaclesSmartAI(string name, char symbol);
    optional<Move<char>> choose_move() override;

private:
    int score_window(char a, char b, char c, char d) const;
    int evaluate(const ObstaclesBoard& state) const;
};

class ObstaclesUI : public ConsoleUI<char> {
public:
    ObstaclesUI();
    array<shared_ptr<Player<char>>, 2> setup_players() override;
    optional<Move<char>> get_human_move(const Player<char>& player) override;
};