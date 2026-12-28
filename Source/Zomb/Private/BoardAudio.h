#pragma once

#include "Encounter.h"

namespace Zomb
{
struct BoardAudioSnapshot
{
    EncounterState::BoardPair West;
    EncounterState::BoardPair Side;

    explicit BoardAudioSnapshot(const EncounterState& State) : West(State.Boards), Side(State.SideBoards) {}

    template <typename Emit>
    void ForEachChange(const EncounterState& State, Emit Report) const
    {
        for (auto Door : {Entrance::West, Entrance::Side})
        {
            const auto& Before = Door == Entrance::West ? West : Side;
            const auto& After = State.BoardsAt(Door);
            for (std::size_t I = 0; I < Before.size(); ++I)
                if (Before[I] != After[I])
                    Report(Door, I, Before[I], After[I], After[I] == 0 && After[1 - I] == 0);
        }
    }
};
}
