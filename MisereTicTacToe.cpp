#include "MisereTicTacToe.h"

using namespace std;
using namespace bgf;

// ==================== MisereBoard ====================

MisereBoard::MisereBoard() : Board<char>(3, 3, BLANK) {}

bool MisereBoard::has_three_in_a_row(char sym) const {
    for (int i = 0; i < 3; ++i) {
        if (board[i][0] == sym && board[i][1] == sym && board[i][2] == sym)
            return true;
        if (board[0][i] == sym && board[1][i] == sym && board[2][i] == sym)
            return true;
    }
    if (board[0][0] == sym && board[1][1] == sym && board[2][2] == sym)
        return true;
    if (board[0][2] == sym && board[1][1] == sym && board[2][0] == sym)
        return true;

    return false;
}

bool MisereBoard::update_board(const Move<char>& move) {
    int x = move.get_x();
    int y = move.get_y();
    char sym = move.get_symbol();

    if (!in_bounds(x, y)) return false;
    if (sym == BLANK) return false;
    if (board[x][y] != BLANK) return false;

    board[x][y] = sym;
    ++n_moves;
    return true;
}

bool MisereBoard::undo_move(const Move<char>& move) {
    int x = move.get_x();
    int y = move.get_y();
    if (!in_bounds(x, y)) return false;
    if (board[x][y] == BLANK) return false;

    board[x][y] = BLANK;
    --n_moves;
    return true;
}

bool MisereBoard::is_win(const Player<char>& /*player*/) const {
    return false;
}

bool MisereBoard::is_lose(const Player<char>& player) const {
    return has_three_in_a_row(player.get_symbol());
}

bool MisereBoard::is_draw(const Player<char>& player) const {
    if (is_lose(player)) return false;
    return n_moves >= rows * columns;
}

unique_ptr<Board<char>> MisereBoard::clone() const {
    auto copy = make_unique<MisereBoard>();
    copy->board = this->board;
    copy->n_moves = this->n_moves;
    return copy;
}

vector<Move<char>> MisereBoard::get_valid_moves(char symbol) const {
    vector<Move<char>> moves;
    for (int i = 0; i < rows; ++i) {
        for (int j = 0; j < columns; ++j) {
            if (board[i][j] == BLANK) {
                moves.emplace_back(i, j, symbol);
            }
        }
    }
    return moves;
}

// ==================== MisereAIPlayer (Smart Minimax + Alpha-Beta + Move Ordering) ====================

MisereAIPlayer::MisereAIPlayer(string name, char symbol, char opp_symbol)
    : Player<char>(move(name), symbol, PlayerType::AI),
      opponent_symbol(opp_symbol) {}

int MisereAIPlayer::evaluate_heuristic(const MisereBoard& b) const {
    // In Misere Tic-Tac-Toe, having two-in-a-row with an open third is dangerous for that player,
    // while avoiding center/dangerous lines keeps options safe.
    int score = 0;
    const auto& mat = b.get_board_matrix();

    auto eval_line = [&](char a, char c, char d) {
        int me_cnt = (a == symbol) + (c == symbol) + (d == symbol);
        int opp_cnt = (a == opponent_symbol) + (c == opponent_symbol) + (d == opponent_symbol);
        int empty_cnt = (a == '.') + (c == '.') + (d == '.');

        if (me_cnt == 2 && empty_cnt == 1) score -= 15;
        if (opp_cnt == 2 && empty_cnt == 1) score += 15;
    };

    for (int i = 0; i < 3; ++i) {
        eval_line(mat[i][0], mat[i][1], mat[i][2]);
        eval_line(mat[0][i], mat[1][i], mat[2][i]);
    }
    eval_line(mat[0][0], mat[1][1], mat[2][2]);
    eval_line(mat[0][2], mat[1][1], mat[2][0]);
    return score;
}

vector<Move<char>> MisereAIPlayer::order_moves(MisereBoard& b, char sym) const {
    auto moves = b.get_valid_moves(sym);
    Player<char> self_p("self", sym, PlayerType::AI);

    // Prioritize safe moves that do NOT immediately lose the game
    stable_sort(moves.begin(), moves.end(), [&](const Move<char>& m1, const Move<char>& m2) {
        b.update_board(m1);
        bool lose1 = b.is_lose(self_p);
        b.undo_move(m1);

        b.update_board(m2);
        bool lose2 = b.is_lose(self_p);
        b.undo_move(m2);

        if (lose1 != lose2) return !lose1; // Safe moves first
        // Prefer edges/corners over center (center creates 4 losing lines in Misere!)
        int d1 = abs(m1.get_x() - 1) + abs(m1.get_y() - 1);
        int d2 = abs(m2.get_x() - 1) + abs(m2.get_y() - 1);
        return d1 > d2;
    });

    return moves;
}

int MisereAIPlayer::minimax(MisereBoard& b, int depth, bool is_maximizing, int alpha, int beta) {
    char current_sym = is_maximizing ? this->symbol : opponent_symbol;
    char prev_sym = is_maximizing ? opponent_symbol : this->symbol;

    Player<char> temp_prev("prev", prev_sym, PlayerType::HUMAN);
    if (b.is_lose(temp_prev)) {
        // Previous player completed 3-in-a-row -> they LOST.
        return is_maximizing ? (1000 - depth * 10) : (-1000 + depth * 10);
    }

    auto valid_moves = order_moves(b, current_sym);
    if (valid_moves.empty()) {
        return 0; // Draw
    }

    if (is_maximizing) {
        int best = numeric_limits<int>::min();
        for (const auto& m : valid_moves) {
            b.update_board(m);
            int score = minimax(b, depth + 1, false, alpha, beta);
            b.undo_move(m);
            best = max(best, score);
            alpha = max(alpha, best);
            if (beta <= alpha) break;
        }
        return best;
    } else {
        int best = numeric_limits<int>::max();
        for (const auto& m : valid_moves) {
            b.update_board(m);
            int score = minimax(b, depth + 1, true, alpha, beta);
            b.undo_move(m);
            best = min(best, score);
            beta = min(beta, best);
            if (beta <= alpha) break;
        }
        return best;
    }
}

optional<Move<char>> MisereAIPlayer::choose_move() {
    const auto* base_board = dynamic_cast<const MisereBoard*>(this->get_board_ptr());
    if (!base_board) return nullopt;

    auto cloned = base_board->clone();
    auto* sim_board = dynamic_cast<MisereBoard*>(cloned.get());
    if (!sim_board) return nullopt;

    auto moves = order_moves(*sim_board, this->symbol);
    if (moves.empty()) return nullopt;

    cout << "[Smart AI - " << this->name << "] thinking...\n";

    int best_score = numeric_limits<int>::min();
    Move<char> best_move = moves.front();

    for (const auto& m : moves) {
        sim_board->update_board(m);
        int score = minimax(*sim_board, 0, false,
                            numeric_limits<int>::min(),
                            numeric_limits<int>::max());
        // Add tiny heuristic tie-breaker
        score += evaluate_heuristic(*sim_board);
        sim_board->undo_move(m);

        if (score > best_score) {
            best_score = score;
            best_move = m;
        }
    }

    cout << "[Smart AI - " << this->name << "] plays ("
         << best_move.get_x() << ", " << best_move.get_y() << ")\n";
    return best_move;
}

// ==================== MisereUI ====================

MisereUI::MisereUI() : ConsoleUI<char>(3) {}

void MisereUI::display_welcome() const {
    cout << "\n=============================================\n"
         << "      MISERE TIC-TAC-TOE (INVERSE 3x3)       \n"
         << "=============================================\n"
         << "Rule: Avoid making 3-in-a-row! If you make\n"
         << "      3 of your marks in a line, YOU LOSE.\n"
         << "=============================================\n\n";
}

void MisereUI::display_board_matrix(const vector<vector<char>>& matrix) const {
    if (matrix.empty() || matrix[0].empty()) return;

    cout << "\n       0     1     2\n";
    cout << "    +-----+-----+-----+\n";
    for (int i = 0; i < 3; ++i) {
        cout << "  " << i << " |";
        for (int j = 0; j < 3; ++j) {
            char cell = matrix[i][j];
            cout << "  " << cell << "  |";
        }
        cout << "\n     +-----+-----+-----+\n";
    }
    cout << "\n";
}

optional<Move<char>> MisereUI::get_human_move(const Player<char>& player) {
    int x = -1, y = -1;
    cout << ">> " << player.get_name() << " [" << player.get_symbol()
         << "], enter row (0-2) and column (0-2): ";
    if (!(cin >> x >> y)) {
        cin.clear();
        cin.ignore(numeric_limits<streamsize>::max(), '\n');
        return nullopt;
    }
    return Move<char>(x, y, player.get_symbol());
}

array<shared_ptr<Player<char>>, 2> MisereUI::setup_players() {
    display_welcome();
    array<char, 2> syms{ 'X', 'O' };
    array<shared_ptr<Player<char>>, 2> players;

    for (int i = 0; i < 2; ++i) {
        string label = "Player " + to_string(i + 1) + " (" + syms[i] + ")";
        string name = prompt_player_name(label);
        PlayerType ptype = prompt_player_type(label);

        if (ptype == PlayerType::RANDOM) {
            players[i] = make_shared<RandomPlayer<char>>(name, syms[i]);
        } else if (ptype == PlayerType::AI) {
            char opp = syms[1 - i];
            players[i] = make_shared<MisereAIPlayer>(name, syms[i], opp);
        } else {
            players[i] = make_shared<Player<char>>(name, syms[i], PlayerType::HUMAN);
        }
        cout << "---------------------------------------------\n";
    }
    return players;
}
