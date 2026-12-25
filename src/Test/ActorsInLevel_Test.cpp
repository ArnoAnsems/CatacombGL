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

#include <gtest/gtest.h>
#include "../Engine/ActorsInLevel.h"
#include "../Engine/Actor.h"

namespace
{
    const DecorateActor fakeDecorateBonus =
    {
        1,   // Id
        5, // spawnOnAllDifficulties;
        5, // spawnOnNormalAndHard;
        5,  // spawnOnHard
        1,  // initialHealth;
        0.5f,    // size;
        Never,  // radarVisibility;
        EgaBrightWhite,   // radarColor;
        {},
        StateIdWaitForPickup,   // initialState;
        0,  // meleeDamage;
        0, // hitSound;
        0,    // speed;
        0, // actionParameter
        0 // ProjectileId
    };

    const DecorateActor fakeDecorateMonster =
    {
        1,   // Id
        53, // spawnOnAllDifficulties;
        52, // spawnOnNormalAndHard;
        0,  // spawnOnHard;
        5,  // initialHealth;
        35 * pixelRadius,    // size;
        WithPurpleGem,  // radarVisibility;
        EgaBrightMagenta,   // radarColor;
        {},
        StateIdHidden,   // initialState;
        8,  // meleeDamage;
        0, // hitSound;
        2500,    // speed;
        0, // actionParameter
        0 // ProjectileId
    };

    const DecorateActor fakeDecorateProjectile =
    {
        1,   // Id
        0, // spawnOnAllDifficulties;
        0, // spawnOnNormalAndHard;
        0,  // spawnOnHard;
        1,  // initialHealth;
        7 * pixelRadius,    // size;
        Flickering,  // radarVisibility;
        EgaBrightWhite,   // radarColor;
        {},
        StateIdProjectileFly,   // initialState;
        1,  // damage;
        0, // hitSound;
        10000,    // speed;
        0, // actionParameter
        0 // ProjectileId
    };
}

class ActorsInLevel_Test : public ::testing::Test
{
public:
    ActorsInLevel_Test::ActorsInLevel_Test() :
        m_actorsInLevel(m_levelWidth, m_levelHeight)
    {
    }

protected:
    static constexpr uint16_t m_levelWidth = 2;
    static constexpr uint16_t m_levelHeight = 5;
    ActorsInLevel m_actorsInLevel;
};

TEST_F(ActorsInLevel_Test, WhenInsertingBlockingActorThenActorIsAtLocation)
{
    std::unique_ptr<Actor> fakeBonusActor = std::make_unique<Actor>(1.5f, 4.5f, 0, fakeDecorateBonus);
    const Actor* pointerToActor = fakeBonusActor.get();
    m_actorsInLevel.InsertBlockingActor(1, 4, std::move(fakeBonusActor));
    EXPECT_EQ(pointerToActor, m_actorsInLevel.GetBlockingActor(1, 4));
}

TEST_F(ActorsInLevel_Test, WhenMovingBlockingActorThenActorIsAtNewLocation)
{
    std::unique_ptr<Actor> fakeBonusActor = std::make_unique<Actor>(1.5f, 4.5f, 0, fakeDecorateBonus);
    const Actor* pointerToActor = fakeBonusActor.get();
    m_actorsInLevel.InsertBlockingActor(1, 3, std::move(fakeBonusActor));
    m_actorsInLevel.MoveBlockingActor(1, 3, 0, 1);
    EXPECT_EQ(nullptr, m_actorsInLevel.GetBlockingActor(1, 3));
}

TEST_F(ActorsInLevel_Test, WhenMovingBlockingActorToSameLocationThenActorIsStillAtLocation)
{
    std::unique_ptr<Actor> fakeBonusActor = std::make_unique<Actor>(1.5f, 4.5f, 0, fakeDecorateBonus);
    const Actor* pointerToActor = fakeBonusActor.get();
    m_actorsInLevel.InsertBlockingActor(0, 4, std::move(fakeBonusActor));
    m_actorsInLevel.MoveBlockingActor(0, 4, 0, 4);
    EXPECT_EQ(pointerToActor, m_actorsInLevel.GetBlockingActor(0, 4));
}

TEST_F(ActorsInLevel_Test, WhenMovingAbsentActorThenActorStillAbsent)
{
    m_actorsInLevel.MoveBlockingActor(1, 2, 0, 1);
    EXPECT_EQ(nullptr, m_actorsInLevel.GetBlockingActor(0, 1));
}

TEST_F(ActorsInLevel_Test, WhenAdding101BonusNonBlockingActorsThen100ArePresent)
{
    for (uint16_t i = 0; i < 101u; i++)
    {
        std::unique_ptr<Actor> fakeBonusActor = std::make_unique<Actor>(1.5f, 4.5f, 0, fakeDecorateBonus);
        m_actorsInLevel.InsertNonBlockingActor(std::move(fakeBonusActor));
    }
    EXPECT_EQ(100u, m_actorsInLevel.GetNumberOfNonBlockingActors());
}

TEST_F(ActorsInLevel_Test, WhenAdding101MonsterNonBlockingActorsThen95ArePresent)
{
    for (uint16_t i = 0; i < 101u; i++)
    {
        std::unique_ptr<Actor> fakeMonsterActor = std::make_unique<Actor>(1.5f, 4.5f, 0, fakeDecorateMonster);
        m_actorsInLevel.InsertNonBlockingActor(std::move(fakeMonsterActor));
    }
    EXPECT_EQ(95u, m_actorsInLevel.GetNumberOfNonBlockingActors());
}

TEST_F(ActorsInLevel_Test, WhenAdding101ProjectileNonBlockingActorsThen85ArePresent)
{
    for (uint16_t i = 0; i < 101u; i++)
    {
        std::unique_ptr<Actor> fakeProjectileActor = std::make_unique<Actor>(1.5f, 4.5f, 0, fakeDecorateProjectile);
        m_actorsInLevel.InsertNonBlockingActor(std::move(fakeProjectileActor));
    }
    EXPECT_EQ(85u, m_actorsInLevel.GetNumberOfNonBlockingActors());
}

TEST_F(ActorsInLevel_Test, WhenMovingAbsentBlockingActorToNonBlockingActorsThenNothingHappens)
{
    m_actorsInLevel.MoveBlockingActorToNonBlocking(0, 1);
    EXPECT_EQ(0u, m_actorsInLevel.GetNumberOfNonBlockingActors());
}

TEST_F(ActorsInLevel_Test, WhenMovingBlockingActorToNonBlockingActorsThenActorIsMoved)
{
    std::unique_ptr<Actor> fakeBonusActor = std::make_unique<Actor>(1.5f, 4.5f, 0, fakeDecorateBonus);
    const Actor* pointerToActor = fakeBonusActor.get();
    m_actorsInLevel.InsertBlockingActor(0, 4, std::move(fakeBonusActor));
    EXPECT_EQ(1u, m_actorsInLevel.GetNumberOfBlockingActors());
    EXPECT_EQ(0u, m_actorsInLevel.GetNumberOfNonBlockingActors());

    m_actorsInLevel.MoveBlockingActorToNonBlocking(0, 4);
    EXPECT_EQ(nullptr, m_actorsInLevel.GetBlockingActor(0, 4));
    EXPECT_EQ(pointerToActor, m_actorsInLevel.GetNonBlockingActor(0));
    EXPECT_EQ(0u, m_actorsInLevel.GetNumberOfBlockingActors());
    EXPECT_EQ(1u, m_actorsInLevel.GetNumberOfNonBlockingActors());
}

TEST_F(ActorsInLevel_Test, WhenMovingBlockingActorToFullNonBlockingActorsThenActorIsRemoved)
{
    for (uint16_t i = 0; i < 100u; i++)
    {
        std::unique_ptr<Actor> fakeBonusActor = std::make_unique<Actor>(1.5f, 4.5f, 0, fakeDecorateBonus);
        m_actorsInLevel.InsertNonBlockingActor(std::move(fakeBonusActor));
    }
    std::unique_ptr<Actor> fakeBonusActor = std::make_unique<Actor>(1.5f, 4.5f, 0, fakeDecorateBonus);
    m_actorsInLevel.InsertBlockingActor(1, 3, std::move(fakeBonusActor));

    m_actorsInLevel.MoveBlockingActorToNonBlocking(1, 3);
    EXPECT_EQ(nullptr, m_actorsInLevel.GetBlockingActor(1, 3));
    EXPECT_EQ(0u, m_actorsInLevel.GetNumberOfBlockingActors());
    EXPECT_EQ(100u, m_actorsInLevel.GetNumberOfNonBlockingActors());
}

TEST_F(ActorsInLevel_Test, WhenRemovingBlockingActorThenActorIsRemoved)
{
    std::unique_ptr<Actor> fakeBonusActor = std::make_unique<Actor>(1.5f, 4.5f, 0, fakeDecorateBonus);
    const Actor* pointerToActor = fakeBonusActor.get();
    m_actorsInLevel.InsertBlockingActor(1, 4, std::move(fakeBonusActor));
    m_actorsInLevel.RemoveActor(pointerToActor);
    EXPECT_EQ(nullptr, m_actorsInLevel.GetBlockingActor(1, 4));
    EXPECT_EQ(0u, m_actorsInLevel.GetNumberOfBlockingActors());
}

TEST_F(ActorsInLevel_Test, WhenRemovingNonBlockingActorThenActorIsRemoved)
{
    std::unique_ptr<Actor> fakeBonusActor = std::make_unique<Actor>(1.5f, 4.5f, 0, fakeDecorateBonus);
    const Actor* pointerToActor = fakeBonusActor.get();
    m_actorsInLevel.InsertNonBlockingActor(std::move(fakeBonusActor));
    m_actorsInLevel.RemoveActor(pointerToActor);
    EXPECT_EQ(nullptr, m_actorsInLevel.GetNonBlockingActor(0));
    EXPECT_EQ(0u, m_actorsInLevel.GetNumberOfNonBlockingActors());
}

TEST_F(ActorsInLevel_Test, WhenRemovingAbsentActorThenNothingHappens)
{
    m_actorsInLevel.RemoveActor(nullptr);
    EXPECT_EQ(0u, m_actorsInLevel.GetNumberOfBlockingActors());
    EXPECT_EQ(0u, m_actorsInLevel.GetNumberOfNonBlockingActors());
}