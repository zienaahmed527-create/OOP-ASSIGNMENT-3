#include "FourInARow.h"
#include <iostream>
#include <limits>
#include <algorithm>


FourInARowBoard::FourInARowBoard() : bgf::Board<char>(6, 7, '.') {}

bool FourInARowBoard::update_board(const bgf::Move<char>& move) {
    int col = move.get_y();
    char sym = move.get_symbol();
    if (col < 0 || col >= 7) return false;

    int row = -1;
    for (int r = 5; r >= 0; --r) {
        if (board[r][col] == '.') {
            row = r;
            break;
        }
    }
    if (row == -1) return false; 

    board[row][col] = sym;
    ++n_moves;
    return true;
}

bool FourInARowBoard::is_win(const bgf::Player<char>& player) const {
    char s = player.get_symbol();
    int dr[4] = { 0, 1, 1, 1 };
    int dc[4] = { 1, 0, 1, -1 };

    for (int r = 0; r < 6; r++) {
        for (int c = 0; c < 7; c++) {
            if (board[r][c] != s) continue;
            for (int d = 0; d < 4; d++) {
                int count = 1;
                for (int k = 1; k < 4; k++) {
                    int nr = r + dr[d] * k;
                    int nc = c + dc[d] * k;
                    if (nr < 0 || nr >= 6 || nc < 0 || nc >= 7) break;
                    if (board[nr][nc] == s) count++;
                    else break;
                }
                if (count == 4) return true;
            }
        }
    }
    return false;
}

bool FourInARowBoard::is_draw(const bgf::Player<char>& player) const {
    return n_moves == 42 && !is_win(player);
}

bool FourInARowBoard::undo_move(const bgf::Move<char>& move) {
    int x = move.get_x();
    int y = move.get_y();
    if (!in_bounds(x, y) || board[x][y] == '.') return false;
    board[x][y] = '.';
    --n_moves;
    return true;
}

std::unique_ptr<bgf::Board<char>> FourInARowBoard::clone() const {
    return std::make_unique<FourInARowBoard>(*this);
}

std::vector<bgf::Move<char>> FourInARowBoard::get_valid_moves(char symbol) const {
    std::vector<bgf::Move<char>> moves;
    for (int c = 0; c < 7; c++) {
        for (int r = 5; r >= 0; --r) {
            if (board[r][c] == '.') {
                moves.emplace_back(r, c, symbol); 
                break;
            }
        }
    }
    return moves;
}


FourInARowMinimaxPlayer::FourInARowMinimaxPlayer(std::string name, char symbol)
    : bgf::Player<char>(std::move(name), symbol, bgf::PlayerType::AI) {}

char FourInARowMinimaxPlayer::opponent_symbol() const {
    return (this->symbol == 'X') ? 'O' : 'X';
}

int FourInARowMinimaxPlayer::evaluate(const bgf::Board<char>& sim_board, char my_sym, char opp_sym) const {
    const auto& mat = sim_board.get_board_matrix();
    int score = 0;

    for (int r = 0; r < 6; r++) {
        if (mat[r][3] == my_sym) score += 3;
        else if (mat[r][3] == opp_sym) score -= 3;
    }

    int dr[4] = { 0, 1, 1, 1 };
    int dc[4] = { 1, 0, 1, -1 };

    for (int r = 0; r < 6; r++) {
        for (int c = 0; c < 7; c++) {
            for (int d = 0; d < 4; d++) {
                int mr = r + dr[d] * 3;
                int mc = c + dc[d] * 3;
                if (mr < 0 || mr >= 6 || mc < 0 || mc >= 7) continue;

                int my = 0, opp = 0, empty = 0;
                for (int k = 0; k < 4; k++) {
                    char cell = mat[r + dr[d] * k][c + dc[d] * k];
                    if (cell == my_sym) my++;
                    else if (cell == opp_sym) opp++;
                    else empty++;
                }

                if (my == 4) score += 100000;
                else if (my == 3 && empty == 1) score += 50;
                else if (my == 2 && empty == 2) score += 10;

                if (opp == 4) score -= 100000;
                else if (opp == 3 && empty == 1) score -= 50;
                else if (opp == 2 && empty == 2) score -= 10;
            }
        }
    }
    return score;
}

int FourInARowMinimaxPlayer::minimax(bgf::Board<char>& sim_board, int depth, int alpha, int beta, bool is_maximizing) const {
    bgf::Player<char> self_probe(this->name, this->symbol, bgf::PlayerType::AI);
    bgf::Player<char> opp_probe("Opponent", opponent_symbol(), bgf::PlayerType::HUMAN);

    if (sim_board.is_win(self_probe)) return 100000 + depth;
    if (sim_board.is_win(opp_probe)) return -100000 - depth;
    if (sim_board.is_draw(self_probe) || depth == 0)
        return evaluate(sim_board, this->symbol, opponent_symbol());

    if (is_maximizing) {
        int best = std::numeric_limits<int>::min();
        for (const auto& move : sim_board.get_valid_moves(this->symbol)) {
            sim_board.update_board(move);
            best = std::max(best, minimax(sim_board, depth - 1, alpha, beta, false));
            sim_board.undo_move(move);
            alpha = std::max(alpha, best);
            if (beta <= alpha) break; 
        }
        return best;
    }
    else {
        int best = std::numeric_limits<int>::max();
        for (const auto& move : sim_board.get_valid_moves(opponent_symbol())) {
            sim_board.update_board(move);
            best = std::min(best, minimax(sim_board, depth - 1, alpha, beta, true));
            sim_board.undo_move(move);
            beta = std::min(beta, best);
            if (beta <= alpha) break;
        }
        return best;
    }
}

std::optional<bgf::Move<char>> FourInARowMinimaxPlayer::choose_move() {
    const bgf::Board<char>* board = this->get_board_ptr();
    if (!board) return std::nullopt;

    std::unique_ptr<bgf::Board<char>> sim_board = board->clone();
    if (!sim_board) return std::nullopt;

    auto candidates = sim_board->get_valid_moves(this->symbol);
    if (candidates.empty()) return std::nullopt;

    const int SEARCH_DEPTH = 5;
    int best_score = std::numeric_limits<int>::min();
    std::optional<bgf::Move<char>> best_move;

    for (const auto& move : candidates) {
        sim_board->update_board(move);
        int score = minimax(*sim_board, SEARCH_DEPTH - 1,
            std::numeric_limits<int>::min(),
            std::numeric_limits<int>::max(), false);
        sim_board->undo_move(move);

        if (score > best_score) {
            best_score = score;
            best_move = move;
        }
    }
    return best_move;
}


FourInARowUI::FourInARowUI() : bgf::ConsoleUI<char>(3) {}

std::array<std::shared_ptr<bgf::Player<char>>, 2> FourInARowUI::setup_players() {
    auto create = [this](const std::string& label, char sym) -> std::shared_ptr<bgf::Player<char>> {
        std::string name = prompt_player_name(label);
        bgf::PlayerType type = prompt_player_type(label);
        switch (type) {
        case bgf::PlayerType::RANDOM:
            return std::make_shared<bgf::RandomPlayer<char>>(name, sym);
        case bgf::PlayerType::AI:
            return std::make_shared<FourInARowMinimaxPlayer>(name, sym);
        case bgf::PlayerType::HUMAN:
        default:
            return std::make_shared<bgf::Player<char>>(name, sym, bgf::PlayerType::HUMAN);
        }
        };
    return { create("Player 1 (X)", 'X'), create("Player 2 (O)", 'O') };
}

std::optional<bgf::Move<char>> FourInARowUI::get_human_move(const bgf::Player<char>& player) {
    int col;
    std::cout << "\n" << player.get_name() << " (" << player.get_symbol() << "), enter column (0-6): ";
    std::cin >> col;
    return bgf::Move<char>(0, col, player.get_symbol()); 
}