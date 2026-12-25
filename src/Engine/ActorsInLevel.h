// Copyright (C) 2026 Arno Ansems
// 
// This program is free software: you can redistribute it and/or modify 
// it under the terms of the GNU General Public License as published by 
// the Free Software Foundation, either version 3 of the License, or 
// (at your option) any later version. 
// 
// This program is distributed in the hope that it will be useful, 
// but WITHOUT ANY WARRANTY; without even the implied warranty of 
// MERCHANTABILITY or FITNESS FOR A PARTICULAR PURPOSE.  See the 
// GNU General Public License for more details. 
// 
// You should have received a copy of the GNU General Public License 
// along with this program.  If not, see http://www.gnu.org/licenses/ 

#pragma once

#include <array>
#include <vector>
#include <memory>
#include <cstdint>

class Actor;

class ActorsInLevel
{
public:
    explicit ActorsInLevel(const uint16_t levelWidth, const uint16_t levelHeight);
    ~ActorsInLevel();

    uint16_t GetNumberOfBlockingActors() const;
    void InsertBlockingActor(const uint16_t x, const uint16_t y, std::unique_ptr<Actor>&& actor);
    Actor* GetBlockingActor(const uint16_t x, const uint16_t y) const;
    void MoveBlockingActor(const uint16_t oldX, const uint16_t oldY, const uint16_t newX, const uint16_t newY);
    void MoveBlockingActorToNonBlocking(const uint16_t x, const uint16_t y);
    uint16_t GetNumberOfNonBlockingActors() const;
    Actor* GetNonBlockingActor(const uint16_t index) const;
    uint16_t GetMaxNonBlockingActors() const;
    void InsertNonBlockingActor(std::unique_ptr<Actor>&& actor);
    void RemoveActor(const Actor* actor);

private:
    static constexpr uint16_t m_maxNonBlockingActors = 100;
    bool FindFreeIndexForNonBlockingActor(const Actor* actor, uint16_t& freeIndex) const;
    uint16_t GetBlockingActorIndex(const uint16_t x, const uint16_t y) const;

    const uint16_t m_levelWidth;
    const uint16_t m_levelHeight;
    std::vector<std::unique_ptr<Actor>> m_blockingActors;
    std::array<std::unique_ptr<Actor>, m_maxNonBlockingActors> m_nonBlockingActors;
};