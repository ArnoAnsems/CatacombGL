// Copyright (C) 2022 Arno Ansems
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

#include "SavedGameInDosFormatLoader.h"
#include "SavedGamesInDosFormat.h"
#include "ISavedGameConverter.h"
#include "Actor.h"
#include "Logging.h"
#include "StringUtility.h"

namespace
{
    const actorDirection DosDirToDirection(const uint16_t dir)
    {
        return
            (dir == 0u) ? north :
            (dir == 1u) ? east :
            (dir == 2u) ? south :
            (dir == 3u) ? west :
            (dir == 4u) ? northeast :
            (dir == 5u) ? southeast :
            (dir == 6u) ? southwest :
            (dir == 7u) ? northwest :
            (dir == 8u) ? nodir :
            nodir;
    }

};

SavedGameInDosFormatLoader::SavedGameInDosFormatLoader(
    const SavedGameInDosFormat& savedGameInDosFormat,
    const ISavedGameConverter& savedGameConverter,
    const std::map<uint16_t, const DecorateActor>& decorateActors) :
    m_savedGameInDosFormat(savedGameInDosFormat),
    m_savedGameConverter(savedGameConverter),
    m_decorateActors(decorateActors)
{
}

Actor* SavedGameInDosFormatLoader::LoadPlayerActor() const
{
    const SavedGameInDosFormat::ObjectInDosFormat& playerObject = m_savedGameInDosFormat.GetObject(0);
    const float playerX = DosToGLCoordinate(playerObject.x);
    const float playerY = DosToGLCoordinate(playerObject.y);
    Actor* playerActor = new Actor(playerX, playerY, 0, m_decorateActors.at(11));
    playerActor->SetAngle(DosToGLAngle(playerObject.angle));
    playerActor->SetHealth(m_savedGameInDosFormat.GetBody());
    playerActor->SetTile((const uint8_t)playerObject.tilex, (const uint8_t)playerObject.tiley);

    return playerActor;
}

uint16_t SavedGameInDosFormatLoader::GetNextObjectIndex(const uint16_t currentObjectLocation, const uint16_t currentObjectIndex)
{
    uint16_t nextObjectIndex = m_savedGameInDosFormat.GetNumberOfObjects();

    const uint16_t expectedNextObjectIndex = m_savedGameInDosFormat.GetObject(currentObjectIndex).next;
    if (expectedNextObjectIndex != 0)
    {
        nextObjectIndex = 0;
        while (nextObjectIndex < m_savedGameInDosFormat.GetNumberOfObjects())
        {
            if (m_savedGameInDosFormat.GetObject(nextObjectIndex).prev == currentObjectLocation)
            {
                break;
            }

            nextObjectIndex++;
        }

        if (nextObjectIndex == m_savedGameInDosFormat.GetNumberOfObjects())
        {
            const std::string warningMessage =
                "WARNING: next object (" + StringUtility::IntToHexadecimal(expectedNextObjectIndex) +
                ") expected in linked list, but no object points to previous object (" +
                StringUtility::IntToHexadecimal(currentObjectLocation) + ")";
            Logging::Instance().AddLogMessage(warningMessage);
        }
    }
    
    return nextObjectIndex;
}

void SavedGameInDosFormatLoader::LoadActors(
    Actor** blockingActors,
    Actor** nonBlockingActors,
    const uint16_t levelWidth,
    const uint16_t levelHeight)
{
    uint16_t nonBlockingIndex = 0;

    uint16_t currentObjectLocation = m_savedGameInDosFormat.GetObjectsMemoryLocation();
    uint16_t currentObjectIndex = 0;

    do
    {
        const SavedGameInDosFormat::ObjectInDosFormat& dosObject = m_savedGameInDosFormat.GetObject(currentObjectIndex);
        if (dosObject.obclass != 1) // Skip player object
        {
            const uint16_t actorId = m_savedGameConverter.GetActorId(dosObject);
            const auto it = m_decorateActors.find(actorId);
            if (it != m_decorateActors.end())
            {
                const DecorateActor& decorateActor = it->second;
                const float x = DosToGLCoordinate(dosObject.x);
                const float y = DosToGLCoordinate(dosObject.y);
                Actor* actor = new Actor(x, y, 0, decorateActor);
                actor->SetTile((uint8_t)dosObject.tilex, (uint8_t)dosObject.tiley);
                actor->SetAngle(DosToGLAngle(dosObject.angle));
                actor->SetActive(m_savedGameConverter.IsActive(dosObject.active));
                actor->SetHealth(dosObject.hitpoints);
                actor->SetTemp1(dosObject.temp1);
                actor->SetTemp2(dosObject.temp2);
                actor->SetDirection(DosDirToDirection(dosObject.dir));
                actor->SetState(m_savedGameConverter.GetDecorateStateId(dosObject), 0);
                actor->SetAnimationFrame(m_savedGameConverter.GetAnimationFrame(dosObject));
                actor->SetTimeToNextAction(0);
                actor->SetSolid(IsSolid(actor->GetState()));
                actor->SetActionPerformed(true);

                if (CanDropItem(decorateActor))
                {
                    if (m_savedGameConverter.ShouldAlwaysDropItem() || actor->GetTemp1() != 0)
                    {
                        // Drop a red key
                        actor->SetTemp1(35);
                    }
                }

                if (SpawnsAsStatue(decorateActor) && actor->GetState() == StateIdHidden)
                {
                    actor->SetHealth(decorateActor.initialHealth);

                    // Catacomb Armageddon stores the delay time of the hanging skeleton in Temp1.
                    // Unfortunately, CatacombGL accidently expects it to be in Temp2.
                    // Hence, why the value of Temp1 is also stored in Temp2 here.
                    if (actor->GetTemp1() > 0 && actor->GetTemp2() == 0)
                    {
                        actor->SetTemp2(actor->GetTemp1());
                    }
                }

                if (IsPortal(decorateActor) && actor->GetState() == StateIdHidden)
                {
                    // Catacomb Apocalypse stores the delay time of the portal in Temp1.
                    // Unfortunately, CatacombGL accidently expects it to be in Temp2.
                    // Hence, why the value of Temp1 is also stored in Temp2 here.
                    if (actor->GetTemp1() > 0 && actor->GetTemp2() == 0)
                    {
                        actor->SetTemp2(actor->GetTemp1());
                    }
                }

                if (IsTimeLord(decorateActor))
                {
                    if (actor->GetTemp1() == 0)
                    {
                        actor->SetState(StateIdHidden, 0u);
                        actor->SetHealth(decorateActor.initialHealth);
                    }
                }

                if (SpawnsAsBunny(decorateActor) && (actor->GetState() == StateIdPeekAlternative || actor->GetState() == StateIdPeek))
                {
                    actor->SetHealth(decorateActor.initialHealth);
                    actor->SetTemp2(actor->GetTemp2() * 20);
                }

                if (actor->GetAction() == ActionFakeWall)
                {
                    actor->SetActive(true);
                }

                if (decorateActor.initialState == StateIdProjectileFly || m_savedGameConverter.IsInertObject(dosObject.obclass))
                {
                    nonBlockingActors[nonBlockingIndex] = actor;
                    nonBlockingIndex++;
                }
                else
                {
                    if (dosObject.tilex < levelWidth && dosObject.tiley < levelHeight)
                    {
                        blockingActors[(dosObject.tiley * levelWidth) + dosObject.tilex] = actor;
                    }
                    else
                    {
                        const std::string warningMessage =
                            "WARNING: actor (" + std::to_string(decorateActor.id) + ") out of bounds at (" +
                            std::to_string(dosObject.tilex) + "," + std::to_string(dosObject.tiley) + ")";
                        Logging::Instance().AddLogMessage(warningMessage);
                        delete actor;
                    }
                }
            }
            else
            {
                const std::string warningMessage =
                    "WARNING: Unidentified actor at (" + std::to_string(dosObject.tilex) + "," + std::to_string(dosObject.tiley) + ") "
                    "with state16=" + StringUtility::IntToHexadecimal(dosObject.state16) +
                    " and state32=" + StringUtility::IntToHexadecimal(dosObject.state32);
                Logging::Instance().AddLogMessage(warningMessage);
            }
        }

        currentObjectIndex = GetNextObjectIndex(currentObjectLocation, currentObjectIndex);
        currentObjectLocation = dosObject.next;
    } while (currentObjectIndex != m_savedGameInDosFormat.GetNumberOfObjects());
}

uint32_t SavedGameInDosFormatLoader::GetPlayerState32() const
{
    const SavedGameInDosFormat::ObjectInDosFormat& playerObject = m_savedGameInDosFormat.GetObject(0);
    return playerObject.state32;
}

constexpr float SavedGameInDosFormatLoader::DosToGLCoordinate(const int32_t dosCoordinate)
{
    const float dosToGLScaleFactor = 65536.0f;
    return (float)dosCoordinate / dosToGLScaleFactor;
}

constexpr float SavedGameInDosFormatLoader::DosToGLAngle(const int16_t dosAngle)
{
    return static_cast<float>((360u + 90u - dosAngle) % 360u);
}

constexpr bool SavedGameInDosFormatLoader::IsSolid(const DecorateStateId stateId)
{
    return
        (stateId == StateIdWalk ||
         stateId == StateIdAttack ||
         stateId == StateIdPain ||
         stateId == StateIdRise ||
         stateId == StateIdSink ||
         stateId == StateIdDecoration);
}

bool SavedGameInDosFormatLoader::CanDropItem(const DecorateActor& decorateActor)
{
    bool canDropItem = false;
    for (const auto& state : decorateActor.states)
    {
        for (const auto& animation : state.second.animation)
        {
            canDropItem |= (animation.action == ActionDropItem);
        }
    }

    return canDropItem;
}

bool SavedGameInDosFormatLoader::SpawnsAsStatue(const DecorateActor& decorateActor)
{
    bool spawnsAsStatue = false;
    const auto& hiddenState = decorateActor.states.find(StateIdHidden);
    if (hiddenState != decorateActor.states.end())
    {
        spawnsAsStatue = (hiddenState->second.animation.front().pictureIndex != 0);
    }

    return spawnsAsStatue;
}

bool SavedGameInDosFormatLoader::SpawnsAsBunny(const DecorateActor& decorateActor)
{
    return decorateActor.initialState == StateIdPeekAlternative;
}

bool SavedGameInDosFormatLoader::IsPortal(const DecorateActor& decorateActor)
{
    bool isPortal = false;
    const auto& pickupState = decorateActor.states.find(StateIdPickup);
    if (pickupState != decorateActor.states.end())
    {
        isPortal = (pickupState->second.animation.front().action == ActionWarpToOtherLevel);
    }
    return isPortal;
}

bool SavedGameInDosFormatLoader::IsTimeLord(const DecorateActor& decorateActor)
{
    return (decorateActor.initialHealth == 16);
}