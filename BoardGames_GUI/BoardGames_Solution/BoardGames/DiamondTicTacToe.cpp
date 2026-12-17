#include "DiamondTicTacToe.h"

using namespace std;
using namespace bgf;

// ==================== DiamondBoard ====================

DiamondBoard::DiamondBoard() : Board<char>(5, 5, OUTSIDE) {
    init_diamond();
}

bool DiamondBoard::is_diamond_cell(int r, int c) {
    return (abs(r - 2) + abs(c - 2)) <= 2;
}

void DiamondBoard::init_diamond() {
    for (int r = 0; r < rows; ++r) {
        for (int c = 0; c < columns; ++c) {
            board[r][c] = is_diamond_cell(r, c) ? BLANK : OUTSIDE;
        }
    }
    n_moves = 0;
}

bool DiamondBoard::shares_at_most_one_cell(const CompletedLine& a, const CompletedLine& b) {
    int shared = 0;
    for (const auto& ca : a.cells) {
        for (const auto& cb : b.cells) {
            if (ca == cb) ++shared;
        }
    }
    return shared <= 1;
}

vector<CompletedLine> DiamondBoard::find_lines_of_length(char sym, int target_len) const {
    vector<CompletedLine> results;
    const array<pair<LineDirection, pair<int, int>>, 4> dirs = {{
        {LineDirection::HORIZONTAL, {0, 1}},
        {LineDirection::VERTICAL,   {1, 0}},
        {LineDirection::MAIN_DIAG,  {1, 1}},
        {LineDirection::ANTI_DIAG,  {1, -1}}
    }};

    for (int r = 0; r < rows; ++r) {
        for (int c = 0; c < columns; ++c) {
            if (!is_diamond_cell(r, c) || board[r][c] != sym) continue;

            for (const auto& [dir, delta] : dirs) {
                int dr = delta.first;
                int dc = delta.second;

                int prev_r = r - dr;
                int prev_c = c - dc;
                if (in_bounds(prev_r, prev_c) && is_diamond_cell(prev_r, prev_c) &&
                    board[prev_r][prev_c] == sym) {
                    continue;
                }

                vector<pair<int, int>> run;
                int cur_r = r, cur_c = c;
                while (in_bounds(cur_r, cur_c) && is_diamond_cell(cur_r, cur_c) &&
                       board[cur_r][cur_c] == sym) {
                    run.emplace_back(cur_r, cur_c);
                    cur_r += dr;
                    cur_c += dc;
                }

                int run_len = static_cast<int>(run.size());
                if (run_len >= target_len) {
                    for (int start = 0; start + target_len <= run_len; ++start) {
                        vector<pair<int, int>> seg(
                            run.begin() + start,
                            run.begin() + start + target_len
                        );
                        results.push_back(CompletedLine{target_len, dir, move(seg)});
                    }
                }
            }
        }
    }
    return results;
}

bool DiamondBoard::update_board(const Move<char>& move) {
    int x = move.get_x();
    int y = move.get_y();
    char sym = move.get_symbol();

    if (!in_bounds(x, y)) return false;
    if (!is_diamond_cell(x, y)) return false;
    if (sym == BLANK || sym == OUTSIDE) return false;
    if (board[x][y] != BLANK) return false;

    board[x][y] = sym;
    ++n_moves;
    return true;
}

bool DiamondBoard::undo_move(const Move<char>& move) {
    int x = move.get_x();
    int y = move.get_y();
    if (!in_bounds(x, y) || !is_diamond_cell(x, y)) return false;
    if (board[x][y] == BLANK) return false;

    board[x][y] = BLANK;
    --n_moves;
    return true;
}

bool DiamondBoard::is_win(const Player<char>& player) const {
    char sym = player.get_symbol();
    auto lines3 = find_lines_of_length(sym, 3);
    auto lines4 = find_lines_of_length(sym, 4);

    for (const auto& l3 : lines3) {
        for (const auto& l4 : lines4) {
            if (l3.dir != l4.dir && shares_at_most_one_cell(l3, l4)) {
                return true;
            }
        }
    }
    return false;
}

bool DiamondBoard::is_draw(const Player<char>& player) const {
    if (is_win(player)) return false;
    return n_moves >= 13;
}

unique_ptr<Board<char>> DiamondBoard::clone() const {
    auto copy = make_unique<DiamondBoard>();
    copy->board = this->board;
    copy->n_moves = this->n_moves;
    return copy;
}

vector<Move<char>> DiamondBoard::get_valid_moves(char symbol) const {
    vector<Move<char>> moves;
    for (int i = 0; i < rows; ++i) {
        for (int j = 0; j < columns; ++j) {
            if (is_diamond_cell(i, j) && board[i][j] == BLANK) {
                moves.emplace_back(i, j, symbol);
            }
        }
    }
    return moves;
}

vector<vector<char>> DiamondBoard::get_display_matrix() const {
    return board;
}

// ==================== DiamondAIPlayer (Smart Tactical Minimax + Alpha-Beta) ====================

DiamondAIPlayer::DiamondAIPlayer(string name, char symbol, char opp_symbol)
    : Player<char>(move(name), symbol, PlayerType::AI),
      opponent_symbol(opp_symbol) {}

int DiamondAIPlayer::evaluate_player_potential(const DiamondBoard& b, char sym) const {
    int score = 0;
    const auto& mat = b.get_board_matrix();

    // 1. Reward already-completed lines of length 3 and 4 in distinct directions
    auto l3 = b.find_lines_of_length(sym, 3);
    auto l4 = b.find_lines_of_length(sym, 4);
    score += static_cast<int>(l3.size()) * 90;
    score += static_cast<int>(l4.size()) * 220;

    // Bonus if player already has lines in multiple distinct directions
    bool dirs_used[4] = {false, false, false, false};
    for (const auto& line : l3) dirs_used[static_cast<int>(line.dir)] = true;
    for (const auto& line : l4) dirs_used[static_cast<int>(line.dir)] = true;
    int distinct_dirs = dirs_used[0] + dirs_used[1] + dirs_used[2] + dirs_used[3];
    if (distinct_dirs >= 2) score += 150;

    // 2. Scan all playable 3-cell and 4-cell windows inside the diamond
    const array<pair<int, int>, 4> dirs = {{
        {0, 1}, {1, 0}, {1, 1}, {1, -1}
    }};

    for (int r = 0; r < 5; ++r) {
        for (int c = 0; c < 5; ++c) {
            if (!DiamondBoard::is_diamond_cell(r, c)) continue;

            for (const auto& [dr, dc] : dirs) {
                // Check 4-cell window
                int own4 = 0, opp4 = 0;
                bool valid4 = true;
                for (int k = 0; k < 4; ++k) {
                    int nr = r + k * dr;
                    int nc = c + k * dc;
                    if (!b.in_bounds(nr, nc) || !DiamondBoard::is_diamond_cell(nr, nc)) {
                        valid4 = false;
                        break;
                    }
                    if (mat[nr][nc] == sym) ++own4;
                    else if (mat[nr][nc] != '.') ++opp4;
                }
                if (valid4 && opp4 == 0 && own4 > 0) {
                    if (own4 == 3) score += 110;
                    else if (own4 == 2) score += 30;
                    else if (own4 == 1) score += 6;
                }

                // Check 3-cell window
                int own3 = 0, opp3 = 0;
                bool valid3 = true;
                for (int k = 0; k < 3; ++k) {
                    int nr = r + k * dr;
                    int nc = c + k * dc;
                    if (!b.in_bounds(nr, nc) || !DiamondBoard::is_diamond_cell(nr, nc)) {
                        valid3 = false;
                        break;
                    }
                    if (mat[nr][nc] == sym) ++own3;
                    else if (mat[nr][nc] != '.') ++opp3;
                }
                if (valid3 && opp3 == 0 && own3 > 0) {
                    if (own3 == 2) score += 35;
                    else if (own3 == 1) score += 8;
                }
            }
        }
    }

    // 3. Central control bonus (center (2,2) participates in 4 directions!)
    if (mat[2][2] == sym) score += 45;
    if (mat[2][1] == sym) score += 15;
    if (mat[2][3] == sym) score += 15;
    if (mat[1][2] == sym) score += 15;
    if (mat[3][2] == sym) score += 15;

    return score;
}

int DiamondAIPlayer::evaluate_board(const DiamondBoard& b) const {
    Player<char> me_p("me", this->symbol, PlayerType::AI);
    Player<char> opp_p("opp", opponent_symbol, PlayerType::AI);

    if (b.is_win(me_p)) return 100000;
    if (b.is_win(opp_p)) return -100000;

    return evaluate_player_potential(b, this->symbol) -
           evaluate_player_potential(b, opponent_symbol);
}

vector<Move<char>> DiamondAIPlayer::order_moves(DiamondBoard& b, char sym) const {
    auto moves = b.get_valid_moves(sym);
    char opp = (sym == this->symbol) ? opponent_symbol : this->symbol;
    Player<char> self_p("self", sym, PlayerType::AI);
    Player<char> opp_p("opp", opp, PlayerType::AI);

    // Order moves: Immediate wins -> Immediate blocks -> Center-closest cells
    stable_sort(moves.begin(), moves.end(), [&](const Move<char>& m1, const Move<char>& m2) {
        b.update_board(m1);
        bool win1 = b.is_win(self_p);
        b.undo_move(m1);

        b.update_board(m2);
        bool win2 = b.is_win(self_p);
        b.undo_move(m2);

        if (win1 != win2) return win1;

        Move<char> opp_m1(m1.get_x(), m1.get_y(), opp);
        b.update_board(opp_m1);
        bool block1 = b.is_win(opp_p);
        b.undo_move(opp_m1);

        Move<char> opp_m2(m2.get_x(), m2.get_y(), opp);
        b.update_board(opp_m2);
        bool block2 = b.is_win(opp_p);
        b.undo_move(opp_m2);

        if (block1 != block2) return block1;

        int dist1 = abs(m1.get_x() - 2) + abs(m1.get_y() - 2);
        int dist2 = abs(m2.get_x() - 2) + abs(m2.get_y() - 2);
        return dist1 < dist2;
    });

    return moves;
}

int DiamondAIPlayer::minimax(DiamondBoard& b, int depth, int max_depth, bool is_max, int alpha, int beta) {
    Player<char> me_p("me", this->symbol, PlayerType::AI);
    Player<char> opp_p("opp", opponent_symbol, PlayerType::AI);

    if (b.is_win(me_p)) return 100000 - depth * 50;
    if (b.is_win(opp_p)) return -100000 + depth * 50;
    if (b.is_draw(me_p) || depth >= max_depth) {
        return evaluate_board(b);
    }

    char turn_sym = is_max ? this->symbol : opponent_symbol;
    auto moves = order_moves(b, turn_sym);
    if (moves.empty()) return evaluate_board(b);

    if (is_max) {
        int best = numeric_limits<int>::min();
        for (const auto& m : moves) {
            b.update_board(m);
            int val = minimax(b, depth + 1, max_depth, false, alpha, beta);
            b.undo_move(m);
            best = max(best, val);
            alpha = max(alpha, best);
            if (beta <= alpha) break;
        }
        return best;
    } else {
        int best = numeric_limits<int>::max();
        for (const auto& m : moves) {
            b.update_board(m);
            int val = minimax(b, depth + 1, max_depth, true, alpha, beta);
            b.undo_move(m);
            best = min(best, val);
            beta = min(beta, best);
            if (beta <= alpha) break;
        }
        return best;
    }
}

optional<Move<char>> DiamondAIPlayer::choose_move() {
    const auto* base_board = dynamic_cast<const DiamondBoard*>(this->get_board_ptr());
    if (!base_board) return nullopt;

    auto cloned = base_board->clone();
    auto* sim_board = dynamic_cast<DiamondBoard*>(cloned.get());
    if (!sim_board) return nullopt;

    auto moves = order_moves(*sim_board, this->symbol);
    if (moves.empty()) return nullopt;

    cout << "[Smart AI - " << this->name << "] analyzing diamond lines...\n";

    // Adaptive search depth: deeper search as board fills up (up to full endgame solve!)
    int remaining = static_cast<int>(moves.size());
    int search_depth = (remaining <= 8) ? remaining : 4;   // 4 keeps the GUI responsive (6 took ~5 s)

    int best_score = numeric_limits<int>::min();
    Move<char> best_move = moves.front();

    for (const auto& m : moves) {
        sim_board->update_board(m);
        int score = minimax(*sim_board, 0, search_depth, false,
                            numeric_limits<int>::min(),
                            numeric_limits<int>::max());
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

// ==================== DiamondUI ====================

DiamondUI::DiamondUI() : ConsoleUI<char>(3) {}

void DiamondUI::display_welcome() const {
    cout << "\n ===================================================\n"
         << "             DIAMOND TIC-TAC-TOE (5x5)             \n"
         << "===================================================\n"
         << "Rule: Win by completing BOTH a 3-in-a-row AND a\n"
         << "      4-in-a-row in DIFFERENT directions at once\n"
         << "      (they may share at most 1 common mark).\n"
         << "===================================================\n\n";
}

void DiamondUI::display_board_matrix(const vector<vector<char>>& matrix) const {
    if (matrix.empty() || matrix[0].empty()) return;

    cout << "\n        0     1     2     3     4\n";
    cout << "                  +-----+\n";

    for (int r = 0; r < 5; ++r) {
        cout << "  " << r << "   ";
        for (int c = 0; c < 5; ++c) {
            if (DiamondBoard::is_diamond_cell(r, c)) {
                cout << "|  " << matrix[r][c] << "  ";
                if (c == 4 || !DiamondBoard::is_diamond_cell(r, c + 1)) {
                    cout << "|";
                }
            } else {
                cout << "      ";
            }
        }
        cout << "\n";

        if (r == 0 || r == 3) {
            cout << "            +-----+-----+-----+\n";
        } else if (r == 1 || r == 2) {
            cout << "      +-----+-----+-----+-----+-----+\n";
        } else if (r == 4) {
            cout << "                  +-----+\n";
        }
    }
    cout << "\n";
}

optional<Move<char>> DiamondUI::get_human_move(const Player<char>& player) {
    int x = -1, y = -1;
    cout << ">> " << player.get_name() << " [" << player.get_symbol()
         << "], enter row and column inside diamond (e.g., 2 2): ";
    if (!(cin >> x >> y)) {
        cin.clear();
        cin.ignore(numeric_limits<streamsize>::max(), '\n');
        return nullopt;
    }
    return Move<char>(x, y, player.get_symbol());
}

array<shared_ptr<Player<char>>, 2> DiamondUI::setup_players() {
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
            players[i] = make_shared<DiamondAIPlayer>(name, syms[i], opp);
        } else {
            players[i] = make_shared<Player<char>>(name, syms[i], PlayerType::HUMAN);
        }
        cout << "---------------------------------------------------\n";
    }
    return players;
}
