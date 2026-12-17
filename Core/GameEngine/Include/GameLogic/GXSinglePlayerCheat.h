/*
**	Command & Conquer Generals Zero Hour(tm)
**	Copyright 2025 Electronic Arts Inc.
**
**	This program is free software: you can redistribute it and/or modify
**	it under the terms of the GNU General Public License as published by
**	the Free Software Foundation, either version 3 of the License, or
**	(at your option) any later version.
**
**	This program is distributed in the hope that it will be useful,
**	but WITHOUT ANY WARRANTY; without even the implied warranty of
**	MERCHANTABILITY or FITNESS FOR A PARTICULAR PURPOSE.  See the
**	GNU General Public License for more details.
**
**	You should have received a copy of the GNU General Public License
**	along with this program.  If not, see <http://www.gnu.org/licenses/>.
*/

// GeneralsX @feature Android port 13/11/2026 Cheats for games against the computer only (campaign,
// skirmish, Generals' Challenge), asked for by a player. The menu (CheatMenu.cpp) sends
// MSG_GX_SINGLE_PLAYER_CHEAT, and the game logic applies it (GameLogicDispatch.cpp): so the cheat is
// part of the game's record and a replay of the game repeats it. The logic refuses it whenever the
// game has more than one human player, live or in a replay, so a network game can never take one.
// v3 (28/11/2026): five more cheats. Toggles are derived from the game state itself, never from a
// stored flag, so a replay and a loaded save read them the same way: unlimited power is ON while
// the player's production carries the +100000 cheat bonus (Energy::adjustPower), god mode is ON
// while any of the player's objects is indestructible (BodyModule::setIndestructible).
#pragma once

#include "Common/NameKeyGenerator.h"
#include "Common/Player.h"
#include "Common/PlayerList.h"
#include "GameLogic/GameLogic.h"
#include "GameLogic/Module/BodyModule.h"
#include "GameLogic/Object.h"

namespace GXSinglePlayerCheat
{
/// The cheat power bonus, in kW. No real base reaches this (plants give hundreds), so production
/// at or above it means the bonus is on.
const Int kUnlimitedPowerBonus = 100000;

enum Cheat
{
	ADD_CASH = 0,          ///< +100000 money
	TOGGLE_INSTANT_BUILD,  ///< every unit, building and upgrade done at once (Player::buildsInstantly)
	REVEAL_MAP,            ///< the whole map revealed
	ADD_GENERAL_POINT,     ///< one General's point (science purchase point)
	TOGGLE_UNLIMITED_POWER, ///< +100000 power production, so Low Power never happens (Energy::adjustPower)
	UNLOCK_ALL_SCIENCES,   ///< grant every grantable science, so all General's Powers open at once
	RESET_SPECIAL_POWERS,  ///< every superweapon / General Power cooldown back to ready now
	TOGGLE_GOD_MODE,       ///< the player's current units and buildings take no damage (indestructible)
	PROMOTE_SELECTED,      ///< selected units to Heroic (LEVEL_HEROIC, max veterancy)
	SET_RANK_5,            ///< v4: set the General's rank to 5 stars (Player::setRankLevel, clamped to the game's rank count/limit; grants the rank sciences + purchase points for each rank gained)
	UNREVEAL_MAP,          ///< v6: undo REVEAL_MAP (the Reveal map switch off)
	LOCK_ALL_SCIENCES,     ///< v6: undo UNLOCK_ALL_SCIENCES (Player::resetSciences; the Unlock switch off)
	DEMOTE_SELECTED,       ///< v6: selected units back to Regular (the Promote switch off)
	SET_RANK_1,            ///< v6: rank back to 1 star (the Rank 5 stars switch off)
	COUNT
};

/// Human players who play. Every skirmish and network game also has the "ReplayObserver" player,
/// flagged human (GameLogic::startNewGame), and a network game may have human observers: neither
/// counts (owner's skirmish, 14/11: counted, it hid the menu).
inline Int humanPlayers()
{
	static const NameKeyType observerKey = NAMEKEY("ReplayObserver");
	Int humans = 0;
	if (ThePlayerList)
		for (Int i = 0; i < ThePlayerList->getPlayerCount(); ++i)
		{
			const Player *player = ThePlayerList->getNthPlayer(i);
			if (player && player->getPlayerType() == PLAYER_HUMAN && !player->isPlayerObserver()
				&& player->getPlayerNameKey() != observerKey)
				++humans;
		}
	return humans;
}

/// The logic's test, the same live and in a replay of the game.
/// v2: cheats are allowed whenever you are the only human player,
/// including a LAN/Internet game vs AI only. They are still refused
/// whenever another human player is in the game, so a network game
/// against real people can never take one.
inline Bool allowedInLogic()
{
	return TheGameLogic && humanPlayers() <= 1;
}

/// The menu's test: a game being played (not watched) against the computer.
inline Bool menuAvailable()
{
	return TheGameLogic && TheGameLogic->isInGame() && !TheGameLogic->isInShellGame()
		&& !TheGameLogic->isInReplayGame() && allowedInLogic();
}

/// Unlimited power is on while the player's production carries the cheat bonus.
inline Bool unlimitedPowerOn(const Player *player)
{
	return player && player->getEnergy() && player->getEnergy()->getProduction() >= kUnlimitedPowerBonus;
}

/// God mode is on while any of the player's objects is indestructible. Applies to the units and
/// buildings that exist when it is turned on; units built afterwards are not covered until it is
/// pressed again (off, then on).
inline Bool godModeOn(const Player *player)
{
	if (!player || !TheGameLogic)
		return FALSE;
	for (Object *obj = TheGameLogic->getFirstObject(); obj; obj = obj->getNextObject())
	{
		if (obj->getControllingPlayer() != player)
			continue;
		BodyModuleInterface *body = obj->getBodyModule();
		if (body && body->isIndestructible())
			return TRUE;
	}
	return FALSE;
}
}
