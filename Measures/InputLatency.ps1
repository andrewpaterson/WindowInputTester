<#
Injects input into a program and times it, for CommonLibraries' WindowThreads.txt's measures (step 0).

The program is started with WINDOWLIB_INPUT_TIMES set, so WindowLib writes when the input came, when the window's focus was
given it, and when the window painted and presented (WindowLib/InputTimes.h).  This script writes when it injected each
input, on the same clock (QueryPerformanceCounter, as GetDebugMicroseconds), and InputLatency.py pairs the two.

Input goes to whatever window is in front.  Before every input the program's window must be the foreground window, or
the script stops: nothing is typed into another program.  Don't touch the keyboard or mouse while it runs.

  -Scene Keys      Presses and lets go of -Keys (virtual key codes, each in turn) -Count times, -IntervalMs apart
                   (jittered), after clicking -ClickX,-ClickY (client space) if given.
  -Scene Drag      Drags the window by its title bar for -DragMs, and back.
  -Scene ClientDrag  Presses at -ClickX,-ClickY (client space) and moves the pointer away and back for -DragMs (a part
                   dragged in LogiCim), then lets go.
  -Scene Clicks    Clicks twice at -ClickX,-ClickY (client space), -GapMs apart, -Count times, -IntervalMs between
                   pairs: whether each pair is a double click however late the window reads it (WindowLib's probe
                   logs each press's click count).
  -Scene LongWork  Watches the window for -WatchMs: whether Windows says it is hung, and whether a drag of its title bar
                   moves it, -DragAtMs after the start (the program's own WINDOW_INPUT_TESTER_LONG_WORK makes the work).

-Prelude is typed before measuring, as a comma separated list: ctrl+shift+n (keys held together), text:TextParser.cpp
(letters and digits, '.' and '_'), enter, wait:3000 (milliseconds).  -Kill ends the program without closing it, so
nothing it was given is saved.

Example:
  powershell -ExecutionPolicy Bypass -File InputLatency.ps1 -Exe ..\x64\Release\WindowInputTester.exe -WorkDir ..\WindowInputTester
      -Out Output\S3-30 -Env @{WINDOW_INPUT_TESTER_SLOW_PAINT_MS='30'; WINDOW_INPUT_TESTER_OPEN='none'} -Scene Keys -Count 300
#>
param(
	[Parameter(Mandatory=$true)][string]$Exe,
	[string]$Arguments = "",
	[string]$WorkDir = "",
	[Parameter(Mandatory=$true)][string]$Out,
	[hashtable]$Env = @{},
	[ValidateSet("Keys", "Drag", "ClientDrag", "Clicks", "LongWork")][string]$Scene = "Keys",
	[int]$Count = 300,
	[int]$IntervalMs = 120,
	[int]$GapMs = 400,
	[int]$HoldMs = 30,
	[int[]]$Keys = @(0x41),
	[string]$Prelude = "",
	[switch]$Kill,
	[int]$ClickX = -1,
	[int]$ClickY = -1,
	[int]$SettleMs = 4000,
	[int]$DragMs = 2000,
	[int]$WatchMs = 14000,
	[int]$DragAtMs = 9000,
	[string]$WindowTitle = ""
)

$ErrorActionPreference = "Stop"

Add-Type -TypeDefinition @"
using System;
using System.Runtime.InteropServices;
public static class LatencyNative
{
	[StructLayout(LayoutKind.Sequential)] public struct RECT { public int Left, Top, Right, Bottom; }
	[StructLayout(LayoutKind.Sequential)] public struct POINT { public int X, Y; }
	[StructLayout(LayoutKind.Sequential)] public struct KEYBDINPUT { public ushort wVk; public ushort wScan; public uint dwFlags; public uint time; public IntPtr dwExtraInfo; }
	[StructLayout(LayoutKind.Sequential)] public struct MOUSEINPUT { public int dx; public int dy; public uint mouseData; public uint dwFlags; public uint time; public IntPtr dwExtraInfo; }
	[StructLayout(LayoutKind.Explicit)] public struct INPUTUNION { [FieldOffset(0)] public MOUSEINPUT mi; [FieldOffset(0)] public KEYBDINPUT ki; }
	[StructLayout(LayoutKind.Sequential)] public struct INPUT { public uint type; public INPUTUNION u; }

	[DllImport("user32.dll")] public static extern uint SendInput(uint nInputs, INPUT[] pInputs, int cbSize);
	[DllImport("user32.dll")] public static extern IntPtr GetForegroundWindow();
	[DllImport("user32.dll")] public static extern uint GetWindowThreadProcessId(IntPtr hWnd, out uint lpdwProcessId);
	[DllImport("user32.dll")] public static extern bool SetForegroundWindow(IntPtr hWnd);
	[DllImport("user32.dll")] public static extern bool GetWindowRect(IntPtr hWnd, out RECT lpRect);
	[DllImport("user32.dll")] public static extern bool ClientToScreen(IntPtr hWnd, ref POINT lpPoint);
	[DllImport("user32.dll")] public static extern bool SetCursorPos(int X, int Y);
	[DllImport("user32.dll")] public static extern bool IsHungAppWindow(IntPtr hWnd);
	[DllImport("user32.dll")] public static extern bool PostMessage(IntPtr hWnd, uint Msg, IntPtr wParam, IntPtr lParam);
	[DllImport("user32.dll")] public static extern uint MapVirtualKey(uint uCode, uint uMapType);
	[DllImport("winmm.dll")] public static extern uint timeBeginPeriod(uint uPeriod);
	[DllImport("winmm.dll")] public static extern uint timeEndPeriod(uint uPeriod);

	public const uint INPUT_MOUSE = 0;
	public const uint INPUT_KEYBOARD = 1;
	public const uint KEYEVENTF_EXTENDEDKEY = 0x0001;
	public const uint KEYEVENTF_KEYUP = 0x0002;
	public const uint MOUSEEVENTF_MOVE = 0x0001;
	public const uint MOUSEEVENTF_LEFTDOWN = 0x0002;
	public const uint MOUSEEVENTF_LEFTUP = 0x0004;

	public static long Microseconds()
	{
		long lCounter = System.Diagnostics.Stopwatch.GetTimestamp();
		long lFrequency = System.Diagnostics.Stopwatch.Frequency;
		return (lCounter / lFrequency) * 1000000 + ((lCounter % lFrequency) * 1000000) / lFrequency;
	}

	public static void Key(ushort usKey, bool bDown)
	{
		INPUT[] asInput = new INPUT[1];
		asInput[0].type = INPUT_KEYBOARD;
		//With its scan code, as a keyboard sends it (raw input reads the scan code: without it Shift isn't seen), and the
		//arrows and the keys above them extended (or they are the numeric keypad's).
		asInput[0].u.ki.wVk = usKey;
		asInput[0].u.ki.wScan = (ushort)MapVirtualKey(usKey, 0);
		asInput[0].u.ki.dwFlags = (bDown ? 0 : KEYEVENTF_KEYUP) | (IsExtended(usKey) ? KEYEVENTF_EXTENDEDKEY : 0);
		SendInput(1, asInput, Marshal.SizeOf(typeof(INPUT)));
	}

	public static bool IsExtended(ushort usKey)
	{
		return ((usKey >= 0x21) && (usKey <= 0x28)) || (usKey == 0x2D) || (usKey == 0x2E) || (usKey == 0xA3) || (usKey == 0xA5);
	}

	public static void NoMove()
	{
		INPUT[] asInput = new INPUT[1];
		asInput[0].type = INPUT_MOUSE;
		asInput[0].u.mi.dwFlags = MOUSEEVENTF_MOVE;
		SendInput(1, asInput, Marshal.SizeOf(typeof(INPUT)));
	}

	public static void LeftButton(bool bDown)
	{
		INPUT[] asInput = new INPUT[1];
		asInput[0].type = INPUT_MOUSE;
		asInput[0].u.mi.dwFlags = bDown ? MOUSEEVENTF_LEFTDOWN : MOUSEEVENTF_LEFTUP;
		SendInput(1, asInput, Marshal.SizeOf(typeof(INPUT)));
	}
}
"@

$OutDir = Split-Path -Parent $Out
if ($OutDir -and -not (Test-Path $OutDir)) { New-Item -ItemType Directory -Force $OutDir | Out-Null }
$ProbeFile = [System.IO.Path]::GetFullPath("$Out.probe.txt")
$DriverFile = [System.IO.Path]::GetFullPath("$Out.driver.txt")
if (Test-Path $ProbeFile) { Remove-Item $ProbeFile }
$Lines = New-Object System.Collections.Generic.List[string]

function Write-Mark([string]$What, [string]$Detail, [long]$Value)
{
	$Lines.Add("$([LatencyNative]::Microseconds()) $What $Detail $Value")
}

function Assert-Foreground([IntPtr]$Window)
{
	#The program's own popups (a chooser, a menu) are its windows too.
	$ProcessId = [uint32]0
	[LatencyNative]::GetWindowThreadProcessId([LatencyNative]::GetForegroundWindow(), [ref]$ProcessId) | Out-Null
	if (($ProcessId -ne [uint32]$Process.Id) -or ($Process.HasExited))
	{
		throw "The program's window isn't in front: stopping before any input goes elsewhere."
	}
}

$KeyNames = @{ ctrl = 0xA2; shift = 0xA0; alt = 0xA4; enter = 0x0D; escape = 0x1B; tab = 0x09; space = 0x20; home = 0x24;
	end = 0x23; up = 0x26; down = 0x28; left = 0x25; right = 0x27; pageup = 0x21; pagedown = 0x22 }

function Get-KeyCode([string]$Name)
{
	if ($KeyNames.ContainsKey($Name)) { return $KeyNames[$Name] }
	if ($Name -match '^[a-z0-9]$') { return [int][char]$Name.ToUpper() }
	if ($Name -match '^f([0-9]+)$') { return 0x6F + [int]$Matches[1] }
	throw "No key called '$Name'."
}

function Send-Chord([IntPtr]$Window, [string]$Chord)
{
	$Codes = @($Chord.Split('+') | ForEach-Object { Get-KeyCode $_.Trim().ToLower() })
	Assert-Foreground $Window
	foreach ($Code in $Codes) { [LatencyNative]::Key([uint16]$Code, $true); Start-Sleep -Milliseconds 20 }
	[array]::Reverse($Codes)
	foreach ($Code in $Codes) { [LatencyNative]::Key([uint16]$Code, $false); Start-Sleep -Milliseconds 20 }
	Start-Sleep -Milliseconds 60
}

function Send-Text([IntPtr]$Window, [string]$Text)
{
	foreach ($Character in $Text.ToCharArray())
	{
		if ($Character -eq '.') { $Chord = "0xBE" }
		elseif ($Character -eq '_') { $Chord = "shift+0xBD" }
		elseif ([char]::IsUpper($Character)) { $Chord = "shift+" + [string]$Character }
		else { $Chord = [string]$Character }
		if ($Chord -match '0x') { Send-Raw $Window $Chord } else { Send-Chord $Window $Chord }
	}
}

function Send-Raw([IntPtr]$Window, [string]$Chord)
{
	$Codes = @($Chord.Split('+') | ForEach-Object { if ($_ -like '0x*') { [Convert]::ToInt32($_, 16) } else { Get-KeyCode $_ } })
	Assert-Foreground $Window
	foreach ($Code in $Codes) { [LatencyNative]::Key([uint16]$Code, $true); Start-Sleep -Milliseconds 20 }
	[array]::Reverse($Codes)
	foreach ($Code in $Codes) { [LatencyNative]::Key([uint16]$Code, $false); Start-Sleep -Milliseconds 20 }
	Start-Sleep -Milliseconds 60
}

function Send-Prelude([IntPtr]$Window, [string]$Steps)
{
	foreach ($Step in $Steps.Split(','))
	{
		$Step = $Step.Trim()
		if ($Step -eq '') { continue }
		if ($Step -like 'wait:*') { Start-Sleep -Milliseconds ([int]$Step.Substring(5)) }
		elseif ($Step -like 'text:*') { Send-Text $Window $Step.Substring(5) }
		else { Send-Chord $Window $Step }
	}
}

function Get-MainWindow([System.Diagnostics.Process]$Process)
{
	$Until = [DateTime]::Now.AddSeconds(30)
	while ([DateTime]::Now -lt $Until)
	{
		$Process.Refresh()
		if ($Process.HasExited) { throw "The program ended before showing its window." }
		if (($Process.MainWindowHandle -ne [IntPtr]::Zero) -and (($WindowTitle -eq "") -or ($Process.MainWindowTitle -like "*$WindowTitle*")))
		{
			return $Process.MainWindowHandle
		}
		Start-Sleep -Milliseconds 100
	}
	throw "The program's window didn't appear in 30 seconds."
}

function Bring-ToFront([IntPtr]$Window)
{
	#Windows lets a program take the foreground after input from it: a mouse move of nothing.  Not a tap of Alt: letting
	#go of Alt puts the window in front into menu mode, and its loop then waits in Windows' menu loop for the next input.
	for ($i = 0; $i -lt 10; $i++)
	{
		[LatencyNative]::NoMove()
		[LatencyNative]::SetForegroundWindow($Window) | Out-Null
		Start-Sleep -Milliseconds 200
		if ([LatencyNative]::GetForegroundWindow() -eq $Window) { return }
	}
	throw "The program's window couldn't be brought to the front."
}

$StartInfo = New-Object System.Diagnostics.ProcessStartInfo
$StartInfo.FileName = [System.IO.Path]::GetFullPath($Exe)
$StartInfo.Arguments = $Arguments
$StartInfo.UseShellExecute = $false
if ($WorkDir -ne "") { $StartInfo.WorkingDirectory = [System.IO.Path]::GetFullPath($WorkDir) }
$StartInfo.EnvironmentVariables["WINDOWLIB_INPUT_TIMES"] = $ProbeFile
foreach ($Name in $Env.Keys) { $StartInfo.EnvironmentVariables[$Name] = [string]$Env[$Name] }

[LatencyNative]::timeBeginPeriod(1) | Out-Null
$Process = [System.Diagnostics.Process]::Start($StartInfo)
try
{
	Write-Mark "start" "process" $Process.Id
	$Window = Get-MainWindow $Process
	Start-Sleep -Milliseconds $SettleMs
	Bring-ToFront $Window
	Assert-Foreground $Window

	if (($ClickX -ge 0) -and ($ClickY -ge 0) -and ($Scene -ne "ClientDrag") -and ($Scene -ne "Clicks"))
	{
		$Point = New-Object LatencyNative+POINT
		$Point.X = $ClickX
		$Point.Y = $ClickY
		[LatencyNative]::ClientToScreen($Window, [ref]$Point) | Out-Null
		[LatencyNative]::SetCursorPos($Point.X, $Point.Y) | Out-Null
		Start-Sleep -Milliseconds 100
		Assert-Foreground $Window
		[LatencyNative]::LeftButton($true)
		Start-Sleep -Milliseconds 50
		[LatencyNative]::LeftButton($false)
		Start-Sleep -Milliseconds 500
	}

	if ($Prelude -ne "") { Send-Prelude $Window $Prelude }

	$Random = New-Object System.Random 12345
	$CpuStart = $Process.TotalProcessorTime.TotalMilliseconds
	$WallStart = [LatencyNative]::Microseconds()
	Write-Mark "measure" "start" 0

	if ($Scene -eq "Keys")
	{
		for ($i = 0; $i -lt $Count; $i++)
		{
			$Key = $Keys[$i % $Keys.Length]
			Assert-Foreground $Window
			Write-Mark "inject" "key" ($Key * 10 + 1)
			[LatencyNative]::Key([uint16]$Key, $true)
			Start-Sleep -Milliseconds $HoldMs
			Assert-Foreground $Window
			Write-Mark "inject" "key" ($Key * 10)
			[LatencyNative]::Key([uint16]$Key, $false)
			Start-Sleep -Milliseconds ([Math]::Max(1, $IntervalMs - $HoldMs + $Random.Next(-$IntervalMs / 3, $IntervalMs / 3)))
		}
	}
	elseif ($Scene -eq "Drag")
	{
		$Rect = New-Object LatencyNative+RECT
		[LatencyNative]::GetWindowRect($Window, [ref]$Rect) | Out-Null
		$X = $Rect.Left + 300
		$Y = $Rect.Top + 12
		[LatencyNative]::SetCursorPos($X, $Y) | Out-Null
		Start-Sleep -Milliseconds 200
		Assert-Foreground $Window
		Write-Mark "inject" "dragstart" 0
		[LatencyNative]::LeftButton($true)
		$Steps = [int]($DragMs / 10)
		for ($i = 0; $i -lt $Steps; $i++)
		{
			$Offset = if ($i -lt $Steps / 2) { $i } else { $Steps - $i }
			[LatencyNative]::SetCursorPos($X + $Offset * 2, $Y + $Offset) | Out-Null
			Start-Sleep -Milliseconds 10
		}
		[LatencyNative]::SetCursorPos($X, $Y) | Out-Null
		[LatencyNative]::LeftButton($false)
		Write-Mark "inject" "dragend" 0
		Start-Sleep -Milliseconds 500
	}
	elseif ($Scene -eq "ClientDrag")
	{
		$Point = New-Object LatencyNative+POINT
		$Point.X = $ClickX
		$Point.Y = $ClickY
		[LatencyNative]::ClientToScreen($Window, [ref]$Point) | Out-Null
		[LatencyNative]::SetCursorPos($Point.X, $Point.Y) | Out-Null
		Start-Sleep -Milliseconds 300
		Assert-Foreground $Window
		Write-Mark "inject" "dragstart" 0
		[LatencyNative]::LeftButton($true)
		$Steps = [int]($DragMs / 10)
		for ($i = 0; $i -lt $Steps; $i++)
		{
			$Offset = if ($i -lt $Steps / 2) { $i } else { $Steps - $i }
			[LatencyNative]::SetCursorPos($Point.X + $Offset * 2, $Point.Y + $Offset) | Out-Null
			Start-Sleep -Milliseconds 10
		}
		[LatencyNative]::SetCursorPos($Point.X, $Point.Y) | Out-Null
		Assert-Foreground $Window
		[LatencyNative]::LeftButton($false)
		Write-Mark "inject" "dragend" 0
		Start-Sleep -Milliseconds 500
	}
	elseif ($Scene -eq "Clicks")
	{
		$Point = New-Object LatencyNative+POINT
		$Point.X = $ClickX
		$Point.Y = $ClickY
		[LatencyNative]::ClientToScreen($Window, [ref]$Point) | Out-Null
		[LatencyNative]::SetCursorPos($Point.X, $Point.Y) | Out-Null
		Start-Sleep -Milliseconds 300
		for ($i = 0; $i -lt $Count; $i++)
		{
			foreach ($Click in @(1, 2))
			{
				Assert-Foreground $Window
				Write-Mark "inject" "click" $Click
				[LatencyNative]::LeftButton($true)
				Start-Sleep -Milliseconds 30
				[LatencyNative]::LeftButton($false)
				if ($Click -eq 1) { Start-Sleep -Milliseconds ([Math]::Max(1, $GapMs - 30)) }
			}
			Start-Sleep -Milliseconds $IntervalMs
		}
	}
	elseif ($Scene -eq "LongWork")
	{
		$Rect = New-Object LatencyNative+RECT
		$Dragged = $false
		$Until = [LatencyNative]::Microseconds() + [long]$WatchMs * 1000
		while ([LatencyNative]::Microseconds() -lt $Until)
		{
			Write-Mark "hung" "window" ([int][LatencyNative]::IsHungAppWindow($Window))
			if ((-not $Dragged) -and ([LatencyNative]::Microseconds() - $WallStart -ge [long]$DragAtMs * 1000))
			{
				[LatencyNative]::GetWindowRect($Window, [ref]$Rect) | Out-Null
				Write-Mark "rect" "before" ($Rect.Left * 100000 + $Rect.Top)
				$X = $Rect.Left + 300
				$Y = $Rect.Top + 12
				[LatencyNative]::SetCursorPos($X, $Y) | Out-Null
				Start-Sleep -Milliseconds 100
				#A hung window may have been replaced in front by its ghost: the drag goes to whatever is at the title bar.
				Write-Mark "inject" "dragstart" 0
				[LatencyNative]::LeftButton($true)
				for ($i = 0; $i -lt 50; $i++)
				{
					[LatencyNative]::SetCursorPos($X + $i * 2, $Y + $i) | Out-Null
					Start-Sleep -Milliseconds 10
				}
				[LatencyNative]::LeftButton($false)
				Write-Mark "inject" "dragend" 0
				Start-Sleep -Milliseconds 300
				[LatencyNative]::GetWindowRect($Window, [ref]$Rect) | Out-Null
				Write-Mark "rect" "after" ($Rect.Left * 100000 + $Rect.Top)
				$Dragged = $true
			}
			Start-Sleep -Milliseconds 250
		}
	}

	Write-Mark "measure" "end" 0
	$Process.Refresh()
	$CpuEnd = $Process.TotalProcessorTime.TotalMilliseconds
	$WallEnd = [LatencyNative]::Microseconds()
	Write-Mark "cpu" "percent-of-one-core" ([long](100.0 * ($CpuEnd - $CpuStart) * 1000.0 / ($WallEnd - $WallStart)))
}
finally
{
	if ((-not $Process.HasExited) -and $Kill)
	{
		$Process.Kill()
		$Process.WaitForExit(15000) | Out-Null
		Write-Mark "end" "killed" 0
	}
	if (-not $Process.HasExited)
	{
		$Process.CloseMainWindow() | Out-Null
		if (-not $Process.WaitForExit(15000))
		{
			$Process.Kill()
			Write-Mark "end" "killed" 0
		}
	}
	if ($Process.HasExited) { Write-Mark "end" "exit" $Process.ExitCode }
	[LatencyNative]::timeEndPeriod(1) | Out-Null
	[System.IO.File]::WriteAllLines($DriverFile, $Lines)
}
