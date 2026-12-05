param(
	[string]$EngineRoot = 'C:\Program Files\Epic Games\UE_5.8',
	[string]$EvidenceName = '',
	# Guests besides the host: 1 or 2. The game has three Golems.
	[ValidateSet(1, 2)]
	[int]$Guests = 2,
	[int]$TimeoutSeconds = 300
)

# A network check with real processes: one host and one or two guests on this machine, each a
# player of its own (profile, save files, identity), on the session service of the local network
# and a real connection. The scripted player is UGolemNetSmokeSubsystem; see its header for what
# each side does. The first guest leaves the room once and comes back.
#
# It checks: opening a room, finding it from another process, entering with a chosen Golem, what
# the host published, the guest's own save file written at the host's save moment, leaving and
# entering again, and that a guest notices the host going away.
# It does not check: several machines, a router or firewall between them, and play itself.

$ErrorActionPreference = 'Stop'
$ProjectRoot = Split-Path -Parent $PSScriptRoot
$Project = Join-Path $ProjectRoot 'ThreeDreamGolems.uproject'
$Evidence = Join-Path $ProjectRoot 'Saved\Evidence\NetSmoke'
if ([string]::IsNullOrWhiteSpace($EvidenceName))
{
	$EvidenceName = 'NetSmoke-{0}' -f (Get-Date -Format 'yyyyMMdd-HHmmss')
}
if ($EvidenceName -notmatch '^[A-Za-z0-9_-]+$')
{
	throw 'EvidenceName must be a simple file name.'
}
$RunDirectory = Join-Path $Evidence $EvidenceName
New-Item -ItemType Directory -Path $RunDirectory -Force | Out-Null
$Editor = Join-Path $EngineRoot 'Engine\Binaries\Win64\UnrealEditor.exe'
if (!(Test-Path -LiteralPath $Editor))
{
	throw "Missing engine: $Editor"
}

# Every run starts from players without a file: the check reads exact DreamCoin amounts.
$SaveGames = Join-Path $ProjectRoot 'Saved\SaveGames'
$Profiles = @('NetSmokeHost') + (1..$Guests | ForEach-Object { 'NetSmokeGuest{0}' -f $_ })
foreach ($Profile in $Profiles)
{
	Get-ChildItem -LiteralPath $SaveGames -Filter ($Profile + '_*') -ErrorAction SilentlyContinue | Remove-Item -Force
}

function Start-Player
{
	param([string]$Profile, [string[]]$SmokeArguments)
	$Report = Join-Path $RunDirectory ($Profile + '.json')
	$Log = Join-Path $RunDirectory ($Profile + '.log')
	$Arguments = @(('"{0}"' -f $Project), '/Game/Golem/Maps/Playables/L_Frontend', '-game', '-NullRHI', '-nosound', '-unattended',
		'-nosplash', '-nop4', '-DisablePlugins=RiderLink', ('-GolemProfile=' + $Profile), ('-GolemName=' + $Profile),
		('-GolemNetSmokeOut="{0}"' -f $Report), ('-GolemNetSmokeSeconds=' + ($TimeoutSeconds - 20)), ('-abslog="{0}"' -f $Log)) + $SmokeArguments
	$Process = Start-Process -FilePath $Editor -ArgumentList $Arguments -PassThru -WindowStyle Hidden
	return [pscustomobject]@{ Profile = $Profile; Process = $Process; Report = $Report; Log = $Log }
}

$Players = @()
$Players += Start-Player -Profile 'NetSmokeHost' -SmokeArguments @('-GolemNetSmoke=Host', ('-GolemNetSmokeGuests=' + $Guests),
	'-GolemNetSmokeExpectReturn')
# The host needs a moment to open its room; a guest that is early simply keeps looking.
Start-Sleep -Seconds 12
for ($Index = 1; $Index -le $Guests; ++$Index)
{
	# Guest 1 takes Jupiter (slot 1) and leaves once; guest 2 takes Neptune (slot 2).
	$SmokeArguments = @('-GolemNetSmoke=Guest', ('-GolemNetSmokeSlot=' + $Index))
	if ($Index -eq 1)
	{
		$SmokeArguments += '-GolemNetSmokeRejoin'
	}
	$Players += Start-Player -Profile ('NetSmokeGuest{0}' -f $Index) -SmokeArguments $SmokeArguments
	Start-Sleep -Seconds 4
}

$Deadline = (Get-Date).AddSeconds($TimeoutSeconds)
while ((Get-Date) -lt $Deadline -and @($Players | Where-Object { !$_.Process.HasExited }).Count -gt 0)
{
	Start-Sleep -Seconds 2
}
$TimedOut = @($Players | Where-Object { !$_.Process.HasExited })
foreach ($Player in $TimedOut)
{
	# Only the processes this script started, by their ids.
	Stop-Process -Id $Player.Process.Id -Force -ErrorAction SilentlyContinue
}

$Failed = $false
$Summary = [ordered]@{ evidence = $RunDirectory; guests = $Guests; players = @() }
foreach ($Player in $Players)
{
	$Entry = [ordered]@{ profile = $Player.Profile; finished = $false; ok = $false; step = 'no report'; facts = @{}; errors = @() }
	if (Test-Path -LiteralPath $Player.Report)
	{
		$Report = Get-Content -LiteralPath $Player.Report -Raw -Encoding UTF8 | ConvertFrom-Json
		$Entry.finished = [bool]$Report.finished
		$Entry.ok = [bool]$Report.ok
		$Entry.step = [string]$Report.step
		$Entry.facts = $Report.facts
		$Entry.errors = @($Report.errors)
	}
	if ($TimedOut -contains $Player)
	{
		$Entry.errors += 'The process had to be stopped after the time limit.'
		$Entry.ok = $false
	}
	if (!$Entry.ok)
	{
		$Failed = $true
	}
	$Summary.players += $Entry
	Write-Output ('{0}: {1} (last step: {2})' -f $Player.Profile, $(if ($Entry.ok) { 'ok' } else { 'FAILED' }), $Entry.step)
	foreach ($Error in $Entry.errors)
	{
		Write-Output ('    ' + $Error)
	}
}
$Summary | ConvertTo-Json -Depth 6 | Set-Content -LiteralPath (Join-Path $RunDirectory 'summary.json') -Encoding UTF8
Write-Output ('Reports and logs: ' + $RunDirectory)
if ($Failed)
{
	exit 1
}
