#include "common-chax.h"
#include "kernel-lib.h"
#include "skill-system.h"
#include "traps.h"
#include "constants/skills.h"

#if defined(SID_TrapLedger) && (COMMON_SKILL_VALID(SID_TrapLedger))

enum {
	TRAP_LEDGER_NEXT = 1,
	TRAP_LEDGER_END,
};

struct TrapLedgerProc {
	PROC_HEADER;

	struct Trap *trap;
	int timer;
};

STATIC_DECLAR bool IsHiddenTrap(const struct Trap *trap)
{
	switch (trap->type) {
	case TRAP_MINE:
	case TRAP_MINE_ASSASSIN:
		return true;

	case TRAP_HIDDEN_CALTROPS:
		return !trap->data[TRAP_EXTDATA_HIDDEN_CALTROPS_REVEALED];

	default:
		return false;
	}
}

STATIC_DECLAR void TrapLedger_ShowNext(ProcPtr proc)
{
	struct TrapLedgerProc *p = (void *)proc;

	while (p->trap->type != TRAP_NONE) {
		struct Trap *trap = p->trap++;

		if (!IsHiddenTrap(trap))
			continue;

		EnsureCameraOntoPosition(proc, trap->xPos, trap->yPos);
		NewSkillMapAnimMini(trap->xPos, trap->yPos, SID_TrapLedger, NULL);
		p->timer = 30;
		return;
	}

	Proc_Goto(proc, TRAP_LEDGER_END);
}

STATIC_DECLAR void TrapLedger_Wait(ProcPtr proc)
{
	struct TrapLedgerProc *p = (void *)proc;

	if (--p->timer > 0)
		return;

	Proc_Break(proc);
}

STATIC_DECLAR const struct ProcCmd ProcScr_TrapLedger[] = {
	PROC_LABEL(TRAP_LEDGER_NEXT),
	PROC_CALL(TrapLedger_ShowNext),
	PROC_YIELD,
	PROC_REPEAT(TrapLedger_Wait),
	PROC_GOTO(TRAP_LEDGER_NEXT),
	PROC_LABEL(TRAP_LEDGER_END),
	PROC_END,
};

#endif

bool ChapterInit_TrapLedger(ProcPtr proc)
{
#if defined(SID_TrapLedger) && (COMMON_SKILL_VALID(SID_TrapLedger))
	struct TrapLedgerProc *p;
	struct Trap *trap = GetTrap(0);
	bool found = false;

	if (trap->type == TRAP_NONE)
		return false;

	FOR_UNITS_ONMAP_ALL(unit, {
		if (UnitOnMapAvaliable(unit) && SkillTester(unit, SID_TrapLedger))
			found = true;
	})

	if (!found)
		return false;

	p = (void *)Proc_StartBlocking(ProcScr_TrapLedger, proc);
	p->trap = trap;
	p->timer = 0;
#endif

	return false;
}
