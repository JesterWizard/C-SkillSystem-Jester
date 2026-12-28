#include "../../../Standalone/credits_roll/Source/StaffCredits.c"

#include "soundwrapper.h"
#include "constants/songs.h"

void CallGameEndingEvent(ProcPtr proc);

/*
 * In place of the PROC_CALL(CallGameEndingEvent) of gProcScr_GameControl (with OverrideEndCredits). Vanilla's end
 * credits are part of the Eirika and Ephraim epilogues. A campaign without the route split has neither: vanilla only
 * reloads the last map there, whose opening skips to the end, so play the roll in its place. The script yields after
 * this call, so it waits for the roll, then shows "Fin".
 */
void StaffCredits_GameEnding(ProcPtr proc)
{
	if (gPlaySt.chapterModeIndex == CHAPTER_MODE_EIRIKA || gPlaySt.chapterModeIndex == CHAPTER_MODE_EPHRAIM) {
		CallGameEndingEvent(proc);
		return;
	}

	StartBgm(SONG_FLY_WITH_THE_BREEZE, NULL);
	StartStaffCredits(proc);
}
