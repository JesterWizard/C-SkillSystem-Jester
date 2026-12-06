#pragma once

#include "common-chax.h"

void GenerateFireTileTrapTargets(int x, int y, int damage);
void GenerateArrowTrapTargets(int x, int y, int damage);
void GenerateGasTrapTargets(int x, int y, int damage, int facing);
int GetTrapMapSpritePalette(const struct Trap *trap);
void SetTrapMapSpritePalette(struct Trap *trap, int palette);
int GetTrapMapSpriteObjPal(const struct Trap *trap);
void LoadTrapMapSpritePalette(int type);
struct Trap* AddTeleportTile(int x, int y, int destX, int destY, int palette);
struct Trap* AddSpinTile(int x, int y, int direction);
struct Trap *AddHiddenCaltrops(int x, int y);
struct Trap *AddCollapsingFloor(int x, int y);
struct Trap *AddGraveyard(int x, int y);
void AddTeleportTilePair(int x1, int y1, int x2, int y2);
struct Trap* AddGrassTile(int x, int y, int turnsLeft);
struct Trap* AddBoulderTile(int x, int y);
struct Trap* AddHealTile(int x, int y, int healAmount, int turnsLeft, int palette);
struct Trap* AddToggleTorch(int x, int y, int duration, int startsLit, int palette);
struct Trap* AddLightRune(int x, int y, int palette);
struct Trap* AddRepeatHouse(int x, int y, int exp);
struct Trap* AddDragonVein(int x, int y, int effect, int param);
int GetEffectiveTerrainAt(int x, int y);
bool PostAction_TeleportTile(ProcPtr parent);
bool PostAction_SpinTile(ProcPtr parent);
bool PostAction_RepeatHouse(ProcPtr parent);
void CutMovementScriptAtCaltrops(struct Unit *unit);
bool PostAction_HiddenCaltrops(ProcPtr proc);
bool CollapsingFloorStopsMoveAt(int x, int y);
void MarkCollapsingFloorBarriers(struct Unit *unit);
bool PostAction_CollapsingFloor(ProcPtr proc);