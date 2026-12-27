#include "strategy.hpp"
#include <iostream>
#include <string>

using kf::Command;
using kf::MatchState;
using Decision = std::optional<Command>;

int failures = 0;

void check(const std::string& label, Decision actual, Decision expected) {
    if (actual == expected) std::cout << "[OK] " << label << '\n';
    else {
        ++failures;
        std::cout << "[FAIL] " << label << " | expected "
                  << (expected ? kf::toString(*expected) : "wait") << " | got "
                  << (actual ? kf::toString(*actual) : "wait") << '\n';
    }
}

MatchState example() {
    MatchState s;
    s.boundsMin = {0,0};
    s.boundsMax = {19,19};
    s.fighter1.position = {8,8};
    s.fighter1.direction = "East";
    s.fighter1.mainWeapon = "Sword";
    s.fighter1.offhandItem = "Shield";
    s.fighter1.hitPoints = s.fighter1.maxHitPoints = 3;
    s.fighter2.position = {9,8};
    s.fighter2.direction = "West";
    s.fighter2.mainWeapon = "Spear";
    s.fighter2.hitPoints = s.fighter2.maxHitPoints = 3;
    return s;
}

Decision decide(const MatchState& s) {
    return chooseCommand(s,s.fighter1,s.fighter2);
}

int main() {
    auto s = example();
    check("Sword attacks front",decide(s),Command::HitMain);
    s.fighter2.position={9,9};
    check("Sword attacks diagonal",decide(s),Command::HitMain);

    s=example();
    s.fighter1.mainWeapon="Spear";
    s.fighter2.position={10,8};
    check("Spear attacks at distance two",decide(s),Command::HitMain);

    s=example();
    s.fighter1.mainWeapon="Bow";
    s.fighter2.position={13,8};
    check("Bow predicts approach from five",decide(s),Command::HitMain);
    s.fighter2.position={12,8};
    check("Bow shoots at four and approaching",decide(s),Command::HitMain);
    s.fighter1.direction="South";
    check("Bow direction is irrelevant",decide(s),Command::HitMain);

    s=example();
    s.fighter1.position={17,18}; s.fighter1.direction="West";
    s.fighter2.position={2,1}; s.turnNumber=3;
    check("Corner can move west inward",decide(s),Command::Move);
    s.fighter1.direction="North";
    check("After north turn moves instead of turning east",decide(s),Command::Move);

    s=example();
    s.boundsMin={3,3}; s.boundsMax={16,16}; s.turnNumber=15;
    s.fighter1.position={17,14}; s.fighter1.direction="West";
    s.fighter2.position={8,7};
    check("Outside moves back in",decide(s),Command::Move);
    s.fighter1.direction="North";
    check("Outside turns west to escape",decide(s),Command::TurnLeft);

    s=example();
    s.fighter1.position={18,10}; s.fighter1.direction="West";
    s.fighter2.position={17,10};
    check("Attacks near edge when safe",decide(s),Command::HitMain);

    s=example();
    s.boundsMin={2,2}; s.boundsMax={17,17}; s.turnNumber=14;
    s.fighter1.position={17,9}; s.fighter1.direction="West";
    s.fighter1.hitPoints=1; s.fighter2.position={16,9};
    check("Attacks as last resort when escape is blocked",decide(s),Command::HitMain);

    s=example();
    s.fighter1.position={9,9}; s.fighter1.mainWeapon="Bow";
    s.fighter2.position={19,19}; s.fighter2.direction="South";
    s.boundsMin={4,4}; s.boundsMax={15,15}; s.turnNumber=20;
    check("Waits at center instead of chasing outside enemy",decide(s),std::nullopt);
    s.fighter1.position={6,9}; s.fighter1.direction="East";
    check("Fallback moves toward center",decide(s),Command::Move);

    s=example();
    s.fighter1.hitPoints=1; s.fighter1.direction="East";
    s.fighter2.position={14,14};
    kf::BonusState heart; heart.type="Heart"; heart.position={9,8};
    s.bonuses.push_back(heart);
    check("Urgent heart before movement toward attack",decide(s),Command::Move);

    s=example();
    s.fighter1.mainWeapon="Bow"; s.fighter1.position={9,9};
    s.fighter2.position={10,9}; s.fighter1.offhandItem="Hammer";
    check("Hammer creates room for bow",decide(s),Command::HitOff);

    s=example();
    s.fighter1.mainWeapon="Bow";
    s.fighter2.position={12,8}; s.fighter2.direction="East";
    check("Bow pursues firing position when enemy moves away",decide(s),Command::Move);

    s=example();
    s.fighter1.position={9,9}; s.fighter1.direction="North";
    s.fighter2.position={10,9};
    check("Sword turns toward nearby enemy",decide(s),Command::TurnRight);

    s=example();
    s.boundsMin={3,3}; s.boundsMax={16,16}; s.turnNumber=15;
    s.fighter1.position={17,14}; s.fighter1.direction="East";
    s.fighter1.activeBonuses={"Reverse"}; s.fighter2.position={8,7};
    check("Reverse moves west while facing east",decide(s),Command::Move);

    s=example();
    s.boundsMin={3,3}; s.boundsMax={16,16}; s.turnNumber=15;
    s.fighter1.position={16,14}; s.fighter1.direction="East";
    s.fighter1.activeBonuses={"Horse"}; s.fighter2.position={8,7};
    check("Horse does not move outward",decide(s),Command::TurnLeft);

    return failures ? 1 : 0;
}
