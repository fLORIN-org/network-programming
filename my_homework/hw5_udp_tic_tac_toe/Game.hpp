
#pragma once

#include <array>
#include <string>

class Game
{
private:
    std::array<char, 9> board_;
    char turn_ = 'X';

public:
    Game()
    {
        reset();
    }

    void reset()
    {
        board_.fill('.');
        turn_ = 'X';
    }

    char currentTurn() const
    {
        return turn_;
    }

    char winner() const
    {
        constexpr int combinations[8][3] =
        {
            {0, 1, 2},
            {3, 4, 5},
            {6, 7, 8},

            {0, 3, 6},
            {1, 4, 7},
            {2, 5, 8},

            {0, 4, 8},
            {2, 4, 6}
        };

        for (const auto& line : combinations)
        {
            char first = board_[line[0]];

            if (first != '.' &&
                first == board_[line[1]] &&
                first == board_[line[2]])
            {
                return first;
            }
        }

        return '.';
    }

    bool isDraw() const
    {
        if (winner() != '.')
            return false;

        for (char cell : board_)
        {
            if (cell == '.')
                return false;
        }

        return true;
    }

    bool isFinished() const
    {
        return winner() != '.' || isDraw();
    }

    std::string makeMove(char player, int cell)
    {
        if (isFinished())
            return "ERROR: Game finished";

        if (player != turn_)
            return "ERROR: Not your turn";

        if (cell < 1 || cell > 9)
            return "ERROR: Invalid cell";

        if (board_[cell - 1] != '.')
            return "ERROR: Cell occupied";

        board_[cell - 1] = player;

        if (!isFinished())
            turn_ = (turn_ == 'X') ? 'O' : 'X';

        return "OK";
    }

    std::string serialize() const
    {
        return std::string(
            board_.begin(), board_.end());
    }

    std::string toText() const
    {
        std::string result;

        for (int i = 0; i < 9; ++i)
        {
            char cell = board_[i];

            if (cell == '.')
                cell = static_cast<char>('1' + i);

            result += ' ';
            result += cell;
            result += ' ';

            if (i % 3 != 2)
                result += '|';
            else if (i != 8)
                result += "\n---+---+---\n";
        }

        return result;
    }
};
