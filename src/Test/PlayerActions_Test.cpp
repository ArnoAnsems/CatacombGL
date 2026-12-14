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
#include "../Engine/PlayerActions.h"

class PlayerActions_Test : public ::testing::Test
{
};

TEST_F(PlayerActions_Test, WhenEnteringLevelAndActionActiveThenActionIsIgnored)
{
	PlayerActions playerActions;
	playerActions.ResetForNewLevel();
	playerActions.SetActionActive(MoveForward, true);
	EXPECT_FALSE(playerActions.GetActionActive(MoveForward));
}

TEST_F(PlayerActions_Test, WhenEnteringLevelAndActionInactiveThenActionCanBeSet)
{
	PlayerActions playerActions;
	playerActions.ResetForNewLevel();
	playerActions.SetActionActive(TurnLeft, false);
	playerActions.SetActionActive(TurnLeft, true);
	EXPECT_TRUE(playerActions.GetActionActive(TurnLeft));
}
