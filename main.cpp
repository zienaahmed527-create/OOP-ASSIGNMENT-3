
#include <iostream>
#include <limits>
#include <memory>

#include "BoardGame_Framework.h"
#include "Numerical.h"
#include "Infinitytictactoe.h"
#include "SUS.h"
#include "FourInARow.h"
#include "5x5tictactoe.h"
#include "wordtictactoe.h"
#include "ObstaclesGame.h"
#include "4x4tictactoe.h"
#include "DiamondTicTacToe.h"
#include "MisereTicTacToe.h"
#include "pyramid-tictactoe.h"

using namespace std;
using namespace bgf;

void menu(){
     cout << "======== App has Started ========" << endl;
     cout << "1.Numerical Tic Tac Toe" << endl;
     cout << "2.Infinity Tic Tac Toe" << endl;
     cout << "3.Obstacles Tic Tac Toe" << endl;
     cout << "4.SUS Tic Tac Toe" << endl;
     cout << "5.Four in a Row Tic Tac Toe" << endl;
     cout << "6.5x5 Tic Tac Toe" << endl;
     cout << "7.Word Tic Tac Toe" << endl;
     cout << "8.4x4 Tic Tac Toe" << endl;
     cout << "9.Diamond Tic Tac Toe" << endl;
     cout << "10.Misere Tic Tac Toe" << endl;
     cout << "11.pyramid-tictactoe" << endl;
     cout << "12.Exit" << endl;
}

int main() {
    int choice = 0;

    while (choice != 12) {
        menu();
        cout << "Enter Choice : " << endl;

        if (!(cin >> choice)) {
            if (cin.eof()) break;
            cin.clear();
            cin.ignore(numeric_limits<streamsize>::max(), '\n');
            choice = 0;
        }

        if (choice == 1) {
            auto board = make_shared<NumericalBoard>();
            auto ui = make_shared<NumericalUI>();
            GameEngine<int> engine(board, ui->setup_players(), ui);
            engine.run();
        }
        else if (choice == 2) {
            auto board = make_shared<InfinityBoard>();
            auto ui = make_shared<InfinityUI>();
            GameEngine<char> engine(board, ui->setup_players(), ui);
            engine.run();
        }
        else if (choice == 3) {
            auto board = make_shared<ObstaclesBoard>();
            auto ui = make_shared<ObstaclesUI>();
            GameEngine<char> engine(board, ui->setup_players(), ui);
            engine.run();
        }
        else if (choice == 4) {
            auto board = make_shared<SUSBoard>();
            auto ui = make_shared<SUSUI>();
            GameEngine<char> engine(board, ui->setup_players(), ui);
            engine.run();
        }
        else if (choice == 5) {
            auto board = make_shared<FourInARowBoard>();
            auto ui = make_shared<FourInARowUI>();
            auto players = ui->setup_players();
            GameEngine<char> engine(board, players, ui);
            engine.run();
        }
        else if (choice == 6) {
            run_5x5tictactoe();
        }
        else if (choice == 7) {
            run_wordtictactoe();
        }
        else if (choice == 8) {
            auto board = std::make_shared<TicTacToe4x4Board>();
            auto ui = std::make_shared<TicTacToe4x4ConsoleUI>();
            auto players = ui->setup_players();
            bgf::GameEngine<char> game(
                board,
                players,
                ui
            );
            game.run();
        } else if(choice == 9){
            auto board = make_shared<DiamondBoard>();
            auto ui = make_shared<DiamondUI>();
            auto players = ui->setup_players();
            GameEngine<char> engine(board, players, ui);
            engine.run();
        } else if(choice == 10){
            auto board = make_shared<MisereBoard>();
            auto ui = make_shared<MisereUI>();
            auto players = ui->setup_players();
            GameEngine<char> engine(board,players , ui);
            engine.run();
        } else if(choice == 11){
            auto ui = std::make_shared<PyramidConsoleUI>();
            auto players = ui->setup_players();
            auto board = std::make_shared<PyramidBoard>();
            bgf::GameEngine<char> game(
            board,
            players,
            ui
           );
          game.run();
        }
        else if (choice != 12) {
            cout << "Invalid choice" << endl;
        }
    }
    if(choice == 12){
        cout << "Program ended" << endl;
    }
    

    return 0;
}