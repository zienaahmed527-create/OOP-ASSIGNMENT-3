#include "SUS.h"
#include <iostream>
#include <limits>
#include <algorithm>


SUSBoard::SUSBoard() : bgf::Board<char>(3, 3, '.') {}

bool SUSBoard::update_board(const bgf::Move<char>& move) {
    int x = move.get_x();
    int y = move.get_y();
    char sym = move.get_symbol();

    if (!in_bounds(x, y) || board[x][y] != '.') return false;

    board[x][y] = sym;
    ++n_moves;

    auto isSUS = [&](int r1, int c1, int r2, int c2, int r3, int c3) {
        return board[r1][c1] == 'S' && board[r2][c2] == 'U' && board[r3][c3] == 'S';
        };

    int gained = 0;
    if (isSUS(x, 0, x, 1, x, 2)) gained++; // الصف
    if (isSUS(0, y, 1, y, 2, y)) gained++; // العمود
    if (x == y && isSUS(0, 0, 1, 1, 2, 2)) gained++; // القطر الرئيسي
    if (x + y == 2 && isSUS(0, 2, 1, 1, 2, 0)) gained++; // القطر التاني

    if (gained > 0) {
        if (sym == 'S') p1_score += gained;
        else p2_score += gained;
    }
    return true;
}

bool SUSBoard::undo_move(const bgf::Move<char>& move) {
    int x = move.get_x();
    int y = move.get_y();
    if (!in_bounds(x, y) || board[x][y] == '.') return false;

    char sym = board[x][y];

    auto isSUS = [&](int r1, int c1, int r2, int c2, int r3, int c3) {
        return board[r1][c1] == 'S' && board[r2][c2] == 'U' && board[r3][c3] == 'S';
        };

    int gained = 0;
    if (isSUS(x, 0, x, 1, x, 2)) gained++;
    if (isSUS(0, y, 1, y, 2, y)) gained++;
    if (x == y && isSUS(0, 0, 1, 1, 2, 2)) gained++;
    if (x + y == 2 && isSUS(0, 2, 1, 1, 2, 0)) gained++;

    if (gained > 0) {
        if (sym == 'S') p1_score -= gained;
        else p2_score -= gained;
    }

    board[x][y] = '.';
    --n_moves;
    return true;
}

bool SUSBoard::is_win(const bgf::Player<char>& player) const {
    if (n_moves < 9) return false;
    if (player.get_symbol() == 'S') return p1_score > p2_score;
    return p2_score > p1_score;
}

bool SUSBoard::is_lose(const bgf::Player<char>& player) const {
    if (n_moves < 9) return false;
    if (player.get_symbol() == 'S') return p1_score < p2_score;
    return p2_score < p1_score;
}

bool SUSBoard::is_draw(const bgf::Player<char>& player) const {
    if (n_moves < 9) return false;
    return p1_score == p2_score;
}

std::unique_ptr<bgf::Board<char>> SUSBoard::clone() const {
    return std::make_unique<SUSBoard>(*this);
}

std::vector<bgf::Move<char>> SUSBoard::get_valid_moves(char symbol) const {
    std::vector<bgf::Move<char>> moves;
    for (int i = 0; i < 3; i++)
        for (int j = 0; j < 3; j++)
            if (board[i][j] == '.')
                moves.emplace_back(i, j, symbol);
    return moves;
}


SUSMinimaxPlayer::SUSMinimaxPlayer(std::string name, char symbol)
    : bgf::Player<char>(std::move(name), symbol, bgf::PlayerType::AI) {}

char SUSMinimaxPlayer::opponent_symbol() const {
    return (this->symbol == 'S') ? 'U' : 'S';
}

int SUSMinimaxPlayer::minimax(bgf::Board<char>& sim_board, int depth, bool is_maximizing) const {
    bgf::Player<char> self_probe(this->name, this->symbol, bgf::PlayerType::AI);
    bgf::Player<char> opp_probe("Opponent", opponent_symbol(), bgf::PlayerType::HUMAN);

    if (sim_board.is_win(self_probe)) return 10 - depth;
    if (sim_board.is_win(opp_probe)) return depth - 10;
    if (sim_board.is_draw(self_probe)) return 0;

    if (is_maximizing) {
        int best = std::numeric_limits<int>::min();
        for (const auto& move : sim_board.get_valid_moves(this->symbol)) {
            sim_board.update_board(move);
            best = std::max(best, minimax(sim_board, depth + 1, false));
            sim_board.undo_move(move);
        }
        return best;
    }
    else {
        int best = std::numeric_limits<int>::max();
        for (const auto& move : sim_board.get_valid_moves(opponent_symbol())) {
            sim_board.update_board(move);
            best = std::min(best, minimax(sim_board, depth + 1, true));
            sim_board.undo_move(move);
        }
        return best;
    }
}

std::optional<bgf::Move<char>> SUSMinimaxPlayer::choose_move() {
    const bgf::Board<char>* board = this->get_board_ptr();
    if (!board) return std::nullopt;

    std::unique_ptr<bgf::Board<char>> sim_board = board->clone();
    if (!sim_board) return std::nullopt;

    auto candidates = sim_board->get_valid_moves(this->symbol);
    if (candidates.empty()) return std::nullopt;

    int best_score = std::numeric_limits<int>::min();
    std::optional<bgf::Move<char>> best_move;

    for (const auto& move : candidates) {
        sim_board->update_board(move);
        int score = minimax(*sim_board, 0, false);
        sim_board->undo_move(move);

        if (score > best_score) {
            best_score = score;
            best_move = move;
        }
    }
    return best_move;
}

// ================== SUSUI ==================

SUSUI::SUSUI() : bgf::ConsoleUI<char>(3) {}

std::array<std::shared_ptr<bgf::Player<char>>, 2> SUSUI::setup_players() {
    auto create = [this](const std::string& label, char sym) -> std::shared_ptr<bgf::Player<char>> {
        std::string name = prompt_player_name(label);
        bgf::PlayerType type = prompt_player_type(label);
        switch (type) {
        case bgf::PlayerType::RANDOM:
            return std::make_shared<bgf::RandomPlayer<char>>(name, sym);
        case bgf::PlayerType::AI:
            return std::make_shared<SUSMinimaxPlayer>(name, sym);
        case bgf::PlayerType::HUMAN:
        default:
            return std::make_shared<bgf::Player<char>>(name, sym, bgf::PlayerType::HUMAN);
        }
        };
    return { create("Player 1 (S)", 'S'), create("Player 2 (U)", 'U') };
}

std::optional<bgf::Move<char>> SUSUI::get_human_move(const bgf::Player<char>& player) {
    int x, y;
    std::cout << "\n" << player.get_name() << " (" << player.get_symbol() << "), enter row and col: ";
    std::cin >> x >> y;
    return bgf::Move<char>(x, y, player.get_symbol());
}