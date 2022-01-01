#include "position.h"

using k_SPwLO::Position;

double Position::getManhattanDistance(const Position& another) const
{
    return fabs(x - another.x) + fabs(y - another.y);
}

std::string Position::toString() const
{
    std::string result;
    result += "[x: " + std::to_string(x) + ", y: " + std::to_string(y) + "]";
    return result;
}