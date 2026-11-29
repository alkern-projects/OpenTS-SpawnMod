/*******************************************************************************
 *                                O P E N  T S
 *******************************************************************************
 * SPDX-License-Identifier: GPL-3.0-or-later
 * Copyright 2026 OpenTS contributors
 *
 * See LICENSE.md for applicable additional terms and warranty disclaimers.
 ******************************************************************************/

#include "always.h"

#include "spawn.h"

#include "_convert.h"
#include "_map.h"
#include "_rect.h"
#include "_rules.h"
#include "_surface.h"
#include "aircraft.h"
#include "airctype.h"
#include "building.h"
#include "builtype.h"
#include "cell.h"
#include "conquer.h"
#include "dialog.h"
#include "draw.h"
#include "dsurface.h"
#include "globals.h"
#include "house.h"
#include "houstype.h"
#include "infantry.h"
#include "infatype.h"
#include "keyboard.h"
#include "map.h"
#include "rules.h"
#include "scheme.h"
#include "session.h"
#include "shapeset.h"
#include "stimer.h"
#include "super.h"
#include "overtype.h"
#include "rgb.h"
#include "surface.h"
#include "unit.h"
#include "unittype.h"
#include "voc.h"

#include "color.hh"
#include "mouse.hh"

#include <algorithm>
#include <cstdio>
#include <cstdlib>


SpawnPanelClass SpawnPanel;
bool CheatFastBuild = false;
bool CheatGodMode = false;
bool CheatUnlimitedPower = false;
bool CheatSuperReady = false;
bool CheatUnlockAll = false;


namespace {

constexpr int COLUMNS = 6;
constexpr int ROWS = 4;
constexpr int CAMEO_W = 64;
constexpr int CAMEO_H = 48;
constexpr int GAP = 2;
constexpr int PAD = 4;
constexpr int BAR_H = 14;
constexpr int PER_PAGE = COLUMNS * ROWS;

constexpr int PANEL_W = PAD * 2 + COLUMNS * CAMEO_W + (COLUMNS - 1) * GAP;
constexpr int HEADER_Y = PAD;
constexpr int TABS_Y = HEADER_Y + BAR_H + GAP;
constexpr int FACTION_Y = TABS_Y + BAR_H + GAP;
constexpr int GRID_Y = FACTION_Y + BAR_H + GAP;
constexpr int FOOTER_Y = GRID_Y + ROWS * CAMEO_H + (ROWS - 1) * GAP + GAP;
constexpr int CHEAT_COLS = 5;
constexpr int CHEAT_ROWS = 2;
constexpr int CHEATS_Y = FOOTER_Y + BAR_H + GAP;
constexpr int PANEL_H = CHEATS_Y + CHEAT_ROWS * BAR_H + (CHEAT_ROWS - 1) * GAP + PAD;
constexpr int CHEAT_W = (PANEL_W - PAD * 2 - GAP * (CHEAT_COLS - 1)) / CHEAT_COLS;
constexpr int MONEY_AMOUNT = 10000;

constexpr int OWNER_X = 52;
constexpr int OWNER_W = 190;
constexpr int QTY_X = OWNER_X + OWNER_W + GAP;
constexpr int QTY_W = 64;
constexpr int CLOSE_W = 44;
constexpr int VET_X = QTY_X + QTY_W + GAP;
constexpr int PAGE_W = 20;

constexpr int QUANTITIES[] = {1, 5, 10};

char const * const TAB_NAMES[] = {"Infantry", "Vehicles", "Aircraft", "Buildings"};
char const * const FACTION_NAMES[] = {"All", "GDI", "Nod", "Other"};
char const * const VETERANCY_NAMES[] = {"Rookie", "Vet", "Elite"};

enum CheatType {
	CHEAT_FAST_BUILD,
	CHEAT_MONEY,
	CHEAT_REVEAL,
	CHEAT_GOD,
	CHEAT_POWER,
	CHEAT_SUPER,
	CHEAT_UNLOCK,
	CHEAT_HEAL,
	CHEAT_ELITE,
	CHEAT_DELETE,
	CHEAT_COUNT
};

char const * const CHEAT_NAMES[CHEAT_COUNT] = {
	"Fast Build", "+10000", "Reveal Map", "God Mode", "Power",
	"SW Ready", "Unlock All", "Heal Sel", "Elite Sel", "Delete Sel"
};

/*
**	Is this cheat a switch that is currently on? One-shot cheats are never on.
*/
bool Cheat_Is_On(int cheat)
{
	switch (cheat) {
		case CHEAT_FAST_BUILD:	return(CheatFastBuild);
		case CHEAT_GOD:			return(CheatGodMode);
		case CHEAT_POWER:		return(CheatUnlimitedPower);
		case CHEAT_SUPER:		return(CheatSuperReady);
		case CHEAT_UNLOCK:		return(CheatUnlockAll);
		case CHEAT_REVEAL:		return(PlayerPtr != NULL && PlayerPtr->IsVisionary);
		default:				return(false);
	}
}

/*
**	Carries out a cheat button and writes what happened into the status text.
*/
void Cheat_Execute(int cheat, char * status, size_t size)
{
	auto onoff = [](bool on) { return(on ? "ON" : "OFF"); };

	switch (cheat) {
		case CHEAT_FAST_BUILD:
			CheatFastBuild = !CheatFastBuild;
			std::snprintf(status, size, "Fast build %s (1 sec)", onoff(CheatFastBuild));
			break;

		case CHEAT_MONEY:
			PlayerPtr->Refund_Money(MONEY_AMOUNT, INCOME_TRIGGER);
			std::snprintf(status, size, "+%d credits", MONEY_AMOUNT);
			break;

		case CHEAT_REVEAL:
			Map.Reveal_The_Map(PlayerPtr);
			std::snprintf(status, size, "Map revealed");
			break;

		case CHEAT_GOD:
			CheatGodMode = !CheatGodMode;
			std::snprintf(status, size, "God mode %s", onoff(CheatGodMode));
			break;

		case CHEAT_POWER:
			CheatUnlimitedPower = !CheatUnlimitedPower;
			PlayerPtr->RecalcPower = true;
			std::snprintf(status, size, "Unlimited power %s", onoff(CheatUnlimitedPower));
			break;

		case CHEAT_SUPER:
			CheatSuperReady = !CheatSuperReady;
			std::snprintf(status, size, "Super weapons always ready %s", onoff(CheatSuperReady));
			break;

		case CHEAT_UNLOCK:
			CheatUnlockAll = !CheatUnlockAll;
			PlayerPtr->IsRecalcNeeded = true;
			std::snprintf(status, size, "Unlock all %s", onoff(CheatUnlockAll));
			break;

		case CHEAT_HEAL:
		case CHEAT_ELITE:
		case CHEAT_DELETE: {
			/*
			**	Work on a copy: deleting an object takes it out of the selection.
			*/
			std::vector<ObjectClass *> picked;
			for (int index = 0; index < CurrentObject.Count(); index++) {
				picked.push_back(CurrentObject[index]);
			}
			int done = 0;
			for (ObjectClass * object : picked) {
				if (object == NULL || !object->IsActive) continue;
				if (cheat == CHEAT_HEAL) {
					object->Strength = object->Class_Of()->MaxStrength;
					object->Mark(MARK_CHANGE);
					done++;
				} else if (cheat == CHEAT_ELITE) {
					TechnoClass * techno = dynamic_cast<TechnoClass *>(object);
					if (techno != NULL) {
						techno->Veterancy.Set_Elite(true);
						done++;
					}
				} else {
					object->Delete_Me();
					done++;
				}
			}
			char const * verb = (cheat == CHEAT_HEAL) ? "Healed" : (cheat == CHEAT_ELITE) ? "Promoted" : "Deleted";
			if (done > 0) {
				std::snprintf(status, size, "%s %d selected", verb, done);
			} else {
				std::snprintf(status, size, "Select something first");
			}
			break;
		}

		default:
			break;
	}
}

/*
**	The ownable bit of a house type, or zero when the scenario has no such house type.
*/
int House_Bit(char const * name)
{
	HousesType house = HouseTypeClass::From_Name(name);
	return((house >= 0 && house < 31) ? (1 << house) : 0);
}

int Pixel(int r, int g, int b)
{
	return(DSurface::Build_Hicolor_Pixel(r, g, b));
}

bool Is_Within(Rect const & rect, Point2D const & point)
{
	return(point.X >= rect.X && point.X < rect.X + rect.Width && point.Y >= rect.Y && point.Y < rect.Y + rect.Height);
}

}


SpawnPanelClass::SpawnPanelClass(void) :
	GadgetClass(0, 0, 1, 1, LEFTPRESS|LEFTHELD|LEFTRELEASE|LEFTUP|RIGHTPRESS|RIGHTHELD|RIGHTRELEASE|RIGHTUP),
	PanelRect(0, 0, PANEL_W, PANEL_H),
	Tab(TAB_INFANTRY),
	Faction(FACTION_ALL),
	Veterancy(0),
	Page(0),
	OwnerIndex(-1),
	Quantity(0),
	Armed(NULL),
	SwallowRelease(false),
	CloseOnRelease(false),
	Hover(-1),
	MousePoint(0, 0),
	Status{}
{
}


/// <summary>
/// Spawning changes the game state on this machine only, so it is refused whenever other
/// machines share the simulation.
/// </summary>
bool SpawnPanelClass::Is_Allowed(void)
{
	return(PlayerPtr != NULL && (Session.Type == GAME_NORMAL || Session.Type == GAME_SKIRMISH));
}


bool SpawnPanelClass::Is_Open(void) const
{
	for (GadgetClass const * gadget = GScreenClass::Buttons; gadget != NULL; gadget = (GadgetClass const *)gadget->Get_Next()) {
		if (gadget == this) {
			return(true);
		}
	}
	return(false);
}


void SpawnPanelClass::Toggle(void)
{
	if (Is_Open()) {
		Close();
	} else {
		Open();
	}
}


void SpawnPanelClass::Open(void)
{
	if (!Is_Allowed()) {
		Session.Messages.Add_Message(NULL, 0, "Spawn panel is off in network games.", PlayerPtr != NULL ? PlayerPtr->Scheme : 0, TextPrintType(TPF_6PT_GRAD|TPF_USE_GRAD_PAL|TPF_FULLSHADOW), TIMER_SECOND * 4);
		return;
	}

	if (Is_Open()) {
		return;
	}

	/*
	**	The map rebuilds its gadget list on a new scenario or a load, which drops this panel
	**	without unlinking it, so its stale links are cleared rather than followed.
	*/
	Zap();

	Armed = NULL;
	SwallowRelease = false;
	Hover = -1;
	Status[0] = '\0';
	if (OwnerIndex < 0 || OwnerIndex >= Houses.Count() || Houses[OwnerIndex] != PlayerPtr) {
		OwnerIndex = Houses.ID(PlayerPtr);
	}

	Layout();
	Build_List();

	/*
	**	The panel goes to the head of the list so that it sees the clicks before the
	**	tactical map does.
	*/
	if (GScreenClass::Buttons != NULL) {
		Add_Head(*GScreenClass::Buttons);
	}
	GScreenClass::Buttons = this;
	Flag_To_Redraw();
}


void SpawnPanelClass::Close(void)
{
	Disarm();
	SwallowRelease = false;
	if (Is_Open()) {
		Map.Remove_A_Button(*this);
	}
	Zap();
}


void SpawnPanelClass::Layout(void)
{
	PanelRect.X = TacticalRect.X + 8;
	PanelRect.Y = TacticalRect.Y + 8;
	PanelRect.Width = PANEL_W;
	PanelRect.Height = PANEL_H;
	X = TacticalRect.X;
	Y = TacticalRect.Y;
	Width = TacticalRect.Width;
	Height = TacticalRect.Height;
}


void SpawnPanelClass::Build_List(void)
{
	List.clear();

	/*
	**	The faction filter uses the Owner= list of each type: a type both sides can build
	**	shows under GDI and under Nod, and one neither side owns falls under Other.
	*/
	int gdi = House_Bit("GDI");
	int nod = House_Bit("Nod");
	FactionType faction = Faction;

	auto wanted = [gdi, nod, faction](TechnoTypeClass const * type) {
		if (type == NULL || type->Level < 0 || type->Level > 10) return(false);
		int own = type->Get_Ownable();
		switch (faction) {
			case FACTION_GDI:	return((own & gdi) != 0);
			case FACTION_NOD:	return((own & nod) != 0);
			case FACTION_OTHER:	return((own & (gdi | nod)) == 0);
			default:			return(true);
		}
	};

	switch (Tab) {
		case TAB_INFANTRY:
			for (int i = 0; i < InfantryTypes.Count(); i++) {
				if (wanted(InfantryTypes[i]) && InfantryTypes[i]->Get_Image_Data() != NULL) List.push_back(InfantryTypes[i]);
			}
			break;

		case TAB_VEHICLES:
			for (int i = 0; i < UnitTypes.Count(); i++) {
				if (wanted(UnitTypes[i])) List.push_back(UnitTypes[i]);
			}
			break;

		case TAB_AIRCRAFT:
			for (int i = 0; i < AircraftTypes.Count(); i++) {
				if (wanted(AircraftTypes[i])) List.push_back(AircraftTypes[i]);
			}
			break;

		case TAB_BUILDINGS:
			for (int i = 0; i < BuildingTypes.Count(); i++) {
				BuildingTypeClass const * type = BuildingTypes[i];
				// An upgrade only fits onto an existing building, so it is left to the sidebar.
				if (wanted(type) && type->PowersUpBuilding.empty() && type->Get_Image_Data() != NULL) List.push_back(type);
			}
			break;

		default:
			break;
	}

	Page = std::clamp(Page, 0, Page_Count() - 1);
}


int SpawnPanelClass::Page_Count(void) const
{
	return(std::max(1, ((int)List.size() + PER_PAGE - 1) / PER_PAGE));
}


HouseClass * SpawnPanelClass::Owner(void) const
{
	if (OwnerIndex >= 0 && OwnerIndex < Houses.Count() && Houses[OwnerIndex] != NULL) {
		return(Houses[OwnerIndex]);
	}
	return(PlayerPtr);
}


void SpawnPanelClass::Cycle_Owner(int step)
{
	int count = Houses.Count();
	if (count <= 0) return;

	int index = Houses.ID(Owner());
	for (int tries = 0; tries < count; tries++) {
		index = (index + step + count) % count;
		HouseClass * house = Houses[index];
		if (house != NULL && !house->IsDefeated) {
			OwnerIndex = index;
			return;
		}
	}
}


void SpawnPanelClass::Arm(TechnoTypeClass const * type)
{
	Disarm();

	if (type->RTTI == RTTI_BUILDINGTYPE) {
		if (Map.PendingObjectPtr != NULL) {
			std::snprintf(Status, sizeof(Status), "Place the sidebar building first.");
			return;
		}

		/*
		**	The placement cursor is borrowed for the footprint. The house is left unset so that
		**	the proximity and shroud checks pass: a spawned building may go anywhere clear.
		*/
		Map.PendingObject = type;
		Map.PendingHouse = HOUSE_NONE;
		Map.Set_Cursor_Shape(type->Occupy_List(true));
		Map.Set_Cursor_Pos();
	}

	Unselect_All();
	Armed = type;
	Status[0] = '\0';
}


void SpawnPanelClass::Disarm(void)
{
	if (Armed != NULL && Armed->RTTI == RTTI_BUILDINGTYPE && Map.PendingObjectPtr == NULL && Map.PendingObject == Armed) {
		Map.Set_Cursor_Shape(NULL);
		Map.PendingObject = NULL;
		Map.PendingHouse = HOUSE_NONE;
	}
	Armed = NULL;
}


/// <summary>
/// Creates one object of the armed type at the cell, or does nothing if it cannot stand there.
/// </summary>
bool SpawnPanelClass::Spawn_One(Cell const & cell)
{
	if (Armed == NULL || !Map.In_Radar(cell)) {
		return(false);
	}

	HouseClass * house = Owner();
	CellClass & cellptr = Map[cell];
	Coord coord;

	switch (Armed->RTTI) {
		case RTTI_BUILDINGTYPE:
			if (!Armed->Legal_Placement(cell, house)) return(false);
			break;

		case RTTI_INFANTRYTYPE:
			if (!cellptr.Is_Clear_To_Move(Armed->Speed, true, false)) return(false);
			coord = cellptr.Closest_Free_Spot(cellptr.Cell_Coord());
			if (coord == COORD_NONE) return(false);
			break;

		default:
			if (!cellptr.Is_Clear_To_Move(Armed->Speed, false, false)) return(false);
			coord = cellptr.Cell_Coord();
			break;
	}

	ObjectClass * obj = Armed->Create_One_Of(house);
	if (obj == NULL) {
		return(false);
	}

	bool placed = (Armed->RTTI == RTTI_BUILDINGTYPE) ? obj->Unlimbo(cell) : obj->Unlimbo(coord, DIR_S);
	if (!placed) {
		delete obj;
		return(false);
	}

	TechnoClass * techno = (TechnoClass *)obj;
	if (Armed->RTTI == RTTI_BUILDINGTYPE) {
		BuildingTypeClass * btype = (BuildingTypeClass *)Armed;
		if (btype->IsFirestormWall) {
			Map.Place_Firestorm_Wall(cell, house, btype);
		} else if (btype->ToOverlay != NULL && btype->ToOverlay->IsWall) {
			Map.Place_Wall(cell, house, btype);
		}
	} else {
		techno->Enter_Idle_Mode();
		if (Veterancy == 1) techno->Veterancy.Set_Veteran(true);
		if (Veterancy == 2) techno->Veterancy.Set_Elite(true);
	}

	if (house == PlayerPtr && techno->IsActive && !techno->DiscoveredBy[PlayerPtr]) {
		techno->Revealed(PlayerPtr);
	}
	return(true);
}


/// <summary>
/// Places the chosen quantity, filling the clicked cell first and then rings around it.
/// </summary>
int SpawnPanelClass::Spawn(Cell const & cell)
{
	if (Armed == NULL || cell == CELL_NONE) {
		return(0);
	}

	if (Armed->RTTI == RTTI_BUILDINGTYPE) {
		return(Spawn_One(cell) ? 1 : 0);
	}

	int wanted = QUANTITIES[Quantity];
	int made = 0;
	for (int radius = 0; radius <= 8 && made < wanted; radius++) {
		for (int dy = -radius; dy <= radius && made < wanted; dy++) {
			for (int dx = -radius; dx <= radius && made < wanted; dx++) {
				if (std::max(std::abs(dx), std::abs(dy)) != radius) continue;
				Cell trycell(cell.X + dx, cell.Y + dy);
				while (made < wanted && Spawn_One(trycell)) {
					made++;
					if (Armed->RTTI != RTTI_INFANTRYTYPE) break;
				}
			}
		}
	}
	return(made);
}


Rect SpawnPanelClass::Cameo_Rect(int slot) const
{
	int column = slot % COLUMNS;
	int row = slot / COLUMNS;
	return(Rect(PanelRect.X + PAD + column * (CAMEO_W + GAP), PanelRect.Y + GRID_Y + row * (CAMEO_H + GAP), CAMEO_W, CAMEO_H));
}


int SpawnPanelClass::Hit_Cameo(Point2D const & point) const
{
	for (int slot = 0; slot < PER_PAGE; slot++) {
		int index = Page * PER_PAGE + slot;
		if (index >= (int)List.size()) break;
		if (Is_Within(Cameo_Rect(slot), point)) return(index);
	}
	return(-1);
}


/// <summary>
/// Reports whether a click at this screen point belongs to the panel: anywhere on the panel,
/// and anywhere on the map while a type is armed for placing. The tactical map reads raw
/// mouse messages on its own, so it asks here first and leaves such clicks alone.
/// </summary>
bool SpawnPanelClass::Wants_Mouse(int x, int y) const
{
	if (!Is_Open()) {
		return(false);
	}
	Point2D point(x, y);
	return(Is_Within(PanelRect, point) || (Armed != NULL && Is_Within(TacticalRect, point)));
}


int SpawnPanelClass::Clicked_On(KeyNumType & key, unsigned flags, int x, int y)
{
	flags &= Flags;
	if (flags == 0) {
		return(false);
	}

	Point2D point(x, y);
	bool inpanel = Is_Within(PanelRect, point);
	bool intactical = Is_Within(TacticalRect, point);
	bool release = (flags & (LEFTRELEASE|RIGHTRELEASE)) != 0;

	if (inpanel || (Armed != NULL && intactical) || (SwallowRelease && release)) {
		MousePoint = point;
		return(Action(flags, key));
	}

	if (!inpanel) {
		Hover = -1;
	}
	return(false);
}


int SpawnPanelClass::Action(unsigned flags, KeyNumType & key)
{
	Point2D point = MousePoint;

	bool inpanel = Is_Within(PanelRect, point);
	Hover = inpanel ? Hit_Cameo(point) : -1;

	if (flags & (LEFTRELEASE|RIGHTRELEASE)) {
		SwallowRelease = false;
		key = KN_NONE;
		// Closing waits for the release, so the tactical map never sees half of the click.
		if (CloseOnRelease) {
			CloseOnRelease = false;
			Close();
		}
		return(true);
	}

	if (flags & RIGHTPRESS) {
		SwallowRelease = true;
		key = KN_NONE;
		if (inpanel) {
			Point2D rel = point - PanelRect.Top_Left();
			if (rel.Y >= HEADER_Y && rel.Y < HEADER_Y + BAR_H && rel.X >= OWNER_X && rel.X < OWNER_X + OWNER_W) {
				Cycle_Owner(-1);
				return(true);
			}
		}
		Disarm();
		return(true);
	}

	if (flags & LEFTPRESS) {
		SwallowRelease = true;
		key = KN_NONE;

		if (!inpanel) {
			Cell cell = Map.Click_Cell_Calc(point);
			if (Armed != NULL && Armed->RTTI == RTTI_BUILDINGTYPE) {
				Map.Set_Cursor_Pos(cell);
				cell = Map.ZoneCell + Map.ZoneOffset;
			}
			int made = Spawn(cell);
			if (made > 0) {
				if (Armed->RTTI == RTTI_BUILDINGTYPE) Sound_Effect(Rule->BuildingSlam);
				std::snprintf(Status, sizeof(Status), "Spawned %d %s", made, Armed->Full_Name());
			} else {
				Sound_Effect(Rule->ScoldSound);
				std::snprintf(Status, sizeof(Status), "No room there.");
			}
			return(true);
		}

		Point2D rel = point - PanelRect.Top_Left();

		if (rel.Y >= HEADER_Y && rel.Y < HEADER_Y + BAR_H) {
			if (rel.X >= OWNER_X && rel.X < OWNER_X + OWNER_W) {
				Cycle_Owner(1);
			} else if (rel.X >= QTY_X && rel.X < QTY_X + QTY_W) {
				Quantity = (Quantity + 1) % (int)std::size(QUANTITIES);
			} else if (rel.X >= VET_X && rel.X < PANEL_W - PAD - CLOSE_W - GAP) {
				Veterancy = (Veterancy + 1) % (int)std::size(VETERANCY_NAMES);
			} else if (rel.X >= PANEL_W - PAD - CLOSE_W) {
				CloseOnRelease = true;
			}
			return(true);
		}

		if (rel.Y >= TABS_Y && rel.Y < TABS_Y + BAR_H) {
			int tabw = (PANEL_W - PAD * 2) / TAB_COUNT;
			int tab = std::clamp((rel.X - PAD) / tabw, 0, TAB_COUNT - 1);
			if (tab != Tab) {
				Tab = (TabType)tab;
				Page = 0;
				Build_List();
			}
			return(true);
		}

		if (rel.Y >= CHEATS_Y && rel.Y < CHEATS_Y + CHEAT_ROWS * (BAR_H + GAP)) {
			int row = (rel.Y - CHEATS_Y) / (BAR_H + GAP);
			int col = (rel.X - PAD) / (CHEAT_W + GAP);
			if (rel.X >= PAD && col >= 0 && col < CHEAT_COLS && row >= 0 && row < CHEAT_ROWS) {
				Cheat_Execute(row * CHEAT_COLS + col, Status, sizeof(Status));
			}
			return(true);
		}

		if (rel.Y >= FACTION_Y && rel.Y < FACTION_Y + BAR_H) {
			int facw = (PANEL_W - PAD * 2) / FACTION_COUNT;
			int faction = std::clamp((rel.X - PAD) / facw, 0, FACTION_COUNT - 1);
			if (faction != Faction) {
				Faction = (FactionType)faction;
				Page = 0;
				Build_List();
			}
			return(true);
		}

		if (rel.Y >= FOOTER_Y && rel.Y < FOOTER_Y + BAR_H) {
			if (rel.X < PAD + PAGE_W) {
				Page = (Page + Page_Count() - 1) % Page_Count();
			} else if (rel.X >= PANEL_W - PAD - PAGE_W) {
				Page = (Page + 1) % Page_Count();
			}
			return(true);
		}

		int index = Hit_Cameo(point);
		if (index >= 0) {
			if (List[index] == Armed) {
				Disarm();
			} else {
				Arm(List[index]);
			}
		}
		return(true);
	}

	/*
	**	Mouse movement: over the panel the arrow is shown; over the map while armed, the
	**	cursor follows for the footprint and shows whether the spot is free.
	*/
	if (inpanel) {
		Map.Override_Mouse_Shape(MOUSE_NORMAL, false);
	} else if (Armed != NULL) {
		Cell cell = Map.Click_Cell_Calc(point);
		if (Armed->RTTI == RTTI_BUILDINGTYPE) {
			if (cell != CELL_NONE && cell != Map.ZoneCell) Map.Set_Cursor_Pos(cell);
			Map.Override_Mouse_Shape(MOUSE_NORMAL, false);
		} else {
			bool ok = cell != CELL_NONE && Map.In_Radar(cell) && Map[cell].Is_Clear_To_Move(Armed->Speed, Armed->RTTI == RTTI_INFANTRYTYPE, false);
			Map.Override_Mouse_Shape(ok ? MOUSE_CAN_MOVE : MOUSE_NO_MOVE, false);
		}
	}
	return(true);
}


void SpawnPanelClass::Render(void)
{
	if (!Is_Open()) {
		if (Armed != NULL) Disarm();
		return;
	}

	if (!Is_Allowed()) {
		Close();
		return;
	}

	Layout();

	Surface & surface = *CompositeSurface;
	int offx = TacticalRect.X;
	Rect panel(PanelRect.X - offx, PanelRect.Y, PanelRect.Width, PanelRect.Height);

	auto local = [&](int x, int y, int w, int h) {
		return(Rect(panel.X + x, panel.Y + y, w, h));
	};

	ColorScheme * white = Fetch_Scheme_By_Name("White");
	ColorScheme * grey = Fetch_Scheme_By_Name("LightGrey");
	ColorScheme * green = Fetch_Scheme_By_Name("Green");
	ColorScheme * gold = Fetch_Scheme_By_Name("LightGold");
	if (gold == NULL) gold = Fetch_Scheme_By_Name("Yellow");
	if (white == NULL) white = grey;
	if (gold == NULL) gold = white;

	TextPrintType text = TextPrintType(TPF_8POINT|TPF_FULLSHADOW);
	TextPrintType ctext = TextPrintType(TPF_8POINT|TPF_FULLSHADOW|TPF_CENTER);

	int border = Pixel(70, 160, 90);
	int bar = Pixel(24, 32, 28);
	int barhot = Pixel(40, 70, 52);

	surface.Fill_Rect_Trans(panel, RGBClass(8, 12, 10), 80);
	surface.Draw_Rect(panel, border);

	/*
	**	Header: title, owner, quantity, close.
	*/
	Rect title = local(PAD, HEADER_Y, OWNER_X - PAD - GAP, BAR_H);
	Fancy_Text_Print("SPAWN", surface, title, Point2D(2, 2), green, TBLACK, text);

	HouseClass * owner = Owner();
	Rect ownerrect = local(OWNER_X, HEADER_Y, OWNER_W, BAR_H);
	surface.Fill_Rect(ownerrect, bar);
	surface.Draw_Rect(ownerrect, border);
	char ownertext[64];
	std::snprintf(ownertext, sizeof(ownertext), "Owner: %s #%d%s", owner->Class->Full_Name(), Houses.ID(owner), owner == PlayerPtr ? " (You)" : "");
	ColorScheme * ownercolor = (owner->Scheme >= 0 && owner->Scheme < ColorSchemes.Count()) ? ColorSchemes[owner->Scheme] : white;
	Fancy_Text_Print(ownertext, surface, ownerrect, Point2D(OWNER_W / 2, 2), ownercolor, TBLACK, ctext);

	Rect qtyrect = local(QTY_X, HEADER_Y, QTY_W, BAR_H);
	surface.Fill_Rect(qtyrect, bar);
	surface.Draw_Rect(qtyrect, border);
	char qtytext[16];
	std::snprintf(qtytext, sizeof(qtytext), "Qty x%d", QUANTITIES[Quantity]);
	Fancy_Text_Print(qtytext, surface, qtyrect, Point2D(QTY_W / 2, 2), white, TBLACK, ctext);

	int vetw = PANEL_W - PAD - CLOSE_W - GAP - VET_X;
	Rect vetrect = local(VET_X, HEADER_Y, vetw, BAR_H);
	surface.Fill_Rect(vetrect, Veterancy > 0 ? barhot : bar);
	surface.Draw_Rect(vetrect, border);
	Fancy_Text_Print(VETERANCY_NAMES[Veterancy], surface, vetrect, Point2D(vetw / 2, 2), Veterancy > 0 ? gold : white, TBLACK, ctext);

	Rect closerect = local(PANEL_W - PAD - CLOSE_W, HEADER_Y, CLOSE_W, BAR_H);
	surface.Fill_Rect(closerect, bar);
	surface.Draw_Rect(closerect, border);
	Fancy_Text_Print("Close", surface, closerect, Point2D(CLOSE_W / 2, 2), white, TBLACK, ctext);

	/*
	**	Tabs.
	*/
	int tabw = (PANEL_W - PAD * 2) / TAB_COUNT;
	for (int tab = 0; tab < TAB_COUNT; tab++) {
		Rect tabrect = local(PAD + tab * tabw, TABS_Y, tabw - GAP, BAR_H);
		surface.Fill_Rect(tabrect, tab == Tab ? barhot : bar);
		surface.Draw_Rect(tabrect, border);
		Fancy_Text_Print(TAB_NAMES[tab], surface, tabrect, Point2D((tabw - GAP) / 2, 2), tab == Tab ? gold : grey, TBLACK, ctext);
	}

	/*
	**	Faction filter.
	*/
	int facw = (PANEL_W - PAD * 2) / FACTION_COUNT;
	for (int faction = 0; faction < FACTION_COUNT; faction++) {
		Rect facrect = local(PAD + faction * facw, FACTION_Y, facw - GAP, BAR_H);
		surface.Fill_Rect(facrect, faction == Faction ? barhot : bar);
		surface.Draw_Rect(facrect, border);
		Fancy_Text_Print(FACTION_NAMES[faction], surface, facrect, Point2D((facw - GAP) / 2, 2), faction == Faction ? gold : grey, TBLACK, ctext);
	}

	/*
	**	Cameo grid.
	*/
	for (int slot = 0; slot < PER_PAGE; slot++) {
		int index = Page * PER_PAGE + slot;
		Rect screen = Cameo_Rect(slot);
		Rect cell(screen.X - offx, screen.Y, screen.Width, screen.Height);

		if (index >= (int)List.size()) {
			surface.Fill_Rect(cell, Pixel(14, 18, 16));
			continue;
		}

		TechnoTypeClass const * type = List[index];
		ShapeSet const * cameo = (ShapeSet const *)type->Get_Cameo_Data();
		if (cameo != NULL) {
			Draw_Shape(surface, *CameoDrawer, cameo, 0, Point2D(0, 0), cell, ShapeFlags_Type(SHAPE_WIN_REL));
		} else {
			surface.Fill_Rect(cell, Pixel(30, 36, 34));
		}

		Rect namerect(cell.X, cell.Y + CAMEO_H - 11, CAMEO_W, 11);
		Fancy_Text_Print(type->Full_Name(), surface, namerect, Point2D(1, 0), white, TBLACK, text);

		if (type == Armed) {
			surface.Draw_Rect(cell, Pixel(80, 255, 110));
			surface.Draw_Rect(Rect(cell.X + 1, cell.Y + 1, cell.Width - 2, cell.Height - 2), Pixel(80, 255, 110));
		} else if (index == Hover) {
			surface.Draw_Rect(cell, Pixel(230, 230, 230));
		}
	}

	/*
	**	Footer: paging and status line.
	*/
	Rect prev = local(PAD, FOOTER_Y, PAGE_W, BAR_H);
	Rect next = local(PANEL_W - PAD - PAGE_W, FOOTER_Y, PAGE_W, BAR_H);
	surface.Fill_Rect(prev, bar);
	surface.Draw_Rect(prev, border);
	surface.Fill_Rect(next, bar);
	surface.Draw_Rect(next, border);
	Fancy_Text_Print("<", surface, prev, Point2D(PAGE_W / 2, 2), white, TBLACK, ctext);
	Fancy_Text_Print(">", surface, next, Point2D(PAGE_W / 2, 2), white, TBLACK, ctext);

	char footer[160];
	if (Status[0] != '\0') {
		std::snprintf(footer, sizeof(footer), "%d/%d  %s", Page + 1, Page_Count(), Status);
	} else if (Armed != NULL) {
		std::snprintf(footer, sizeof(footer), "%d/%d  Click map: %s  -  Right click: stop", Page + 1, Page_Count(), Armed->Full_Name());
	} else if (Hover >= 0 && Hover < (int)List.size()) {
		std::snprintf(footer, sizeof(footer), "%d/%d  %s", Page + 1, Page_Count(), List[Hover]->Full_Name());
	} else {
		std::snprintf(footer, sizeof(footer), "%d/%d  Pick a unit, then click the map", Page + 1, Page_Count());
	}
	Rect footrect = local(PAD + PAGE_W + GAP, FOOTER_Y, PANEL_W - PAD * 2 - PAGE_W * 2 - GAP * 2, BAR_H);
	Fancy_Text_Print(footer, surface, footrect, Point2D(footrect.Width / 2, 2), grey, TBLACK, ctext);

	/*
	**	Cheat buttons. Switches that are on are lit.
	*/
	for (int cheat = 0; cheat < CHEAT_COUNT; cheat++) {
		int row = cheat / CHEAT_COLS;
		int col = cheat % CHEAT_COLS;
		Rect cheatrect = local(PAD + col * (CHEAT_W + GAP), CHEATS_Y + row * (BAR_H + GAP), CHEAT_W, BAR_H);
		bool on = Cheat_Is_On(cheat);
		surface.Fill_Rect(cheatrect, on ? barhot : bar);
		surface.Draw_Rect(cheatrect, border);
		Fancy_Text_Print(CHEAT_NAMES[cheat], surface, cheatrect, Point2D(CHEAT_W / 2, 2), on ? gold : white, TBLACK, ctext);
	}
}


/// <summary>
/// Keeps the ongoing cheats applied. Super weapons are topped up every frame while their
/// cheat is on.
/// </summary>
void Cheats_AI(void)
{
	if (!CheatSuperReady || !SpawnPanelClass::Is_Allowed()) {
		return;
	}

	for (int index = 0; index < PlayerPtr->SuperWeapon.Count(); index++) {
		SuperClass * super = PlayerPtr->SuperWeapon[index];
		if (super != NULL && super->Is_Present() && !super->Is_Ready()) {
			super->Forced_Charge(false);
		}
	}
}
