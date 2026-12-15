#pragma once

#include <array>
#include <iomanip>
#include <iostream>
#include <limits>
#include <memory>
#include <optional>
#include <random>
#include <string>
#include <utility>
#include <vector>

namespace bgf {

    template <typename T> class Board;
    template <typename T> class Player;

    enum class PlayerType { HUMAN, RANDOM, AI };
    enum class GameStatus { IN_PROGRESS, WIN, LOSE, DRAW };

    // A move on the board. origin is only used by piece-moving games.
    template <typename T>
    class Move {
    protected:
        int x;
        int y;
        T symbol;
        std::optional<std::pair<int, int>> origin;

    public:
        Move(int x, int y, T symbol)
            : x(x), y(y), symbol(symbol), origin(std::nullopt) {}

        Move(int x, int y, T symbol, int from_x, int from_y)
            : x(x), y(y), symbol(symbol), origin(std::make_pair(from_x, from_y)) {}

        Move(int x, int y, T symbol, std::optional<std::pair<int, int>> origin)
            : x(x), y(y), symbol(symbol), origin(origin) {}

        virtual ~Move() = default;

        int get_x() const { return x; }
        int get_y() const { return y; }
        T get_symbol() const { return symbol; }

        std::optional<std::pair<int, int>> get_origin() const { return origin; }
        std::optional<int> get_from_x() const {
            return origin ? std::optional<int>(origin->first) : std::nullopt;
        }
        std::optional<int> get_from_y() const {
            return origin ? std::optional<int>(origin->second) : std::nullopt;
        }
        bool has_origin() const { return origin.has_value(); }
    };

    // Abstract base class for any game board.
    template <typename T>
    class Board {
    protected:
        int rows;
        int columns;
        std::vector<std::vector<T>> board;
        int n_moves = 0;

    public:
        Board(int rows, int columns, T blank = T{})
            : rows(rows), columns(columns), board(rows, std::vector<T>(columns, blank)) {}

        virtual ~Board() = default;

        virtual bool update_board(const Move<T>& move) = 0;
        virtual bool is_win(const Player<T>& player) const = 0;
        virtual bool is_lose(const Player<T>& player) const { return false; }
        virtual bool is_draw(const Player<T>& player) const = 0;

        virtual bool game_is_over(const Player<T>& player) const {
            return is_win(player) || is_lose(player) || is_draw(player);
        }

        virtual bool undo_move(const Move<T>& move) { return false; }
        virtual std::unique_ptr<Board<T>> clone() const { return nullptr; }
        virtual std::vector<Move<T>> get_valid_moves(T symbol) const { return {}; }

        virtual std::vector<std::vector<T>> get_display_matrix() const { return board; }

        const std::vector<std::vector<T>>& get_board_matrix() const { return board; }
        int get_rows() const { return rows; }
        int get_columns() const { return columns; }
        int get_n_moves() const { return n_moves; }
        T get_cell(int x, int y) const { return board[x][y]; }

        bool in_bounds(int x, int y) const {
            return x >= 0 && x < rows && y >= 0 && y < columns;
        }
    };

    // Base Player class.
    template <typename T>
    class Player {
    protected:
        std::string name;
        T symbol;
        PlayerType type;
        const Board<T>* boardPtr = nullptr;

    public:
        Player(std::string name, T symbol, PlayerType type)
            : name(name), symbol(symbol), type(type) {}

        virtual ~Player() = default;

        std::string get_name() const { return name; }
        T get_symbol() const { return symbol; }
        PlayerType get_type() const { return type; }

        void set_board_ptr(const Board<T>* b) { boardPtr = b; }
        const Board<T>* get_board_ptr() const { return boardPtr; }

        virtual std::optional<Move<T>> choose_move() { return std::nullopt; }
    };

    // Ready-to-use random computer player.
    template <typename T>
    class RandomPlayer : public Player<T> {
    private:
        std::mt19937 rng{ std::random_device{}() };

    public:
        RandomPlayer(std::string name, T symbol)
            : Player<T>(name, symbol, PlayerType::RANDOM) {}

        std::optional<Move<T>> choose_move() override {
            const Board<T>* board = this->get_board_ptr();
            if (!board) return std::nullopt;

            std::vector<Move<T>> moves = board->get_valid_moves(this->symbol);
            if (moves.empty()) return std::nullopt;

            std::uniform_int_distribution<int> dist(0, static_cast<int>(moves.size()) - 1);
            return moves[dist(rng)];
        }
    };

    // Abstract UI interface.
    template <typename T>
    class UI {
    public:
        virtual ~UI() = default;

        virtual void display_message(const std::string& message) = 0;
        virtual void display_board_matrix(const std::vector<std::vector<T>>& matrix) const = 0;
        virtual std::array<std::shared_ptr<Player<T>>, 2> setup_players() = 0;
        virtual std::optional<Move<T>> get_human_move(const Player<T>& player) = 0;
    };

    // Standard console UI base class.
    template <typename T>
    class ConsoleUI : public UI<T> {
    protected:
        int cell_width;

        std::string prompt_player_name(const std::string& label) {
            std::string name;
            std::cout << "Enter " << label << " name: ";
            std::getline(std::cin >> std::ws, name);
            return name;
        }

        PlayerType prompt_player_type(const std::string& label) {
            std::cout << "Choose " << label << " type:\n"
                << "1. Human\n"
                << "2. Random Computer\n"
                << "3. Smart AI\n> ";
            int choice = 1;
            while (!(std::cin >> choice) || choice < 1 || choice > 3) {
                std::cin.clear();
                std::cin.ignore(std::numeric_limits<std::streamsize>::max(), '\n');
                std::cout << "Invalid choice. Enter 1, 2, or 3: ";
            }
            if (choice == 2) return PlayerType::RANDOM;
            if (choice == 3) return PlayerType::AI;
            return PlayerType::HUMAN;
        }

    public:
        ConsoleUI(int width = 3) : cell_width(width) {}

        void display_message(const std::string& message) override {
            std::cout << message << "\n";
        }

        void display_board_matrix(const std::vector<std::vector<T>>& matrix) const override {
            if (matrix.empty() || matrix[0].empty()) return;

            int rows = static_cast<int>(matrix.size());
            int cols = static_cast<int>(matrix[0].size());

            std::cout << "\n    ";
            for (int j = 0; j < cols; ++j)
                std::cout << std::setw(cell_width + 1) << j;
            std::cout << "\n   " << std::string((cell_width + 2) * cols, '-') << "\n";

            for (int i = 0; i < rows; ++i) {
                std::cout << std::setw(2) << i << " |";
                for (int j = 0; j < cols; ++j)
                    std::cout << std::setw(cell_width) << matrix[i][j] << " |";
                std::cout << "\n   " << std::string((cell_width + 2) * cols, '-') << "\n";
            }
            std::cout << std::endl;
        }
    };

    // Controls turn-taking and win/draw checking.
    template <typename T>
    class GameEngine {
    private:
        std::shared_ptr<Board<T>> boardPtr;
        std::array<std::shared_ptr<Player<T>>, 2> players;
        std::shared_ptr<UI<T>> ui;

        int current_turn = 0;
        GameStatus status = GameStatus::IN_PROGRESS;
        std::string status_message;

    public:
        GameEngine(std::shared_ptr<Board<T>> b,
            std::array<std::shared_ptr<Player<T>>, 2> p,
            std::shared_ptr<UI<T>> u = nullptr)
            : boardPtr(b), players(p), ui(u) {
            players[0]->set_board_ptr(boardPtr.get());
            players[1]->set_board_ptr(boardPtr.get());
        }

        const Board<T>& get_board() const { return *boardPtr; }
        const Player<T>& get_current_player() const { return *players[current_turn]; }
        GameStatus get_status() const { return status; }
        std::string get_status_message() const { return status_message; }

        bool submit_move(const Move<T>& move) {
            if (status != GameStatus::IN_PROGRESS) return false;
            if (!boardPtr->update_board(move)) return false;

            Player<T>& active = *players[current_turn];
            Player<T>& opponent = *players[1 - current_turn];

            if (boardPtr->is_win(active)) {
                status = GameStatus::WIN;
                status_message = active.get_name() + " wins!";
            }
            else if (boardPtr->is_lose(active)) {
                status = GameStatus::LOSE;
                status_message = opponent.get_name() + " wins!";
            }
            else if (boardPtr->is_draw(active)) {
                status = GameStatus::DRAW;
                status_message = "Draw!";
            }
            else {
                current_turn = 1 - current_turn;
            }
            return true;
        }

        bool step_ai() {
            if (status != GameStatus::IN_PROGRESS) return false;
            if (players[current_turn]->get_type() == PlayerType::HUMAN) return false;

            std::optional<Move<T>> move = players[current_turn]->choose_move();
            if (!move) return false;

            return submit_move(*move);
        }

        void run() {
            ui->display_board_matrix(boardPtr->get_display_matrix());

            while (status == GameStatus::IN_PROGRESS) {
                Player<T>& active = *players[current_turn];

                auto fetch_move = [&]() -> std::optional<Move<T>> {
                    return (active.get_type() == PlayerType::HUMAN)
                        ? ui->get_human_move(active)
                        : active.choose_move();
                    };

                std::optional<Move<T>> move = fetch_move();
                while (!move || !submit_move(*move)) {
                    ui->display_message("Invalid move. Try again.");
                    move = fetch_move();
                }

                ui->display_board_matrix(boardPtr->get_display_matrix());
            }

            ui->display_message(status_message);
        }
    };

} // namespace bgf
