/*******************************************************************************
 *                                O P E N  T S
 *******************************************************************************
 * SPDX-License-Identifier: GPL-3.0-or-later
 * Copyright 2026 OpenTS contributors
 *
 * See LICENSE.md for applicable additional terms and warranty disclaimers.
 ******************************************************************************/

#include "always.h"

#include "orders.h"

#include "_map.h"
#include "cell.h"
#include "foot.h"
#include "globals.h"
#include "house.h"
#include "inline.h"
#include "_keyboar.h"
#include "keyboard.h"
#include "options.h"
#include "goptions.h"
#include "session.h"

#include <deque>
#include <unordered_map>


namespace {

/*
**	A unit counts as having arrived once it is this close to its destination, in leptons.
*/
constexpr int ARRIVE_DISTANCE = 384;

/*
**	A unit that chases a target out of weapon range for this many frames drops it and
**	carries on to its destination.
*/
constexpr int MAX_CHASE_FRAMES = 90;

/*
**	A unit that is sent on again this many times without getting any closer gives up on
**	the leg, so a blocked destination does not hold it forever.
*/
constexpr int MAX_STUCK_TRIES = 40;

struct OrderState {
	std::deque<Cell> Legs;		// Destinations still to visit, in order.
	Cell Current;				// The destination being worked on.
	bool Active = false;		// Is a leg under way?
	int Best = 0;				// Closest the unit has come to the current destination.
	int Stuck = 0;				// Times sent on without getting closer.
	int Chase = 0;				// Frames spent chasing a target out of range.
};

std::unordered_map<FootClass *, OrderState> Orders;


bool Is_Commandable(ObjectClass * object)
{
	if (object == NULL || !object->Is_Foot()) return(false);
	if (object->RTTI != RTTI_UNIT && object->RTTI != RTTI_INFANTRY) return(false);
	TechnoClass * techno = (TechnoClass *)object;
	return(techno->House == PlayerPtr && techno->Can_Player_Move());
}


void Move_To(FootClass * foot, Cell const & cell)
{
	foot->Assign_Mission(MISSION_MOVE);
	foot->SuspendedNavCom = NULL;
	foot->SuspendedTarCom = NULL;
	foot->ArchiveTarget = NULL;
	foot->Clear_Navigation_List();
	foot->Assign_Target(NULL);
	foot->Assign_Destination(&Map[cell]);
}


void Engage(FootClass * foot, AbstractClass * target)
{
	foot->Assign_Mission(MISSION_ATTACK);
	foot->SuspendedNavCom = NULL;
	foot->SuspendedTarCom = NULL;
	foot->Assign_Destination(NULL);
	foot->Assign_Target(target);
}


void Start_Leg(FootClass * foot, OrderState & state)
{
	state.Current = state.Legs.front();
	state.Legs.pop_front();
	state.Active = true;
	state.Best = foot->Distance(Map[state.Current].Center_Coord());
	state.Stuck = 0;
	state.Chase = 0;
	Move_To(foot, state.Current);
}

}


bool AttackMove::Is_Allowed(void)
{
	return(PlayerPtr != NULL && (Session.Type == GAME_NORMAL || Session.Type == GAME_SKIRMISH));
}


bool AttackMove::Is_Queue_Key_Down(void)
{
	return(Keyboard->Down(Options.KeyQueueMove1) || Keyboard->Down(Options.KeyQueueMove2)
		|| Keyboard->Down(Options.KeySelect1) || Keyboard->Down(Options.KeySelect2));
}


bool AttackMove::Issue(Cell const & cell, bool queued)
{
	if (!Is_Allowed() || cell == CELL_NONE) {
		return(false);
	}

	bool any = false;
	for (int index = 0; index < CurrentObject.Count(); index++) {
		ObjectClass * object = CurrentObject[index];
		if (!Is_Commandable(object)) continue;

		FootClass * foot = (FootClass *)object;
		OrderState & state = Orders[foot];
		if (!queued) {
			state.Legs.clear();
			state.Active = false;
		}
		state.Legs.push_back(cell);
		if (!state.Active) {
			Start_Leg(foot, state);
		}

		if (!any) {
			foot->Response_Move();
		}
		any = true;
	}
	return(any);
}


void AttackMove::Forget(AbstractClass const * object)
{
	if (!Orders.empty()) {
		Orders.erase((FootClass *)object);
	}
}


void AttackMove::Forget_Selected(void)
{
	if (Orders.empty()) return;
	for (int index = 0; index < CurrentObject.Count(); index++) {
		Orders.erase((FootClass *)CurrentObject[index]);
	}
}


void AttackMove::Clear(void)
{
	Orders.clear();
}


void AttackMove::AI(void)
{
	if (Orders.empty()) return;

	if (!Is_Allowed()) {
		Orders.clear();
		return;
	}

	for (auto it = Orders.begin(); it != Orders.end(); ) {
		FootClass * foot = it->first;
		OrderState & state = it->second;

		if (!foot->IsActive || foot->IsInLimbo || foot->Strength <= 0 || foot->House != PlayerPtr) {
			it = Orders.erase(it);
			continue;
		}

		if (!state.Active) {
			if (state.Legs.empty()) {
				it = Orders.erase(it);
				continue;
			}
			Start_Leg(foot, state);
		}

		/*
		**	Fighting: keep at it while the target stays in reach. A target that leads the
		**	unit away for too long is dropped so the unit returns to its route.
		*/
		if (foot->TarCom != NULL) {
			if (foot->In_Range(foot->TarCom, 0)) {
				state.Chase = 0;
			} else if (++state.Chase > MAX_CHASE_FRAMES) {
				Move_To(foot, state.Current);
				state.Chase = 0;
			}
			++it;
			continue;
		}
		state.Chase = 0;

		int distance = foot->Distance(Map[state.Current].Center_Coord());

		/*
		**	Arrived: move on to the next destination, or finish and guard the spot.
		*/
		if (distance <= ARRIVE_DISTANCE) {
			if (!state.Legs.empty()) {
				Start_Leg(foot, state);
				++it;
				continue;
			}
			foot->Assign_Mission(MISSION_GUARD);
			it = Orders.erase(it);
			continue;
		}

		/*
		**	On the way: look for an enemy within weapon range.
		*/
		if (foot->Is_Weapon_Equipped()) {
			AbstractClass * target = foot->Greatest_Threat(THREAT_RANGE, foot->Center_Coord(), false);
			if (target != NULL) {
				Engage(foot, target);
				++it;
				continue;
			}
		}

		/*
		**	Nothing to fight: make sure the unit is still heading for the destination. A unit
		**	that keeps stopping without getting closer gives up on this leg.
		*/
		if (distance < state.Best - 256) {
			state.Best = distance;
			state.Stuck = 0;
		}
		if (foot->Mission != MISSION_MOVE || foot->NavCom == NULL) {
			if (++state.Stuck > MAX_STUCK_TRIES) {
				state.Active = false;
				if (state.Legs.empty()) {
					foot->Assign_Mission(MISSION_GUARD);
					it = Orders.erase(it);
					continue;
				}
			} else {
				Move_To(foot, state.Current);
			}
		}
		++it;
	}
}
