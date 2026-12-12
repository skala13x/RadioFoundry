// SPDX-License-Identifier: MIT
// Copyright (c) 2026 The RadioFoundry Authors
// Copyright (c) 2026 Sandro Kalatozishvili
// Dual-watch Home controls on a board that uses Back for pane selection and VFO.
#include <stdio.h>
#include "sim/ui_sim.h"

typedef struct { const char *name, *script; } case_t;

static int run_case(const case_t *test, sim_map_t map)
{
	char err[256];
	sim_reset(sim_geom_find("240x320i10x5"), map);
	if (!sim_run(test->script, err, sizeof err)) {
		printf("FAIL %s: %s\n", test->name, err);
		return 1;
	}
	if (sim_rec.codeplug_writes != 0) {
		printf("FAIL %s: unexpected codeplug write\n", test->name);
		return 1;
	}
	return 0;
}

int main(void)
{
	static const case_t cases[] = {
		{ "Back with dual watch off", "back expect:dual=0 expect:screen=home expect:pos=3" },
		{ "Back selects B", "quick 7 back expect:dual=1 expect:sel=B expect:avfo=0 expect:bvfo=0" },
		{ "Back returns to A without stopping", "quick 7 back back expect:dual=1 expect:sel=A" },
		{ "Hold toggles A to VFO", "quick 7 long:back expect:dual=1 expect:sel=A expect:avfo=1 expect:bvfo=0" },
		{ "Hold restores A's channel", "quick 7 long:back long:back expect:dual=1 expect:sel=A expect:avfo=0 expect:apos=3" },
		{ "Hold toggles B to VFO", "quick 7 back long:back expect:dual=1 expect:sel=B expect:avfo=0 expect:bvfo=1" },
		{ "Hold restores B's channel", "quick 7 back long:back long:back expect:dual=1 expect:sel=B expect:bvfo=0 expect:bpos=4" },
		{ "Each pane keeps its own mode", "quick 7 long:back back long:back expect:avfo=1 expect:bvfo=1 "
		  "back long:back expect:dual=1 expect:sel=A expect:avfo=0 expect:bvfo=1" },
		{ "Selected pane differs from receiver", "quick 7 back tune:a long:back expect:dual=1 expect:sel=B expect:bvfo=1 expect:avfo=0" },
		{ "Back in a menu still returns", "quick 7 ok back expect:screen=home expect:dual=1 expect:sel=A" },
		{ "Hold in a menu goes Home", "quick 7 ok long:back expect:screen=home expect:dual=1 expect:sel=A expect:avfo=0" },
		{ "Back deletes VFO digits", "quick 7 long:back 1 4 back expect:dual=1 expect:sel=A expect:avfo=1 expect:entry=1" },
		{ "Hold cancels VFO entry", "quick 7 long:back 1 4 long:back expect:screen=home expect:dual=1 expect:avfo=1 expect:entry=none" },
		{ "Locked keys ignore Back and its hold", "quick 7 long:quick back long:back expect:locked=1 expect:dual=1 expect:sel=A expect:avfo=0" },
		{ "The Dual watch key still stops it", "quick 7 back dualkey expect:dual=0" },
		{ "The footer describes pane selection", "quick 7 wait:5000 expect:shows=Back_A/B expect:hides=Back_stop" },
	};
	static const case_t arrows[] = {
		{ "Previous zone on A without a dedicated A/B key", "quick 7 left expect:dual=1 expect:sel=A expect:azone=2 expect:bzone=0" },
		{ "Next zone on A without a dedicated A/B key", "quick 7 right expect:dual=1 expect:sel=A expect:azone=1 expect:bzone=0" },
		{ "Previous zone on B without a dedicated A/B key", "quick 7 back left expect:dual=1 expect:sel=B expect:azone=0 expect:bzone=2" },
		{ "Next zone on B without a dedicated A/B key", "quick 7 back right expect:dual=1 expect:sel=B expect:azone=0 expect:bzone=1" },
		{ "Explicit previous zone assignment", "quick 7 back zone- expect:dual=1 expect:sel=B expect:azone=0 expect:bzone=2" },
		{ "Explicit next zone assignment", "quick 7 zone+ expect:dual=1 expect:sel=A expect:azone=1 expect:bzone=0" },
		{ "Back still changes panes between zone changes", "quick 7 right back left expect:dual=1 expect:sel=B expect:azone=1 expect:bzone=2" },
		{ "Previous zone with the watch off", "left expect:dual=0 expect:zone=2" },
	};
	int fails = 0;
	sim_dual_back_select(true);
	for (size_t i = 0; i < sizeof cases / sizeof cases[0]; i++)
		fails += run_case(&cases[i], SIM_MAP_K);
	sim_ab_key_available(false);
	for (size_t i = 0; i < sizeof arrows / sizeof arrows[0]; i++)
		fails += run_case(&arrows[i], SIM_MAP_M);
	sim_dual_back_select(false);
	const case_t fallback = { "No A/B control keeps arrow selection", "quick 7 right expect:dual=1 expect:sel=B expect:azone=0 expect:bzone=0" };
	fails += run_case(&fallback, SIM_MAP_M);
	sim_ab_key_available(true);
	char err[256];
	sim_reset(sim_geom_find("240x320i10x5"), SIM_MAP_K);
	if (!sim_run("quick 7 back back expect:dual=0", err, sizeof err)) {
		printf("FAIL default Back behavior: %s\n", err);
		fails++;
	}
	printf("uiDualBackTest: %zu cases, %d failures\n", sizeof cases / sizeof cases[0] + sizeof arrows / sizeof arrows[0] + 2, fails);
	return fails != 0;
}
