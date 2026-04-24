#pragma once

#include <array>
#include <exception>
#include <optional>

class InvalidOperation : public std::exception {
public:
    const char* what() const noexcept override {
        return "invalid operation";
    }
};

struct PlayInfo {
    int dummyCount = 0;
    int magnifierCount = 0;
    int converterCount = 0;
    int cageCount = 0;
};

class GameState {
public:
    enum class BulletType { Live, Blank };
    enum class ItemType { Dummy, Magnifier, Converter, Cage };

    GameState() {
        hp[0] = 5;
        hp[1] = 5;
        currentPlayer = 0;
        liveCount = 0;
        blankCount = 0;
        cageActive = false;
        cageUsedThisTurn = false;
        knownTopBullet = std::nullopt;
    }

    void fireAtOpponent(BulletType topBulletBeforeAction) {
        knownTopBullet = std::nullopt;
        if (topBulletBeforeAction == BulletType::Live) {
            hp[1 - currentPlayer]--;
            liveCount--;
        } else {
            blankCount--;
        }
        
        if (winnerId() != -1) return;

        if (cageActive) {
            cageActive = false;
        } else {
            endTurn();
        }
    }

    void fireAtSelf(BulletType topBulletBeforeAction) {
        knownTopBullet = std::nullopt;
        bool turnEnds = false;
        if (topBulletBeforeAction == BulletType::Live) {
            hp[currentPlayer]--;
            liveCount--;
            turnEnds = true;
        } else {
            blankCount--;
            turnEnds = false;
        }

        if (winnerId() != -1) return;

        if (turnEnds) {
            if (cageActive) {
                cageActive = false;
            } else {
                endTurn();
            }
        }
    }

    void useDummy(BulletType topBulletBeforeUse) {
        if (getItemCount(currentPlayer, ItemType::Dummy) <= 0) throw InvalidOperation();
        decrementItemCount(currentPlayer, ItemType::Dummy);
        knownTopBullet = std::nullopt;
        if (topBulletBeforeUse == BulletType::Live) {
            liveCount--;
        } else {
            blankCount--;
        }
    }

    void useMagnifier(BulletType topBulletBeforeUse) {
        if (getItemCount(currentPlayer, ItemType::Magnifier) <= 0) throw InvalidOperation();
        decrementItemCount(currentPlayer, ItemType::Magnifier);
        knownTopBullet = topBulletBeforeUse;
    }

    void useConverter(BulletType topBulletBeforeUse) {
        if (getItemCount(currentPlayer, ItemType::Converter) <= 0) throw InvalidOperation();
        decrementItemCount(currentPlayer, ItemType::Converter);
        if (topBulletBeforeUse == BulletType::Live) {
            liveCount--;
            blankCount++;
            knownTopBullet = BulletType::Blank;
        } else {
            blankCount--;
            liveCount++;
            knownTopBullet = BulletType::Live;
        }
    }

    void useCage() {
        if (getItemCount(currentPlayer, ItemType::Cage) <= 0) throw InvalidOperation();
        if (cageUsedThisTurn) throw InvalidOperation();
        decrementItemCount(currentPlayer, ItemType::Cage);
        cageActive = true;
        cageUsedThisTurn = true;
    }

    void reloadBullets(int live, int blank) {
        liveCount = live;
        blankCount = blank;
        knownTopBullet = std::nullopt;
    }

    void reloadItem(int playerId, ItemType item) {
        if (playerId == 0 || playerId == 1) {
            if (item == ItemType::Dummy) items[playerId].dummyCount++;
            else if (item == ItemType::Magnifier) items[playerId].magnifierCount++;
            else if (item == ItemType::Converter) items[playerId].converterCount++;
            else if (item == ItemType::Cage) items[playerId].cageCount++;
        }
    }

    double nextLiveBulletProbability() const {
        if (knownTopBullet.has_value()) {
            return *knownTopBullet == BulletType::Live ? 1.0 : 0.0;
        }
        int total = liveCount + blankCount;
        if (total == 0) return 0.0;
        return static_cast<double>(liveCount) / total;
    }

    double nextBlankBulletProbability() const {
        if (knownTopBullet.has_value()) {
            return *knownTopBullet == BulletType::Blank ? 1.0 : 0.0;
        }
        int total = liveCount + blankCount;
        if (total == 0) return 0.0;
        return static_cast<double>(blankCount) / total;
    }

    int winnerId() const {
        if (hp[0] <= 0) return 1;
        if (hp[1] <= 0) return 0;
        return -1;
    }

private:
    int hp[2];
    PlayInfo items[2];
    int currentPlayer;
    int liveCount;
    int blankCount;
    bool cageActive;
    bool cageUsedThisTurn;
    std::optional<BulletType> knownTopBullet;

    void endTurn() {
        currentPlayer = 1 - currentPlayer;
        cageActive = false;
        cageUsedThisTurn = false;
    }

    int getItemCount(int playerId, ItemType item) const {
        if (item == ItemType::Dummy) return items[playerId].dummyCount;
        if (item == ItemType::Magnifier) return items[playerId].magnifierCount;
        if (item == ItemType::Converter) return items[playerId].converterCount;
        if (item == ItemType::Cage) return items[playerId].cageCount;
        return 0;
    }

    void decrementItemCount(int playerId, ItemType item) {
        if (item == ItemType::Dummy) items[playerId].dummyCount--;
        else if (item == ItemType::Magnifier) items[playerId].magnifierCount--;
        else if (item == ItemType::Converter) items[playerId].converterCount--;
        else if (item == ItemType::Cage) items[playerId].cageCount--;
    }
};
