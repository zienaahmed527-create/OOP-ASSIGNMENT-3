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
    vector<Move<char>> validmoves;
    for(int i = 0 ; i < rows ; i++){
        for(int j = 0 ; j < columns ; j++){
            if(board[i][j] == BLANK){
                validmoves.push_back(Move<char>(i,j,symbol));
            }
        }
    }
    return validmoves;
}
// for smart AI
unique_ptr<Board<char>> InfinityBoard :: clone() const {
     return make_unique<InfinityBoard>(*this);
}

//////////Infinity Players Class //////////

char InfinityPlayers :: opp_symbol() const{
    return (symbol == 'X') ? 'O' : 'X';
}
int InfinityPlayers::minimax(Board<char>& sim_board, int depth, bool is_maximizing) const {
    Player<char> me("me", symbol, PlayerType::AI);
    Player<char> opp("opp", opp_symbol(), PlayerType::AI);

    if (sim_board.is_win(me))  return 10 + depth;      // Ai wins
    if (sim_board.is_win(opp)) return -(10 + depth);   // Opponent wins
    if (depth == 0) return 0;                          // base case

    char turn = is_maximizing ? symbol : opp_symbol();
    vector<Move<char>> moves = sim_board.get_valid_moves(turn);
    if (moves.empty()) return 0;

    int best = is_maximizing ? -1000 : 1000;
    for (const Move<char>& m : moves) {
        auto copy = sim_board.clone();
        copy->update_board(m);
        int score = minimax(*copy, depth - 1, !is_maximizing); // recursion
        if (is_maximizing) best = max(best, score);
        else               best = min(best, score);
    }
    return best;
}

optional<Move<char>> InfinityPlayers::choose_move() {
    if (type != PlayerType::AI) return nullopt;

    const Board<char>* real = get_board_ptr();
    if (!real) return nullopt;

    vector<Move<char>> moves = real->get_valid_moves(symbol);
    if (moves.empty()) return nullopt;

    int bestScore = -1000;
    Move<char> bestMove = moves[0];

    for (const Move<char>& m : moves) {
        auto copy = real->clone();                // copy of board
        copy->update_board(m);                    // checking moves on the copy
        int score = minimax(*copy, 4, false);     // opponent turn (AI assumptions)
        if (score > bestScore) {                  // Best score move 
            bestScore = score;
            bestMove = m;
        }
    }
    return bestMove;
}


//////////Infinity UI Class //////////
InfinityUI :: InfinityUI() : ConsoleUI<char>(3) {}

array<shared_ptr<Player<char>>,2> InfinityUI :: setup_players(){
    array<shared_ptr<Player<char>>,2> players;
    string name1 = prompt_player_name("Player 1");
    PlayerType type1 = prompt_player_type("Player 1");

    switch(type1){
        case PlayerType::HUMAN:
        case PlayerType:: AI:
            players[0] = make_shared<InfinityPlayers>(name1,'X',type1);
            break;
        case PlayerType::RANDOM:   
            players[0] = make_shared<RandomPlayer<char>>(name1,'X');
            break;
    }
     string name2 = prompt_player_name("Player 2");
    PlayerType type2 = prompt_player_type("Player 2");
    
    switch(type2){
        case PlayerType::HUMAN:
        case PlayerType:: AI:
            players[1] = make_shared<InfinityPlayers>(name2,'O',type2);
            break;
        case PlayerType::RANDOM:
            players[1] = make_shared<RandomPlayer<char>>(name2,'O');
            break;
    }
    return players;
} 
optional<Move<char>> InfinityUI :: get_human_move(const Player<char>&player){
    int x, y;
    cout << "\n" << player.get_name() << " (" << player.get_symbol()
         << "), enter x and y (0 to 2): ";

    while (!(cin >> x >> y) || x < 0 || x > 2 || y < 0 || y > 2) {
        cin.clear();
        cin.ignore(numeric_limits<streamsize>::max(), '\n');
        cout << "Invalid input. Please enter two numbers between 0 and 2: ";
    }
    return Move<char>(x, y, player.get_symbol());
}
