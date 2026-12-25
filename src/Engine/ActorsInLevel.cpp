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

#include "ActorsInLevel.h"
#include "Actor.h"
#include "Logging.h"

ActorsInLevel::ActorsInLevel(const uint16_t levelWidth, const uint16_t levelHeight) :
    m_levelWidth(levelWidth),
    m_levelHeight(levelHeight)
{
    const uint16_t mapSize = m_levelWidth * m_levelHeight;
    m_blockingActors.resize(mapSize);
}

ActorsInLevel::~ActorsInLevel()
{

}

uint16_t ActorsInLevel::GetBlockingActorIndex(const uint16_t x, const uint16_t y) const
{
    return (y * m_levelWidth) + x;
}

uint16_t ActorsInLevel::GetMaxNonBlockingActors() const
{
    return m_maxNonBlockingActors;
}

void ActorsInLevel::InsertBlockingActor(const uint16_t x, const uint16_t y, std::unique_ptr<Actor>&& actor)
{
    if (x >= m_levelWidth || y >= m_levelHeight)
    {
        Logging::Instance().FatalError("InsertBlockingActor(" + std::to_string(x) + "," + std::to_string(y) + ") is outside of bounds (" + std::to_string(m_levelWidth) + "," + std::to_string(m_levelHeight) + ")");
    }

    m_blockingActors.at(GetBlockingActorIndex(x, y)) = std::move(actor);
}

Actor* ActorsInLevel::GetBlockingActor(const uint16_t x, const uint16_t y) const
{
    if (x >= m_levelWidth || y >= m_levelHeight)
    {
        Logging::Instance().FatalError("GetBlockingActor(" + std::to_string(x) + "," + std::to_string(y) + ") is outside of bounds (" + std::to_string(m_levelWidth) + "," + std::to_string(m_levelHeight) + ")");
    }

    return m_blockingActors.at(GetBlockingActorIndex(x, y)).get();
}

void ActorsInLevel::MoveBlockingActor(const uint16_t oldX, const uint16_t oldY, const uint16_t newX, const uint16_t newY)
{
    if (oldX != newX || oldY != newY)
    {
        m_blockingActors.at(GetBlockingActorIndex(newX, newY)) = std::move(m_blockingActors.at(GetBlockingActorIndex(oldX, oldY)));
    }
}

bool ActorsInLevel::FindFreeIndexForNonBlockingActor(const Actor* actor, uint16_t& freeIndex) const
{
    uint16_t i = 0;

    // To ensure that there is always a free index available when Nemesis needs to drop a key,
    // the last five indices can only be occupied by bonus items.
    // To ensure that the corpses of fallen monsters can spawn after crystal hour glass usages, the
    // ten indices before that cannot be occupied by projectiles.
    constexpr uint16_t maxNonBonusItems = m_maxNonBlockingActors - 5;
    constexpr uint16_t maxProjectiles = maxNonBonusItems - 10;
    const bool isBonusItem = (actor->GetDecorateActor().initialState == StateIdWaitForPickup);
    const bool isProjectile = (actor->GetDecorateActor().initialState == StateIdProjectileFly);
    const uint8_t maxActorIndex = isBonusItem ? m_maxNonBlockingActors : isProjectile ? maxProjectiles : maxNonBonusItems;

    while (i < maxActorIndex && m_nonBlockingActors.at(i))
    {
        i++;
    }
    if (i < maxActorIndex)
    {
        freeIndex = i;
    }

    return (i < maxActorIndex);
}

void ActorsInLevel::MoveBlockingActorToNonBlocking(const uint16_t x, const uint16_t y)
{
    Actor* actor = GetBlockingActor(x, y);
    if (actor != nullptr)
    {
        uint16_t freeIndex = 0;
        const bool isFreeSpotFound = FindFreeIndexForNonBlockingActor(actor, freeIndex);
        if (isFreeSpotFound)
        {
            m_nonBlockingActors.at(freeIndex) = std::move(m_blockingActors.at(GetBlockingActorIndex(x, y)));
        }
        else
        {
            // No free space left; just remove the actor
            m_blockingActors.at(GetBlockingActorIndex(x, y)).reset();
        }
    }
}

Actor* ActorsInLevel::GetNonBlockingActor(const uint16_t index) const
{
    return m_nonBlockingActors.at(index).get();
}

void ActorsInLevel::InsertNonBlockingActor(std::unique_ptr<Actor>&& actor)
{
    uint16_t freeIndex = 0;
    const bool isFreeSpotFound = FindFreeIndexForNonBlockingActor(actor.get(), freeIndex);
    if (isFreeSpotFound)
    {
        m_nonBlockingActors.at(freeIndex) = std::move(actor);
    }
    else
    {
        // No free space left; just remove the actor
        actor.reset();
    }
}

void ActorsInLevel::RemoveActor(const Actor* actor)
{
    if (actor != nullptr)
    {
        for (uint16_t i = 0; i < m_maxNonBlockingActors; i++)
        {
            if (m_nonBlockingActors.at(i).get() == actor)
            {
                m_nonBlockingActors.at(i).reset();
            }
        }

        for (uint16_t i = 0; i < m_levelWidth * m_levelHeight; i++)
        {
            if (m_blockingActors.at(i).get() == actor)
            {
                m_blockingActors.at(i).reset();
            }
        }
    }
}

uint16_t ActorsInLevel::GetNumberOfBlockingActors() const
{
    uint16_t numberOfBlockingActors = 0;
    for (uint16_t i = 0; i < m_levelWidth * m_levelHeight; i++)
    {
        if (m_blockingActors.at(i))
        {
            numberOfBlockingActors++;
        }
    }

    return numberOfBlockingActors;
}

uint16_t ActorsInLevel::GetNumberOfNonBlockingActors() const
{
    uint16_t numberOfNonBlockingActors = 0;
    for (uint16_t i = 0; i < m_maxNonBlockingActors; i++)
    {
        if (m_nonBlockingActors.at(i))
        {
            numberOfNonBlockingActors++;
        }
    }

    return numberOfNonBlockingActors;
}