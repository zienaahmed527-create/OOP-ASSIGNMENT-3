#include <iostream>
#include "wordtictactoe.h"
#include <algorithm>
using namespace std;
using namespace bgf;

WordBoard :: WordBoard(): Board<char>(3,3,BLANK){
}

bool WordBoard :: update_board(const Move <char>&move){

    if(!in_bounds(move.get_x(),move.get_y()) || board[move.get_x()][move.get_y()] != BLANK ){
        return false;
    }
    board[move.get_x()][move.get_y()] = move.get_symbol(); // symbol = Alphabet
    n_moves++;
    return true;
}

bool WordBoard :: load_validnames(const string& checkword) const{  // extract words from file
    ifstream file("dic.txt");
    string word;
    string reversedword = checkword;
    reverse(reversedword.begin(),reversedword.end());

    if (!file.is_open()){
    cout << "couldn't load file" << endl;
    return false;
    }

    while(file >> word){
        if(word == checkword){
          return true;
        } else {
            if(word == reversedword){
                return true;
            }
        }
    }

 return false;
}

bool WordBoard :: is_win(const Player<char>& player) const{
           string gatherword;
        if(board[0][0] != BLANK && board[1][1] != BLANK &&   // diagonal from left
            board[2][2] != BLANK){

            gatherword += board[0][0];
            gatherword += board[1][1];
            gatherword += board[2][2];

            if(load_validnames(gatherword)){ // check word in file
                return true;
            } else{
                gatherword.clear();
            }
        }
        if(board[0][2] != BLANK && board[1][1] != BLANK &&   // diagonal from right
            board[2][0] != BLANK){

            gatherword += board[0][2];
            gatherword += board[1][1];
            gatherword += board[2][0];
           

            if(load_validnames(gatherword)){ // check word in file
                return true;
            } else{
                gatherword.clear();
            }

        }
        for(int i = 0 ; i  < rows ; i++){

        if(board[i][0] != BLANK && board[i][1] != BLANK && board[i][2] != BLANK){ // rows

            gatherword += board[i][0];
            gatherword += board[i][1];
            gatherword += board[i][2];

             if(load_validnames(gatherword)){ 
                return true;
            } else{
                gatherword.clear();
            }
        }

    }
         for(int j = 0 ; j < columns ; j++){
         if(board[0][j] != BLANK && board[1][j] != BLANK && board[2][j] != BLANK){ // columns

            gatherword += board[0][j];
            gatherword += board[1][j];
            gatherword += board[2][j];

             if(load_validnames(gatherword)){ 
                return true;
            } else{
                gatherword.clear();
            }
         }
        }

    return false;
}

bool WordBoard :: is_draw(const Player<char>& player) const {
   if(n_moves == 9 && !is_win(player)){
    return true;
   }
   return false;
}

vector<Move<char>> WordBoard :: get_valid_moves(char symbol) const {
    vector<Move<char>> validmoves;
    for(int i = 0 ; i < rows ; i ++){
        for(int j = 0 ; j < columns ; j++){
            if(board[i][j] == BLANK){
                validmoves.push_back(Move<char>(i,j,symbol));
            }
        }
    }
}
WordPlayer :: WordPlayer(string name,char symbol, PlayerType type) : Player(name,symbol,type){}

array<shared_ptr<Player<char>>, 2> WordUI :: setup_players() {
    array<shared_ptr<Player<char>>, 2> players;
    for(int i = 0 ; i < 28 ; i++){  // vector containing all alphabets
        alphabet[i] = 'A' + i;
    }
    string name1 = prompt_player_name("Player 1");
    PlayerType type1 = prompt_player_type("Player 1");
}