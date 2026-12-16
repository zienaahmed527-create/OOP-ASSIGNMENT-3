#include "BoardGame_Framework.h"
#include "4x4tictactoe.h"
#include <memory>
#include <iostream>
int main() {
    auto board = std::make_shared<TicTacToe4x4Board>();
    auto ui = std::make_shared<TicTacToe4x4ConsoleUI>();
    auto players = ui->setup_players();
    bgf::GameEngine<char> game(
        board,
        players,
        ui
    );
    game.run();
    return 0;
}