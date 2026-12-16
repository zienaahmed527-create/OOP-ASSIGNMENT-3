#pragma once

#include <iostream>
#include <array>
#include <vector>
#include <memory>
#include <string>
#include <optional>
#include "BoardGame_Framework.h"
using namespace std;
using namespace bgf;

class XO_Board : public Board<char> {
    private:
     static constexpr char BLANK = ' ';
public:
   XO_Board(); 
    // Mandatory Functions 
    bool update_board(const Move<char>& move) override;
    bool is_win(const Player<char>& player) const override;
    bool is_draw(const Player<char>& player) const override;
    bool is_lose(const Player<char>& player) const override;
    unique_ptr<Board<char>> clone() const override; // for Smart AI
    int countlines(char symbol) const; 

    // Empty cells > random moves for random player
    vector<Move<char>> get_valid_moves(char symbol) const override;
};

class XO_Player :public Player<char>{
 public:
 XO_Player(string name, char symbol, PlayerType type); // Parameterized constructor
 optional<Move<char>> choose_move() override; // for Smart AI
};

class XO_UI : public ConsoleUI<char> {  
public:
XO_UI();
array<shared_ptr<Player<char>>, 2> setup_players() override;
optional<Move<char>> get_human_move(const Player<char>& player) override;
};

void run_5x5tictactoe();