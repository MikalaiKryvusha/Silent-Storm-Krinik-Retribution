param([switch]$CaptureInput)

$ErrorActionPreference = 'Stop'
Add-Type -AssemblyName System.Drawing
Add-Type -ReferencedAssemblies System.Drawing -TypeDefinition @'
using System;
using System.Drawing;
using System.Drawing.Imaging;
using System.Runtime.InteropServices;

public static class SceneWindow
{
    [DllImport("user32.dll")] public static extern IntPtr SetThreadDpiAwarenessContext(IntPtr context);
    [DllImport("user32.dll")] private static extern uint GetWindowThreadProcessId(IntPtr window, out uint pid);
    [DllImport("user32.dll")] private static extern bool GetWindowRect(IntPtr window, out RECT bounds);
    [DllImport("user32.dll")] private static extern IntPtr GetForegroundWindow();
    [StructLayout(LayoutKind.Sequential)] private struct RECT { public int Left, Top, Right, Bottom; }

    [DllImport("user32.dll")] private static extern void keybd_event(byte vk, byte scan, uint flags, UIntPtr extra);
    public static bool Key(uint pid, byte vk, byte scan, bool extended, int duration) {
        uint owner;
        GetWindowThreadProcessId(GetForegroundWindow(), out owner);
        if(owner != pid) return false;
        uint flags = extended ? 1u : 0u;
        keybd_event(vk, scan, flags, UIntPtr.Zero);
        try { System.Threading.Thread.Sleep(duration); }
        finally { keybd_event(vk, scan, flags | 2, UIntPtr.Zero); }
        return true;
    }
    public static bool CaptureForeground(uint processId, string path)
    {
        SetThreadDpiAwarenessContext(new IntPtr(-4));
        var window = GetForegroundWindow();
        uint owner;
        GetWindowThreadProcessId(window, out owner);
        RECT bounds;
        if (owner != processId || !GetWindowRect(window, out bounds)) return false;
        var width = bounds.Right - bounds.Left;
        var height = bounds.Bottom - bounds.Top;
        if (width <= 0 || height <= 0) return false;
        using (var bitmap = new Bitmap(width, height))
        using (var graphics = Graphics.FromImage(bitmap)) {
            graphics.CopyFromScreen(bounds.Left, bounds.Top, 0, 0, bitmap.Size);
            bitmap.Save(path, ImageFormat.Png);
        }
        return true;
    }
}
'@
$root = Split-Path -Parent $PSScriptRoot
$complete = Join-Path $root 'upstream/Complete'
$run = Join-Path $root ('build/native-reference-' + [Guid]::NewGuid().ToString('N'))
$res = New-Item -ItemType Directory -Path (Join-Path $run 'res') -Force
Write-Output "Run directory $run"
Copy-Item -LiteralPath (Join-Path $complete 'cfg') -Destination $run -Recurse
Add-Content -LiteralPath (Join-Path $run 'cfg/config.cfg') -Value 'setvar gfx_fullscreen = 0'
foreach ($file in 'game.db', 'tree.mma') {
    Copy-Item -LiteralPath (Join-Path $complete $file) -Destination $run
}
New-Item -ItemType Junction -Path (Join-Path $run 'Scripts') -Target (Join-Path $complete 'Scripts') | Out-Null
$categories = 'Fonts','Textures','LRTextures','Heads','Skeletons','Animations','Binds','Geometries',
    'AIBinds','AIBSPTrees','AIGeometries','Terrain','Sequences','Locators','Lights','Effects',
    'Buildings','Waypoints','Sounds','Scengraph','Units','Globals','Chapters','Groups'
foreach ($category in $categories) {
    New-Item -ItemType Junction -Path (Join-Path $res.FullName $category) -Target (Join-Path $complete $category) | Out-Null
}
foreach ($category in 'Cursors','Music','Video') {
    New-Item -ItemType Junction -Path (Join-Path $res.FullName $category) -Target (Join-Path $complete "res/$category") | Out-Null
}
foreach ($file in 'FaceGenHead.gdp','FaceGenHead.mmt') {
    Copy-Item -LiteralPath (Join-Path $complete "res/$file") -Destination $res.FullName
}
Set-Content (Join-Path $run 'idle.cfg') '// Start at intermission.' -Encoding ascii
$start = New-Object Diagnostics.ProcessStartInfo
$start.FileName = Join-Path $root 'Silent-Storm-Reconstruction/build/RelWithDebInfo/Game.exe'
$start.Arguments = '-windowed -nosound -harness -cfg idle.cfg'
$start.WorkingDirectory = $run
$start.UseShellExecute = $false
$start.EnvironmentVariables['PATH'] = (Join-Path $root 'upstream/bin') + ';' + $env:PATH
$command = Join-Path $run '_harness_cmd.txt'
$game = [Diagnostics.Process]::Start($start)
try {
    $timer = [Diagnostics.Stopwatch]::StartNew()
    while (!$game.HasExited -and $game.MainWindowHandle -eq 0 -and $timer.Elapsed.TotalSeconds -lt 12) {
        Start-Sleep -Milliseconds 100
        $game.Refresh()
    }
    if ($game.HasExited -or !$game.MainWindowHandle) { throw 'No game window at startup' }
    [IO.File]::WriteAllText($command, "console map -1`n")
    if ($game.WaitForExit(6000)) { throw "Early exit $($game.ExitCode)" }
    function Save-Frame($name) {
        if (![SceneWindow]::CaptureForeground($game.Id, (Join-Path $run "$name.png"))) {
            throw "Could not capture foreground game window for $name"
        }
    }
    # The engine writes this snapshot after the hidden frame completes. Require it on every run.
    $snapshot = Join-Path $run 'temp/restart.sav'
    $timer.Restart()
    do {
        Start-Sleep -Milliseconds 100
        $size = (Get-Item -LiteralPath $snapshot -ErrorAction SilentlyContinue).Length
    } while (!$size -and !$game.HasExited -and $timer.Elapsed.TotalSeconds -lt 12)
    if (!$size) { throw 'Mission snapshot missing' }
    Write-Output ("Mission snapshot {0} bytes" -f $size)
    # Query the mission's Lua state. Each label is unique within this fresh run.
    function Read-MissionState($label) {
        $prefix = "KR_${label}_"
        $query = 'local g=PlayerGetUnits(0); out("PARTY ",GroupGetSize(g)); local u=GroupGetUnit(g,0); if IsValid(u) then out("ACTOR ",UnitGetName(u)); out("POS ",GetPos(u)) end; out("TURN ",GetTurn())'
        $query = $query.Replace('out("', ('out("' + $prefix))
        [IO.File]::WriteAllText("$command.tmp", ('console @' + $query))
        [IO.File]::Move("$command.tmp", $command)
        $wait = [Diagnostics.Stopwatch]::StartNew()
        do {
            Start-Sleep -Milliseconds 100
            $log = Get-Content -Raw -LiteralPath (Join-Path $run '_console.log')
        } while ($log -notmatch "(?m)^${prefix}TURN \d+" -and !$game.HasExited -and $wait.Elapsed.TotalSeconds -lt 8)
        $numbers = '([-\d.]+), ([-\d.]+), ([-\d.]+)'
        $trace = "(?m)^${prefix}PARTY (\d+)\r?\n${prefix}ACTOR ([^\r\n]+)\r?\n${prefix}POS .*?Position \( $numbers \)\s+${prefix}TURN (\d+)"
        if ($log -notmatch $trace) { throw "Missing mission state for $label" }
        [pscustomobject]@{
            step = $label
            party = [int]$Matches[1]
            actor = $Matches[2]
            position = @([double]$Matches[3], [double]$Matches[4], [double]$Matches[5])
            turn = [int]$Matches[6]
        }
    }
    $states = @(Read-MissionState 'before')
    if ($CaptureInput) {
        Save-Frame 'before'
        # Right arrow strafes the camera. C selects the crouching pose in cfg/input.cfg.
        foreach ($step in @(@('camera',39,77,$true,600), @('crouch',67,46,$false,150))) {
            if (![SceneWindow]::Key($game.Id,$step[1],$step[2],$step[3],$step[4])) { throw 'Game lost focus' }
            Start-Sleep -Milliseconds 900
            Save-Frame $step[0]
            $states += Read-MissionState $step[0]
        }
    }
    ConvertTo-Json -InputObject $states -Depth 3 | Set-Content -LiteralPath (Join-Path $run 'mission-state.json') -Encoding utf8
    [IO.File]::WriteAllText($command, "quit`n")
    if (!$game.WaitForExit(5000) -or $game.ExitCode -ne 0) { throw 'Game did not exit cleanly' }
    $receipt = Get-Content -Raw (Join-Path $run '_saveload.log')
    if (!$receipt.Contains('[harness] cmd: console map -1') -or !$receipt.Contains('[harness] cmd: quit')) {
        throw 'Missing command receipt'
    }
    Write-Output $receipt
} finally {
    if (!$game.HasExited) { $game.Kill(); $game.WaitForExit() }
    $game.Dispose()
}
