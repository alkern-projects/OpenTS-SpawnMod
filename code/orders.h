/*******************************************************************************
 *                                O P E N  T S
 *******************************************************************************
 * SPDX-License-Identifier: GPL-3.0-or-later
 * Copyright 2026 OpenTS contributors
 *
 * See LICENSE.md for applicable additional terms and warranty disclaimers.
 ******************************************************************************/

#pragma once

#include "coord.h"

class AbstractClass;


/// <summary>
/// Attack move orders for the player's ground units.
/// A unit on attack move keeps heading for its destination and only stops to fight enemies
/// that come within weapon range, then carries on. Orders can be queued (hold the queue move
/// key) so a unit works through several destinations in turn.
/// The state lives on this machine only, so attack move orders are limited to campaign and
/// skirmish games; multiplayer falls back to the classic guard area order.
/// </summary>
namespace AttackMove {

	/// Are attack move orders handled here in the current game?
	bool Is_Allowed(void);

	/// Is a queue key held (Shift or the queue move key), so a new order is added after the current ones?
	bool Is_Queue_Key_Down(void);

	/// Gives the selected units an attack move order to this cell. Returns true if any unit took it.
	bool Issue(Cell const & cell, bool queued);

	/// Drops any attack move order of this object; called when it leaves the game.
	void Forget(AbstractClass const * object);

	/// Drops the attack move orders of the selected objects, when the player gives them another order.
	void Forget_Selected(void);

	/// Advances every attack move order; called once per game frame.
	void AI(void);

	/// Forgets every order, when a scenario ends or loads.
	void Clear(void);

}
