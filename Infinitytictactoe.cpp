#include "Infinitytictactoe.h"
#include <iostream>
using namespace std;
using namespace bgf;

InfinityBoard :: InfinityBoard() : Board<char>(3,3,BLANK) {}

bool InfinityBoard :: update_board(const Move<char>& move) {
 int x = move.get_x();
 int y = move.get_y();
 char symb = move.get_symbol();
 if(!in_bounds(x,y) || board[x][y] != BLANK){  // validation for moves
    return false;
 }

board[x][y] = symb; //update the board

if(symb =='X'){
    Xmoves.push(make_pair(x,y));
       if(Xmoves.size() > 3){
          pair<int,int> oldX = Xmoves.front();
          board[oldX.first][oldX.second] = BLANK; // remove old pair
          Xmoves.pop();
        }
} else{
    Omoves.push(make_pair(x,y));
       if(Omoves.size() > 3){
         pair<int,int> oldO = Omoves.front();
         board[oldO.first][oldO.second] = BLANK; // remove old pair
         Omoves.pop();
        }
}

++n_moves; 
 return true;
}

bool InfinityBoard :: is_win(const Player<char>& player) const{
  char symb = player.get_symbol();
  for(int i = 0 ; i < 3 ; i++){
    if((board[i][0] == symb && board [i] [1] == symb && board[i][2] == symb) || 
    (board[0][i] == symb && board [1] [i] == symb && board[2][i] == symb)) {
        return true;
    }
  }
  if((board[0][0] == symb && board[1][1] == symb && board[2][2] == symb) || 
  (board[0][2] == symb && board[1][1] == symb && board[2][0] == symb)){
    return true;
  }
  return false;
}
bool InfinityBoard :: is_draw(const Player<char>& player) const{
  return false; //infinity tic tac toe cannot be drawn .. Never 9 cells are filled at the same time
}

vector<Move<char>> InfinityBoard :: get_valid_moves(char symbol) const{
    vector<Move<char>> valid_moves;
    
}