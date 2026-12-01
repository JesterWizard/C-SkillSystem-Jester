#pragma once

/* Standalone/pair_up: what PairUp.c shares with PairUpBanim.c */

bool PairUp_IsUnlocked(void);
bool PairUp_IsPaired(const struct Unit *unit);
bool PairUp_IsLeader(const struct Unit *unit);
bool PairUp_IsSupport(const struct Unit *unit);
struct Unit *PairUp_GetLeader(const struct Unit *unit);
struct Unit *PairUp_GetSupport(const struct Unit *unit);

/* PairUpBanim.c: the support named under its leader in the battle's top bar (EKR_POS_L or _R), or NULL */
struct Unit *PairUpBanim_GetTagSupport(int pos);
