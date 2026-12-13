// SPDX-License-Identifier: MIT
// Copyright (c) 2026 The RadioFoundry Authors
// Copyright (c) 2026 Sandro Kalatozishvili
// The selected pane owns the status-strip signal icon while the receiver keeps visiting both channels.
#include <stdio.h>
#include "sim/ui_sim.h"
#include "ui/ui_screens.h"
#include "ui/ui_app.h"
#include "ui/ui_nav.h"
#include "ui/gfx.h"

static int fails, checks;

static bool run(const char *script)
{
	char err[256];
	if (sim_run(script, err, sizeof err))
		return true;
	printf("FAIL script: %s\n", err);
	fails++;
	return false;
}

static void check(bool ok, const char *name)
{
	checks++;
	if (!ok) {
		printf("FAIL %s\n", name);
		fails++;
	}
}

// The rightmost 80 pixels of this display's strip contain signal, GPS and battery, away from the state/mode text.
static uint32_t strip_icons(void)
{
	uint32_t hash = 2166136261u;
	for (int y = 0; y < ui_layout.strip_h; y++)
		for (int x = gfx_width() - 80; x < gfx_width(); x++)
			hash = (hash ^ gfx_get_pixel(x, y)) * 16777619u;
	return hash;
}

static uint32_t expected_icons;
static unsigned icon_changes;

static void watch_signal(uint32_t now_ms)
{
	(void)now_ms;
	icon_changes += strip_icons() != expected_icons;
}

static void reset(void)
{
	sim_reset(sim_geom_find("240x320i10x5"), SIM_MAP_K);
	run("wait:1500");
}

int main(void)
{
	sim_dual_back_select(true);
	reset();
	run("quick 7 tune:a rssi:-75 expect:dual=1 expect:sel=A");
	uint32_t strong = strip_icons();
	uint32_t requests = sim_rec.dual_requests;
	for (unsigned i = 0; i < 8; i++) {
		run("tune:b rssi:-125 expect:dual=1 expect:sel=A expect:pos=4");
		check(strip_icons() == strong, "A's signal stays visible while B is visited");
		check(sim_view()->rssi_dbm == -125, "B's raw receiver reading stays unchanged");
		run("tune:a rssi:-75 expect:dual=1 expect:sel=A expect:pos=3");
		check(strip_icons() == strong, "A's next visit does not blink its signal");
	}
	check(sim_rec.dual_requests == requests, "signal redraws do not configure or stop dual watch");
	run("tune:b rssi:-125 back wait:300 expect:dual=1 expect:sel=B");
	uint32_t weak = strip_icons();
	check(weak != strong, "selecting B shows B's weaker signal");
	requests = sim_rec.dual_requests;
	for (unsigned i = 0; i < 8; i++) {
		run("tune:a rssi:-75 expect:dual=1 expect:sel=B expect:pos=3");
		check(strip_icons() == weak, "B's signal stays visible while A is visited");
		run("tune:b rssi:-125 expect:dual=1 expect:sel=B expect:pos=4");
		check(strip_icons() == weak, "B's next visit does not blink its signal");
	}
	check(sim_rec.dual_requests == requests, "B's signal redraws do not retune or stop the watch");
	run("back expect:sel=A expect:dual=1");
	check(strip_icons() == strong, "returning to A restores A's cached signal");

	// A retune publishes the new channel before its RSSI is ready. The first reading can still be B's.
	reset();
	run("quick 7 tune:a rssi:-75 tune:b rssi:-125");
	strong = strip_icons();
	requests = sim_rec.dual_requests;
	expected_icons = strong;
	icon_changes = 0;
	sim_set_tick_hook(watch_signal);
	for (unsigned i = 0; i < 8; i++) {
		run("tune:a rssi:-125,0 expect:sel=A expect:dual=1");
		check(strip_icons() == strong, "A ignores B's old reading during the retune settle");
		run("rssi:-75 tune:b rssi:-125 expect:sel=A expect:dual=1");
		check(strip_icons() == strong, "A keeps its settled reading across repeated hops");
	}
	sim_set_tick_hook(NULL);
	check(icon_changes == 0, "A's icon stays stable on every intermediate UI tick");
	check(sim_rec.dual_requests == requests, "ignoring unsettled samples leaves the receiver's watch alone");
	run("back expect:sel=B");
	weak = strip_icons();
	expected_icons = weak;
	icon_changes = 0;
	sim_set_tick_hook(watch_signal);
	run("tune:a rssi:-75 tune:b rssi:-75,0 expect:dual=1 expect:sel=B");
	check(strip_icons() == weak, "B ignores A's old reading during the retune settle");
	run("rssi:-125");
	check(strip_icons() == weak, "B's settled reading does not flash its signal");
	sim_set_tick_hook(NULL);
	check(icon_changes == 0, "B's icon stays stable on every intermediate UI tick");

	reset();
	run("quick 7 rssi:-115");
	weak = strip_icons();
	run("rssi:0 expect:dual=1");
	check(strip_icons() == weak, "an unavailable reading does not flash full signal");
	run("pttdown rssi:-65 expect:dual=1 expect:sel=A");
	check(strip_icons() == weak, "transmit readings do not replace the selected receive signal");
	run("pttup rssi:-75 expect:dual=1");
	check(strip_icons() != weak, "receive signal updates again after transmitting");

	reset();
	run("quick 7 rssi:-115 tune:b rx:9991234,91,g expect:dual=1 expect:sel=A");
	check(ui_st.dual.rx == 1 && sim_view()->state == RS_RX, "the unselected channel's call is still received");
	check(ui_st.dual.signal_dbm[0] == -115, "the other channel's call does not replace A's signal");
	requests = sim_rec.dual_requests;
	run("rxend wait:300 expect:dual=1");
	check(sim_rec.dual_requests == requests, "signal display leaves call-end scan handling unchanged");

	reset();
	run("quick 7 rssi:-75");
	input_event_t next_zone = { ACT_ZONE_UP, GESTURE_PRESS, 0 };
	ui_app_key(&next_zone);
	check(ui_st.dual.signal_dbm[0] == 0, "replacing a pane clears the previous channel's signal");

#if CONFIG_SPECTRUM
	reset();
	run("quick 7 rssi:-75");
	strong = strip_icons();
	run("ok 6 0 rssi:-125 expect:screen=spectrum expect:spec_active=1");
	check(strip_icons() != strong, "Spectrum retains its own live signal indicator");
	check(ui_st.dual.signal_dbm[0] == -75, "Spectrum does not overwrite the paused watch's samples");
	run("back rssi:-75 expect:dual=1 expect:sel=A");
#endif

	reset();
	run("receivers:2 quick 7 rxa:9991234,91,g rxb:9995678,3100,g expect:dual=1 expect:sel=A");
	strong = strip_icons();
	run("back expect:sel=B expect:dual=1");
	check(strip_icons() != strong, "per-receiver reports retain each pane's own level");
	check(ui_st.dual.pane[0].rx && ui_st.dual.pane[1].rx, "both receiver reports remain active");

	reset();
	run("rssi:-75");
	strong = strip_icons();
	run("rssi:-125 expect:dual=0");
	check(strip_icons() != strong, "single-channel Home still follows the live reading");
	sim_dual_back_select(false);
	printf("uiDualSignalTest: %d checks, %d failures\n", checks, fails);
	return fails != 0;
}
