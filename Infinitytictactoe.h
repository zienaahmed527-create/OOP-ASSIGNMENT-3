#pragma once
#include "BoardGame_Framework.h"
#include <iostream>
#include <string>
#include <array>
#include <vector>
#include <memory>
#include <optional>
#include <queue>
using namespace std;
using namespace bgf;

class InfinityBoard : public Board<char>{
    protected:
      static constexpr char BLANK = ' ';
      queue<pair<int,int>> xMoves,oMoves; // queue to store the moves
    public:
    InfinityBoard() : Board<char>(3, 3, BLANK){} // 3x3 fixed with blank spots
    // Mandatory Functions
    bool update_board(const Move<char>& move)  override; 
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

class InfinityUI : public ConsoleUI<char>{
    public:
    InfinityUI();
    array<shared_ptr<Player<char>>, 2> setup_players() override;
    optional<Move<char>> get_human_move(const Player<char>& player) override;
};


