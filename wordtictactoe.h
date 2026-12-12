#include <iostream>
#include "BoardGame_Framework.h"
#include <string>
#include <fstream>
using namespace std;
using namespace bgf;

class WordBoard : public Board<char> {
    protected:
    static constexpr char BLANK =' ';
    vector<string> dic;
    public:
    WordBoard();
    // Mandatory
   bool update_board(const Move<char>& move) override;
   bool is_win(const Player<char>& player) const override;
   bool is_draw(const Player<char>& player) const override;
   bool is_lose(const Player<char>& player) const override;
   void load_validnames(const string& filename);
   string check_validname(const string& word);
    
   // for random computer
   vector<Move<char>> get_valid_moves(char symbol) const override;
};

class WordPlayer : public Player<char>{
    public:
    WordPlayer(string name,char symbol, PlayerType type);  
};

class WordUI : public ConsoleUI<char> {
array<shared_ptr<Player<char>>, 2> setup_players() override;
optional<Move<char>> get_human_move(const Player<char>& player) override;
};
