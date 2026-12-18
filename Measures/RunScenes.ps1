<#
Runs CommonLibraries' WindowThreads.txt's scenes S1-S6 (step 0's measures) on Windows, each through InputLatency.ps1, and
sums each up with InputLatency.py.  Everything is Release x64, from the checkouts beside this one.

Input is injected into each program's window in turn (the window is checked to be in front before every input): don't
use the keyboard or mouse while it runs.  It takes about 8 minutes.

  powershell -ExecutionPolicy Bypass -File RunScenes.ps1 [-Out Output\<name>] [-Only S1,S3] [-Gdi] [-Repeat 1]
#>
param(
	[string]$Out = "",
	[string[]]$Only = @(),
	[switch]$Gdi,
	[int]$Repeat = 1
)

$ErrorActionPreference = "Stop"
#With -File, -Only S1,S3 comes as one string.
$Only = @($Only | ForEach-Object { $_.Split(",") } | Where-Object { $_ -ne "" })
$Here = Split-Path -Parent $MyInvocation.MyCommand.Path
$Root = [System.IO.Path]::GetFullPath("$Here\..\..")
if ($Out -eq "") { $Out = "$Here\Output\" + (Get-Date -Format "yyyy-MM-dd-HHmm") + $(if ($Gdi) { "-gdi" } else { "" }) }
New-Item -ItemType Directory -Force $Out | Out-Null
$Scratch = "$Out\user"
New-Item -ItemType Directory -Force $Scratch | Out-Null

$Tester = "$Root\WindowInputTester\x64\Release\WindowInputTester.exe"
$TesterDir = "$Root\WindowInputTester\WindowInputTester"
$IDE = "$Root\HCP65-IDE\HCP65IDE\x64\Release\HCP65IDE.exe"
$IDEDir = "$Root\HCP65-IDE\HCP65IDE\HCP65IDE"
$Emulator = "$Root\HCP65\HCP65-Emulator\x64\Release\HCP65Emulator.exe"
$EmulatorDir = "$Root\HCP65\HCP65-Emulator\HCP65Emulator"
$LogiCim = "$Root\LogiCim\LogiCim\x64\Release\LogiCim.exe"
$LogiCimDir = "$Root\LogiCim\LogiCim\LogiCim"
$Goober = "$Root\CommonLibraries\Tests\TestSupportLib\TestSupportLib\Input\Scene\Goober.DRG"
#The Processor Board took over 2 minutes to import (2026-12-08); Mainboard Small takes about a second, 28 ms a paint.
$Board = "$Root\HCP65\Kicad\Computer\Main\Mainboard Small\Mainboard Small.kicad_sch"
$Renderer = if ($Gdi) { "-gdi" } else { "" }

#Letters typed and the caret moved, in turn: A, Down, B, Right.
$Typing = @(0x41, 0x28, 0x42, 0x27)

$Scenes = @(
	@{ Name = "S1"; Exe = $IDE; Dir = $IDEDir; Args = "`"$Root\CommonLibraries\Libraries\BaseLib\BaseLib.vcxproj`" $Renderer";
		Env = @{ HCP65_IDE_SETTINGS = "$Scratch\Settings.xml"; HCP65_IDE_KEYMAP = "$Scratch\Keymap.xml" }; KeepRecent = $true;
		Run = @{ Scene = "Keys"; Keys = $Typing; Count = 300; SettleMs = 15000; Kill = $true;
			Prelude = "wait:15000,ctrl+shift+n,wait:1000,text:TextParser.cpp,wait:2000,enter,wait:5000" } },
	@{ Name = "S2"; Exe = $Tester; Dir = $TesterDir; Args = $Renderer; Env = @{ WINDOW_INPUT_TESTER_OPEN = $Goober };
		Run = @{ Scene = "Keys"; Keys = @(0x41); Count = 300 } },
	@{ Name = "S3-10"; Exe = $Tester; Dir = $TesterDir; Args = $Renderer;
		Env = @{ WINDOW_INPUT_TESTER_SLOW_PAINT_MS = "10"; WINDOW_INPUT_TESTER_OPEN = "none" };
		Run = @{ Scene = "Keys"; Keys = @(0x41); Count = 200 } },
	@{ Name = "S3-30"; Exe = $Tester; Dir = $TesterDir; Args = $Renderer;
		Env = @{ WINDOW_INPUT_TESTER_SLOW_PAINT_MS = "30"; WINDOW_INPUT_TESTER_OPEN = "none" };
		Run = @{ Scene = "Keys"; Keys = @(0x41); Count = 200 } },
	@{ Name = "S3-100"; Exe = $Tester; Dir = $TesterDir; Args = $Renderer;
		Env = @{ WINDOW_INPUT_TESTER_SLOW_PAINT_MS = "100"; WINDOW_INPUT_TESTER_OPEN = "none" };
		Run = @{ Scene = "Keys"; Keys = @(0x41); Count = 200 } },
	@{ Name = "S4"; Exe = $Emulator; Dir = $EmulatorDir; Args = $Renderer; Env = @{};
		Run = @{ Scene = "Drag"; DragMs = 2000; SettleMs = 6000 } },
	@{ Name = "S5"; Exe = $LogiCim; Dir = $LogiCimDir; Args = $Renderer; Env = @{ LOGICIM_IMPORT = $Board };
		Run = @{ Scene = "ClientDrag"; ClickX = 640; ClickY = 400; DragMs = 3000; SettleMs = 8000; Kill = $true } },
	#Two clicks 400 ms apart on a text, every paint 600 ms: read a paint apart they'd be two clicks if judged when read.
	@{ Name = "S7"; Exe = $Tester; Dir = $TesterDir; Args = $Renderer;
		Env = @{ WINDOW_INPUT_TESTER_SLOW_PAINT_MS = "600"; WINDOW_INPUT_TESTER_OPEN = "$Root\CommonLibraries\Libraries\WindowLib\WindowThreads.txt" };
		Run = @{ Scene = "Clicks"; ClickX = 300; ClickY = 300; Count = 12; GapMs = 400; IntervalMs = 1500; SettleMs = 4000 } },
	@{ Name = "S6"; Exe = $Tester; Dir = $TesterDir; Args = $Renderer;
		Env = @{ WINDOW_INPUT_TESTER_LONG_WORK = "6000,8000"; WINDOW_INPUT_TESTER_OPEN = "none" };
		Run = @{ Scene = "LongWork"; WatchMs = 16000; DragAtMs = 10500; SettleMs = 1000 } }  #The drag once Windows says it is hung.
)

foreach ($Scene in $Scenes)
{
	if (($Only.Count -gt 0) -and -not ($Only | Where-Object { $Scene.Name -like "$_*" })) { continue }
	for ($r = 1; $r -le $Repeat; $r++)
	{
		$Base = "$Out\" + $Scene.Name + $(if ($Repeat -gt 1) { "-$r" } else { "" })
		Write-Host "$($Scene.Name) ($r of $Repeat)"
		$Parameters = $Scene.Run.Clone()
		#HCP65_IDE_RECENT would make the IDE's run a scripted one, which takes no input from the keyboard: the user's own list
		#of recent solutions is kept and put back instead.
		$Recent = "$env:APPDATA\HCP65IDE\RecentSolutions.xml"
		$RecentKept = $Scene.KeepRecent -and (Test-Path $Recent)
		if ($RecentKept) { Copy-Item $Recent "$Scratch\RecentSolutions.kept.xml" -Force }
		try
		{
			& "$Here\InputLatency.ps1" -Exe $Scene.Exe -WorkDir $Scene.Dir -Arguments $Scene.Args -Out $Base -Env $Scene.Env @Parameters
		}
		catch
		{
			#Another window came in front (someone used the machine): this scene is left out and the rest are run.
			Write-Host "$($Scene.Name) stopped: $($_.Exception.Message)"
			Set-Content "$Base.stopped.txt" $_.Exception.Message
			continue
		}
		finally
		{
			if ($RecentKept) { Copy-Item "$Scratch\RecentSolutions.kept.xml" $Recent -Force }
		}
		python "$Here\InputLatency.py" $Base
		Start-Sleep -Seconds 2
	}
}
