#include <iostream>
#include "wordtictactoe.h"
using namespace std;
using namespace bgf;

WordBoard :: WordBoard(): Board<char>(3,3,BLANK){
    load_validnames("dic.txt");
}

bool WordBoard :: update_board(const Move <char>&move){

    if(!in_bounds(move.get_x(),move.get_y()) || board[move.get_x()][move.get_y()] != BLANK ){
        return false;
    }
    board[move.get_x()][move.get_y()] = move.get_symbol(); // symbol = Alphabet
    n_moves++;
    return true;
}

void WordBoard :: load_validnames(const string& filename){  // extract words from file
    ifstream file(filename);
     if (!file.is_open()) {
            cout << "Cannot open file: " << filename << endl;
        }
    string word;
    while(file >> word){
        for(int i = 0 ; i < word.size() ; i++){
            word[i] = toupper(word[i]);  // let them all be uppercase 
        }
        if(word.size() == 3){
          dic.push_back(word);
        }
    }
    file.close();
}

bool WordBoard :: is_win(const Player<char>& player) const{
    string validnames;

}