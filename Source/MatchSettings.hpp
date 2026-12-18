#pragma once

#include "Components/SquadComponent.hpp"

struct MatchSettings
{
    Squad playerTeam = Squad::Ally;
    int greenShips = 1000;
    int redShips = 1000;
    int spawnRange = 1000;
    bool vsync = false;

    constexpr int AiCount(Squad team) const
    {
        const int total = team == Squad::Ally ? greenShips : redShips;
        return total - (team == playerTeam ? 1 : 0);
    }
};
