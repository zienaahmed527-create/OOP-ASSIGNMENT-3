#pragma once
#include <iostream>
#include "BoardGame_Framework.h"
#include <string>
#include <fstream> 
using namespace std;
using namespace bgf;

class WordBoard : public Board<char> {
    protected:
    static constexpr char BLANK =' ';
    static vector<string> wordFileLoad;
    public:
    WordBoard();
    // Mandatory
   bool update_board(const Move<char>& move) override;
   bool is_win(const Player<char>& player) const override;
   bool is_draw(const Player<char>& player) const override;
   unique_ptr<Board<char>> clone() const override;
   bool load_validnames(const string& checkword) const ;
    
   // for random computer
   vector<Move<char>> get_valid_moves(char symbol) const override;
};

class WordPlayer : public Player<char>{
    public:
    WordPlayer(string name,char symbol, PlayerType type);  
    optional<Move<char>> choose_move() override; // for random / AI
};

class WordUI : public ConsoleUI<char> {
protected:
public:
optional<Move<char>> get_human_move(const Player<char>& player) override;
array<shared_ptr<Player<char>>, 2> setup_players(); // function overload

};

void run_wordtictactoe();
