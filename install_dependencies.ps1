[CmdletBinding()]
param()

$ErrorActionPreference = "Stop"
$scriptDirectory = $PSScriptRoot
$dllName = "RaidVisualsLive.dll"
$repository = "shiboleet/RaidVisualsLive"

function Write-Status([string]$Message, [string]$Kind = "Info") {
    $color = switch ($Kind) {
        "Ok" { "Green" }
        "Warn" { "Yellow" }
        "Error" { "Red" }
        default { "Cyan" }
    }
    Write-Host ("[{0}] {1}" -f $Kind.ToUpperInvariant(), $Message) -ForegroundColor $color
}

function Resolve-GameRoot {
    $detected = [IO.Path]::GetFullPath((Join-Path $scriptDirectory "..\..\.."))
    if (Test-Path -LiteralPath (Join-Path $detected "WoW.exe") -PathType Leaf) {
        Write-Status "Detected WoW root: $detected" "Ok"
        return $detected
    }

    Write-Status "Expected WoW.exe at '$detected'. RaidVisuals Live may have been moved." "Warn"
    while ($true) {
        $entered = Read-Host "Enter the full folder path containing WoW.exe (or leave blank to cancel)"
        if ([string]::IsNullOrWhiteSpace($entered)) {
            throw "Installation cancelled because no WoW folder was supplied."
        }
        try {
            $candidate = (Resolve-Path -LiteralPath $entered.Trim()).Path
        } catch {
            Write-Status "That folder does not exist: $entered" "Error"
            continue
        }
        if (Test-Path -LiteralPath (Join-Path $candidate "WoW.exe") -PathType Leaf) {
            Write-Status "Using WoW root: $candidate" "Ok"
            return $candidate
        }
        Write-Status "WoW.exe was not found in '$candidate'." "Error"
    }
}

function Assert-GameClosed {
    if (Get-Process -Name "WoW" -ErrorAction SilentlyContinue) {
        throw "WoW.exe is running. Close the game completely, then rerun this installer."
    }
}

function Test-X86WindowsDll([string]$Path) {
    if (-not (Test-Path -LiteralPath $Path -PathType Leaf)) {
        return $false
    }
    if ((Get-Item -LiteralPath $Path).Length -lt 1024) {
        return $false
    }
    $stream = [IO.File]::OpenRead($Path)
    $reader = New-Object IO.BinaryReader($stream)
    try {
        if ($reader.ReadUInt16() -ne 0x5A4D) {
            return $false
        }
        $stream.Position = 0x3C
        $peOffset = $reader.ReadInt32()
        if ($peOffset -le 0 -or $peOffset -gt $stream.Length - 6) {
            return $false
        }
        $stream.Position = $peOffset
        if ($reader.ReadUInt32() -ne 0x00004550) {
            return $false
        }
        return ($reader.ReadUInt16() -eq 0x014C)
    } catch {
        return $false
    } finally {
        $reader.Dispose()
        $stream.Dispose()
    }
}

function Find-BundledDll {
    $candidates = @(
        (Join-Path $scriptDirectory $dllName),
        (Join-Path (Join-Path $scriptDirectory "dependencies") $dllName)
    )
    foreach ($candidate in $candidates) {
        if (Test-Path -LiteralPath $candidate -PathType Leaf) {
            return $candidate
        }
    }
    return $null
}

function Download-LatestDll([string]$Destination) {
    Write-Status "Checking the latest RaidVisuals Live release..."
    $headers = @{ "User-Agent" = "RaidVisualsLive installer" }
    $release = Invoke-RestMethod -Uri "https://api.github.com/repos/$repository/releases/latest" `
        -Headers $headers -TimeoutSec 30
    $asset = $release.assets |
        Where-Object { $_.name -ieq $dllName } |
        Select-Object -First 1
    if (-not $asset) {
        throw "The latest release does not contain $dllName."
    }
    Write-Status "Downloading $dllName from $($release.tag_name)..."
    Invoke-WebRequest -Uri $asset.browser_download_url -Headers $headers -OutFile $Destination `
        -UseBasicParsing -TimeoutSec 120
}

function Prepare-Dll([string]$TempRoot) {
    $output = Join-Path $TempRoot $dllName
    $bundled = Find-BundledDll
    if ($bundled) {
        Write-Status "Using bundled $dllName." "Ok"
        Copy-Item -LiteralPath $bundled -Destination $output -Force
    } else {
        Download-LatestDll $output
    }
    if (-not (Test-X86WindowsDll $output)) {
        throw "$dllName is not a valid 32-bit Windows DLL. It was not installed."
    }
    return $output
}

function Install-Dll([string]$Source, [string]$GameRoot) {
    $destination = Join-Path $GameRoot $dllName
    Write-Status "Installing $dllName..."
    Copy-Item -LiteralPath $Source -Destination $destination -Force
    Start-Sleep -Milliseconds 750
    if (-not (Test-X86WindowsDll $destination)) {
        throw "$dllName disappeared or was changed after copying. Windows Defender or another antivirus may have quarantined it."
    }
    Write-Status "$dllName is present in the WoW root." "Ok"
}

function Update-DllList([string]$GameRoot) {
    $listPath = Join-Path $GameRoot "dlls.txt"
    $lines = if (Test-Path -LiteralPath $listPath -PathType Leaf) {
        [IO.File]::ReadAllLines($listPath)
    } else {
        @()
    }

    foreach ($line in $lines) {
        if ($line.Trim() -ieq $dllName) {
            Write-Status "dlls.txt already contains $dllName." "Ok"
            return
        }
    }

    if (Test-Path -LiteralPath $listPath -PathType Leaf) {
        $backup = Join-Path $GameRoot (
            "dlls.txt.RaidVisualsLive-backup-" + (Get-Date -Format "yyyyMMdd-HHmmss")
        )
        Copy-Item -LiteralPath $listPath -Destination $backup -Force
        Write-Status "Backed up dlls.txt to $(Split-Path $backup -Leaf)." "Ok"
    }

    $updated = New-Object Collections.Generic.List[string]
    $inserted = $false
    foreach ($line in $lines) {
        [void]$updated.Add($line)
        if (-not $inserted -and $line.Trim() -ieq "ClassicAPI.dll") {
            [void]$updated.Add($dllName)
            $inserted = $true
        }
    }
    if (-not $inserted) {
        [void]$updated.Add($dllName)
    }
    [IO.File]::WriteAllLines($listPath, [string[]]$updated)
    Write-Status "Added $dllName to dlls.txt without changing existing entries." "Ok"
}

try {
    [Net.ServicePointManager]::SecurityProtocol = [Net.SecurityProtocolType]::Tls12
    $gameRoot = Resolve-GameRoot
    Assert-GameClosed

    $tempRoot = Join-Path ([IO.Path]::GetTempPath()) (
        "RaidVisualsLive-DLL-" + [Guid]::NewGuid().ToString("N")
    )
    New-Item -ItemType Directory -Path $tempRoot | Out-Null
    try {
        $dll = Prepare-Dll $tempRoot
        Install-Dll $dll $gameRoot
        Update-DllList $gameRoot
    } finally {
        Remove-Item -LiteralPath $tempRoot -Recurse -Force -ErrorAction SilentlyContinue
    }

    Write-Status "Done. Launch through OctoLauncher with vanillaFixes enabled, then use /rv in game." "Ok"
} catch {
    Write-Status $_.Exception.Message "Error"
    Write-Status "The script did not launch the game or change antivirus settings." "Warn"
    exit 1
}
