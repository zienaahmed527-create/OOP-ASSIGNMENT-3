#include "ObstaclesGame.h"
#include <iostream>
#include <memory>

using namespace std;
using namespace bgf;

int main() {
    cout << "========================================\n";
    cout << "   Welcome to Obstacles (6x6 Connect-4)\n";
    cout << "   After every 2 moves, up to 2 '#' obstacles appear.\n";
    cout << "========================================\n\n";

   
    auto board = make_shared<ObstaclesBoard>();
    auto ui = make_shared<ObstaclesUI>();
    auto players = ui->setup_players();

 
    GameEngine<char> game(board, players, ui);
    game.run();

   
    cout << "\n--- Game Over ---\n";
    cout << "Result: " << game.get_status_message() << "\n";
    cout << "Total valid moves played: " << board->get_n_moves() << "\n";

    return 0;
}
