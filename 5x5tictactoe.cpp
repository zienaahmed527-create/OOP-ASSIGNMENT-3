#include <iostream>
#include "5x5tictactoe.h"
#include <limits>
using namespace std;
using namespace bgf;

XO_Board::XO_Board() : Board<char>(5,5,BLANK) { 
} // default board initialization

bool XO_Board :: update_board(const Move<char>& move){
  if(!in_bounds(move.get_x(),move.get_y()) || board[move.get_x()][move.get_y()] != BLANK){
    return false;
  }
  board[move.get_x()][move.get_y()] = move.get_symbol();
  n_moves++;
  return true;
}
int XO_Board :: countlines(char symbol) const{
  int mostlines = 0;  // tracking number of lines of each player to determine winner
  for(int i = 0 ; i < rows ; i++){
    for(int j = 0 ; j < columns ; j++){
      if( j <= 2 && board[i][j] == symbol && board[i][j+1] == symbol && board[i][j+2] == symbol){
        mostlines++;
      } // check rows
     if(i <= 2 && board[i][j] == symbol && board[i+1][j] == symbol && board[i+2][j] == symbol){
        mostlines++;
      } // check columns

      if( j <= 2 && i <= 2 &&board[i][j] == symbol && board[i+1][j+1] == symbol && board[i+2][j+2]== symbol){
        mostlines++;
      }  // diagonal check from left to right
      if(j >= 2 && i <= 2 && board[i][j] == symbol && board[i+1][j-1] == symbol && board[i+2][j-2]== symbol){
        mostlines++;
      } // diagonal check from right to left  // j > = 2 to avoid out of bounds error
    }
  }
  return mostlines;
}
bool XO_Board :: is_win(const Player<char>& player)const{
   if(n_moves < 24){
    return false; // no one can win before 24 moves
   }
   char player1 = player.get_symbol();
   char player2 = (player1 == 'X') ? 'O' : 'X'; // get the other player's symbol
   if(countlines(player1) > countlines(player2)){
    return true; // player 1 wins
   } else{
    return false; // player 2 wins or draw
   }
}

bool XO_Board :: is_draw(const Player<char>& player) const{
  char player1 = player.get_symbol();
  char player2 = (player1 == 'X') ? 'O' : 'X'; 
 if(n_moves == 24 && countlines(player1) == countlines(player2)){
    return true; 
  }
  return false;
}
bool XO_Board :: is_lose(const Player<char>&player) const{
  char player1 = player.get_symbol();
  char player2 = (player1 == 'X') ? 'O' : 'X'; 
 if(n_moves == 24 && countlines(player1) < countlines(player2)){
    return true; 
  }
  return false;
}
vector<Move<char>> XO_Board :: get_valid_moves(char symbol) const { // for random/AI players
    vector<Move<char>> valid_moves;
    for(int i = 0 ; i < rows ; i++){
        for(int j = 0 ; j < columns ; j++){
            if(board[i][j] == BLANK){
                valid_moves.push_back(Move<char>(i,j,symbol)); // constructor parameters of MOVE class
            }
        }
    }
    return valid_moves;
}

unique_ptr<Board<char>> XO_Board :: clone() const {  // Smart AI board copy
  return make_unique<XO_Board>(*this); 
}

optional<Move<char>> XO_Player :: choose_move(){
  const Board<char>* board = get_board_ptr();
  if(board == nullptr){
    return nullopt;
  }

  char me = symbol;
  char opp = (me == 'X') ? 'O' : 'X';

  // score = my score - opponent score
  auto evaluate = [&](const Board<char>& b){
    const XO_Board& xo = static_cast<const XO_Board&>(b);
    return xo.countlines(me) - xo.countlines(opp);
  };

  vector<Move<char>> myMoves = board->get_valid_moves(me);
  if(myMoves.empty()){
    return nullopt;
  }

  int bestScore = -1000;
  Move<char> bestMove = myMoves[0];

  for(const Move<char>& m1 : myMoves){
    unique_ptr<Board<char>> b1 = board->clone();
    b1->update_board(m1);

    int score;
    if(b1->get_n_moves() >= 24){
      score = evaluate(*b1);   // game done
    } else {
      // calculating opponent moves
      score = 1000;
      for(const Move<char>& m2 : b1->get_valid_moves(opp)){
        unique_ptr<Board<char>> b2 = b1->clone();
        b2->update_board(m2);
        int s = evaluate(*b2);
        if(s < score){
          score = s;
        }
      }
    }

    // choosing best move by score
    if(score > bestScore){
      bestScore = score;
      bestMove = m1;
    }
  }
  return bestMove;
}
XO_Player :: XO_Player(string name,char symbol, PlayerType type) : Player<char>(name,symbol,type){

} // parameterized constructor because we need to pass different names and symbols for each player

XO_UI ::XO_UI() : ConsoleUI<char>(3){}

array<shared_ptr<Player<char>>, 2> XO_UI ::setup_players() {
    array<shared_ptr<Player<char>>, 2> players;
    string name1 = prompt_player_name("Player 1"); // input of player 1 name
    PlayerType type1 = prompt_player_type("Player 1"); // input of player 1 type
    switch(type1){
        case PlayerType :: HUMAN:
            players[0] = make_shared<XO_Player>(name1,'X',type1);
            break;
        case PlayerType :: RANDOM:
            players[0] = make_shared<RandomPlayer<char>>(name1,'X');
            break;
          case PlayerType :: AI:
          players[0] = make_shared <XO_Player>(name1 ,'X', type1);
          break;
    }
    string name2 = prompt_player_name("Player 2"); // input of player 2 name
    PlayerType type2 = prompt_player_type("Player 2"); // input of player 2 type
    switch(type2){
        case PlayerType :: HUMAN:
            players[1] = make_shared<XO_Player>(name2,'O',type2);
            break;
        case PlayerType :: RANDOM:
            players[1] = make_shared<RandomPlayer<char>>(name2,'O');
            break;
        case PlayerType :: AI:
          players[1] = make_shared <XO_Player>(name2 ,'O', type2);
          break;
    }
    return players;
}

optional<Move<char>> XO_UI ::get_human_move(const Player<char>& player) {
  int x,y;
  cout << "\n" << player.get_name() << " (" << player.get_symbol()
        << "), enter x and y (0 to 4): ";

  while(!(cin >> x >> y)){
    cin.clear();
    cin.ignore(numeric_limits<streamsize>::max(), '\n');
    cout << "Invalid input. Enter x and y (0 to 4): ";
  }
  return optional<Move<char>>(Move<char>(x, y, player.get_symbol()));
}

void run_5x5tictactoe(){
    auto gameui = make_shared<XO_UI>();
    auto gameboard = make_shared<XO_Board>();
    auto players = gameui -> setup_players();

    GameEngine<char> game(gameboard,players,gameui);
    game.run();
    cout << "X lines: " << gameboard->countlines('X') << endl;
    cout << "O lines: " << gameboard->countlines('O') << endl;
}