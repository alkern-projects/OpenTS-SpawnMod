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
#include "gadget.h"
#include "point.h"
#include "rect.h"

#include <vector>

class HouseClass;
class TechnoTypeClass;


/// <summary>
/// The spawn panel: a cheat panel drawn over the tactical view that lists every unit,
/// aircraft, infantry and building type by its cameo. Picking one arms it, and each left
/// click on the map then places it for the chosen owner, free and instantly. A right click
/// disarms it. It only works outside network games, because spawning is not sent as an event.
/// </summary>
class SpawnPanelClass : public GadgetClass
{
		typedef GadgetClass BASECLASS;

	public:
		SpawnPanelClass(void);

		static bool Is_Allowed(void);

		void Toggle(void);
		void Open(void);
		void Close(void);
		bool Is_Open(void) const;

		/// Does the panel own a mouse click at this screen point? Then the tactical map must ignore it.
		bool Wants_Mouse(int x, int y) const;

		/// Draws the panel onto the composite surface; called once per frame by the screen.
		void Render(void);

	protected:
		virtual int Action(unsigned flags, KeyNumType & key) override;

	private:
		virtual int Clicked_On(KeyNumType & key, unsigned flags, int x, int y) override;

		enum TabType {
			TAB_INFANTRY,
			TAB_VEHICLES,
			TAB_AIRCRAFT,
			TAB_BUILDINGS,
			TAB_COUNT
		};

		enum FactionType {
			FACTION_ALL,
			FACTION_GDI,
			FACTION_NOD,
			FACTION_OTHER,
			FACTION_COUNT
		};

		void Layout(void);
		void Build_List(void);
		void Arm(TechnoTypeClass const * type);
		void Disarm(void);
		void Cycle_Owner(int step);
		HouseClass * Owner(void) const;
		int Spawn(Cell const & cell);
		bool Spawn_One(Cell const & cell);
		int Page_Count(void) const;
		int Hit_Cameo(Point2D const & point) const;
		Rect Cameo_Rect(int slot) const;

		Rect PanelRect;
		TabType Tab;
		FactionType Faction;
		int Veterancy;
		int Page;
		int OwnerIndex;
		int Quantity;
		TechnoTypeClass const * Armed;
		bool SwallowRelease;
		bool CloseOnRelease;
		int Hover;
		Point2D MousePoint;
		char Status[96];
		std::vector<TechnoTypeClass const *> List;
};


extern SpawnPanelClass SpawnPanel;

/*
**	Cheat: while set, everything the player's factories build takes one second.
**	Campaign and skirmish only. Not saved.
*/
extern bool CheatFastBuild;

/*
**	More cheats for the player, all campaign and skirmish only and not saved:
**	no damage, power always covering the drain, super weapons kept charged, and no tech
**	level or prerequisite limits on building.
*/
extern bool CheatGodMode;
extern bool CheatUnlimitedPower;
extern bool CheatSuperReady;
extern bool CheatUnlockAll;

/// Keeps the ongoing cheats applied; called once per game frame.
void Cheats_AI(void);
