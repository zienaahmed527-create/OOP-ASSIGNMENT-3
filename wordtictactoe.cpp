#include <iostream>
#include <cstdlib>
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
vector<string> WordBoard::wordFileLoad;

bool WordBoard :: load_validnames(const string& checkword) const{  // extract words from file
    ifstream file("dic.txt");
    string word;
    string reversedword = checkword;
    reverse(reversedword.begin(),reversedword.end());

    if (!file.is_open()){
    cout << "couldn't load file" << endl;
    return false;
    }
   if(wordFileLoad.empty()){
        while(file >> word){
        wordFileLoad.push_back(word);
    }
   }   
    if(find(wordFileLoad.begin(),wordFileLoad.end(),checkword) != wordFileLoad.end()){
        return true;
    } else if(find(wordFileLoad.begin(),wordFileLoad.end(),reversedword) != wordFileLoad.end()){
        return true;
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
    return validmoves;
}

// SMART AI FUNCTION
unique_ptr<Board<char>> WordBoard::clone() const {
    return make_unique<WordBoard>(*this);
}


WordPlayer :: WordPlayer(string name,char symbol, PlayerType type) : Player(name,symbol,type){}

optional<Move<char>> WordPlayer ::choose_move(){
 vector<Move<char>> moves = get_board_ptr() -> get_valid_moves('A'); // A is nothing .. just for parameter
    // FOR SMART AI
  if (get_type() == PlayerType::AI) {
        for (auto& m : moves) {                     
            for (char c = 'A'; c <= 'Z'; c++) {     // loop to check all alphabets
                auto copy = get_board_ptr()->clone();   // board copy
                Move<char> tryMove(m.get_x(), m.get_y(), c);
                copy->update_board(tryMove);            
                if (copy->is_win(*this)) {      // word is collected         
                    return tryMove;             // play it   
                }
            }
        }
    }


    // FOR RANDOM PLAYER 
    // also used when return tryMove is false >> AI didn't win by any move
    int i = rand() % moves.size();  // choosing random index from vector valid moves to choose move
    char alphabet = 'A' + rand() % 26;
    return Move<char>(moves[i].get_x(),moves[i].get_y(),alphabet);
}


optional<Move<char>> WordUI :: get_human_move(const Player<char>& player) {
    char userinput;
    cout << "Enter Alphabet: ";
    while(!(cin >> userinput)){
        cin.clear();
        cin.ignore(std::numeric_limits<std::streamsize>::max(), '\n');
        cout << "Invalid input. Please enter a letter :  ";
    }
    userinput = toupper(userinput);
    int x,y;
    cout << "\n" << player.get_name() << 
         " enter x and y (0 to 2): ";
    while(!(cin >> x >> y )){
        cin.clear();
        cin.ignore(std::numeric_limits<std::streamsize>::max(), '\n');
        cout << "Invalid input. Please enter two numbers between 0 and 2 :  ";
    }
    return Move<char>(x,y,userinput);
}


array<shared_ptr<Player<char>>, 2> WordUI :: setup_players() {
    array<shared_ptr<Player<char>>, 2> players;
    string name1 = prompt_player_name("Player 1");
    PlayerType type1 = prompt_player_type("Player 1");

    switch(type1){
      case PlayerType ::HUMAN:
       players[0]= make_shared<WordPlayer>(name1,'A',type1);
        // A is random to fulfill the parameter needed
       break;
      case PlayerType :: RANDOM:
      case PlayerType :: AI:
       players[0] = make_shared <WordPlayer>(name1,'B',type1);
        // B is random to fulfill the parameter needed
       break;
    }

    string name2 = prompt_player_name("Player 2");
    PlayerType type2 = prompt_player_type("Player 2");

    switch(type2){
    case PlayerType ::HUMAN:
    players[1]= make_shared<WordPlayer>(name2,'A',type2); 
    // A is random to fulfill the parameter needed
    // changed in get_human_move()
    break;
    case PlayerType :: RANDOM:
    case PlayerType :: AI:
    players[1] = make_shared <WordPlayer>(name2,'B',type2);
     // B is random to fulfill the parameter needed
    // changed in choose_move()
    break;
    }
    return players;
}

void run_wordtictactoe(){
 auto gameui = make_shared<WordUI>();
    auto gameboard = make_shared<WordBoard>();
    auto players = gameui -> setup_players();
    GameEngine<char> game(gameboard,players,gameui);
    game.run();
}