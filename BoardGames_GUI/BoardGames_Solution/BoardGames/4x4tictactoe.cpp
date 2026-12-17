#include "4x4tictactoe.h"
#include "BoardGame_Framework.h"
#include <iostream>
#include <cstdlib>
#include <limits>
#include <memory>
#include <algorithm>



class TicTacToe4x4AI : public bgf::Player<char> {
private:
    char opponent_symbol;
    int evaluate(const TicTacToe4x4Board& board) const {
        bgf::Player<char> ai(
            "AI", this->symbol, bgf::PlayerType::AI
        );
        bgf::Player<char> opponent(
            "Opponent", opponent_symbol, bgf::PlayerType::HUMAN
        );
        if (board.is_win(ai))
            return 100000;
        if (board.is_win(opponent))
            return -100000;
        int score = 0;
        const auto& matrix = board.get_board_matrix();
        auto evaluate_line = [&](char a, char b, char c) {
            int mine = 0;
            int enemy = 0;
            for (char cell : {a, b, c}) {
                if (cell == this->symbol)
                    mine++;
                else if (cell == opponent_symbol)
                    enemy++;
            }
            if (enemy == 0) {
                if (mine == 2) score += 12;
                else if (mine == 1) score += 2;
            }
            if (mine == 0) {
                if (enemy == 2) score -= 14;
                else if (enemy == 1) score -= 2;
            }
            };

        for (int r = 0; r < 4; r++) {
            for (int c = 0; c < 2; c++) {
                evaluate_line(
                    matrix[r][c],
                    matrix[r][c + 1],
                    matrix[r][c + 2]
                );
            }
        }

        for (int c = 0; c < 4; c++) {
            for (int r = 0; r < 2; r++) {
                evaluate_line(
                    matrix[r][c],
                    matrix[r + 1][c],
                    matrix[r + 2][c]
                );
            }
        }

        for (int r = 0; r < 2; r++) {
            for (int c = 0; c < 2; c++) {
                evaluate_line(
                    matrix[r][c],
                    matrix[r + 1][c + 1],
                    matrix[r + 2][c + 2]
                );
            }
        }

        // Diagonal down-left
        for (int r = 0; r < 2; r++) {
            for (int c = 2; c < 4; c++) {
                evaluate_line(
                    matrix[r][c],
                    matrix[r + 1][c - 1],
                    matrix[r + 2][c - 2]
                );
            }
        }

        return score;
    }

    int minimax(
        TicTacToe4x4Board& board,
        char currentSymbol,
        int depth,
        int alpha,
        int beta
    ) const {
        int currentScore = evaluate(board);
        if (depth == 0 ||
            currentScore >= 100000 ||
            currentScore <= -100000) {
            return currentScore;
        }
        auto moves = board.get_valid_moves(currentSymbol);
        if (moves.empty())
            return 0;
        bool maximizing = (currentSymbol == this->symbol);
        int bestScore = maximizing ? -1000000 : 1000000;
        char nextSymbol = maximizing
            ? opponent_symbol
            : this->symbol;

        for (const auto& move : moves) {
            if (!board.update_board(move))
                continue;
            int score = minimax(
                board,
                nextSymbol,
                depth - 1,
                alpha,
                beta
            );

            board.undo_move(move);
            if (maximizing) {
                bestScore = std::max(bestScore, score);
                alpha = std::max(alpha, bestScore);
            }
            else {
                bestScore = std::min(bestScore, score);
                beta = std::min(beta, bestScore);
            }

            if (beta <= alpha)
                break;
        }

        return bestScore;
    }

public:
    TicTacToe4x4AI(std::string name, char symbol)
        : bgf::Player<char>(
            name, symbol, bgf::PlayerType::AI
        ),
        opponent_symbol(symbol == 'X' ? 'O' : 'X') {
    }

    std::optional<bgf::Move<char>> choose_move() override {
        auto boardPtr =
            dynamic_cast<const TicTacToe4x4Board*>(
                this->get_board_ptr()
                );

        if (!boardPtr)
            return std::nullopt;
        auto moves =
            boardPtr->get_valid_moves(this->symbol);

        if (moves.empty())
            return std::nullopt;
        int bestScore = -1000000;
        std::optional<bgf::Move<char>> bestMove;

        for (const auto& move : moves) {
            auto copyBase = boardPtr->clone();
            auto copy = dynamic_cast<TicTacToe4x4Board*>(
                copyBase.get()
                );

            if (!copy)
                continue;

            if (!copy->update_board(move))
                continue;

            int score = minimax(
                *copy,
                opponent_symbol,
                3,
                -1000000,
                1000000
            );

            if (score > bestScore) {
                bestScore = score;
                bestMove = move;
            }
        }
        return bestMove;
    }
};

std::shared_ptr<bgf::Player<char>> make_4x4_smart_ai(const std::string& name, char symbol) {
    return std::make_shared<TicTacToe4x4AI>(name, symbol);
}

TicTacToe4x4Board::TicTacToe4x4Board()
    : bgf::Board<char>(4, 4, '.') {
}

int TicTacToe4x4Board::count_pieces(char symbol) const {
    int count = 0;
    for (const auto& row : board) {
        for (char cell : row) {
            if (cell == symbol)
                ++count;
        }
    }
    return count;
}
int TicTacToe4x4Board::get_piece_count(char symbol) const {
    return count_pieces(symbol);
}
bool TicTacToe4x4Board::is_placement_phase(char symbol) const {
    return count_pieces(symbol) < Pieces_Per_Player;
}
bool TicTacToe4x4Board::is_adjacent(int x1, int y1, int x2, int y2) const {
    return (std::abs(x1 - x2) + std::abs(y1 - y2)) == 1;
}
bool TicTacToe4x4Board::has_three_in_a_row(char symbol) const {
    for (int r = 0; r < 4; ++r)
        for (int c = 0; c <= 1; ++c)
            if (board[r][c] == symbol && board[r][c + 1] == symbol && board[r][c + 2] == symbol)
                return true;
    for (int c = 0; c < 4; ++c)
        for (int r = 0; r <= 1; ++r)
            if (board[r][c] == symbol && board[r + 1][c] == symbol && board[r + 2][c] == symbol)
                return true;
    for (int r = 0; r <= 1; ++r) {
        for (int c = 0; c <= 1; ++c)
            if (board[r][c] == symbol && board[r + 1][c + 1] == symbol && board[r + 2][c + 2] == symbol)
                return true;
        for (int c = 2; c < 4; ++c)
            if (board[r][c] == symbol && board[r + 1][c - 1] == symbol && board[r + 2][c - 2] == symbol)
                return true;
    }
    return false;
}

bool TicTacToe4x4Board::update_board(const bgf::Move<char>& move) {
    const int to_x = move.get_x();
    const int to_y = move.get_y();
    const char symbol = move.get_symbol();
    if ((symbol != 'X' && symbol != 'O') || !in_bounds(to_x, to_y))
        return false;
    if (board[to_x][to_y] != '.')
        return false;

    if (is_placement_phase(symbol)) {
        if (move.has_origin()) return false;
        board[to_x][to_y] = symbol;
        ++n_moves;
        return true;
    }
    if (!move.has_origin()) return false;
    const auto from = move.get_origin();
    const int from_x = from->first;
    const int from_y = from->second;

    if (!in_bounds(from_x, from_y))
        return false;

    if (board[from_x][from_y] != symbol)
        return false;

    if (!is_adjacent(from_x, from_y, to_x, to_y))
        return false;

    board[from_x][from_y] = '.';
    board[to_x][to_y] = symbol;

    ++n_moves;

    return true;
}
bool TicTacToe4x4Board::is_win(const bgf::Player<char>& player) const {
    return has_three_in_a_row(player.get_symbol());
}
bool TicTacToe4x4Board::is_draw(const bgf::Player<char>& player) const {
    return get_valid_moves(player.get_symbol()).empty();
}
std::vector<bgf::Move<char>> TicTacToe4x4Board::get_valid_moves(char symbol) const {
    std::vector<bgf::Move<char>> moves;
    if (symbol != 'X' && symbol != 'O') return moves;
    if (is_placement_phase(symbol)) {
        for (int r = 0; r < 4; ++r)
            for (int c = 0; c < 4; ++c)
                if (board[r][c] == '.')
                    moves.emplace_back(r, c, symbol);
        return moves;
    }
    for (int r = 0; r < 4; ++r) {
        for (int c = 0; c < 4; ++c) {
            if (board[r][c] != symbol) continue;
            const int dr[] = { -1, 1, 0, 0 };
            const int dc[] = { 0, 0, -1, 1 };
            for (int k = 0; k < 4; ++k) {
                int nr = r + dr[k];
                int nc = c + dc[k];
                if (in_bounds(nr, nc) && board[nr][nc] == '.')
                    moves.emplace_back(nr, nc, symbol, r, c);
            }
        }
    }
    return moves;
}
bool TicTacToe4x4Board::undo_move(const bgf::Move<char>& move) {
    const int to_x = move.get_x();
    const int to_y = move.get_y();
    const char symbol = move.get_symbol();
    if (!in_bounds(to_x, to_y) || board[to_x][to_y] != symbol)
        return false;

    if (move.has_origin()) {
        auto from = move.get_origin();
        int from_x = from->first;
        int from_y = from->second;
        if (!in_bounds(from_x, from_y) || board[from_x][from_y] != '.')
            return false;
        board[to_x][to_y] = '.';
        board[from_x][from_y] = symbol;
    }
    else {
        board[to_x][to_y] = '.';
    }
    if (n_moves > 0) --n_moves;
    return true;
}
std::unique_ptr<bgf::Board<char>> TicTacToe4x4Board::clone() const {
    auto copy = std::make_unique<TicTacToe4x4Board>();
    copy->board = board;
    copy->n_moves = n_moves;
    return copy;
}
TicTacToe4x4ConsoleUI::TicTacToe4x4ConsoleUI() :bgf::ConsoleUI<char>(3) {}


std::array<std::shared_ptr<bgf::Player<char>>, 2>
TicTacToe4x4ConsoleUI::setup_players() {

    std::array<std::shared_ptr<bgf::Player<char>>, 2> players;
    for (int i = 0; i < 2; i++) {
        char symbol = (i == 0) ? 'X' : 'O';
        std::string name;
        int choice;
        std::cout << "\nPlayer " << i + 1
            << " (" << symbol << ")\n";
        std::cout << "Choose player type:\n";
        std::cout << "1. Human\n";
        std::cout << "2. Random Player\n";
        std::cout << "3. Smart AI\n";
        std::cout << "Your choice: ";
        while (!(std::cin >> choice) ||
            choice < 1 || choice > 3) {
            std::cin.clear();
            std::cin.ignore(
                std::numeric_limits<std::streamsize>::max(),
                '\n'
            );
            std::cout << "Invalid choice. Choose 1, 2, or 3: ";
        }
        if (choice == 1) {
            std::cout << "Enter player name: ";
            std::getline(std::cin >> std::ws, name);
            players[i] = std::make_shared<bgf::Player<char>>(
                name,
                symbol,
                bgf::PlayerType::HUMAN
            );
        }
        else if (choice == 2) {
            name = "Random Computer";
            players[i] = std::make_shared<bgf::RandomPlayer<char>>(
                name,
                symbol
            );
        }
        else {
            name = "Smart AI";
            players[i] = std::make_shared<TicTacToe4x4AI>(
                name,
                symbol
            );
        }
    }
    return players;
}

std::optional<bgf::Move<char>>
TicTacToe4x4ConsoleUI::get_human_move(const bgf::Player<char>& player) {
    const auto* game_board = dynamic_cast<const TicTacToe4x4Board*>(player.get_board_ptr());
    if (!game_board) return std::nullopt;
    int to_row, to_col;
    if (game_board->is_placement_phase(player.get_symbol())) {
        std::cout << player.get_name() << "(" << player.get_symbol() << "), place piece" <<
            (game_board->get_piece_count(player.get_symbol()) + 1) << "/4. Enter row and column(0-3): ";
        if (!(std::cin >> to_row >> to_col)) {
            std::cin.clear();
            std::cin.ignore(std::numeric_limits<std::streamsize>::max(), '\n');
        }
        return bgf::Move<char>(to_row, to_col, player.get_symbol());
    }
    int from_row, from_col;
    std::cout << player.get_name() << "(" << player.get_symbol() << "), enter from row and column, then to row and column(0-3): ";
    if (!(std::cin >> from_row >> from_col >> to_row >> to_col)) {
        std::cin.clear();
        std::cin.ignore(std::numeric_limits<std::streamsize>::max(), '\n');
        return std::nullopt;
    }
    return bgf::Move<char>(to_row, to_col, player.get_symbol(), from_row, from_col);
}