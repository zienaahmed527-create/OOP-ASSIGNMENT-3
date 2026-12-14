#include "Numerical.h"
#include <iostream>
#include <iomanip> // عشان التنسيق

// ================== NumericalBoard ==================

NumericalBoard::NumericalBoard() : bgf::Board<int>(3, 3, 0) {
    for (int i = 0; i < 10; i++) used[i] = false; 
}

bool NumericalBoard::update_board(const bgf::Move<int>& move) {
    int x = move.get_x();
    int y = move.get_y();
    int n = move.get_symbol(); 

    if (!in_bounds(x, y) || board[x][y] != 0) return false;

    if (n < 1 || n > 9 || used[n]) return false;

    bool isOddPlayersTurn = (n_moves % 2 == 0);
    bool isNumberOdd = (n % 2 != 0);
    if (isOddPlayersTurn != isNumberOdd) return false; 

    board[x][y] = n;
    used[n] = true;
    ++n_moves;
    return true;
}

bool NumericalBoard::is_win(const bgf::Player<int>& player) const {
    
    for (int i = 0; i < 3; i++) {
        
        if (board[i][0] != 0 && board[i][1] != 0 && board[i][2] != 0 &&
            board[i][0] + board[i][1] + board[i][2] == 15) return true;
        
        if (board[0][i] != 0 && board[1][i] != 0 && board[2][i] != 0 &&
            board[0][i] + board[1][i] + board[2][i] == 15) return true;
    }
    
    if (board[0][0] != 0 && board[1][1] != 0 && board[2][2] != 0 &&
        board[0][0] + board[1][1] + board[2][2] == 15) return true;

   
    if (board[0][2] != 0 && board[1][1] != 0 && board[2][0] != 0 &&
        board[0][2] + board[1][1] + board[2][0] == 15) return true;

    return false;
}

bool NumericalBoard::is_draw(const bgf::Player<int>& player) const {
    return n_moves == 9 && !is_win(player); 
}

bool NumericalBoard::undo_move(const bgf::Move<int>& move) {
    int x = move.get_x();
    int y = move.get_y();
    if (!in_bounds(x, y) || board[x][y] == 0) return false;

    used[board[x][y]] = false;
    board[x][y] = 0;           
    --n_moves;
    return true;
}

std::unique_ptr<bgf::Board<int>> NumericalBoard::clone() const {
    return std::make_unique<NumericalBoard>(*this);
}

std::vector<bgf::Move<int>> NumericalBoard::get_valid_moves(int symbol) const {
    std::vector<bgf::Move<int>> moves;
    for (int i = 0; i < 3; i++) {
        for (int j = 0; j < 3; j++) {
            if (board[i][j] == 0) { 
                for (int n = 1; n <= 9; n++) {
                    if (!used[n] && ((n % 2 != 0) == (symbol % 2 != 0))) {
                        moves.emplace_back(i, j, n);
                    }
                }
            }
        }
    }
    return moves;
}

// ================== NumericalUI ==================

NumericalUI::NumericalUI() : bgf::ConsoleUI<int>(3) {}

std::array<std::shared_ptr<bgf::Player<int>>, 2> NumericalUI::setup_players() {
    auto create = [this](const std::string& label, int sym) -> std::shared_ptr<bgf::Player<int>> {
        std::string name = prompt_player_name(label);
        bgf::PlayerType type = prompt_player_type(label);

        switch (type) {
        case bgf::PlayerType::RANDOM:
            return std::make_shared<bgf::RandomPlayer<int>>(name, sym);
        case bgf::PlayerType::AI:
        case bgf::PlayerType::HUMAN:
        default:
            return std::make_shared<bgf::Player<int>>(name, sym, bgf::PlayerType::HUMAN);
        }
        };

    return {
        create("Player 1 (Odd Numbers)", 1),
        create("Player 2 (Even Numbers)", 2)
    };
}
std::optional<bgf::Move<int>> NumericalUI::get_human_move(const bgf::Player<int>& player) {
    int x, y, number;
    std::cout << "\n" << player.get_name() << ", enter row, col, and number (e.g., 0 1 5): ";
    std::cin >> x >> y >> number;
    return bgf::Move<int>(x, y, number);
}

void NumericalUI::display_board_matrix(const std::vector<std::vector<int>>& matrix) const {
    std::cout << "\n    0   1   2\n";
    std::cout << "  -------------\n";
    for (int i = 0; i < 3; i++) {
        std::cout << i << " | ";
        for (int j = 0; j < 3; j++) {
            if (matrix[i][j] == 0) std::cout << ". | "; 
            else std::cout << matrix[i][j] << " | ";
        }
        std::cout << "\n  -------------\n";
    }
}