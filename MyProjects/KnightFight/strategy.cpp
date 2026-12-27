#include "strategy.hpp"

#include <algorithm>
#include <array>
#include <cmath>

using kf::Command;
using kf::FighterState;
using kf::MatchState;
using kf::Position;

namespace {
const std::array<Position, 4> directions = {{{0,-1}, {1,0}, {0,1}, {-1,0}}};
using Decision = std::optional<Command>;

int directionNumber(const FighterState& fighter) {
    auto direction = kf::parseDirection(fighter.direction);
    return direction ? static_cast<int>(*direction) : 0;
}

bool samePosition(Position a, Position b) {
    return a.x == b.x && a.y == b.y;
}

int distance(Position a, Position b) {
    return std::abs(a.x-b.x) + std::abs(a.y-b.y);
}

bool hasBonus(const FighterState& fighter, const std::string& bonus) {
    return std::find(fighter.activeBonuses.begin(), fighter.activeBonuses.end(),
                     bonus) != fighter.activeBonuses.end();
}

int shrink(const MatchState& state, int futureTurns) {
    return std::max(0, (state.turnNumber + futureTurns) / 5 - state.boundsMin.x);
}

int margin(Position p, const MatchState& state, int futureTurns = 0) {
    return std::min({p.x-state.boundsMin.x, state.boundsMax.x-p.x,
                     p.y-state.boundsMin.y, state.boundsMax.y-p.y})
           - (futureTurns > 0 ? shrink(state, futureTurns) : 0);
}

bool canHit(const FighterState& fighter, Position position,
            int direction, Position target) {
    Position f = directions[direction];
    int dx = target.x-position.x, dy = target.y-position.y;
    int ahead = dx*f.x + dy*f.y;
    int side = std::abs(dx*f.y - dy*f.x);
    if (fighter.mainWeapon == "Sword") return ahead == 1 && side <= 1;
    if (fighter.mainWeapon == "Spear") return side == 0 && (ahead == 1 || ahead == 2);
    if (fighter.mainWeapon == "Bow")
        return (dx == 0 || dy == 0) &&
               (distance(position,target) == 3 || distance(position,target) == 4);
    return false;
}

Position moveDestination(const FighterState& fighter, int direction,
                         const FighterState& enemy) {
    Position f = directions[direction];
    if (hasBonus(fighter, "Reverse")) { f.x = -f.x; f.y = -f.y; }
    int length = hasBonus(fighter, "Horse") ? 2 : 1;
    Position next = {fighter.position.x + f.x*length, fighter.position.y + f.y*length};
    if (samePosition(next, enemy.position)) {
        if (length == 1) return fighter.position;
        next = {next.x + f.x, next.y + f.y};
    }
    return next;
}

bool dangerousBonus(Position p, const MatchState& state) {
    for (const auto& bonus : state.bonuses)
        if (!bonus.isCollected && !bonus.isDestroyed && samePosition(p,bonus.position) &&
            (bonus.type == "Storm" || bonus.type == "Reverse" || bonus.type == "Tp"))
            return true;
    return false;
}

int turnsNeeded(int current, int target) {
    int diff = std::abs(current-target);
    return std::min(diff,4-diff);
}

Command turnToward(int current, int target) {
    if (current == target) return Command::Move;
    return (target-current+4)%4 == 3 ? Command::TurnLeft : Command::TurnRight;
}

int outsideDistance(Position p, const MatchState& state, int futureTurns) {
    int s = shrink(state, futureTurns);
    return std::max({state.boundsMin.x+s-p.x,p.x-state.boundsMax.x+s,0}) +
           std::max({state.boundsMin.y+s-p.y,p.y-state.boundsMax.y+s,0});
}

Decision moveToward(const MatchState& state, const FighterState& me,
                    const FighterState& enemy, Position target, bool escape = false) {
    int current = directionNumber(me);
    int bestScore = 0;
    Decision best;
    for (int d=0; d<4; ++d) {
        Position next = moveDestination(me,d,enemy);
        if (samePosition(next,me.position) || next.x<0 || next.x>=20 ||
            next.y<0 || next.y>=20 || dangerousBonus(next,state)) continue;
        int turns = turnsNeeded(current,d);
        int arrival = turns+1;
        if (margin(next,state,arrival)<0 &&
            (!escape || outsideDistance(next,state,arrival) >=
                        outsideDistance(me.position,state,arrival))) continue;
        int damage = 0;
        for (int t=1; t<=turns; ++t)
            if (margin(me.position,state,t)<0) ++damage;
        if (damage >= me.hitPoints) continue;
        if (margin(next,state,arrival)<0 && damage+1 >= me.hitPoints) continue;

        int gain = distance(me.position,target)-distance(next,target);
        int score = 4*gain-turns;
        if (escape)
            score += 12*(outsideDistance(me.position,state,arrival) -
                         outsideDistance(next,state,arrival));
        if (score > bestScore) {
            bestScore = score;
            best = turnToward(current,d);
        }
    }
    return best;
}

Decision attackPosition(const MatchState& state, const FighterState& me,
                         const FighterState& enemy, Position target) {
    if (margin(target,state)<0) return std::nullopt;
    int current = directionNumber(me);
    int bestCost = 10000;
    Decision best;
    for (int x=target.x-4; x<=target.x+4; ++x)
        for (int y=target.y-4; y<=target.y+4; ++y) {
            Position p{x,y};
            if (samePosition(p,enemy.position) || dangerousBonus(p,state)) continue;
            int steps = distance(me.position,p);
            if (margin(p,state,std::max(1,steps))<0) continue;
            for (int d=0; d<4; ++d) {
                if (!canHit(me,p,d,target) || (steps==0 && me.mainWeapon=="Bow")) continue;
                Decision action = steps==0
                    ? (d==current ? Decision{} : Decision{turnToward(current,d)})
                    : moveToward(state,me,enemy,p);
                if (!action) continue;
                int cost = 4*steps + turnsNeeded(current,d);
                if (me.mainWeapon=="Bow") cost = 4*steps;
                if (*action==Command::Move) --cost;
                if (cost < bestCost) { bestCost = cost; best = action; }
            }
        }
    return best;
}

bool usefulOffhand(const MatchState& state, const FighterState& me,
                   const FighterState& enemy, int direction) {
    Position f = directions[direction];
    int dx = enemy.position.x-me.position.x, dy = enemy.position.y-me.position.y;
    int ahead = dx*f.x+dy*f.y;
    int side = std::abs(dx*f.y-dy*f.x);
    if (me.offhandItem=="Shield")
        return ahead>0 && side<=ahead &&
               canHit(enemy,enemy.position,directionNumber(enemy),me.position);
    if (side!=0 || ahead<=0) return false;
    if (me.offhandItem=="Hammer" && ahead==1)
        return me.mainWeapon=="Bow" ||
               margin({enemy.position.x+2*f.x,enemy.position.y+2*f.y},state,1)<0;
    if (me.offhandItem!="GrapplingHook" || ahead>5) return false;
    for (const auto& bonus : state.bonuses) {
        if (bonus.isCollected || bonus.isDestroyed) continue;
        int bx=bonus.position.x-me.position.x, by=bonus.position.y-me.position.y;
        int gap=bx*f.x+by*f.y;
        if (bx*f.y==by*f.x && gap>0 && gap<ahead) return false;
    }
    if (me.mainWeapon=="Sword") return ahead==3;
    if (me.mainWeapon=="Spear") return ahead==3 || ahead==4;
    return me.mainWeapon=="Bow" && ahead==5;
}

Decision nearbyBonus(const MatchState& state, const FighterState& me,
                     const FighterState& enemy, bool urgent) {
    Decision best;
    int bestDist = 3;
    for (const auto& b : state.bonuses) {
        if (b.isCollected || b.isDestroyed) continue;
        bool important = (b.type=="Heart" && me.hitPoints<me.maxHitPoints) ||
                         (b.type=="Bolt" && enemy.hitPoints==1);
        bool useful = b.type=="Heart" || b.type=="Bolt" || b.type=="Horse" || b.type=="Ring";
        if (!useful || important!=urgent) continue;
        int dist = distance(me.position,b.position);
        if (dist==0 || dist>=bestDist || margin(b.position,state,dist+1)<0) continue;
        auto action = moveToward(state,me,enemy,b.position);
        if (action) { bestDist=dist; best=action; }
    }
    return best;
}
}

std::optional<Command> chooseCommand(const MatchState& state,
                                     const FighterState& me, const FighterState& enemy) {
    int direction = directionNumber(me);
    Position center = {me.position.x<=9 ? 9 : 10, me.position.y<=9 ? 9 : 10};
    bool danger = margin(me.position,state,1)<0;
    bool bow = me.mainWeapon=="Bow";
    Position predicted = moveDestination(enemy,directionNumber(enemy),me);
    bool hitNow = canHit(me,me.position,direction,enemy.position);
    bool hitNext = canHit(me,me.position,direction,predicted);
    bool goodHit = bow ? hitNext && (hitNow ||
                    distance(me.position,predicted)<distance(me.position,enemy.position))
                       : hitNow;

    if (goodHit && (!danger || (enemy.hitPoints==1 && me.hitPoints>1)))
        return Command::HitMain;

    if (danger || margin(me.position,state,3)<0) {
        if (auto escape = moveToward(state,me,enemy,center,true)) return escape;
        if (danger) {
            if (hitNow) return Command::HitMain;
            if (usefulOffhand(state,me,enemy,direction)) return Command::HitOff;
            return std::nullopt;
        }
    }

    if (usefulOffhand(state,me,enemy,direction)) return Command::HitOff;
    if (auto bonus = nearbyBonus(state,me,enemy,true)) return bonus;

    if (bow && hitNow && !hitNext) {
        if (auto attack = attackPosition(state,me,enemy,predicted)) return attack;
        return Command::HitMain;
    }
    if (auto attack = attackPosition(state,me,enemy,enemy.position)) return attack;
    if (auto bonus = nearbyBonus(state,me,enemy,false)) return bonus;
    return moveToward(state,me,enemy,center);
}
