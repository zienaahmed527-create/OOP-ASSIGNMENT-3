// ============================================================================
//  GameFactory.cpp - the ONLY place that knows about individual games.
//
//  The GUI (main_win32.cpp) never mentions a game by name: its menu, setup
//  screen and board are all generated from the registry at the bottom of this
//  file.  To add a new game:
//     1. write a  build_MyGame(const Setup&)  function (copy any build_* below),
//     2. add ONE line to registry().
//  Nothing in the GUI has to change.
//
//  Player types (Human / Smart AI / Random Computer) are created by
//  makePlayer(): a game that has no smart AI simply passes no 'smart' factory,
//  and the GUI automatically hides the "Smart AI" choice for it.
// ============================================================================
#include <algorithm>
#include <array>
#include <functional>
#include <optional>
#include <string>

#include "IGame.h"
#include "../BoardGame_Framework.h"
#include "../Numerical.h"
#include "../Infinitytictactoe.h"
#include "../SUS.h"
#include "../FourInARow.h"
#include "../5x5tictactoe.h"
#include "../wordtictactoe.h"
#include "../ObstaclesGame.h"
#include "../pyramid-tictactoe.h"
#include "../4x4tictactoe.h"
#include "../DiamondTicTacToe.h"
#include "../MisereTicTacToe.h"

namespace {

// ---------------------------------------------------------------- Adapter
// Wraps bgf::GameEngine<T> behind the non-template IGame interface.
template <typename T>
struct Spec {
    int rows = 3, cols = 3;
    RenderStyle style = RenderStyle::Text;
    std::shared_ptr<bgf::Board<T>> board;
    std::array<std::shared_ptr<bgf::Player<T>>, 2> players;
    std::string symbol[2];                                   // shown next to player names
    std::function<std::string(T)> cellText;
    // (row, col, selected palette value, player) -> move   (or nullopt + error text)
    std::function<std::optional<bgf::Move<T>>(int, int, int, const bgf::Player<T>&, std::string&)> makeMove;
    std::vector<PaletteItem> palette;
    std::function<bool(const bgf::Board<T>&, const bgf::Player<T>&, int)> paletteEnabled;
    std::function<std::string()> info;
    std::function<bool(int, int)> hidden;                    // cell is not part of the board
    std::function<bool(int, int)> selected;                  // cell is highlighted
    std::function<void(int, const std::vector<std::vector<T>>&, const std::vector<std::vector<T>>&)> afterMove;
    std::string hint;
};

template <typename T>
class Adapter : public IGame {
public:
    explicit Adapter(Spec<T> s) : s_(std::move(s)), engine_(s_.board, s_.players, nullptr) {}

    int rows() const override { return s_.rows; }
    int cols() const override { return s_.cols; }
    RenderStyle style() const override { return s_.style; }
    std::string cellText(int r, int c) const override {
        if (hidden_(r, c)) return std::string();
        return s_.cellText(engine_.get_board().get_cell(r, c));
    }
    bool cellHidden(int r, int c) const override { return hidden_(r, c); }
    bool cellSelected(int r, int c) const override { return s_.selected && s_.selected(r, c); }

    int currentPlayer() const override { return (&engine_.get_current_player() == s_.players[0].get()) ? 0 : 1; }
    std::string playerName(int i) const override { return s_.players[i]->get_name(); }
    std::string playerSymbol(int i) const override { return s_.symbol[i]; }
    bool playerIsHuman(int i) const override { return s_.players[i]->get_type() == bgf::PlayerType::HUMAN; }

    bool isOver() const override { return engine_.get_status() != bgf::GameStatus::IN_PROGRESS; }
    std::string resultText() const override { return engine_.get_status_message(); }
    std::string info() const override { return s_.info ? s_.info() : std::string(); }
    std::vector<PaletteItem> palette() const override { return s_.palette; }
    bool paletteEnabled(int v) const override {
        if (isOver()) return false;
        if (!s_.paletteEnabled) return true;
        return s_.paletteEnabled(engine_.get_board(), engine_.get_current_player(), v);
    }
    std::string hint() const override { return s_.hint; }
    std::string lastError() const override { return err_; }

    bool humanMove(int r, int c, int pal) override {
        err_.clear();
        if (isOver() || !playerIsHuman(currentPlayer())) return false;
        auto mv = s_.makeMove(r, c, pal, engine_.get_current_player(), err_);
        if (!mv) return false;
        return submit([&] { return engine_.submit_move(*mv); });
    }
    bool stepAI() override {
        err_.clear();
        if (isOver() || playerIsHuman(currentPlayer())) return false;
        return submit([&] { return engine_.step_ai(); });
    }

private:
    template <typename F> bool submit(F&& f) {
        int mover = currentPlayer();
        auto before = engine_.get_board().get_board_matrix();
        if (!f()) { err_ = "That move is not allowed."; return false; }
        if (s_.afterMove) s_.afterMove(mover, before, engine_.get_board().get_board_matrix());
        return true;
    }
    bool hidden_(int r, int c) const { return s_.hidden && s_.hidden(r, c); }
    Spec<T> s_;
    bgf::GameEngine<T> engine_;
    std::string err_;
};

// ---------------------------------------------------------------- players
template <typename T> using PlayerPtr = std::shared_ptr<bgf::Player<T>>;
template <typename T> using PlayerMaker = std::function<PlayerPtr<T>(const std::string& name, T symbol)>;

// How a game builds its three kinds of players. Only 'smart' is optional.
template <typename T>
struct PlayerKit {
    PlayerMaker<T> smart;     // empty => this game has no Smart AI
    PlayerMaker<T> random;    // empty => bgf::RandomPlayer<T>
    PlayerMaker<T> human;     // empty => plain bgf::Player<T> (HUMAN)
};

template <typename T>
PlayerPtr<T> makePlayer(PType t, const std::string& name, T sym, const PlayerKit<T>& kit) {
    switch (t) {
    case PType::SmartAI:
        if (kit.smart) return kit.smart(name, sym);
        [[fallthrough]];                                   // no AI for this game -> behave like random
    case PType::Random:
        return kit.random ? kit.random(name, sym) : std::make_shared<bgf::RandomPlayer<T>>(name, sym);
    case PType::Human:
    default:
        return kit.human ? kit.human(name, sym) : std::make_shared<bgf::Player<T>>(name, sym, bgf::PlayerType::HUMAN);
    }
}

template <typename T>
void makePlayers(Spec<T>& s, const Setup& su, T sym1, T sym2, const PlayerKit<T>& kit) {
    s.players[0] = makePlayer<T>(su.types[0], su.names[0], sym1, kit);
    s.players[1] = makePlayer<T>(su.types[1], su.names[1], sym2, kit);
}

// ---------------------------------------------------------------- helpers
std::string charText(char c) { return (c == '.' || c == ' ') ? std::string() : std::string(1, c); }

template <typename T>
std::optional<bgf::Move<T>> cellMove(int r, int c, const bgf::Player<T>& p) { return bgf::Move<T>(r, c, p.get_symbol()); }

auto clickCell = [](int r, int c, int, const bgf::Player<char>& p, std::string&) { return cellMove<char>(r, c, p); };

bgf::PlayerType toBgf(PType t) {
    return t == PType::Human ? bgf::PlayerType::HUMAN : t == PType::Random ? bgf::PlayerType::RANDOM : bgf::PlayerType::AI;
}

// ================================================================ the games
std::unique_ptr<IGame> build_Numerical(const Setup& su) {
    Spec<int> s;
    s.board = std::make_shared<NumericalBoard>();
    makePlayers<int>(s, su, 1, 2, PlayerKit<int>{});               // no smart AI in this game
    s.symbol[0] = "Odd"; s.symbol[1] = "Even";
    s.cellText = [](int v) { return v == 0 ? std::string() : std::to_string(v); };
    for (int n = 1; n <= 9; ++n) s.palette.push_back({ std::to_string(n), n });
    s.paletteEnabled = [](const bgf::Board<int>& b, const bgf::Player<int>& p, int v) {
        for (auto& row : b.get_board_matrix()) for (int x : row) if (x == v) return false;
        return (v % 2) == (p.get_symbol() % 2);
    };
    s.makeMove = [](int r, int c, int pal, const bgf::Player<int>& p, std::string& err) -> std::optional<bgf::Move<int>> {
        if (pal < 0) { err = "Pick a number first."; return std::nullopt; }
        if ((pal % 2) != (p.get_symbol() % 2)) { err = std::string("You must play ") + (p.get_symbol() == 1 ? "odd" : "even") + " numbers."; return std::nullopt; }
        return bgf::Move<int>(r, c, pal);
    };
    s.hint = "Pick a number, then click an empty cell. A row, column or diagonal that sums to 15 wins.";
    return std::make_unique<Adapter<int>>(std::move(s));
}

std::unique_ptr<IGame> build_Infinity(const Setup& su) {
    Spec<char> s;
    s.board = std::make_shared<InfinityBoard>();
    PlayerKit<char> kit;
    kit.smart = [](const std::string& n, char c) { return std::make_shared<InfinityPlayers>(n, c, bgf::PlayerType::AI); };
    makePlayers<char>(s, su, 'X', 'O', kit);
    s.symbol[0] = "X"; s.symbol[1] = "O";
    s.cellText = charText; s.makeMove = clickCell;
    s.hint = "Only your 3 newest marks stay on the board - the oldest disappears on your 4th move. Get 3 in a line.";
    return std::make_unique<Adapter<char>>(std::move(s));
}

std::unique_ptr<IGame> build_Obstacles(const Setup& su) {
    Spec<char> s;
    s.rows = s.cols = 6;
    s.board = std::make_shared<ObstaclesBoard>();
    PlayerKit<char> kit;
    kit.smart = [](const std::string& n, char c) { return std::make_shared<ObstaclesSmartAI>(n, c); };
    makePlayers<char>(s, su, 'X', 'O', kit);
    s.symbol[0] = "X"; s.symbol[1] = "O";
    s.cellText = charText; s.makeMove = clickCell;
    s.hint = "Get 4 in a line on a 6x6 board. After every round 2 random obstacles appear.";
    return std::make_unique<Adapter<char>>(std::move(s));
}

int countSUS(const std::vector<std::vector<char>>& m) {
    int n = 0;
    for (int i = 0; i < 3; ++i) {
        if (m[i][0] == 'S' && m[i][1] == 'U' && m[i][2] == 'S') ++n;
        if (m[0][i] == 'S' && m[1][i] == 'U' && m[2][i] == 'S') ++n;
    }
    if (m[0][0] == 'S' && m[1][1] == 'U' && m[2][2] == 'S') ++n;
    if (m[0][2] == 'S' && m[1][1] == 'U' && m[2][0] == 'S') ++n;
    return n;
}

std::unique_ptr<IGame> build_SUS(const Setup& su) {
    Spec<char> s;
    s.board = std::make_shared<SUSBoard>();
    PlayerKit<char> kit;
    kit.smart = [](const std::string& n, char c) { return std::make_shared<SUSMinimaxPlayer>(n, c); };
    makePlayers<char>(s, su, 'S', 'U', kit);
    s.symbol[0] = "S"; s.symbol[1] = "U";
    s.cellText = charText; s.makeMove = clickCell;
    // the board keeps its scores private, so the GUI recounts S-U-S lines after each move
    auto scores = std::make_shared<std::array<int, 2>>(std::array<int, 2>{ 0, 0 });
    s.afterMove = [scores](int mover, const std::vector<std::vector<char>>& before, const std::vector<std::vector<char>>& after) {
        (*scores)[mover] += std::max(0, countSUS(after) - countSUS(before));
    };
    s.info = [scores] { return "SUS lines   S: " + std::to_string((*scores)[0]) + "   U: " + std::to_string((*scores)[1]); };
    s.hint = "Player 1 always places S, player 2 always U. Every S-U-S line you complete scores a point.";
    return std::make_unique<Adapter<char>>(std::move(s));
}

std::unique_ptr<IGame> build_FourInARow(const Setup& su) {
    Spec<char> s;
    s.rows = 6; s.cols = 7;
    s.style = RenderStyle::Discs;
    s.board = std::make_shared<FourInARowBoard>();
    PlayerKit<char> kit;
    kit.smart = [](const std::string& n, char c) { return std::make_shared<FourInARowMinimaxPlayer>(n, c); };
    makePlayers<char>(s, su, 'X', 'O', kit);
    s.symbol[0] = "Red"; s.symbol[1] = "Yellow";
    s.cellText = charText;
    s.makeMove = [](int, int c, int, const bgf::Player<char>& p, std::string&) -> std::optional<bgf::Move<char>> {
        return bgf::Move<char>(0, c, p.get_symbol());              // click a column: disc falls down
    };
    s.hint = "Click a column to drop your disc. Connect 4 in any direction.";
    return std::make_unique<Adapter<char>>(std::move(s));
}

std::unique_ptr<IGame> build_XO5x5(const Setup& su) {
    Spec<char> s;
    s.rows = s.cols = 5;
    auto board = std::make_shared<XO_Board>();
    s.board = board;
    PlayerKit<char> kit;
    kit.smart = [](const std::string& n, char c) { return std::make_shared<XO_Player>(n, c, bgf::PlayerType::AI); };
    makePlayers<char>(s, su, 'X', 'O', kit);
    s.symbol[0] = "X"; s.symbol[1] = "O";
    s.cellText = charText; s.makeMove = clickCell;
    s.info = [board] { return "3-in-a-row lines   X: " + std::to_string(board->countlines('X')) + "   O: " + std::to_string(board->countlines('O')); };
    s.hint = "Fill 24 of the 25 cells. The player with more 3-in-a-row lines wins.";
    return std::make_unique<Adapter<char>>(std::move(s));
}

std::unique_ptr<IGame> build_Word(const Setup& su) {
    Spec<char> s;
    s.board = std::make_shared<WordBoard>();
    // WordPlayer picks letters itself when it is Random / AI; the symbol is only a placeholder.
    auto wp = [](bgf::PlayerType t) {
        return [t](const std::string& n, char) -> PlayerPtr<char> { return std::make_shared<WordPlayer>(n, 'A', t); };
    };
    PlayerKit<char> kit;
    kit.smart = wp(bgf::PlayerType::AI);
    kit.random = wp(bgf::PlayerType::RANDOM);
    kit.human = wp(bgf::PlayerType::HUMAN);
    makePlayers<char>(s, su, 'A', 'A', kit);
    s.symbol[0] = "letters"; s.symbol[1] = "letters";
    s.cellText = charText;
    for (char ch = 'A'; ch <= 'Z'; ++ch) s.palette.push_back({ std::string(1, ch), ch });
    s.makeMove = [](int r, int c, int pal, const bgf::Player<char>&, std::string& err) -> std::optional<bgf::Move<char>> {
        if (pal < 0) { err = "Pick a letter first."; return std::nullopt; }
        return bgf::Move<char>(r, c, static_cast<char>(pal));
    };
    s.hint = "Pick a letter (or type it), then click a cell. Spell a 3-letter word from dic.txt in any row, column or diagonal - forwards or backwards.";
    return std::make_unique<Adapter<char>>(std::move(s));
}

// ---- Pyramid: 3 rows (1-3-5 cells) drawn inside a 3x5 grid
std::unique_ptr<IGame> build_Pyramid(const Setup& su) {
    Spec<char> s;
    s.rows = 3; s.cols = 5;
    s.board = std::make_shared<PyramidBoard>();
    PlayerKit<char> kit;
    kit.smart = [](const std::string& n, char c) { return std::make_shared<PyramidSmartAI>(n, c); };
    makePlayers<char>(s, su, 'X', 'O', kit);
    s.symbol[0] = "X"; s.symbol[1] = "O";
    s.cellText = charText; s.makeMove = clickCell;
    s.hidden = [](int r, int c) {
        if (r == 0) return c != 2;
        if (r == 1) return c < 1 || c > 3;
        return false;
    };
    s.hint = "Pyramid board with 9 cells. Get 3 of your marks in a straight line.";
    return std::make_unique<Adapter<char>>(std::move(s));
}

// ---- 4x4 moving: place 4 pieces each, then slide one piece per turn to an adjacent empty cell
std::unique_ptr<IGame> build_TTT4x4(const Setup& su) {
    Spec<char> s;
    s.rows = s.cols = 4;
    auto board = std::make_shared<TicTacToe4x4Board>();
    s.board = board;
    PlayerKit<char> kit;
    kit.smart = [](const std::string& n, char c) { return make_4x4_smart_ai(n, c); };
    makePlayers<char>(s, su, 'X', 'O', kit);
    s.symbol[0] = "X"; s.symbol[1] = "O";
    s.cellText = charText;
    auto sel = std::make_shared<std::array<int, 2>>(std::array<int, 2>{ -1, -1 });   // picked-up piece
    s.makeMove = [board, sel](int r, int c, int, const bgf::Player<char>& p, std::string& err) -> std::optional<bgf::Move<char>> {
        char me = p.get_symbol();
        if (board->is_placement_phase(me)) return bgf::Move<char>(r, c, me);
        if (board->get_cell(r, c) == me) { (*sel)[0] = r; (*sel)[1] = c; return std::nullopt; }   // (re)pick a piece
        if ((*sel)[0] < 0) { err = "Click one of your own pieces first."; return std::nullopt; }
        int fr = (*sel)[0], fc = (*sel)[1];
        (*sel)[0] = (*sel)[1] = -1;
        return bgf::Move<char>(r, c, me, fr, fc);
    };
    s.selected = [sel](int r, int c) { return (*sel)[0] == r && (*sel)[1] == c; };
    s.info = [board, sel] {
        if ((*sel)[0] >= 0) return std::string("Piece picked - click an adjacent empty cell");
        bool placing = board->is_placement_phase('X') || board->is_placement_phase('O');
        if (placing) return "Placing   X: " + std::to_string(board->get_piece_count('X')) + "/4   O: " + std::to_string(board->get_piece_count('O')) + "/4";
        return std::string("Movement phase");
    };
    s.hint = "Each player first places 4 pieces. Then click one of your pieces and an adjacent empty cell to slide it. Get 3 in a line.";
    return std::make_unique<Adapter<char>>(std::move(s));
}

// ---- Diamond: 13-cell diamond inside a 5x5 grid. Win = a 3-line AND a 4-line in different directions.
std::unique_ptr<IGame> build_Diamond(const Setup& su) {
    Spec<char> s;
    s.rows = s.cols = 5;
    s.board = std::make_shared<DiamondBoard>();
    PlayerKit<char> kit;
    kit.smart = [](const std::string& n, char c) { return std::make_shared<DiamondAIPlayer>(n, c, c == 'X' ? 'O' : 'X'); };
    makePlayers<char>(s, su, 'X', 'O', kit);
    s.symbol[0] = "X"; s.symbol[1] = "O";
    s.cellText = charText; s.makeMove = clickCell;
    s.hidden = [](int r, int c) { return !DiamondBoard::is_diamond_cell(r, c); };
    s.hint = "To win, complete a 3-in-a-row AND a 4-in-a-row in different directions (they may share at most one mark).";
    return std::make_unique<Adapter<char>>(std::move(s));
}

// ---- Misere: three in a row LOSES
std::unique_ptr<IGame> build_Misere(const Setup& su) {
    Spec<char> s;
    s.board = std::make_shared<MisereBoard>();
    PlayerKit<char> kit;
    kit.smart = [](const std::string& n, char c) { return std::make_shared<MisereAIPlayer>(n, c, c == 'X' ? 'O' : 'X'); };
    makePlayers<char>(s, su, 'X', 'O', kit);
    s.symbol[0] = "X"; s.symbol[1] = "O";
    s.cellText = charText; s.makeMove = clickCell;
    s.hint = "Avoid making 3 in a row - whoever completes a line of three LOSES. A full board is a draw.";
    return std::make_unique<Adapter<char>>(std::move(s));
}

// ================================================================ registry
//  One line per game. 'smart' = does this game have a Smart AI?
struct Entry {
    GameInfo info;
    std::unique_ptr<IGame> (*build)(const Setup&);
};

const std::vector<Entry>& registry() {
    static const std::vector<Entry> r = {
        // smart  title                    rules                                                   p1 label          p2 label            accent    badge
        { { false, "Numerical Tic-Tac-Toe", "Odd vs even numbers - make a line that sums to 15.", "Player 1 (odd)",  "Player 2 (even)",  0x38bdf8, "15"  }, build_Numerical   },
        { { true,  "Infinity Tic-Tac-Toe",  "Only your 3 newest marks stay. Never a draw.",        "Player 1 (X)",    "Player 2 (O)",     0xa78bfa, "INF" }, build_Infinity    },
        { { true,  "Obstacles Tic-Tac-Toe", "4 in a row on 6x6 while random blocks appear.",       "Player 1 (X)",    "Player 2 (O)",     0xfb923c, "6x6" }, build_Obstacles   },
        { { true,  "SUS Tic-Tac-Toe",       "Score points by completing S-U-S lines.",             "Player 1 (S)",    "Player 2 (U)",     0x34d399, "SUS" }, build_SUS         },
        { { true,  "Four in a Row",         "Drop discs, connect four.",                           "Player 1 (Red)",  "Player 2 (Yellow)",0xef4444, "4"   }, build_FourInARow  },
        { { true,  "5x5 Tic-Tac-Toe",       "Most 3-in-a-row lines after 24 moves wins.",          "Player 1 (X)",    "Player 2 (O)",     0x60a5fa, "5x5" }, build_XO5x5       },
        { { true,  "Word Tic-Tac-Toe",      "Place letters and spell a 3-letter word.",            "Player 1",        "Player 2",         0xf472b6, "ABC" }, build_Word        },
        { { true,  "Pyramid Tic-Tac-Toe",   "Pyramid-shaped board - get 3 in a line.",             "Player 1 (X)",    "Player 2 (O)",     0xfacc15, "PYR" }, build_Pyramid     },
        { { true,  "4x4 Moving Tic-Tac-Toe","Place 4 pieces each, then slide them. 3 in a line wins.","Player 1 (X)", "Player 2 (O)",     0x2dd4bf, "4x4" }, build_TTT4x4      },
        { { true,  "Diamond Tic-Tac-Toe",   "Make a 3-line and a 4-line in different directions.", "Player 1 (X)",    "Player 2 (O)",     0x22d3ee, "DIA" }, build_Diamond     },
        { { true,  "Mis\xc3\xa8re" " Tic-Tac-Toe",    "Reverse rules - making 3 in a row makes you lose.",   "Player 1 (X)",    "Player 2 (O)",     0xf87171, "!3"  }, build_Misere      },
    };
    return r;
}

} // namespace

const std::vector<GameInfo>& allGames() {
    static const std::vector<GameInfo> v = [] {
        std::vector<GameInfo> out;
        for (const auto& e : registry()) out.push_back(e.info);
        return out;
    }();
    return v;
}

std::unique_ptr<IGame> makeGame(int index, const Setup& setup) {
    if (index < 0 || index >= static_cast<int>(registry().size())) return nullptr;
    return registry()[index].build(setup);
}
