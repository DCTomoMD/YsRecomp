/*
 * --reward-check: the reward part of the profile checked against the run (Phase 3C-9, review_jp/06_phase3c_plan.md
 * chapter 17). Reads g_ys_profile.reward, .common and .engine; the hooks go through app/ys_reward.c, the reader the
 * player uses (its own YsReward: the console does not change).
 *
 * At each kill hook (the enemy died):
 *   - the walker read from RAM (YsRewardProfile.walker) is one whose HP (YsEngineProfile.walker_hp, indexed by the
 *     walker) is 0 now and was not 0 at the start of the frame (it died in this frame), and how many walkers did so;
 * at each GOLD and EXP hook after a kill, the new value the hook reads from the registers is the one in RAM after the
 * store (checked at the next hook and at the end of the frame). One line per kill and a summary at the end.
 * --reward-check-walker HEX reads the walker at HEX instead (the test shows a wrong address fails).
 */
#ifndef YS_REWARD_CHECK_H
#define YS_REWARD_CHECK_H

#include "pce_trace.h"

#define YS_REWARD_CHECK_HELP \
    "  --reward-check         the reward part of the profile against the run: the walker of each kill died in that\n" \
    "                         frame, and GOLD and EXP stored as the hooks read them (tools/trace/ys_reward_check.c)\n" \
    "  --reward-check-walker HEX  the same, reading the walker at HEX instead of the profile's (a wrong one must fail)\n"

int ys_reward_check_arg(int argc, char **argv, int *i); /* 1 = taken, 0 = not this option */
int ys_reward_check_setup(TraceRun *r);                  /* nonzero = error (no reward, common or engine part) */
void ys_reward_check_frame(TraceRun *r, long frame);
void ys_reward_check_done(void);

#endif
