#pragma once
// Non-template interface over bgf::GameEngine<T>.
// The GUI only talks to IGame, so it doesn't care whether a game uses
// Board<char> or Board<int>.
#include <string>
#include <memory>
#include <vector>

enum class PType { Human, Random, SmartAI };
enum class RenderStyle { Text, Discs };

struct PaletteItem {
    std::string label;
    int value;
};

struct GameInfo {
    bool hasSmartAI = false;   // filled in automatically from the game's builder
    std::string title;
    std::string rules;
    std::string p1Label;
    std::string p2Label;
    unsigned accent = 0x7c5cff;   // card colour in the menu (0xRRGGBB)
    std::string badge;            // short monogram shown on the card
};

struct Setup {
    std::string names[2];
    PType types[2] = { PType::Human, PType::Human };
};

class IGame {
public:
    virtual ~IGame() = default;

    virtual int rows() const = 0;
    virtual int cols() const = 0;
    virtual RenderStyle style() const = 0;
    virtual std::string cellText(int r, int c) const = 0; // "" = empty, "#" = obstacle
    virtual bool cellHidden(int, int) const { return false; }    // not part of the board (pyramid / diamond corners)
    virtual bool cellSelected(int, int) const { return false; }  // highlighted (piece picked up before moving)

    virtual int currentPlayer() const = 0;            // 0 or 1
    virtual std::string playerName(int i) const = 0;
    virtual std::string playerSymbol(int i) const = 0;
    virtual bool playerIsHuman(int i) const = 0;

    virtual bool isOver() const = 0;
    virtual std::string resultText() const = 0;           // valid when isOver()
    virtual std::string info() const { return {}; }       // extra line (scores, ...)

    // palette = pick-a-number / pick-a-letter buttons (empty for most games)
    virtual std::vector<PaletteItem> palette() const { return {}; }
    virtual bool paletteEnabled(int) const { return true; }
    virtual std::string hint() const { return {}; }

    virtual bool humanMove(int r, int c, int paletteValue) = 0;
    virtual bool stepAI() = 0;
    virtual std::string lastError() const { return {}; }
};

const std::vector<GameInfo>& allGames();
// Games are identified by their index in allGames().
std::unique_ptr<IGame> makeGame(int index, const Setup& setup);
