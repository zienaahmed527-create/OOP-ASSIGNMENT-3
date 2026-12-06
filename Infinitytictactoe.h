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
      queue<pair<int,int>> Xmoves,Omoves; // queue to store the moves
    public:
    InfinityBoard();
    // Mandatory Functions
    bool update_board(const Move<char>& move)  override; 
    bool is_win(const Player<char>& player) const override;
    bool is_draw(const Player<char>& player) const override;

     
    // Empty cells >> Valid Moves
    vector<Move<char>> get_valid_moves(char symbol) const override;

    // for Smart AI
    unique_ptr<Board<char>> clone() const override; // snapshot of current board


};

class InfinityPlayers : public Player<char>{  // SMART AI AND HUMAN
    
    public:
    // Main constructor for main player info
    InfinityPlayers(string name, char symbol, PlayerType type)
        : Player(name, symbol, type) {
    }  
    // for smart AI
    optional<Move<char>> choose_move() override;

    private: // smart AI functions
    char opp_symbol() const; 
    int minimax(Board<char>& sim_board, int depth, bool is_maximizing) const;
};

class InfinityUI : public ConsoleUI<char>{
    public:
    InfinityUI();
    array<shared_ptr<Player<char>>, 2> setup_players() override;
    optional<Move<char>> get_human_move(const Player<char>& player) override;
};


