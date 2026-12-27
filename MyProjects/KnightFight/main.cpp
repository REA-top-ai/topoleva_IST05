#include "strategy.hpp"

#include <kf/sdk/Client.hpp>
#include <algorithm>
#include <chrono>
#include <cstdint>
#include <cstdlib>
#include <fstream>
#include <iostream>
#include <string>
#include <thread>

using namespace std::chrono_literals;

void saveResult(const kf::MatchState& state, const std::string& myName,
                const std::string& link) {
    bool first = state.fighter1.name == myName;
    const auto& me = first ? state.fighter1 : state.fighter2;
    const auto& enemy = first ? state.fighter2 : state.fighter1;

    std::string winner = state.winner;
    if (winner == "Fighter1") winner = state.fighter1.name;
    if (winner == "Fighter2") winner = state.fighter2.name;

    std::string result = winner == myName ? "WIN" :
                         winner == enemy.name ? "LOSS" :
                         (winner == "Draw" || winner == "None") ? "DRAW" : "UNKNOWN";

    std::cout << result << " | " << enemy.name << " | Winner: " << winner
              << " | Turns: " << state.turnNumber << std::endl;

    std::ofstream file("matches.txt", std::ios::app);
    if (!file) {
        std::cerr << "Cannot open matches.txt\n";
        return;
    }
    file << result << " | " << myName << " vs " << enemy.name
         << " | Winner: " << winner << " | Turns: " << state.turnNumber
         << " | HP: " << me.hitPoints << " | " << link << '\n';
}

int main() {
    const char* name = std::getenv("KF_BOT_NAME");
    const char* secret = std::getenv("KF_BOT_SECRET");
    if (!name || !secret || !*name || !*secret) {
        std::cerr << "Set KF_BOT_NAME and KF_BOT_SECRET\n";
        return 1;
    }

    kf::Client client{kf::Config{"https://knights-fight.ru/api"}};
    auto login = client.login(name,secret);
    if (!login) {
        std::cerr << login.error().message << '\n';
        return 1;
    }
    std::string myName = login->name.empty() ? name : login->name;

    std::string matchId;
    std::cout << "Waiting for an opponent..." << std::endl;
    while (matchId.empty()) {
        auto lobby = client.joinLobby();
        if (!lobby) {
            if (lobby.error().code == kf::ErrorCode::Timeout) continue;
            std::cerr << lobby.error().message << '\n';
            return 1;
        }
        matchId = lobby->matchId;
        if (matchId.empty()) std::this_thread::sleep_for(1s);
    }

    std::string link = "https://knights-fight.ru/match/" + matchId;
    std::cout << "Heuristic bot | " << link << std::endl;

    auto stream = client.openStream(matchId);
    if (!stream) {
        std::cerr << stream.error().message << '\n';
        return 1;
    }

    int lastTurn = -1;
    std::uint32_t sequence = 1;

    while (true) {
        auto frame = (*stream)->poll(5s);
        if (!frame || (!*frame && (*stream)->finished())) {
            auto finalState = client.matchState(matchId);
            if (finalState && finalState->status == "Finished") {
                saveResult(*finalState,myName,link);
                return 0;
            }
            std::cerr << "Match stream disconnected\n";
            return 1;
        }
        if (!*frame) continue;

        auto state = (**frame).state;
        if (state.status == "Finished") {
            saveResult(state,myName,link);
            return 0;
        }
        if (state.status != "InProgress") continue;

        int completed = (**frame).kind == "turn" ? (**frame).turnNumber
                                                   : std::max(0,state.turnNumber-1);
        if (completed <= lastTurn) continue;
        state.turnNumber = completed;

        bool first = state.fighter1.name == myName;
        const auto& me = first ? state.fighter1 : state.fighter2;
        const auto& enemy = first ? state.fighter2 : state.fighter1;
        if (me.name != myName) return 1;
        if (!me.isAlive || me.bufferedMovesCount != 0) continue;

        auto command = chooseCommand(state,me,enemy);
        if (command) {
            auto sent = client.sendCommand(*command,sequence++);
            if (!sent) {
                std::cerr << sent.error().message << '\n';
                return 1;
            }
        }
        lastTurn = completed;

        std::cout << "After turn " << completed << " | (" << me.position.x
                  << "," << me.position.y << ") | " << me.direction
                  << " | HP: " << me.hitPoints << " | "
                  << (command ? kf::toString(*command) : "wait") << std::endl;
    }
}
