$ErrorActionPreference = "Stop"
Add-Type -AssemblyName System.Drawing
Add-Type -AssemblyName System.Windows.Forms

Add-Type -TypeDefinition @"
using System;
using System.Runtime.InteropServices;
public static class PokerReferenceNative {
    [DllImport("user32.dll")] public static extern bool SetCursorPos(int x, int y);
    [DllImport("user32.dll")] public static extern void mouse_event(uint flags, uint dx, uint dy, uint data, UIntPtr extraInfo);
    [DllImport("user32.dll")] public static extern bool SetForegroundWindow(IntPtr hwnd);
    [DllImport("user32.dll")] public static extern IntPtr GetForegroundWindow();
    [DllImport("user32.dll")] public static extern uint GetWindowThreadProcessId(IntPtr hwnd, out uint processId);
}
"@

$root = (Resolve-Path (Join-Path $PSScriptRoot "..")).Path
$exe = Join-Path $root "Покер Офлайн-original.exe"
$out = Join-Path (Get-Location).Path "original-reference"
New-Item -ItemType Directory -Force -Path $out | Out-Null
if (!(Test-Path $exe)) { throw "Original executable not found: $exe" }

function Save-DesktopShot([string]$path, [int]$expectedProcessId) {
    $foreground = [PokerReferenceNative]::GetForegroundWindow()
    [uint32]$foregroundProcessId = 0
    [PokerReferenceNative]::GetWindowThreadProcessId($foreground, [ref]$foregroundProcessId) | Out-Null

    # The original EXE may hand its GUI window to a child process. Accept the
    # root process and every live descendant, but never an unrelated window.
    $processTable = @(Get-CimInstance Win32_Process)
    $allowedProcessIds = [System.Collections.Generic.HashSet[int]]::new()
    [void]$allowedProcessIds.Add($expectedProcessId)
    do {
        $added = $false
        foreach ($candidate in $processTable) {
            $candidateId = [int]$candidate.ProcessId
            $parentId = [int]$candidate.ParentProcessId
            if ($allowedProcessIds.Contains($parentId) -and $allowedProcessIds.Add($candidateId)) {
                $added = $true
            }
        }
    } while ($added)

    # Some Windows/Qt launches expose the GUI under a second process instance
    # whose parent chain is no longer available to CIM. Accept it only when the
    # foreground process is running the exact original executable on disk.
    $foregroundProcess = $processTable | Where-Object { [int]$_.ProcessId -eq [int]$foregroundProcessId } | Select-Object -First 1
    $expectedExecutable = [System.IO.Path]::GetFullPath($exe)
    $isOriginalExecutable = $false
    if ($foregroundProcess -and $foregroundProcess.ExecutablePath) {
        $isOriginalExecutable = [string]::Equals(
            [System.IO.Path]::GetFullPath([string]$foregroundProcess.ExecutablePath),
            $expectedExecutable,
            [System.StringComparison]::OrdinalIgnoreCase
        )
    }
    if (!$allowedProcessIds.Contains([int]$foregroundProcessId) -and !$isOriginalExecutable) {
        throw "Refusing invalid reference screenshot: foreground PID $foregroundProcessId is not the original app or one of its child processes (root PID $expectedProcessId)."
    }
    $bounds = [System.Windows.Forms.Screen]::PrimaryScreen.Bounds
    $bitmap = New-Object System.Drawing.Bitmap($bounds.Width, $bounds.Height)
    $graphics = [System.Drawing.Graphics]::FromImage($bitmap)
    try {
        $graphics.CopyFromScreen($bounds.Location, [System.Drawing.Point]::Empty, $bounds.Size)
        $bitmap.Save($path, [System.Drawing.Imaging.ImageFormat]::Png)
    } finally {
        $graphics.Dispose()
        $bitmap.Dispose()
    }
}

$process = Start-Process -FilePath $exe -WorkingDirectory $root -PassThru
try {
    try { $process.WaitForInputIdle(15000) | Out-Null } catch {}
    Start-Sleep -Seconds 5
    $process.Refresh()
    if (!$process.HasExited -and $process.MainWindowHandle -ne [IntPtr]::Zero) {
        [PokerReferenceNative]::SetForegroundWindow($process.MainWindowHandle) | Out-Null
    }
    Start-Sleep -Milliseconds 500
    Save-DesktopShot (Join-Path $out "original-splash.png") $process.Id

    # Capture the actual settings dialog from the splash-screen gear control.
    [PokerReferenceNative]::SetCursorPos(972, 716) | Out-Null
    [PokerReferenceNative]::mouse_event(0x0002, 0, 0, 0, [UIntPtr]::Zero)
    Start-Sleep -Milliseconds 80
    [PokerReferenceNative]::mouse_event(0x0004, 0, 0, 0, [UIntPtr]::Zero)
    Start-Sleep -Seconds 1
    Save-DesktopShot (Join-Path $out "original-settings.png") $process.Id
    [PokerReferenceNative]::SetCursorPos(780, 127) | Out-Null
    [PokerReferenceNative]::mouse_event(0x0002, 0, 0, 0, [UIntPtr]::Zero)
    Start-Sleep -Milliseconds 80
    [PokerReferenceNative]::mouse_event(0x0004, 0, 0, 0, [UIntPtr]::Zero)
    Start-Sleep -Milliseconds 500

    $bounds = [System.Windows.Forms.Screen]::PrimaryScreen.Bounds
    [PokerReferenceNative]::SetCursorPos([int]($bounds.Width / 2), [int]($bounds.Height / 2)) | Out-Null
    [PokerReferenceNative]::mouse_event(0x0002, 0, 0, 0, [UIntPtr]::Zero)
    Start-Sleep -Milliseconds 80
    [PokerReferenceNative]::mouse_event(0x0004, 0, 0, 0, [UIntPtr]::Zero)
    Start-Sleep -Seconds 3
    Save-DesktopShot (Join-Path $out "original-game.png") $process.Id

    # Capture the original exit/menu dialog opened by the power icon.
    [PokerReferenceNative]::SetCursorPos(145, 128) | Out-Null
    [PokerReferenceNative]::mouse_event(0x0002, 0, 0, 0, [UIntPtr]::Zero)
    Start-Sleep -Milliseconds 80
    [PokerReferenceNative]::mouse_event(0x0004, 0, 0, 0, [UIntPtr]::Zero)
    Start-Sleep -Seconds 1
    Save-DesktopShot (Join-Path $out "original-exit-menu.png") $process.Id

    foreach ($name in @("original-splash.png", "original-game.png", "original-settings.png", "original-exit-menu.png")) {
        $shot = Get-Item (Join-Path $out $name)
        if ($shot.Length -lt 20000) { throw "Reference screenshot is unexpectedly small: $name" }
        Write-Host "$name captured: $($shot.Length) bytes"
    }
} finally {
    if (!$process.HasExited) { Stop-Process -Id $process.Id -Force }
}


# Capture the original portrait layout by setting its own per-user orientation preference.
$settingsDir = Join-Path $env:APPDATA "PokerDesktop"
New-Item -ItemType Directory -Force -Path $settingsDir | Out-Null
$settingsPath = Join-Path $settingsDir "poker_settings.json"
[System.IO.File]::WriteAllText($settingsPath, '{"orientation":"portrait","theme":"light","muted":true}', [System.Text.UTF8Encoding]::new($false))

$process = Start-Process -FilePath $exe -WorkingDirectory $root -PassThru
try {
    try { $process.WaitForInputIdle(15000) | Out-Null } catch {}
    Start-Sleep -Seconds 5
    $process.Refresh()
    if (!$process.HasExited -and $process.MainWindowHandle -ne [IntPtr]::Zero) {
        [PokerReferenceNative]::SetForegroundWindow($process.MainWindowHandle) | Out-Null
    }
    Start-Sleep -Milliseconds 500
    Save-DesktopShot (Join-Path $out "original-portrait-splash.png") $process.Id

    $bounds = [System.Windows.Forms.Screen]::PrimaryScreen.Bounds
    [PokerReferenceNative]::SetCursorPos([int]($bounds.Width / 2), [int]($bounds.Height / 2)) | Out-Null
    [PokerReferenceNative]::mouse_event(0x0002, 0, 0, 0, [UIntPtr]::Zero)
    Start-Sleep -Milliseconds 80
    [PokerReferenceNative]::mouse_event(0x0004, 0, 0, 0, [UIntPtr]::Zero)
    Start-Sleep -Seconds 3
    Save-DesktopShot (Join-Path $out "original-portrait.png") $process.Id

    # The portrait keyboard toggle is the first round control at the upper-left.
    [PokerReferenceNative]::SetCursorPos(292, 40) | Out-Null
    [PokerReferenceNative]::mouse_event(0x0002, 0, 0, 0, [UIntPtr]::Zero)
    Start-Sleep -Milliseconds 80
    [PokerReferenceNative]::mouse_event(0x0004, 0, 0, 0, [UIntPtr]::Zero)
    Start-Sleep -Seconds 1
    Save-DesktopShot (Join-Path $out "original-portrait-keypad.png") $process.Id

    $shot = Get-Item (Join-Path $out "original-portrait.png")
    if ($shot.Length -lt 20000) { throw "Original portrait screenshot is unexpectedly small" }
    $keypadShot = Get-Item (Join-Path $out "original-portrait-keypad.png")
    if ($keypadShot.Length -lt 20000) { throw "Original portrait keypad screenshot is unexpectedly small" }
    Write-Host "original-portrait.png captured: $($shot.Length) bytes"
    Write-Host "original-portrait-keypad.png captured: $($keypadShot.Length) bytes"
} finally {
    if (!$process.HasExited) { Stop-Process -Id $process.Id -Force }
}
