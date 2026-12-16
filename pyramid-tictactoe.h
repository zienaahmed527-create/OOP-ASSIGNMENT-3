#pragma once
#include "BoardGame_Framework.h"
#include <algorithm>
#include <array>
#include <limits>
#include <memory>
#include <optional>
#include <string>
#include <vector>

class PyramidBoard : public bgf::Board<char> {
private:
    static constexpr char EMPTY = ' ';
    bool is_valid_cell(int r, int c) const {
        if (r == 0)
            return c == 2;

        if (r == 1)
            return c >= 1 && c <= 3;

        if (r == 2)
            return c >= 0 && c <= 4;
        return false;
    }

    bool has_three(char symbol) const {

        const std::array<std::pair<int, int>, 4> directions = { {
            {0, 1}, {1, 0}, {1, 1}, {1, -1}
        } };

        for (int r = 0; r < rows; r++) {
            for (int c = 0; c < columns; c++) {
                if (!is_valid_cell(r, c))
                    continue;
                if (board[r][c] != symbol)
                    continue;
                for (const auto& direction : directions) {
                    int dr = direction.first;
                    int dc = direction.second;
                    int r2 = r + dr;
                    int c2 = c + dc;
                    int r3 = r + 2 * dr;
                    int c3 = c + 2 * dc;
                    if (
                        is_valid_cell(r2, c2) && is_valid_cell(r3, c3) &&
                        board[r2][c2] == symbol && board[r3][c3] == symbol
                        ) {
                        return true;
                    }
                }
            }
        }
        return false;
    }

public:
    PyramidBoard()
        : bgf::Board<char>(3, 5, EMPTY) {
    }
    bool update_board(const bgf::Move<char>& move) override {
        int r = move.get_x();
        int c = move.get_y();
        char symbol = move.get_symbol();

        if (!is_valid_cell(r, c))
            return false;

        if (board[r][c] != EMPTY)
            return false;

        if (symbol != 'X' && symbol != 'O')
            return false;

        board[r][c] = symbol;

        n_moves++;

        return true;
    }

    bool is_win(const bgf::Player<char>& player) const override {
        return has_three(player.get_symbol());
    }
    bool is_draw(const bgf::Player<char>& player) const override {
        return n_moves == 9;
    }
    bool undo_move(const bgf::Move<char>& move) override {
        int r = move.get_x();
        int c = move.get_y();

        if (!is_valid_cell(r, c))
            return false;

        if (board[r][c] != move.get_symbol())
            return false;

        board[r][c] = EMPTY;
        n_moves--;
        return true;
    }

    std::unique_ptr<bgf::Board<char>> clone() const override {
        return std::make_unique<PyramidBoard>(*this);
    }

    std::vector<bgf::Move<char>>
        get_valid_moves(char symbol) const override {
        std::vector<bgf::Move<char>> moves;
        for (int r = 0; r < rows; r++) {
            for (int c = 0; c < columns; c++) {
                if (is_valid_cell(r, c) &&
                    board[r][c] == EMPTY) {
                    moves.emplace_back(r, c, symbol);
                }
            }
        }
        return moves;
    }

    std::vector<std::vector<char>>
        get_display_matrix() const override {
        std::vector<std::vector<char>> display(
            3, std::vector<char>(5, ' ')
        );
        for (int r = 0; r < rows; r++) {
            for (int c = 0; c < columns; c++) {
                if (is_valid_cell(r, c)) {
                    display[r][c] = board[r][c];
                }
            }
        }
        return display;
    }

};

class PyramidSmartAI : public bgf::Player<char> {
private:
    char ai_symbol;
    char human_symbol;
    int minimax(
        const PyramidBoard& position,
        char turn,
        int depth,
        int alpha,
        int beta
    ) const {

        char previous_symbol =
            (turn == ai_symbol) ? human_symbol : ai_symbol;
        bgf::Player<char> previous_player(
            "Previous",
            previous_symbol,
            bgf::PlayerType::HUMAN
        );

        if (position.is_win(previous_player)) {
            if (previous_symbol == ai_symbol)
                return 100 - depth;
            return depth - 100;
        }

        if (position.is_draw(previous_player))
            return 0;
        bool maximizing = (turn == ai_symbol);
        auto moves = position.get_valid_moves(turn);

        if (maximizing) {
            int best_score = std::numeric_limits<int>::min();
            for (const auto& move : moves) {
                auto next_base = position.clone();
                auto* next =
                    dynamic_cast<PyramidBoard*>(next_base.get());
                if (!next || !next->update_board(move))
                    continue;
                int score = minimax(
                    *next,
                    human_symbol,
                    depth + 1,
                    alpha,
                    beta
                );

                best_score = std::max(best_score, score);
                alpha = std::max(alpha, best_score);
                if (beta <= alpha)
                    break;
            }
            return best_score;
        }
        else {
            int best_score = std::numeric_limits<int>::max();
            for (const auto& move : moves) {
                auto next_base = position.clone();
                auto* next =
                    dynamic_cast<PyramidBoard*>(next_base.get());
                if (!next || !next->update_board(move))
                    continue;
                int score = minimax(
                    *next,
                    ai_symbol,
                    depth + 1,
                    alpha,
                    beta
                );

                best_score = std::min(best_score, score);
                beta = std::min(beta, best_score);
                if (beta <= alpha)
                    break;
            }
            return best_score;
        }
    }

public:
    PyramidSmartAI(std::string name, char symbol)
        : bgf::Player<char>(
            std::move(name),
            symbol,
            bgf::PlayerType::AI
        ),
        ai_symbol(symbol),
        human_symbol(symbol == 'X' ? 'O' : 'X') {
    }

    std::optional<bgf::Move<char>> choose_move() override {
        const auto* current_board =
            dynamic_cast<const PyramidBoard*>(
                this->get_board_ptr()
                );
        if (!current_board)
            return std::nullopt;
        auto moves = current_board->get_valid_moves(ai_symbol);
        if (moves.empty())
            return std::nullopt;
        int best_score = std::numeric_limits<int>::min();

        std::optional<bgf::Move<char>> best_move;
        for (const auto& move : moves) {
            auto next_base = current_board->clone();
            auto* next =
                dynamic_cast<PyramidBoard*>(next_base.get());
            if (!next || !next->update_board(move))
                continue;
            int score = minimax(
                *next,
                human_symbol,
                1,
                std::numeric_limits<int>::min(),
                std::numeric_limits<int>::max()
            );

            if (score > best_score) {
                best_score = score;
                best_move = move;
            }
        }
        return best_move;
    }

};

class PyramidConsoleUI : public bgf::ConsoleUI<char> {
public:
    PyramidConsoleUI()
        : bgf::ConsoleUI<char>(3) {
    }
    void display_board_matrix(
        const std::vector<std::vector<char>>& matrix
    ) const override {

        if (matrix.size() != 3 || matrix[0].size() != 5)
            return;
        std::cout << "\n";
        std::cout << "              ["
            << matrix[0][2] << "]\n\n";
        std::cout << "       ["
            << matrix[1][1] << "] ["
            << matrix[1][2] << "] ["
            << matrix[1][3] << "]\n\n";
        std::cout << "   ["
            << matrix[2][0] << "] ["
            << matrix[2][1] << "] ["
            << matrix[2][2] << "] ["
            << matrix[2][3] << "] ["
            << matrix[2][4] << "]\n\n";
    }


    std::array<std::shared_ptr<bgf::Player<char>>, 2>
        setup_players() override {
        std::array<std::shared_ptr<bgf::Player<char>>, 2> players;
        for (int i = 0; i < 2; i++) {
            char symbol = (i == 0) ? 'X' : 'O';
            std::string label =
                (i == 0) ? "Player 1 (X)" : "Player 2 (O)";
            std::cout << "\nChoose type for " << label << ":\n";
            bgf::PlayerType type = prompt_player_type(label);
            std::string name;

            if (type == bgf::PlayerType::HUMAN) {
                std::cout << "Enter player name: ";
                std::getline(std::cin >> std::ws, name);
                players[i] =
                    std::make_shared<bgf::Player<char>>(
                        name,
                        symbol,
                        bgf::PlayerType::HUMAN
                    );
            }

            else if (type == bgf::PlayerType::RANDOM) {
                name = "Random Player";
                players[i] =
                    std::make_shared<bgf::RandomPlayer<char>>(
                        name,
                        symbol
                    );

            }

            else if (type == bgf::PlayerType::AI) {
                name = "Smart AI";
                players[i] =
                    std::make_shared<PyramidSmartAI>(
                        name,
                        symbol
                    );
            }
        }
        return players;
    }

    std::optional<bgf::Move<char>>
        get_human_move(const bgf::Player<char>& player) override {
        int row, column;
        std::cout << player.get_name()
            << " (" << player.get_symbol() << ")";
        std::cout << ", enter row and column: ";
        if (!(std::cin >> row >> column)) {
            std::cin.clear();
            std::cin.ignore(
                std::numeric_limits<std::streamsize>::max(),
                '\n'
            );
            return std::nullopt;
        }
        return bgf::Move<char>(
            row,
            column,
            player.get_symbol()
        );
    }

};
