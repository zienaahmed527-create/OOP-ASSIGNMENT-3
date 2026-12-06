#include <iostream>
#include "BoardGame_Framework.h"
#include "Numerical.h"

int main() {
    std::cout << "Welcome to Numerical Tic-Tac-Toe!\n\n";

    auto board = std::make_shared<NumericalBoard>();

    auto ui = std::make_shared<NumericalUI>();

    auto players = ui->setup_players();

    bgf::GameEngine<int> engine(board, players, ui);

    engine.run();

    return 0;
}