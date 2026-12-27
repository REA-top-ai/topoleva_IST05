#pragma once

#include <kf/sdk/Enums.hpp>
#include <kf/sdk/Models.hpp>
#include <optional>

std::optional<kf::Command> chooseCommand(const kf::MatchState& state,
                                         const kf::FighterState& me,
                                         const kf::FighterState& enemy);
