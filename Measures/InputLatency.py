#!/usr/bin/env python3
"""Pairs InputLatency.ps1's log of injected input with WindowLib's log of the same run
(WINDOWLIB_INPUT_TIMES, WindowLib/InputTimes.h) and prints what the input waited for: CommonLibraries' WindowThreads.txt's
measures, step 0.

  python InputLatency.py Output/S3-30            reads Output/S3-30.driver.txt and Output/S3-30.probe.txt

Both logs are lines of "<microseconds> <what> <detail> <value>" on one clock.  For each key injected (pressed):
  pump      injected to read from the window's messages (raw)
  focus     read to given to the window's focus (input)
  wait      given to the focus to the start of the next paint
  paint     that paint
  present   that paint's end to the next present
  total     injected to that present
"""
import sys


def read_log(path):
	events = []
	with open(path, "r") as f:
		for line in f:
			parts = line.split()
			if len(parts) != 4:
				continue
			events.append((int(parts[0]), parts[1], parts[2], int(parts[3])))
	events.sort(key=lambda e: e[0])
	return events


def percentile(values, fraction):
	if not values:
		return float("nan")
	ordered = sorted(values)
	index = min(len(ordered) - 1, int(round(fraction * (len(ordered) - 1))))
	return ordered[index]


def describe(name, values_us):
	if not values_us:
		return "%-8s (none)" % name
	ms = [v / 1000.0 for v in values_us]
	return "%-8s median %7.2f  p95 %7.2f  max %7.2f  ms  (%d)" % (name, percentile(ms, 0.5), percentile(ms, 0.95), max(ms), len(ms))


def first_after(events, start, time, predicate):
	"""The index of the first event at or after index start whose time is at least time and that predicate accepts."""
	i = start
	while i < len(events):
		if events[i][0] >= time and predicate(events[i]):
			return i
		i += 1
	return -1


def paints_in(probe, begin, end):
	starts = [e[0] for e in probe if e[1] == "paint" and e[3] == 1 and begin <= e[0] <= end]
	durations = []
	open_start = None
	for e in probe:
		if e[1] != "paint" or e[0] < begin or e[0] > end:
			continue
		if e[3] == 1:
			open_start = e[0]
		elif open_start is not None:
			durations.append(e[0] - open_start)
			open_start = None
	gaps = [b - a for a, b in zip(starts, starts[1:])]
	return starts, durations, gaps


def keys(driver, probe, out):
	begin = next(e[0] for e in driver if e[1] == "measure" and e[2] == "start")
	end = next(e[0] for e in driver if e[1] == "measure" and e[2] == "end")
	injected = [e for e in driver if e[1] == "inject" and e[2] == "key" and e[3] % 10 == 1]
	if not injected:
		out.append("No keys were injected.")
		return
	#Each key's raw presses, in order, so a press is paired with the first of its own key read after it was injected.
	raws_of = {}
	for i, e in enumerate(probe):
		if e[1] == "raw" and e[2] == "key":
			raws_of.setdefault(e[3], []).append(i)
	cursor_of = {}

	pump, focus, wait, paint, present, total = [], [], [], [], [], []
	lost = 0
	for inj in injected:
		raws = raws_of.get(inj[3], [])
		raw_cursor = cursor_of.get(inj[3], 0)
		while raw_cursor < len(raws) and probe[raws[raw_cursor]][0] < inj[0]:
			raw_cursor += 1
		if raw_cursor >= len(raws):
			cursor_of[inj[3]] = raw_cursor
			lost += 1
			continue
		ri = raws[raw_cursor]
		cursor_of[inj[3]] = raw_cursor + 1
		ii = first_after(probe, ri, probe[ri][0], lambda e: e[1] == "input" and e[3] == 1)
		if ii < 0:
			lost += 1
			continue
		ps = first_after(probe, ii, probe[ii][0], lambda e: e[1] == "paint" and e[3] == 1)
		if ps < 0:
			lost += 1
			continue
		pe = first_after(probe, ps, probe[ps][0], lambda e: e[1] == "paint" and e[3] == 0)
		if pe < 0:
			lost += 1
			continue
		pr = first_after(probe, pe, probe[pe][0], lambda e: e[1] == "present")
		if pr < 0:
			lost += 1
			continue
		pump.append(probe[ri][0] - inj[0])
		focus.append(probe[ii][0] - probe[ri][0])
		wait.append(probe[ps][0] - probe[ii][0])
		paint.append(probe[pe][0] - probe[ps][0])
		present.append(probe[pr][0] - probe[pe][0])
		total.append(probe[pr][0] - inj[0])

	out.append("Keys injected: %d, followed to a present: %d, lost: %d" % (len(injected), len(total), lost))
	for name, values in (("pump", pump), ("focus", focus), ("wait", wait), ("paint", paint), ("present", present), ("total", total)):
		out.append("  " + describe(name, values))
	starts, durations, gaps = paints_in(probe, begin, end)
	out.append("Paints while measuring: %d" % len(starts))
	out.append("  " + describe("paint", durations))
	out.append("  " + describe("between", gaps))
	putoffs = sum(1 for e in probe if e[1] == "putoff" and begin <= e[0] <= end)
	presents = sum(1 for e in probe if e[1] == "present" and begin <= e[0] <= end)
	out.append("Presents: %d, put off: %d" % (presents, putoffs))


def drag(driver, probe, out):
	start = next(e[0] for e in driver if e[1] == "inject" and e[2] == "dragstart")
	end = next(e[0] for e in driver if e[1] == "inject" and e[2] == "dragend")
	starts, durations, gaps = paints_in(probe, start, end)
	seconds = (end - start) / 1e6
	out.append("Drag of %.2f s: %d paints (%.1f a second)" % (seconds, len(starts), len(starts) / seconds if seconds > 0 else 0))
	if starts:
		edges = [starts[0] - start] + gaps + [end - starts[-1]]
	else:
		edges = [end - start]
	out.append("  longest time without a paint: %.1f ms" % (max(edges) / 1000.0))
	out.append("  " + describe("paint", durations))


def long_work(driver, probe, out):
	hung = [e for e in driver if e[1] == "hung"]
	first_hung = next((e[0] for e in hung if e[3] == 1), None)
	start = next(e[0] for e in driver if e[1] == "measure" and e[2] == "start")
	out.append("Hung samples: %d of %d; first said hung %s" % (sum(1 for e in hung if e[3] == 1), len(hung),
		"%.1f s after the start" % ((first_hung - start) / 1e6) if first_hung else "never"))
	before = next((e[3] for e in driver if e[1] == "rect" and e[2] == "before"), None)
	after = next((e[3] for e in driver if e[1] == "rect" and e[2] == "after"), None)
	if before is not None and after is not None:
		out.append("Dragged during the work: the window %s (%d,%d to %d,%d)" % ("moved" if before != after else "didn't move",
			before // 100000, before % 100000, after // 100000, after % 100000))
	end = next(e[0] for e in driver if e[1] == "measure" and e[2] == "end")
	starts, durations, gaps = paints_in(probe, start, end)
	if gaps:
		out.append("Longest time between paints: %.1f ms" % (max(gaps) / 1000.0))


def clicks(driver, probe, out):
	injected = [e for e in driver if e[1] == "inject" and e[2] == "click"]
	counts = [e[3] for e in probe if e[1] == "clicks" and e[2] == "count"]
	reads = [e[0] for e in probe if e[1] == "input" and e[2] == "Button_1" and e[3] == 1]
	pairs = len(injected) // 2
	doubles = 0
	late = 0
	late_doubles = 0
	gaps = []
	for i in range(pairs):
		double = (2 * i + 1 < len(counts)) and (counts[2 * i + 1] == 2)
		doubles += 1 if double else 0
		if 2 * i + 1 < len(reads):
			gap = reads[2 * i + 1] - reads[2 * i]
			gaps.append(gap)
			#Judged by when each press was read, as before WindowThreads.txt's item B, a gap over half a second is two clicks.
			if gap > 500000:
				late += 1
				late_doubles += 1 if double else 0
	injected_gaps = [injected[2 * i + 1][0] - injected[2 * i][0] for i in range(pairs)]
	out.append("Pairs of clicks: %d, %d of them double clicks" % (pairs, doubles))
	out.append("  " + describe("apart", injected_gaps))
	out.append("  " + describe("read", gaps))
	out.append("  read more than 500 ms apart: %d, of which double clicks: %d" % (late, late_doubles))
	start = next(e[0] for e in driver if e[1] == "measure" and e[2] == "start")
	end = next(e[0] for e in driver if e[1] == "measure" and e[2] == "end")
	starts, durations, gaps = paints_in(probe, start, end)
	out.append("  " + describe("paint", durations))


def main():
	if len(sys.argv) != 2:
		print(__doc__)
		return 1
	base = sys.argv[1]
	driver = read_log(base + ".driver.txt")
	probe = read_log(base + ".probe.txt")
	out = [base]
	if any(e[1] == "inject" and e[2] == "key" for e in driver):
		keys(driver, probe, out)
	elif any(e[1] == "inject" and e[2] == "click" for e in driver):
		clicks(driver, probe, out)
	elif any(e[1] == "hung" for e in driver):
		long_work(driver, probe, out)
	elif any(e[1] == "inject" and e[2] == "dragstart" for e in driver):
		drag(driver, probe, out)
	cpu = next((e[3] for e in driver if e[1] == "cpu"), None)
	if cpu is not None:
		out.append("CPU while measuring: %d%% of one core" % cpu)
	text = "\n".join(out)
	print(text)
	with open(base + ".summary.txt", "w") as f:
		f.write(text + "\n")
	return 0


if __name__ == "__main__":
	sys.exit(main())
