#pragma once

#include <iostream>
#include "BoardGame_Framework.h"
using namespace std;
using namespace bgf;

class XO_Board : public Board<char> {
public:
    // Mandatory Functions 
    bool update_board(const Move<char>& move) override;
    bool is_win(const Player<char>& player) const override;
    bool is_draw(const Player<char>& player) const override;
    bool is_lose(const Player<char>& player) const override;
    bool game_is_over(const Player<char>& player) const override;

    // Empty cells > random moves for random player
    vector<Move<char>> get_valid_moves(char symbol) const override;
    
};

class XO_Player :public Player<char>{
 public:
 XO_Player(string name, char symbol, PlayerType type); // Parameterized constructor
optional<Move<char>> choose_move() override; // chosen move for random player
};

class XO_UI : public ConsoleUI<char> {
array<shared_ptr<Player<char>>, 2> setup_players() override;
optional<Move<char>> get_human_move(const Player<char>& player) override;
};