[CmdletBinding(DefaultParameterSetName='Launch')]
param(
    [ValidateSet('Default','Entrance')][string]$Scene = 'Default',
    [Parameter(ParameterSetName='Keyboard')][switch]$CaptureInput,
    [Parameter(ParameterSetName='SavedState')][switch]$SaveTrace,
    [switch]$TurnBased,
    [switch]$StaticProps,
    [switch]$RequireActorPose,
    # Play: open the mission and leave the game running for a person (desktop shortcut).
    [switch]$Play,
    # GameDb: a game.db of the same v1.2 format to use instead of upstream/Complete's English one,
    # e.g. the owner's GOG Gold Russian database. Fonts are byte-identical between the two sets.
    [string]$GameDb
)
if ($TurnBased -and $Scene -ne 'Entrance') { throw 'TurnBased requires the authored Entrance scene' }
if ($StaticProps -and $Scene -ne 'Entrance') { throw 'StaticProps requires the authored Entrance scene' }
if ($RequireActorPose -and ($Scene -ne 'Entrance' -or $Play)) { throw 'RequireActorPose requires an Entrance capture' }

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

    // The slot header stores the game's own 320x200 BGRA thumbnail after two integers.
    public static void ExportSlotFrame(string slot, string output) {
        const int width = 320, height = 200;
        using (var file = new System.IO.BinaryReader(System.IO.File.OpenRead(slot))) {
            if (file.ReadUInt32() != 0x828CA022) throw new System.IO.InvalidDataException("Unknown slot header");
            file.ReadInt32();
            var pixels = file.ReadBytes(width * height * 4);
            if (pixels.Length != width * height * 4) throw new System.IO.EndOfStreamException();
            using (var bitmap = new Bitmap(width, height, PixelFormat.Format32bppRgb)) {
                var area = new Rectangle(0, 0, width, height);
                var buffer = bitmap.LockBits(area, ImageLockMode.WriteOnly, PixelFormat.Format32bppRgb);
                try { Marshal.Copy(pixels, 0, buffer.Scan0, pixels.Length); }
                finally { bitmap.UnlockBits(buffer); }
                bitmap.Save(output, ImageFormat.Png);
            }
        }
    }
}
'@
$root = Split-Path -Parent $PSScriptRoot
$complete = Join-Path $root 'upstream/Complete'
$run = Join-Path $root ('build/native-reference-' + [Guid]::NewGuid().ToString('N'))
$res = New-Item -ItemType Directory -Path (Join-Path $run 'res') -Force
Write-Output "Run directory $run"
if ($StaticProps) {
    & python -B (Join-Path $PSScriptRoot 'package-static-geometry.py') (Join-Path $res.FullName 'Geometries.res')
    if ($LASTEXITCODE -ne 0) { throw 'Failed to package native scenery geometry' }
}
Copy-Item -LiteralPath (Join-Path $complete 'cfg') -Destination $run -Recurse
Add-Content -LiteralPath (Join-Path $run 'cfg/config.cfg') -Value 'setvar gfx_fullscreen = 0'
foreach ($file in 'game.db', 'tree.mma') {
    Copy-Item -LiteralPath (Join-Path $complete $file) -Destination $run
}
if ($GameDb) {
    if (!(Test-Path -LiteralPath $GameDb -PathType Leaf)) { throw "GameDb not found: $GameDb" }
    Copy-Item -LiteralPath $GameDb -Destination (Join-Path $run 'game.db') -Force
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
$keepRunning = $false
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
    $variant = if ($Scene -eq 'Entrance') { 3845 } else { -1 }
    function Send-HarnessCommand([string]$text) {
        [IO.File]::WriteAllText("$command.tmp", $text)
        [IO.File]::Move("$command.tmp", $command)
    }
    Send-HarnessCommand "console map $variant"
    if ($game.WaitForExit(6000)) { throw "Early exit $($game.ExitCode)" }
    if ($Play) {
        # No captures and no quit: the mission stays open until the player closes the window.
        $keepRunning = $true
        Write-Output "Game is running: $run"
        return
    }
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
        Send-HarnessCommand ('console @' + $query)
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
    if ($SaveTrace -or $Scene -eq 'Entrance') {
        $consoleLog = Join-Path $run '_console.log'
        function Wait-ForLine([string]$pattern) {
            $wait = [Diagnostics.Stopwatch]::StartNew()
            do {
                if ((Get-Content -Raw -LiteralPath $consoleLog) -match $pattern) { return }
                if ($game.HasExited) { throw "Game exited while waiting for $pattern" }
                Start-Sleep -Milliseconds 100
            } while ($wait.Elapsed.TotalSeconds -lt 15)
            throw "Timed out waiting for $pattern"
        }
        function Save-TraceSlot([string]$label) {
            $slot = "kr_$label"
            $file = "save/default/$slot/game.sav"
            $path = Join-Path $run $file
            if (Test-Path -LiteralPath $path) { throw "Slot already exists: $file" }
            Send-HarnessCommand "console save $slot"
            # CICSave emits 'Game saved...' only after serialization and file close.
            # Match after this unique slot's announcement, never a previous save.
            Wait-ForLine ("(?ms)^saving slot " + $slot + "\.\.\.\r?$.*?Game saved\.\.\.")
            $result = & python (Join-Path $PSScriptRoot 'read-native-camera.py') $path
            if ($LASTEXITCODE -ne 0) { throw "Invalid saved camera in $file" }
            [pscustomobject]@{
                step = $label
                file = $file
                sha256 = (Get-FileHash -LiteralPath $path -Algorithm SHA256).Hash
                camera = ($result | ConvertFrom-Json).activePlayerCamera
            }
        }
        function Save-EntranceSlot {
            # Mission and turn receipts can precede the renderer's first cached actor pose.
            foreach ($attempt in 1..3) {
                $label = if ($attempt -eq 1) { 'entrance' } else { "entrance_$attempt" }
                $candidate = Save-TraceSlot $label
                if (!$RequireActorPose) { return $candidate }
                $candidatePath = Join-Path $run $candidate.file
                $pose = & {
                    $ErrorActionPreference = 'Continue'
                    $result = & python -B (Join-Path $PSScriptRoot 'export-native-actor.py') $candidatePath --complete $complete 2>&1
                    [pscustomobject]@{ code = $LASTEXITCODE; detail = ($result | Out-String).Trim() }
                }
                if ($pose.code -eq 0) { return $candidate }
                if ($pose.code -ne 3) { throw "Cannot validate the Entrance actor in ${candidatePath}: $($pose.detail)" }
                Write-Warning "Actor pose not ready in $($candidate.file)"
            }
            throw 'Entrance actor pose was empty in three captures'
        }
    }
    if ($Scene -eq 'Entrance') {
        if ($TurnBased) {
            Send-HarnessCommand 'console @WantTurnBased(1); while IsRealTime() do Sleep(100) end; out("KR_TURN_BASED_READY")'
            Wait-ForLine '(?m)^KR_TURN_BASED_READY\r?$'
            $states = @(Read-MissionState 'playerturn')
        }
        # Script 60 defines these globals, resolves the two objects and initializes
        # both values to "0". The sentinels detect a missing global-game variable.
        $query = 'out("KR_ENTRANCE ",plpl," ",GetGlobalGameVar("PlatformPlace","ABSENT")," ",stname," ",GetGlobalGameVar("ETStoreState","ABSENT")); if IsValid(platform) then out("KR_PLATFORM ",ObjectGetName(platform)," ",ObjectGetDestroyStage(platform)) end; if IsValid(button) then out("KR_SWITCH ",ObjectGetName(button)," ",ObjectGetDestroyStage(button)) end'
        Send-HarnessCommand ('console @' + $query)
        Wait-ForLine '(?m)^KR_ENTRANCE PlatformPlace 0 ETStoreState 0\r?$'
        Wait-ForLine '(?m)^KR_PLATFORM PLATFORM 0\r?$'
        Wait-ForLine '(?m)^KR_SWITCH SW 0\r?$'
        $actor = $states[0]
        if ($actor.party -ne 3 -or $actor.actor -cne 'FRITZ' -or
            $actor.position[0] -ne 32.5 -or $actor.position[1] -ne 2.5 -or
            [Math]::Abs($actor.position[2] - 4.656) -gt 0.001) {
            throw 'Unexpected Entrance party or spawn position'
        }
        $slot = Save-EntranceSlot
        $anchor = $slot.camera.anchor
        # Terrain following adjusts Z between frames; retain the measured float in the slot.
        if ($anchor[0] -ne 32.5 -or $anchor[1] -ne 3.125) {
            throw 'Unexpected Entrance player-camera anchor XY'
        }
        $slotPath = Join-Path $run $slot.file
        if ($StaticProps) {
            $props = Join-Path $run 'props.json'
            & python -B (Join-Path $PSScriptRoot 'export-native-props.py') $slotPath $props --instances (Join-Path $run 'props.bin')
            if ($LASTEXITCODE -ne 0) { throw 'Could not extract native scenery registrations' }
            $drawList = Get-Content -Raw -LiteralPath $props | ConvertFrom-Json
            if (!$drawList.materials.'457'.alphaTest -or $drawList.materials.'457'.texture -ne 698 -or
                $drawList.materials.'110'.texture -ne 2464) { throw 'Expected native tree and stone materials' }
        }
        $terrainDir = Join-Path $run 'terrain'
        & python -B (Join-Path $PSScriptRoot 'export-native-terrain.py') $slotPath $terrainDir
        if ($LASTEXITCODE -ne 0) { throw 'Could not extract Entrance terrain' }
        $terrain = Get-Content -Raw -LiteralPath (Join-Path $terrainDir 'terrain.json') | ConvertFrom-Json
        if ($terrain.cells[0] -ne 56 -or $terrain.cells[1] -ne 120 -or
            $terrain.tiles.sha256 -ne '3422212c8d77c6cfb9a01f5930464997ee6e15eaad6fb8ad3715909a0f8439a1') {
            throw 'Unexpected Entrance terrain size or tile grid'
        }
        [SceneWindow]::ExportSlotFrame($slotPath, (Join-Path $run 'entrance.png'))
        $slot | ConvertTo-Json -Depth 6 | Set-Content -LiteralPath (Join-Path $run 'entrance-slot.json') -Encoding utf8
    }
    if ($SaveTrace) {
        $samples = @(Save-TraceSlot 'before')
        $samples += Save-TraceSlot 'idle'
        # CameraSet waits for the UI action. WaitForUnit yields until the pose action ends.
        $script = 'CameraSet(GetCamera(26)); out("KR_CAMERA_DONE"); local u=GroupGetUnit(PlayerGetUnits(0),0); UnitSetPose(u,POSE_CROUCH); WaitForUnit(u); out("KR_POSE_DONE")'
        Send-HarnessCommand ('console @' + $script)
        Wait-ForLine '(?m)^KR_CAMERA_DONE\r?$'
        Wait-ForLine '(?m)^KR_POSE_DONE\r?$'
        $samples += Save-TraceSlot 'script'
        $states += Read-MissionState 'script'
        $tracePath = Join-Path $run 'saved-state.json'
        ConvertTo-Json -InputObject $samples -Depth 6 | Set-Content -LiteralPath $tracePath -Encoding utf8
        $before = $samples[0].camera
        $idle = $samples[1].camera
        $after = $samples[2].camera
        foreach ($component in 'rod','pitch','yaw','roll','fov') {
            if ($before.$component -ne $idle.$component) { throw "Idle camera changed $component" }
        }
        $fixedAxes = if ($Scene -eq 'Entrance') { 2 } else { 3 }
        for ($i = 0; $i -lt $fixedAxes; $i++) {
            if ($before.anchor[$i] -ne $idle.anchor[$i]) { throw "Idle anchor changed on axis $i" }
        }
        # Entrance has a real map rectangle: record 26 moves the anchor across the map.
        # The default world's XY clamp varies; its same-run witness is the vertical shift.
        $anchorMoved = if ($Scene -eq 'Entrance') {
            [Math]::Abs($after.anchor[0] - $idle.anchor[0]) -gt 1
        } else {
            [Math]::Abs($after.anchor[2] - $idle.anchor[2]) -ge 0.1
        }
        if ([Math]::Abs($after.rod - $idle.rod) -lt 1 -or
            [Math]::Abs($after.pitch - $idle.pitch) -lt 0.1 -or !$anchorMoved) {
            throw "Scripted camera transition missing; see $tracePath"
        }
        Write-Output "Saved camera trace $tracePath"
    }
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
    Send-HarnessCommand "quit"
    if (!$game.WaitForExit(5000) -or $game.ExitCode -ne 0) { throw 'Game did not exit cleanly' }
    $receipt = Get-Content -Raw (Join-Path $run '_saveload.log')
    if (!$receipt.Contains("[harness] cmd: console map $variant") -or !$receipt.Contains('[harness] cmd: quit')) {
        throw 'Missing command receipt'
    }
    Write-Output $receipt
} finally {
    if (!$keepRunning -and !$game.HasExited) { $game.Kill(); $game.WaitForExit() }
    $game.Dispose()
}
