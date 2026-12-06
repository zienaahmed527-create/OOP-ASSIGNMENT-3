#pragma once
#include "BoardGame_Framework.h"
#include <iostream>
#include <string>
using namespace std;
using namespace bgf;

template <typename T>
class InfinityBoard : public Board<char>{
    protected:
      static constexpr char BLANK = ' ';
    public:
    // Mandatory Functions
    bool update_board(const Move<T>& move) const override; 
    bool is_win(const Player<char>& player) const override;
    bool is_draw(const Player<char>& player) const override;

    // Empty cells >> Valid Moves
    vector<Move<char>> get_valid_moves(char symbol) const override;

};

class InfinityPlayers : public Player<char>{
    
    public:
    // Main constructor for main player info
    InfinityPlayers(string name, char symbol, PlayerType type)
        : Player(name, symbol, type) {
    }  

};
template <typename T>
class InfinityUI : public ConsoleUI<T>{
    public:
    InfinityUI();
    array<shared_ptr<Player<char>>, 2> setup_players() override;
    optional<Move<char>> get_human_move(const Player<char>& player) override;
};


