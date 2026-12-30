#include "common/envNumber.h"
#include "common/guestPause.h"
#include "graphics/host_gpu/renderer/cache/gcBudget.h"
#include "graphics/host_gpu/renderer/leaveOut.h"

#include <algorithm>
#include <atomic>
#include <cstdint>
#include <tuple>
#include <utility>
#include <gtest/gtest.h>
#include <thread>

namespace {

using Common::GuestPause::AutoStall;
using Common::GuestPause::CompileStall;
using Common::GuestPause::GuestClock;
using Common::GuestPause::PauseLimit;

constexpr uint64_t MS = 1'000'000;

TEST(GuestPause, ClockStandsStillWhileHeldAndGoesOnFromThere) {
	uint64_t   host = 1000;
	const auto now  = [&host] { return host; };
	GuestClock clock;
	EXPECT_EQ(clock.Read(now), 1000u);
	clock.Hold(now);
	host = 5000;
	EXPECT_EQ(clock.Read(now), 1000u);
	EXPECT_EQ(clock.Release(now), 4000u);
	EXPECT_EQ(clock.Read(now), 1000u);
	host = 5500;
	EXPECT_EQ(clock.Read(now), 1500u);

	clock.Hold(now);
	host = 6000;
	EXPECT_EQ(clock.Release(now), 500u);
	host = 6001;
	EXPECT_EQ(clock.Read(now), 1501u);
}

TEST(GuestPause, ClockNeverGoesBackWhilePausesComeAndGo) {
	GuestClock        clock;
	const auto        host = Common::GuestPause::HostTsc;
	std::atomic<bool> done {false};
	std::thread       pauses([&] {
		for (int i = 0; i < 20000; i++) {
			clock.Hold(host);
			clock.Release(host);
		}
		done.store(true);
	});
	uint64_t last      = 0;
	bool     monotonic = true;
	while (!done.load()) {
		const auto now = clock.Read(host);
		monotonic &= now >= last;
		last = now;
	}
	pauses.join();
	EXPECT_TRUE(monotonic);
}

TEST(GuestPause, OnlyALongCompilePauses) {
	CompileStall stall;
	uint64_t     now = 10'000 * MS;
	EXPECT_EQ(stall.NextChange(false), UINT64_MAX);
	stall.Begin(now);
	EXPECT_TRUE(stall.IsNew());
	EXPECT_EQ(stall.NextChange(false), now + CompileStall::THRESHOLD_NS);
	stall.End(now + 100 * MS);
	EXPECT_EQ(stall.NextChange(false), UINT64_MAX);

	// After the gap the count starts again.
	now += 100 * MS + CompileStall::GAP_NS;
	stall.Begin(now);
	EXPECT_EQ(stall.NextChange(false), now + CompileStall::THRESHOLD_NS);
}

TEST(GuestPause, BackToBackCompilesAreOneStall) {
	CompileStall stall;
	uint64_t     now = 10'000 * MS;
	for (int i = 0; i < 3; i++) {
		stall.Begin(now);
		EXPECT_EQ(stall.IsNew(), i == 0);
		stall.End(now + 60 * MS);
		now += 70 * MS;
	}
	stall.Begin(now);
	EXPECT_EQ(stall.NextChange(false), now + CompileStall::THRESHOLD_NS - 180 * MS);

	// Paused: the end is one gap after the last compile, and a new compile puts it off.
	EXPECT_EQ(stall.NextChange(true), UINT64_MAX);
	now += 500 * MS;
	stall.End(now);
	EXPECT_EQ(stall.NextChange(true), now + CompileStall::GAP_NS);
	stall.Begin(now + 10 * MS);
	EXPECT_EQ(stall.NextChange(true), UINT64_MAX);
	stall.End(now + 20 * MS);
	EXPECT_EQ(stall.NextChange(true), now + 20 * MS + CompileStall::GAP_NS);
}

TEST(GuestPause, NestedCompilesEndWithTheLast) {
	CompileStall stall;
	stall.Begin(1000 * MS);
	stall.Begin(1100 * MS);
	stall.End(1200 * MS);
	EXPECT_EQ(stall.NextChange(true), UINT64_MAX);
	stall.End(1300 * MS);
	EXPECT_EQ(stall.NextChange(true), 1300 * MS + CompileStall::GAP_NS);
}

constexpr AutoStall::Limits LIMITS {.draw_words = 60'000, .wait_words = 20'000, .sum_words = 240'000};

TEST(AutoPause, SizeDecidesWhetherOneCompilePauses) {
	struct Case {
		uint64_t words;
		bool     draw;
		bool     pauses;
	};
	for (const auto [words, draw, pauses]: {Case {20'000, false, false}, Case {20'001, false, true},
	                                        Case {60'000, true, false}, Case {60'001, true, true},
	                                        Case {1'000'000, true, true}, Case {0, false, false}}) {
		AutoStall stall(LIMITS);
		stall.Begin(1, words, draw, "CS 1 ", 1000 * MS);
		EXPECT_EQ(stall.NextChange(false) == 1000 * MS + AutoStall::IMMEDIATE_GRACE_NS, pauses)
		    << words << (draw ? " draw" : " compute");
		if (pauses) {
			EXPECT_EQ(stall.Reason(), "CS 1 of " + std::to_string(words) + " words");
			EXPECT_EQ(stall.NextChange(true), UINT64_MAX);
		}
		stall.End(1, 3000 * MS);
		EXPECT_EQ(stall.NextChange(false), UINT64_MAX);
		if (pauses) {
			EXPECT_EQ(stall.NextChange(true), 3000 * MS + CompileStall::GAP_NS);
		}
	}
}

TEST(AutoPause, ADrawPipelineThatIsAwaitedCountsLikeCompute) {
	AutoStall stall(LIMITS);
	stall.Begin(1, 50'000, true, "PS 1 ", 1000 * MS);
	EXPECT_EQ(stall.NextChange(false), UINT64_MAX);
	stall.Await(1, 1100 * MS);
	stall.Await(1, 1200 * MS);
	EXPECT_EQ(stall.NextChange(false), 1100 * MS + AutoStall::IMMEDIATE_GRACE_NS);
	// The one that is only left out does not keep the game paused.
	stall.Begin(2, 50'000, true, "PS 2 ", 1300 * MS);
	stall.End(1, 1400 * MS);
	EXPECT_EQ(stall.NextChange(true), 1400 * MS + CompileStall::GAP_NS);
	stall.End(2, 1500 * MS);
	stall.Await(2, 1600 * MS); // Too late to matter.
	EXPECT_EQ(stall.NextChange(true), 1400 * MS + CompileStall::GAP_NS);
}

TEST(AutoPause, OptionalDrawsDoNotTriggerSumPause) {
	AutoStall stall(LIMITS);
	for (uint64_t id = 1; id <= 6; id++) {
		stall.Begin(id, 60'000, true, "PS ", 1000 * MS);
	}
	EXPECT_EQ(stall.NextChange(false), UINT64_MAX);
	// A single small compute compile alongside optional draws still does not exceed sum_words.
	stall.Begin(7, 1'000, false, "CS ", 1000 * MS);
	EXPECT_EQ(stall.NextChange(false), 1000 * MS + AutoStall::THRESHOLD_NS);
	for (uint64_t id = 1; id <= 7; id++) {
		stall.End(id, 1005 * MS);
	}
	EXPECT_EQ(stall.NextChange(false), UINT64_MAX);
}

TEST(AutoPause, ManySmallWaitedOnesTogetherPauseAfterGrace) {
	constexpr AutoStall::Limits small_sum {
	    .draw_words = 60'000, .wait_words = 20'000, .sum_words = 50'000};
	AutoStall stall(small_sum);
	for (uint64_t id = 1; id <= 2; id++) {
		stall.Begin(id, 20'000, false, "CS ", 1000 * MS);
	}
	EXPECT_EQ(stall.NextChange(false), 1000 * MS + AutoStall::THRESHOLD_NS);
	stall.Begin(3, 15'000, false, "CS ", 1010 * MS);
	EXPECT_EQ(stall.NextChange(false), 1010 * MS + AutoStall::IMMEDIATE_GRACE_NS);
	EXPECT_EQ(stall.Reason(), "3 compiles of 55000 words together");
	// Finishing within the grace period clears the immediate pause (e.g., 0 ms driver cache hit).
	stall.End(3, 1011 * MS);
	EXPECT_EQ(stall.NextChange(false), 1000 * MS + AutoStall::THRESHOLD_NS);
	EXPECT_EQ(stall.NextChange(true), UINT64_MAX);
	stall.End(2, 1012 * MS);
	stall.End(1, 1013 * MS);
	EXPECT_EQ(stall.NextChange(false), UINT64_MAX);
	EXPECT_EQ(stall.NextChange(true), 1013 * MS + CompileStall::GAP_NS);
}

TEST(AutoPause, SmallOnesInARowPauseInTheEnd) {
	AutoStall stall(LIMITS);
	uint64_t  now = 1000 * MS;
	for (uint64_t id = 1; id <= 4; id++) {
		stall.Begin(id, 10'000, false, "CS ", now);
		EXPECT_EQ(stall.NextChange(false), now + AutoStall::THRESHOLD_NS - (id - 1) * 100 * MS);
		now += 100 * MS;
		stall.End(id, now);
	}
	EXPECT_EQ(stall.Reason(), "small compiles one after the other");
}

TEST(PauseLimit, ALongPauseEndsAtItsLimitAndRests) {
	PauseLimit limit {{.max_ns = 4000 * MS, .cooldown_ns = 1000 * MS, .budget_ns = 4000 * MS,
	                   .window_ns = 10'000 * MS}};
	EXPECT_TRUE(limit.Allows(1000 * MS));
	limit.Begin(1000 * MS);
	// The 4 s of one burst and the 4 s of the window are the same span here.
	EXPECT_EQ(limit.Deadline(), 5000 * MS);
	EXPECT_FALSE(limit.Allows(2000 * MS)); // one at a time
	EXPECT_EQ(limit.End(4000 * MS, 5000 * MS), PauseLimit::Cut::Max);
	EXPECT_FALSE(limit.Allows(5500 * MS)); // the cooldown, and the window has nothing left
	EXPECT_EQ(limit.NextAllowed(5500 * MS), 10'000 * MS);
	// The window rolls over and the whole budget is free again.
	EXPECT_TRUE(limit.Allows(10'000 * MS));
	limit.Begin(10'000 * MS);
	EXPECT_EQ(limit.Deadline(), 14'000 * MS);
	EXPECT_EQ(limit.End(2000 * MS, 12'000 * MS), PauseLimit::Cut::None);
	EXPECT_TRUE(limit.Allows(12'500 * MS)); // a pause that ended by itself costs no cooldown
	limit.Begin(12'500 * MS);
	EXPECT_EQ(limit.Deadline(), 14'500 * MS); // only 2 s of the budget are left
	EXPECT_EQ(limit.End(2000 * MS, 14'500 * MS), PauseLimit::Cut::Budget);
	EXPECT_FALSE(limit.Allows(15'000 * MS));
	EXPECT_EQ(limit.NextAllowed(15'000 * MS), 20'000 * MS);
}

TEST(PauseLimit, TheBudgetEndsAPauseBeforeTheLimitDoes) {
	PauseLimit limit {{.max_ns = 2000 * MS, .cooldown_ns = 500 * MS, .budget_ns = 3000 * MS,
	                   .window_ns = 10'000 * MS}};
	limit.Begin(0);
	EXPECT_EQ(limit.Deadline(), 2000 * MS);
	EXPECT_EQ(limit.End(2000 * MS, 2000 * MS), PauseLimit::Cut::Max);
	EXPECT_FALSE(limit.Allows(2400 * MS));
	EXPECT_TRUE(limit.Allows(2500 * MS));
	limit.Begin(2500 * MS);
	EXPECT_EQ(limit.Deadline(), 3500 * MS);
	EXPECT_EQ(limit.End(1000 * MS, 3500 * MS), PauseLimit::Cut::Budget);
	EXPECT_FALSE(limit.Allows(4000 * MS));
	EXPECT_EQ(limit.NextAllowed(4000 * MS), 10'000 * MS);
}

TEST(PauseLimit, NoLimitHoldsAsBefore) {
	PauseLimit limit {{.max_ns = 0, .cooldown_ns = 0, .budget_ns = 0, .window_ns = 1000 * MS}};
	for (uint64_t now = 0; now < 100; now++) {
		EXPECT_TRUE(limit.Allows(now));
		limit.Begin(now);
		EXPECT_EQ(limit.Deadline(), UINT64_MAX);
		EXPECT_EQ(limit.End(10 * MS, now + 10 * MS), PauseLimit::Cut::None);
		EXPECT_TRUE(limit.Allows(now + 10 * MS));
	}
}

TEST(PauseLimit, AZeroWindowTurnsTheBudgetOff) {
	PauseLimit limit {{.max_ns = 2000 * MS, .cooldown_ns = 0, .budget_ns = 1500 * MS,
	                   .window_ns = 0}};
	EXPECT_EQ(limit.GetLimits().budget_ns, 0u);
	EXPECT_EQ(limit.GetLimits().window_ns, 0u);
	limit.Begin(1000 * MS);
	EXPECT_EQ(limit.Deadline(), 3000 * MS);
	EXPECT_EQ(limit.End(2000 * MS, 3000 * MS), PauseLimit::Cut::Max);
	// No cooldown either: the next pause may begin at once even though the budget would be empty.
	EXPECT_TRUE(limit.Allows(3000 * MS));
	limit.Begin(3000 * MS);
	EXPECT_EQ(limit.Deadline(), 5000 * MS);
	EXPECT_EQ(limit.End(2000 * MS, 5000 * MS), PauseLimit::Cut::Max);
}

TEST(PauseLimit, OnlyTheBudgetCanEndAPause) {
	PauseLimit limit {{.max_ns = 0, .cooldown_ns = 500 * MS, .budget_ns = 1000 * MS,
	                   .window_ns = 10'000 * MS}};
	limit.Begin(0);
	EXPECT_EQ(limit.Deadline(), 1000 * MS);
	EXPECT_EQ(limit.End(1000 * MS, 1000 * MS), PauseLimit::Cut::Budget);
	EXPECT_FALSE(limit.Allows(1200 * MS));
	// The cooldown is over by 1500 ms, but the budget for the window is still used up.
	EXPECT_FALSE(limit.Allows(1500 * MS));
	EXPECT_EQ(limit.NextAllowed(1500 * MS), 10'000 * MS);
}

TEST(PauseLimit, DeadlinesAndCooldownsSaturate) {
	// Values near the end of the clock must not wrap around into an early cutoff or a bad wait.
	PauseLimit limit {{.max_ns = 1000 * MS, .cooldown_ns = 1000 * MS, .budget_ns = 1000 * MS,
	                   .window_ns = 1000 * MS}};
	const uint64_t start = UINT64_MAX - 500 * MS;
	limit.Begin(start);
	EXPECT_EQ(limit.Deadline(), UINT64_MAX);
	EXPECT_EQ(limit.End(1000 * MS, UINT64_MAX), PauseLimit::Cut::Max);
	EXPECT_EQ(limit.NextAllowed(UINT64_MAX), UINT64_MAX);
	const auto room_limit = PauseLimit {{.max_ns = 0, .cooldown_ns = 0, .budget_ns = 1000 * MS,
	                                     .window_ns = 10'000 * MS}};
	room_limit.Begin(start);
	EXPECT_EQ(room_limit.Deadline(), UINT64_MAX);
	EXPECT_EQ(room_limit.End(1000 * MS, UINT64_MAX), PauseLimit::Cut::Budget);
}

TEST(PauseLimit, ThereIsAlwaysAMomentToAskAgain) {
	// The timing thread waits until NextAllowed; a limit that says "not now" must say when.
	PauseLimit limit {{.max_ns = 3000 * MS, .cooldown_ns = 700 * MS, .budget_ns = 2500 * MS,
	                   .window_ns = 9000 * MS}};
	uint64_t now = 0;
	for (int round = 0; round < 500 && now < 100'000 * MS; round++) {
		if (!limit.Allows(now)) {
			const auto next = limit.NextAllowed(now);
			EXPECT_GT(next, now) << round;
			now = next;
			continue;
		}
		limit.Begin(now);
		const auto held   = (round % 5) * 1200 * MS;
		const auto deadline = limit.Deadline();
		const auto end    = std::min(now + held, deadline);
		const auto cut    = limit.End(end - now, end);
		EXPECT_EQ(cut == PauseLimit::Cut::None, end < deadline) << round;
		now = end + 100 * MS;
	}
}

TEST(EnvNumber, OnlyWholeDecimalNumbersCount) {
	using Common::ParseWhole;
	EXPECT_EQ(ParseWhole("0"), 0u);
	EXPECT_EQ(ParseWhole("512"), 512u);
	EXPECT_EQ(ParseWhole("001024"), 1024u);
	EXPECT_EQ(ParseWhole("18446744073709551615"), UINT64_MAX);
	EXPECT_FALSE(ParseWhole("").has_value());
	EXPECT_FALSE(ParseWhole(" ").has_value());
	EXPECT_FALSE(ParseWhole(" 512").has_value());
	EXPECT_FALSE(ParseWhole("512 ").has_value());
	EXPECT_FALSE(ParseWhole("-1").has_value());
	EXPECT_FALSE(ParseWhole("+1").has_value());
	EXPECT_FALSE(ParseWhole("1024abc").has_value());
	EXPECT_FALSE(ParseWhole("1.5").has_value());
	EXPECT_FALSE(ParseWhole("0x400").has_value());
	EXPECT_FALSE(ParseWhole("18446744073709551616").has_value()); // UINT64_MAX + 1
	EXPECT_FALSE(ParseWhole("999999999999999999999999").has_value());
}

TEST(GcBudget, SmallCardsReachTheirThresholds) {
	using Libs::Graphics::BufferGcThresholds;
	using Libs::Graphics::TextureGcThresholds;
	constexpr uint64_t GiB = 1024ull * 1024 * 1024;
	// What the collector did before, in full.
	const auto before = [](uint64_t b) {
		const uint64_t half  = GiB / 2;
		const uint64_t thr   = std::min(b, 8 * GiB);
		const uint64_t press = std::max(std::min(b - 6 * thr / 10, b - GiB), GiB + half);
		const uint64_t crit  = std::max(std::min(b - 2 * thr / 10, b - half), 3 * GiB);
		return std::tuple {press, crit, std::max(b, crit + half)};
	};
	const auto before_buffer = [](uint64_t b) {
		const uint64_t half  = GiB / 2;
		const uint64_t thr   = std::min(b, 8 * GiB);
		const uint64_t press = std::max(std::min(b - 6 * thr / 10, b - GiB), GiB);
		const uint64_t crit  = std::max(std::min(b - 2 * thr / 10, b - half), 2 * GiB);
		return std::pair {press, crit};
	};
	// At 4 GiB and above every number is what it always was.
	for (const uint64_t b: {4 * GiB, 7 * GiB, 8 * GiB, 16 * GiB, 24 * GiB, 64 * GiB}) {
		const auto now  = TextureGcThresholds(b);
		const auto old  = before(b);
		const auto buf  = BufferGcThresholds(b);
		const auto oldb = before_buffer(b);
		EXPECT_EQ(now.pressure, std::get<0>(old)) << b / GiB;
		EXPECT_EQ(now.critical, std::get<1>(old)) << b / GiB;
		EXPECT_EQ(now.full, std::get<2>(old)) << b / GiB;
		EXPECT_EQ(buf.pressure, oldb.first) << b / GiB;
		EXPECT_EQ(buf.critical, oldb.second) << b / GiB;
		EXPECT_LE(now.pressure, now.critical) << b / GiB;
		EXPECT_LE(now.critical, now.full) << b / GiB;
	}
	// A 4 GB card grants about 3.5 GiB: 40 % and 80 % of that leave room before the driver has to
	// take memory back, instead of sitting at the old 1.5 GiB and 3 GiB floors.
	const uint64_t budget = 7 * GiB / 2;
	const auto     small  = TextureGcThresholds(budget);
	EXPECT_NEAR(static_cast<double>(small.pressure), 0.4 * static_cast<double>(budget), 1.0);
	EXPECT_NEAR(static_cast<double>(small.critical), 0.8 * static_cast<double>(budget), 1.0);
	EXPECT_EQ(small.full, budget);
	const auto old = before(budget);
	EXPECT_LT(small.pressure, std::get<0>(old));
	EXPECT_LT(small.critical, std::get<1>(old));
	// At 3.5 GiB the buffer collector's old 1 GiB and 2 GiB floors were already below 40 % and
	// 80 %, so it has the same thresholds; it only changes on smaller budgets where they bound.
	const auto old_buffer = before_buffer(budget);
	const auto buf        = BufferGcThresholds(budget);
	EXPECT_EQ(buf.pressure, old_buffer.first);
	EXPECT_EQ(buf.critical, old_buffer.second);
	const auto tiny_buffer = BufferGcThresholds(GiB * 2);
	EXPECT_LT(tiny_buffer.pressure, before_buffer(GiB * 2).first);
	EXPECT_LT(tiny_buffer.critical, before_buffer(GiB * 2).second);
	// The same proportions hold at the 3.25 GiB budget of some 4 GB cards, and the old 3 GiB floor
	// would even have put the collector's full point above the budget.
	const auto smaller = TextureGcThresholds(13 * GiB / 4);
	EXPECT_LE(smaller.pressure, smaller.critical);
	EXPECT_LE(smaller.critical, smaller.full);
	EXPECT_EQ(smaller.full, 13 * GiB / 4);
	EXPECT_LT(smaller.full, std::get<2>(before(13 * GiB / 4)));
	// Nothing odd without a budget at all, or with a very small one.
	const auto none = TextureGcThresholds(0);
	EXPECT_EQ(none.pressure, 0u);
	EXPECT_EQ(none.critical, 0u);
	EXPECT_EQ(none.full, 0u);
	EXPECT_EQ(BufferGcThresholds(0).critical, 0u);
	const auto tiny = TextureGcThresholds(GiB / 2);
	EXPECT_LE(tiny.pressure, tiny.critical);
	EXPECT_LE(tiny.critical, tiny.full);
	EXPECT_LE(tiny.full, GiB / 2);
}

TEST(LeaveOut, HistoryKnowsTargetsOfEveryFrame) {
	Libs::Graphics::LeaveOut::History history;
	EXPECT_FALSE(history.In(0));
	for (uint64_t frame = 100; frame < 104; frame++) {
		EXPECT_FALSE(history.Usual(frame));
		history.Note(frame);
		history.Note(frame);
		EXPECT_TRUE(history.In(frame));
	}
	EXPECT_TRUE(history.Usual(104));
	EXPECT_FALSE(history.In(104));
	EXPECT_TRUE(history.Usual(108));
	EXPECT_FALSE(history.Usual(109));
	EXPECT_FALSE(history.Usual(100'000));
	// Two targets that take turns.
	for (uint64_t frame = 200; frame < 220; frame += 2) {
		history.Note(frame);
	}
	EXPECT_TRUE(history.Usual(219));
	EXPECT_TRUE(history.Usual(220));
}

TEST(LeaveOut, EveryOtherDrawWaits) {
	using namespace Libs::Graphics::LeaveOut;
	const Draw scene {.words = 60'000, .has_color = true, .depth_test = true, .depth_write = true,
	                  .compare = vk::CompareOp::eGreaterOrEqual, .vertices = 7,
	                  .target = {2560, 1440}, .drawable = {1792, 1008}, .redrawn = true};
	const auto why = [&](auto&& change) {
		auto draw = scene;
		change(draw);
		return WhyWait(draw, 60'000);
	};
	EXPECT_EQ(why([](Draw&) {}), Wait::None);
	EXPECT_EQ(why([](Draw& d) { d.depth_write = false; d.blends = true; }), Wait::None);
	EXPECT_EQ(why([](Draw& d) { d.words++; }), Wait::Size);
	EXPECT_EQ(why([](Draw& d) { d.words = 0; }), Wait::Size);
	EXPECT_EQ(why([](Draw& d) { d.counted = true; }), Wait::Query);
	EXPECT_EQ(why([](Draw& d) { d.writes_memory = true; }), Wait::Memory);
	EXPECT_EQ(why([](Draw& d) { d.has_color = false; }), Wait::DepthOnly);
	EXPECT_EQ(why([](Draw& d) { d.depth_test = false; }), Wait::NoDepthTest);
	EXPECT_EQ(why([](Draw& d) { d.clears_depth = true; }), Wait::NoDepthTest);
	EXPECT_EQ(why([](Draw& d) { d.compare = vk::CompareOp::eAlways; }), Wait::NoDepthTest);
	EXPECT_EQ(why([](Draw& d) { d.compare = vk::CompareOp::eEqual; }), Wait::EarlierDepth);
	EXPECT_EQ(why([](Draw& d) { d.depth_write = false; }), Wait::EarlierDepth);
	EXPECT_EQ(why([](Draw& d) { d.after_depth_pass = true; }), Wait::EarlierDepth);
	EXPECT_EQ(why([](Draw& d) { d.vertices = 6; }), Wait::FewVertices);
	EXPECT_EQ(why([](Draw& d) { d.vertices = 0; }), Wait::FewVertices);
	EXPECT_EQ(why([](Draw& d) { d.reads_target = true; }), Wait::OwnTarget);
	EXPECT_EQ(why([](Draw& d) { d.read_back = true; }), Wait::ReadBack);
	EXPECT_EQ(why([](Draw& d) { d.layers = 6; }), Wait::SmallTarget);
	EXPECT_EQ(why([](Draw& d) { d.target = {2048, 2048}; }), Wait::SmallTarget);
	EXPECT_EQ(why([](Draw& d) { d.target = {512, 256}; }), Wait::SmallTarget);
	EXPECT_EQ(why([](Draw& d) { d.drawable.width = 1280; }), Wait::PartOfTarget);
	EXPECT_EQ(why([](Draw& d) { d.redrawn = false; }), Wait::NotEveryFrame);
}

} // namespace

int main(int argc, char** argv) {
	::testing::InitGoogleTest(&argc, argv);
	return RUN_ALL_TESTS();
}
