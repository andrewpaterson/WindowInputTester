#!/usr/bin/env python3
"""Runs CommonLibraries' WindowThreads.txt's scene S7 on Linux (item E's proof): pairs of clicks 400 ms apart on a text in
WindowInputTester, every paint 600 ms, on a headless X server (Xvfb, nothing on the screen), the clicks sent with
xdotool, and sums it up with InputLatency.py as RunScenes.ps1 does on Windows.  Needs Xvfb and xdotool
(apt-get install xvfb xdotool) and the tester's Linux build (the CMakeLists.txt beside this folder's).

  python3 RunScenesLinux.py <tester executable> [output folder]

The display is on localhost TCP: WSLg's /tmp/.X11-unix can't be written to.  Each xdotool call takes about 100 ms to
start, so the wait between a pair's clicks is 300 ms; the driver's log says when each was sent.
"""
import os
import subprocess
import sys
import time

import InputLatency

DISPLAY = "127.0.0.1:99"
PAIRS = 12


def mark(lines, what, detail, value):
	#CLOCK_MONOTONIC in microseconds, the probe's clock (GetDebugMicroseconds).
	lines.append("%d %s %s %d" % (time.monotonic_ns() // 1000, what, detail, value))


def xdotool(*args):
	cEnv = dict(os.environ, DISPLAY=DISPLAY)
	return subprocess.run(["xdotool"] + list(args), env=cEnv, capture_output=True, text=True).stdout.strip()


def find_window():
	for i in range(100):
		szWindow = xdotool("search", "--onlyvisible", "--name", ".")
		if szWindow:
			return szWindow.split()[-1]
		time.sleep(0.2)
	return None


def clicks(szWindow, szDriver):
	aszLines = []
	xdotool("mousemove", "--window", szWindow, "300", "300")
	time.sleep(1.0)
	mark(aszLines, "measure", "start", 0)
	iClick = 0
	for iPair in range(PAIRS):
		for iHalf in range(2):
			iClick += 1
			mark(aszLines, "inject", "click", iClick)
			xdotool("click", "1")
			if iHalf == 0:
				time.sleep(0.3)
		time.sleep(1.5)
	mark(aszLines, "measure", "end", 0)
	time.sleep(2.0)
	#A move after, so the probe has lines past the last click and writes them.
	xdotool("mousemove", "--window", szWindow, "320", "320")
	time.sleep(3.0)
	with open(szDriver, "w") as f:
		f.write("\n".join(aszLines) + "\n")


def main():
	if len(sys.argv) < 2:
		print(__doc__)
		return 1
	szTester = os.path.abspath(sys.argv[1])
	szHere = os.path.dirname(os.path.abspath(__file__))
	szRoot = os.path.dirname(os.path.dirname(szHere))
	szOut = os.path.abspath(sys.argv[2]) if len(sys.argv) > 2 else os.path.join(szHere, "Output", time.strftime("%Y-%m-%d-%H%M") + "-linux")
	os.makedirs(szOut, exist_ok=True)
	szBase = os.path.join(szOut, "S7")

	cServer = subprocess.Popen(["Xvfb", ":99", "-screen", "0", "1600x1000x24", "-listen", "tcp", "-nolisten", "unix", "-ac"],
		stdout=subprocess.DEVNULL, stderr=subprocess.DEVNULL)
	cTester = None
	try:
		time.sleep(1.0)
		cEnv = dict(os.environ, DISPLAY=DISPLAY, BASELIB_BREAK="0", WINDOW_INPUT_TESTER_SLOW_PAINT_MS="600",
			WINDOW_INPUT_TESTER_OPEN=os.path.join(szRoot, "CommonLibraries", "Libraries", "WindowLib", "WindowThreads.txt"),
			WINDOWLIB_INPUT_TIMES=szBase + ".probe.txt")
		cTester = subprocess.Popen([szTester, "-gdi"], cwd=os.path.join(szRoot, "WindowInputTester", "WindowInputTester"), env=cEnv,
			stdout=subprocess.DEVNULL, stderr=subprocess.DEVNULL)
		szWindow = find_window()
		if szWindow is None:
			print("The tester's window didn't appear")
			return 1
		#The text is opened and painted first.
		time.sleep(4.0)
		clicks(szWindow, szBase + ".driver.txt")
	finally:
		if cTester:
			cTester.kill()
			cTester.wait()
		cServer.kill()
		cServer.wait()

	aszOut = [szBase]
	InputLatency.clicks(InputLatency.read_log(szBase + ".driver.txt"), InputLatency.read_log(szBase + ".probe.txt"), aszOut)
	szText = "\n".join(aszOut)
	print(szText)
	with open(szBase + ".txt", "w") as f:
		f.write(szText + "\n")
	return 0


if __name__ == "__main__":
	sys.exit(main())
