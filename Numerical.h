#pragma once
#include "BoardGame_Framework.h"
#include <vector>
#include <memory>
#include <array>

class NumericalBoard : public bgf::Board<int> {
private:
    std::array<bool, 10> used; 

public:
    NumericalBoard();
    bool update_board(const bgf::Move<int>& move) override;
    bool is_win(const bgf::Player<int>& player) const override;
    bool is_draw(const bgf::Player<int>& player) const override;
    std::unique_ptr<bgf::Board<int>> clone() const override;
    std::vector<bgf::Move<int>> get_valid_moves(int symbol) const override;
    bool undo_move(const bgf::Move<int>& move) override;
};

class NumericalUI : public bgf::ConsoleUI<int> {
public:
    NumericalUI();
    std::array<std::shared_ptr<bgf::Player<int>>, 2> setup_players() override;
    std::optional<bgf::Move<int>> get_human_move(const bgf::Player<int>& player) override;

    void display_board_matrix(const std::vector<std::vector<int>>& matrix) const override;
};