#include "ObstaclesGame.h"
#include <algorithm>
#include <cstdlib>
#include <iostream>
#include <limits>

using namespace std;
using namespace bgf;



ObstaclesBoard::ObstaclesBoard()
    : Board<char>(6, 6, '.'), rng(random_device{}()) {}

void ObstaclesBoard::add_random_obstacles() {
    vector<pair<int, int>> empty_cells;

    for (int r = 0; r < rows; ++r) {
        for (int c = 0; c < columns; ++c) {
            if (board[r][c] == '.') {
                empty_cells.push_back({ r, c });
            }
        }
    }

   
    shuffle(empty_cells.begin(), empty_cells.end(), rng);

    
    int obstacles_to_add = min(2, static_cast<int>(empty_cells.size()));
    for (int i = 0; i < obstacles_to_add; ++i) {
        int r = empty_cells[i].first;
        int c = empty_cells[i].second;
        board[r][c] = '#';
    }
}

bool ObstaclesBoard::update_board(const Move<char>& move) {
    int r = move.get_x();
    int c = move.get_y();
    char sym = move.get_symbol();

    if (!in_bounds(r, c)) return false;
    if (board[r][c] != '.') return false;
    if (sym != 'X' && sym != 'O') return false;

   
    board[r][c] = sym;
    ++n_moves;
    ++moves_in_round;

    
    if (moves_in_round == 2) {
        add_random_obstacles();
        moves_in_round = 0;
    }

    return true;
}

bool ObstaclesBoard::has_four(char symbol) const {
  
    for (int r = 0; r < rows; ++r) {
        for (int c = 0; c <= columns - 4; ++c) {
            if (board[r][c] == symbol &&
                board[r][c + 1] == symbol &&
                board[r][c + 2] == symbol &&
                board[r][c + 3] == symbol) {
                return true;
            }
        }
    }

    
    for (int r = 0; r <= rows - 4; ++r) {
        for (int c = 0; c < columns; ++c) {
            if (board[r][c] == symbol &&
                board[r + 1][c] == symbol &&
                board[r + 2][c] == symbol &&
                board[r + 3][c] == symbol) {
                return true;
            }
        }
    }


    for (int r = 0; r <= rows - 4; ++r) {
        for (int c = 0; c <= columns - 4; ++c) {
            if (board[r][c] == symbol &&
                board[r + 1][c + 1] == symbol &&
                board[r + 2][c + 2] == symbol &&
                board[r + 3][c + 3] == symbol) {
                return true;
            }
        }
    }

    
    for (int r = 0; r <= rows - 4; ++r) {
        for (int c = 3; c < columns; ++c) {
            if (board[r][c] == symbol &&
                board[r + 1][c - 1] == symbol &&
                board[r + 2][c - 2] == symbol &&
                board[r + 3][c - 3] == symbol) {
                return true;
            }
        }
    }

    return false;
}

bool ObstaclesBoard::is_win(const Player<char>& player) const {
    return has_four(player.get_symbol());
}

bool ObstaclesBoard::is_draw(const Player<char>&) const {
    
    for (int r = 0; r < rows; ++r) {
        for (int c = 0; c < columns; ++c) {
            if (board[r][c] == '.') return false;
        }
    }
    return true;
}

bool ObstaclesBoard::undo_move(const Move<char>& move) {
    int r = move.get_x();
    int c = move.get_y();
    if (!in_bounds(r, c)) return false;
    if (board[r][c] != move.get_symbol()) return false;

    board[r][c] = '.';
    --n_moves;
    return true;
}

unique_ptr<Board<char>> ObstaclesBoard::clone() const {
    return make_unique<ObstaclesBoard>(*this);
}

vector<Move<char>> ObstaclesBoard::get_valid_moves(char symbol) const {
    vector<Move<char>> moves;
    for (int r = 0; r < rows; ++r) {
        for (int c = 0; c < columns; ++c) {
            if (board[r][c] == '.') {
                moves.emplace_back(r, c, symbol);
            }
        }
    }
    return moves;
}

// ================== (ObstaclesSmartAI) ==================

ObstaclesSmartAI::ObstaclesSmartAI(string name, char symbol)
    : Player<char>(name, symbol, PlayerType::AI) {}


int ObstaclesSmartAI::score_window(char a, char b, char c, char d) const {
    char cells[4] = { a, b, c, d };
    char opp = (symbol == 'X') ? 'O' : 'X';

    int mine = 0;
    int theirs = 0;

    for (char ch : cells) {
        if (ch == '#') return 0;      
        if (ch == symbol) ++mine;
        else if (ch == opp) ++theirs;
    }

    
    if (mine > 0 && theirs > 0) return 0;

    if (mine == 3) return 100;
    if (mine == 2) return 15;
    if (mine == 1) return 2;

    if (theirs == 3) return -120;
    if (theirs == 2) return -18;
    if (theirs == 1) return -2;

    return 0;
}

int ObstaclesSmartAI::evaluate(const ObstaclesBoard& state) const {
    int total_score = 0;

    
    for (int r = 0; r < 6; ++r) {
        for (int c = 0; c <= 2; ++c) {
            total_score += score_window(
                state.get_cell(r, c),
                state.get_cell(r, c + 1),
                state.get_cell(r, c + 2),
                state.get_cell(r, c + 3)
            );
        }
    }

   
    for (int r = 0; r <= 2; ++r) {
        for (int c = 0; c < 6; ++c) {
            total_score += score_window(
                state.get_cell(r, c),
                state.get_cell(r + 1, c),
                state.get_cell(r + 2, c),
                state.get_cell(r + 3, c)
            );
        }
    }

   
    for (int r = 0; r <= 2; ++r) {
        for (int c = 0; c <= 2; ++c) {
            total_score += score_window(
                state.get_cell(r, c),
                state.get_cell(r + 1, c + 1),
                state.get_cell(r + 2, c + 2),
                state.get_cell(r + 3, c + 3)
            );
        }
    }

    
    for (int r = 0; r <= 2; ++r) {
        for (int c = 3; c < 6; ++c) {
            total_score += score_window(
                state.get_cell(r, c),
                state.get_cell(r + 1, c - 1),
                state.get_cell(r + 2, c - 2),
                state.get_cell(r + 3, c - 3)
            );
        }
    }

   
    for (int r = 0; r < 6; ++r) {
        for (int c = 0; c < 6; ++c) {
            if (state.get_cell(r, c) == symbol) {
                int dist_r = abs(r - 2);
                int dist_c = abs(c - 2);
                total_score += (4 - dist_r) + (4 - dist_c);
            }
        }
    }

    return total_score;
}

optional<Move<char>> ObstaclesSmartAI::choose_move() {
    const auto* current = dynamic_cast<const ObstaclesBoard*>(boardPtr);
    if (!current) return nullopt;

    vector<Move<char>> moves = current->get_valid_moves(symbol);
    if (moves.empty()) return nullopt;

    char opp = (symbol == 'X') ? 'O' : 'X';

    
    for (const auto& m : moves) {
        ObstaclesBoard temp = *current;
        if (temp.update_board(m) && temp.has_four(symbol)) {
            return m;
        }
    }

    
    Move<char> best_move = moves[0];
    int best_score = -1000000000;

    for (const auto& m : moves) {
        ObstaclesBoard temp = *current;
        if (!temp.update_board(m)) continue;

        int score = evaluate(temp);

       
        for (const auto& opp_move : temp.get_valid_moves(opp)) {
            ObstaclesBoard opp_board = temp;
            if (opp_board.update_board(opp_move) && opp_board.has_four(opp)) {
                score -= 5000;
                break;
            }
        }

        if (score > best_score) {
            best_score = score;
            best_move = m;
        }
    }

    return best_move;
}



ObstaclesUI::ObstaclesUI() : ConsoleUI<char>(2) {}

array<shared_ptr<Player<char>>, 2> ObstaclesUI::setup_players() {
    array<shared_ptr<Player<char>>, 2> players;

    for (int i = 0; i < 2; ++i) {
        char sym = (i == 0) ? 'X' : 'O';
        string label = (i == 0) ? "Player 1 (X)" : "Player 2 (O)";

        string name = prompt_player_name(label);
        PlayerType type = prompt_player_type(label);

        if (type == PlayerType::HUMAN) {
            players[i] = make_shared<Player<char>>(name, sym, type);
        }
        else if (type == PlayerType::RANDOM) {
            players[i] = make_shared<RandomPlayer<char>>(name, sym);
        }
        else {
            players[i] = make_shared<ObstaclesSmartAI>(name, sym);
        }
    }

    return players;
}

optional<Move<char>> ObstaclesUI::get_human_move(const Player<char>& player) {
    int r = 0, c = 0;
    cout << player.get_name() << " (" << player.get_symbol()
        << ") - enter row and column: ";

    if (!(cin >> r >> c)) {
        cin.clear();
        cin.ignore(numeric_limits<streamsize>::max(), '\n');
        return nullopt;
    }

    return Move<char>(r, c, player.get_symbol());
}