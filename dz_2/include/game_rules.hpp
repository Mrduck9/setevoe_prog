#pragma once

// Правила игры «Камень — ножницы — бумага» и разбор хода игрока.
// Вынесено отдельно, чтобы и сервер, и клиент пользовались одними правилами.

#include <string>

enum class Move
{
    Rock,
    Paper,
    Scissors
};

enum class Outcome
{
    Draw,
    FirstWins,
    SecondWins
};

// Приводит ход к одному символу нижнего регистра и проверяет его.
// Допустимые варианты: r / p / s и цифры 1 / 2 / 3.
// Возвращает false, если ход не распознан.
inline bool ParseMove(const std::string& text, Move& move)
{
    // Берём первый непробельный символ: клиент может прислать "\r\n" и т.п.
    char c = 0;
    for (char ch : text)
    {
        if (ch != ' ' && ch != '\t' && ch != '\r' && ch != '\n')
        {
            c = ch;
            break;
        }
    }

    if (c >= 'A' && c <= 'Z') c = static_cast<char>(c - 'A' + 'a');

    switch (c)
    {
    case 'r': case '1': move = Move::Rock;     return true;
    case 'p': case '2': move = Move::Paper;    return true;
    case 's': case '3': move = Move::Scissors; return true;
    default: return false;
    }
}

// Возвращает название хода по-русски
inline const char* MoveName(Move move)
{
    switch (move)
    {
    case Move::Rock:     return "камень";
    case Move::Paper:    return "бумага";
    case Move::Scissors: return "ножницы";
    }
    return "?";
}

// Определяет исход: камень бьёт ножницы, ножницы бьют бумагу, бумага бьёт камень
inline Outcome Judge(Move first, Move second)
{
    if (first == second) return Outcome::Draw;

    const bool first_wins =
        (first == Move::Rock     && second == Move::Scissors) ||
        (first == Move::Scissors && second == Move::Paper) ||
        (first == Move::Paper    && second == Move::Rock);

    return first_wins ? Outcome::FirstWins : Outcome::SecondWins;
}

// Текст состояния игрока, который отправляется клиенту
inline std::string OutcomeText(Outcome outcome)
{
    switch (outcome)
    {
    case Outcome::Draw:        return "Ничья";
    case Outcome::FirstWins:   return "Вы выиграли";
    case Outcome::SecondWins:  return "Вы проиграли";
    }
    return "?";
}
