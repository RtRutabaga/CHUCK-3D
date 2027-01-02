param([switch]$NoCapture,[switch]$MotionCapture,[switch]$NoGroom,[string]$PackageRoot,[switch]$WorldAuditOnly,[string[]]$Only,[switch]$RetryFailed,[string[]]$FixedStep=@(),[string]$CompleteFrom)
$ErrorActionPreference='Stop'
if($NoCapture -and $MotionCapture) { throw 'MotionCapture requires captures; omit NoCapture.' }
$projectRoot=Split-Path $PSScriptRoot -Parent
if(!$PackageRoot) { $PackageRoot=Join-Path $projectRoot 'Builds\Windows' }
$PackageRoot=(Resolve-Path -LiteralPath $PackageRoot).Path
$game=Join-Path $PackageRoot 'Chuck3D\Binaries\Win64\Chuck3D.exe'
if (!(Test-Path -LiteralPath $game)) { throw 'No packaged game. Build Windows first; see docs/PLAYING.md.' }
$evidence=Join-Path $projectRoot 'Local'
New-Item -ItemType Directory -Force -Path $evidence | Out-Null
$log=Join-Path $evidence ('verify-package-'+(Get-Date -Format 'yyyyMMdd-HHmmss')+'.log')
$arguments=@('-ChuckSmokeTest','-windowed','-ResX=1280','-ResY=720',('-abslog="'+$log+'"'))
# ---- Steps (Claude, 2026-11-19, from the plan "Game verification efficiency"). Every check below is a named step. A
# failing step no longer stops the run: all of them run, and the failures are listed together at the end.
#   -Only a,b      runs only the named steps (the names are on the CHUCK_VERIFY_STEP lines). A partial run never prints
#                  CHUCK_PACKAGE_VERIFIED and cannot be promoted.
#   -RetryFailed   reruns each failed step once at the end, on the same candidate. A step that passes on its retry counts as
#                  passed; the retry is written to the output and to the flake ledger, Local/verify-flakes.csv.
#   -FixedStep a,b these steps run at a fixed frame step (-BENCHMARK -FPS=60), so their game time does not depend on how
#                  loaded the machine is. None by default: the temple heroes' trials failed under it (their voices'
#                  timing needs real time; 2026-11-19). Add a step only after it has passed this way.
#   -CompleteFrom <log>  (2026-12-10, the user approved) finishes a full run that failed only because a check's own
#                  expectation was out of date (a count that grew with new content, say). It reruns exactly the steps that
#                  full run failed, on the identical build (its fingerprint: the exe's hash and every pak's size and time);
#                  if they pass, this run's log gets CHUCK_PACKAGE_VERIFIED_ALL with completed_from= and the diff of this
#                  script against the copy the full run used (Local/verify-script-diff-*.txt), which the receipt records.
#                  Once only (a completion cannot be completed), and never after a rebuild: change game code, run it all.
#                  It is for stale expectations, not for flakes (-RetryFailed) and not for loosening a check.
# A step that has passed only on its retry three times is reported (CHUCK_VERIFY_FLAKY): fix it at its source rather than
# keep rerunning it. Never skip or loosen a check to get a pass. Promotion needs the full run's marker in the smoke test's
# log (CHUCK_PACKAGE_VERIFIED_ALL), which only a complete run with every step passing writes.
# The build's fingerprint and a copy of this script, kept so a later -CompleteFrom run can prove it tests the same build
# and show what changed in the checks. (Written into the smoke test's log at the end: the game rewrites that log.)
function Get-BuildFingerprint {
    $sha=[Security.Cryptography.SHA256]::Create()
    try {
        $s=[IO.File]::OpenRead($game); try { $exe=[BitConverter]::ToString($sha.ComputeHash($s)).Replace('-','') } finally { $s.Dispose() }
        $paks=Get-ChildItem -LiteralPath (Join-Path $PackageRoot 'Chuck3D\Content\Paks') -File -ErrorAction SilentlyContinue | Sort-Object Name |
            ForEach-Object { '{0}:{1}:{2}' -f $_.Name,$_.Length,$_.LastWriteTimeUtc.Ticks }
        $text=$exe+'|'+($paks -join '|')
        return [BitConverter]::ToString($sha.ComputeHash([Text.Encoding]::UTF8.GetBytes($text))).Replace('-','')
    } finally { $sha.Dispose() }
}
$script:Fingerprint=Get-BuildFingerprint
$script:ScriptCopy=Join-Path $evidence ('verify-script-'+(Get-Date -Format 'yyyyMMdd-HHmmss')+'.ps1')
Copy-Item -LiteralPath $PSCommandPath -Destination $script:ScriptCopy
$script:Supplement=$null
if($CompleteFrom) {
    if($Only -or $WorldAuditOnly) { throw '-CompleteFrom chooses its own steps; do not pass -Only or -WorldAuditOnly.' }
    $prior=(Resolve-Path -LiteralPath $CompleteFrom).Path
    $marker=Select-String -LiteralPath $prior -Pattern '^CHUCK_VERIFY_INCOMPLETE ' | Select-Object -Last 1
    if(!$marker) { throw "$prior is not the log of a full run that failed (no CHUCK_VERIFY_INCOMPLETE line)." }
    if($marker.Line -match ' completed_from=') { throw 'A completion run cannot itself be completed: run the full verification.' }
    if($marker.Line -notmatch ' fingerprint=(\w+) ' -or $Matches[1] -ne $script:Fingerprint) { throw 'The build is not the one that full run tested (fingerprint differs): run the full verification.' }
    $marker.Line -match ' failed=([\w,-]+) ' | Out-Null; $Only=@($Matches[1] -split ',')
    $marker.Line -match ' steps=(\d+) ' | Out-Null; $priorSteps=[int]$Matches[1]
    $marker.Line -match ' script=(\S+)' | Out-Null; $priorScript=$Matches[1]
    $diff=Join-Path $evidence ('verify-script-diff-'+(Get-Date -Format 'yyyyMMdd-HHmmss')+'.txt')
    & git diff --no-index -- $priorScript $PSCommandPath | Set-Content -LiteralPath $diff -Encoding UTF8
    $script:Supplement=[pscustomobject]@{Prior=$prior;Steps=$priorSteps;Diff=$diff}
    Write-Output "CHUCK_VERIFY_COMPLETING from=$prior steps=$($Only -join ',') script_diff=$diff"
}
$script:StepResults=[System.Collections.Generic.List[object]]::new()
# (2026-12-10, the user approved) Counts of things a region still being built gains (ladders, lots, awnings, vehicles)
# are minimums, not exact numbers: new content must not fail a check, and anything going missing still does. Pattern
# names its counts as groups, (?<ladders>\d+); AtLeast gives each its floor (raise a floor when content is added).
function Test-AtLeast([string]$Log,[string]$Pattern,[hashtable]$AtLeast) {
    $m=Select-String -LiteralPath $Log -Pattern $Pattern | Select-Object -Last 1
    if(!$m) { return $false }
    foreach($k in $AtLeast.Keys) { if([int]$m.Matches[0].Groups[$k].Value -lt $AtLeast[$k]) { return $false } }
    return $true
}
$script:Retried=@(); $script:StepArgs=@(); $script:SmokePasses=0; $script:LastError=$null
$flakeLedger=Join-Path $evidence 'verify-flakes.csv'
# Each launch has a time limit (2026-11-19: a GPU hang, DXGI_ERROR_DEVICE_HUNG, left one frozen in its crash handler for ten
# hours): past it the game and its crash reporter are stopped and the step fails, with the other steps still to run.
$launchLimitMinutes=30
function Start-Game($ArgumentList) {
    $p=Start-Process -FilePath $game -ArgumentList (@($ArgumentList)+$script:StepArgs) -WindowStyle Hidden -PassThru
    $null=$p.Handle   # (keeps the exit code readable after it exits)
    if(!$p.WaitForExit($launchLimitMinutes*60000)) {
        Get-Process CrashReportClient* -ErrorAction SilentlyContinue | Stop-Process -Force -ErrorAction SilentlyContinue
        Stop-Process -Id $p.Id -Force -ErrorAction SilentlyContinue; $p.WaitForExit(30000) | Out-Null
        throw "The game did not finish within $launchLimitMinutes minutes (hung) and was stopped: $(@($ArgumentList) -join ' ')"
    }
    $p.WaitForExit(); return $p
}
function Invoke-Step($Step) {
    $script:StepArgs=if($FixedStep -contains $Step.Name) {@('-BENCHMARK','-FPS=60')} else {@()}
    $started=Get-Date; $script:LastError=$null
    try { & $Step.Body $Step.Arg } catch { $script:LastError=$_.Exception.Message }
    $script:StepArgs=@()
    $line="CHUCK_VERIFY_STEP name=$($Step.Name) pass=$([int](!$script:LastError)) seconds=$([int]((Get-Date)-$started).TotalSeconds) fixed_step=$([int]($FixedStep -contains $Step.Name))"
    if($script:LastError) { $line+=" error=$($script:LastError)" }
    Write-Output $line
}
function Step {
    param([Parameter(Position=0)][string]$Name,[Parameter(Position=1)][scriptblock]$Body,$Arg)
    if($Only -and $Only -notcontains $Name) { return }
    $s=[pscustomobject]@{Name=$Name;Body=$Body;Arg=$Arg}
    Invoke-Step $s
    $script:StepResults.Add([pscustomobject]@{Step=$s;Error=$script:LastError})
}
function Complete-Steps([switch]$Partial) {
    if($RetryFailed) {
        foreach($r in @($script:StepResults | Where-Object { $_.Error })) {
            $first=$r.Error
            Invoke-Step $r.Step
            $again=$script:LastError
            Write-Output "CHUCK_VERIFY_RETRY name=$($r.Step.Name) pass=$([int](!$again))"
            Add-Content -LiteralPath $flakeLedger -Value ('"{0}","{1}","{2}","{3}","{4}"' -f (Get-Date -Format s),$PackageRoot,$r.Step.Name,($first -replace '"',''''),$(if($again){'failed again'}else{'passed on retry'}))
            if(!$again) {
                $script:Retried+=$r.Step.Name
                $count=@(Select-String -LiteralPath $flakeLedger -Pattern ('"'+[regex]::Escape($r.Step.Name)+'",".*","passed on retry"')).Count
                if($count -ge 3) { Write-Output "CHUCK_VERIFY_FLAKY name=$($r.Step.Name) retries=$count (fix it at its source; see $flakeLedger)" }
            }
            $r.Error=$again
        }
    }
    $failed=@($script:StepResults | Where-Object { $_.Error })
    Write-Output "CHUCK_VERIFY_SUMMARY steps=$($script:StepResults.Count) failed=$($failed.Count) retried=$($script:Retried.Count) partial=$([int]($Partial -or ([bool]$Only -and !$script:Supplement)))"
    foreach($f in $failed) { Write-Output "CHUCK_VERIFY_FAILED name=$($f.Step.Name) error=$($f.Error)" }
    if($failed -and !$Partial -and (!$Only -or $script:Supplement)) {
        # (2026-12-10) the record a -CompleteFrom run needs: which steps failed, on which build, checked by which script
        Add-Content -LiteralPath $log -Value ("CHUCK_VERIFY_INCOMPLETE failed=$(($failed | ForEach-Object { $_.Step.Name }) -join ',') steps=$($script:StepResults.Count) fingerprint=$($script:Fingerprint) script=$($script:ScriptCopy)"+$(if($script:Supplement){" completed_from=$($script:Supplement.Prior)"}else{''}))
    }
    if($failed) { throw "Package verification failed: $(($failed | ForEach-Object { $_.Step.Name }) -join ', '). The CHUCK_VERIFY_FAILED lines above say where to look." }
    if($script:Supplement) { return }
    if($Only) { Write-Output "CHUCK_PACKAGE_PARTIAL steps=$(($script:StepResults | ForEach-Object { $_.Step.Name }) -join ',') (not a verification for promotion)"; exit 0 }
}
# The world audit (WorldAudit.cpp, docs/AUTOMATION-DEFECT-CATALOG.md): collision gaps and floating props in each region.
# Both planted probes must be found (the audit is not blind), and neither count may rise above the region's known
# findings, listed in the catalog; lower is better (lower the number here when a finding is fixed). Intended cases go in
# Unreal/Chuck3D/Content/Data/Audit/Allow.txt with a reason, not here.
$worldAudit=[ordered]@{ Waterdeep=@{Gaps=18;Floating=36}; Chult=@{Gaps=0;Floating=0}; ShipArrival=@{Gaps=0;Floating=0} }
foreach($region in $worldAudit.Keys) { Step ('world-'+$region) -Arg $region {param($region)
    $auditLog=Join-Path $evidence ('verify-world-audit-'+$region+'-'+(Get-Date -Format 'yyyyMMdd-HHmmss')+'.log')
    $auditProcess=Start-Game @(('-ChuckWorldAudit='+$region),'-windowed','-ResX=1280','-ResY=720',('-abslog="'+$auditLog+'"'))
    $summary=Select-String -LiteralPath $auditLog -Pattern ('CHUCK_WORLD_AUDIT region='+$region+' .*') | Select-Object -Last 1
    if($auditProcess.ExitCode -or !$summary -or $summary.Line -notmatch 'gaps=(\d+) .*floating=(\d+) .*probes_found=2/2') {
        throw "World audit of $region failed or was blind. Inspect $auditLog"
    }
    $gaps=[int]$Matches[1]; $floating=[int]$Matches[2]; $limit=$worldAudit[$region]
    Write-Output ("CHUCK_WORLD_AUDIT_VERIFY region=$region gaps=$gaps/$($limit.Gaps) floating=$floating/$($limit.Floating)")
    if($gaps -gt $limit.Gaps -or $floating -gt $limit.Floating) {
        throw "World audit of $region found new faults (gaps $gaps > $($limit.Gaps) or floating $floating > $($limit.Floating)). The list and a shot list are in $(Join-Path $PackageRoot 'Chuck3D\Saved\Audit'); inspect $auditLog"
    }
}}
if($WorldAuditOnly) { Complete-Steps -Partial; Write-Output 'CHUCK_WORLD_AUDIT_VERIFIED'; return }
# The motion and sound audits (MotionAudit.cpp, SoundAudit.cpp; the catalog's step 2). Each must not be blind (the
# motion detector's self-test and Chuck's own walk; the planted sound heard through the floor at half the places or
# more), and its findings may not rise above the region's known ones plus a small margin: one-shot sounds and where
# a looping clip happens to be when the recording starts vary from run to run (motion +1 mesh, sound +3 sources).
# Lower the numbers here when findings are fixed. Intended cases go in Content/Data/Audit/Allow.txt ("motion", "sound").
$motionAudit=[ordered]@{ Waterdeep=@{PopMeshes=4;JitterMeshes=0}; Chult=@{PopMeshes=1;JitterMeshes=0}; ShipArrival=@{PopMeshes=7;JitterMeshes=0} }
$soundAudit=[ordered]@{ Waterdeep=4; Chult=20; ShipArrival=4 }
foreach($region in $motionAudit.Keys) { Step ('motion-'+$region) -Arg $region {param($region)
    $auditLog=Join-Path $evidence ('verify-motion-audit-'+$region+'-'+(Get-Date -Format 'yyyyMMdd-HHmmss')+'.log')
    $auditProcess=Start-Game @(('-ChuckMotionAudit='+$region),'-windowed','-ResX=1280','-ResY=720',('-abslog="'+$auditLog+'"'))
    $summary=Select-String -LiteralPath $auditLog -Pattern ('CHUCK_MOTION_AUDIT region='+$region+' .*') | Select-Object -Last 1
    if($auditProcess.ExitCode -or !$summary -or $summary.Line -notmatch 'pop_meshes=(\d+) jitter_meshes=(\d+) .*chuck_moved=1 .*selftest=1') {
        throw "Motion audit of $region failed or was blind. Inspect $auditLog"
    }
    $pops=[int]$Matches[1]; $jitter=[int]$Matches[2]; $limit=$motionAudit[$region]
    Write-Output ("CHUCK_MOTION_AUDIT_VERIFY region=$region pop_meshes=$pops/$($limit.PopMeshes)+1 jitter_meshes=$jitter/$($limit.JitterMeshes)+1")
    if($pops -gt $limit.PopMeshes+1 -or $jitter -gt $limit.JitterMeshes+1) {
        throw "Motion audit of $region found new pops or jitter. The list is $(Join-Path $PackageRoot ('Chuck3D\Saved\Audit\'+$region+'-motion.csv')); inspect $auditLog"
    }
}}
foreach($region in $soundAudit.Keys) { Step ('sound-'+$region) -Arg $region {param($region)
    $auditLog=Join-Path $evidence ('verify-sound-audit-'+$region+'-'+(Get-Date -Format 'yyyyMMdd-HHmmss')+'.log')
    $auditProcess=Start-Game @(('-ChuckSoundAudit='+$region),'-windowed','-ResX=1280','-ResY=720',('-abslog="'+$auditLog+'"'))
    $summary=Select-String -LiteralPath $auditLog -Pattern ('CHUCK_SOUND_AUDIT region='+$region+' .*') | Select-Object -Last 1
    if($auditProcess.ExitCode -or !$summary -or $summary.Line -notmatch 'places=(\d+) .*leaks=(\d+) .*probe_heard=(\d+)/') {
        throw "Sound audit of $region failed. Inspect $auditLog"
    }
    $places=[int]$Matches[1]; $leaks=[int]$Matches[2]; $probe=[int]$Matches[3]; $limit=$soundAudit[$region]
    Write-Output ("CHUCK_SOUND_AUDIT_VERIFY region=$region leaks=$leaks/$limit+3 probe_heard=$probe/$places")
    if($places -lt 10 -or $probe*2 -lt $places) { throw "Sound audit of $region was deaf (probe heard at $probe of $places places). Inspect $auditLog" }
    if($leaks -gt $limit+3) {
        throw "Sound audit of $region found new leaks. The list is $(Join-Path $PackageRoot ('Chuck3D\Saved\Audit\'+$region+'-sound.csv')); inspect $auditLog"
    }
}}
# The robot playtester (Claude, 2026-11-14; PlaytestAudit.cpp): 90 s of a robot player on each region, with each
# region's own seed, so a run is repeatable up to the game's own variation. Its planted solid must be found and it must
# cover ground (20+ cells of 2 m); faults (inside, stuck, out of the world) may not exceed the known ones. The ship's 2
# are the arrival compartment's crawlway mouth and the hidden collision by it (docs/AUTOMATION-DEFECT-CATALOG.md).
# Falls the game catches are listed, not counted. Intended cases go in Content/Data/Audit/Allow.txt ("playtest").
$playtest=[ordered]@{ Waterdeep=0; Chult=0; ShipArrival=0 }
foreach($region in $playtest.Keys) { Step ('playtest-'+$region) -Arg $region {param($region)
    $auditLog=Join-Path $evidence ('verify-playtest-'+$region+'-'+(Get-Date -Format 'yyyyMMdd-HHmmss')+'.log')
    $auditProcess=Start-Game @(('-ChuckPlaytest='+$region),'-windowed','-ResX=1280','-ResY=720',('-abslog="'+$auditLog+'"'))
    $summary=Select-String -LiteralPath $auditLog -Pattern ('CHUCK_PLAYTEST region='+$region+' .*') | Select-Object -Last 1
    if($auditProcess.ExitCode -or !$summary -or $summary.Line -notmatch 'cells=(\d+) .*inside=(\d+) stuck=(\d+) void=(\d+) .*probe=2') {
        throw "Playtest of $region failed or was blind. Inspect $auditLog"
    }
    $cells=[int]$Matches[1]; $faults=[int]$Matches[2]+[int]$Matches[3]+[int]$Matches[4]; $limit=$playtest[$region]
    Write-Output ("CHUCK_PLAYTEST_VERIFY region=$region faults=$faults/$limit cells=$cells")
    if($cells -lt 20) { throw "Playtest of $region hardly moved ($cells cells). Inspect $auditLog" }
    if($faults -gt $limit) {
        throw "Playtest of $region found new places he gets inside, stuck or out of the world. The list is $(Join-Path $PackageRoot ('Chuck3D\Saved\Audit\'+$region+'-playtest.csv')); inspect $auditLog"
    }
}}
# The voice files' loudness (Tools/Check-VoiceLoudness.py), when Python is installed; reported, not a failure.
if(Get-Command python -ErrorAction SilentlyContinue) {
    $voice=& python (Join-Path $PSScriptRoot 'Check-VoiceLoudness.py') 2>&1 | Out-String
    Write-Output ($voice.Trim())
}

Step 'riverZombie' {
$riverZombieLog=Join-Path $evidence ('verify-river-zombies-'+(Get-Date -Format 'yyyyMMdd-HHmmss')+'.log')
$riverZombieProcess=Start-Game @('-ChuckRiverZombieTest','-windowed','-ResX=1280','-ResY=720',('-abslog="'+$riverZombieLog+'"'))
if($riverZombieProcess.ExitCode -or !(Select-String -LiteralPath $riverZombieLog -Pattern 'CHUCK_RIVER_ZOMBIE_TEST failures=0 trials=5' -Quiet) -or
   !(Select-String -LiteralPath $riverZombieLog -Pattern 'CHUCK_RIVER_ZOMBIES total=67 road=8 flanks=24 path_attackers=11 opposite=24' -Quiet) -or
   !(Select-String -LiteralPath $riverZombieLog -Pattern 'CHUCK_RIVER_MILL_TEST pass=1 configured=19 moved=19 bounded=19 stationary=48' -Quiet) -or
   !(Select-String -LiteralPath $riverZombieLog -Pattern 'CHUCK_RIVER_MIST_CHECK pools=16 pass=1' -Quiet)) {
    throw "Far-bank zombies verification failed. Inspect $riverZombieLog"
}
}
# The golden cigarettes: the run up the first giant, then the same up the second (trail round both feet).
Step 'golden' {
foreach($goldenTree in 0,1) {
$goldenLog=Join-Path $evidence ('verify-golden-leaf-tree'+$goldenTree+'-'+(Get-Date -Format 'yyyyMMdd-HHmmss')+'.log')
$goldenProcess=Start-Game @('-ChuckGoldenLeafTest',('-ChuckGoldenLeafTree='+$goldenTree),'-windowed','-ResX=1280','-ResY=720',('-abslog="'+$goldenLog+'"'))
if($goldenProcess.ExitCode -or !(Select-String -LiteralPath $goldenLog -Pattern 'CHUCK_GOLDEN_TEST failures=0 duration=45' -Quiet) -or
   !(Select-String -LiteralPath $goldenLog -Pattern ('CHUCK_GOLDEN_SETUP tree='+$goldenTree+' pickups=8') -Quiet) -or
   !(Select-String -LiteralPath $goldenLog -Pattern 'CHUCK_GOLDEN_CLIMB ' -Quiet) -or
   !(Select-String -LiteralPath $goldenLog -Pattern 'CHUCK_GOLDEN_FIRST_GRIP ' -Quiet) -or
   !(Select-String -LiteralPath $goldenLog -Pattern 'CHUCK_GOLDEN_RECOLLECT ' -Quiet) -or
   (Select-String -LiteralPath $goldenLog -Pattern 'CHUCK_GOLDEN_FAIL|Fatal error:|bUsedWithInstancedStaticMeshes' -Quiet)) {
    throw "Golden cigarette verification failed. Inspect $goldenLog"
}
}
}
Step 'impact' {
$impactLog=Join-Path $evidence ('verify-zombie-impact-'+(Get-Date -Format 'yyyyMMdd-HHmmss')+'.log')
$impactProcess=Start-Game @('-ChuckZombieImpactTest','-windowed','-ResX=1280','-ResY=720',('-abslog="'+$impactLog+'"'))
if($impactProcess.ExitCode -or !(Select-String -LiteralPath $impactLog -Pattern 'CHUCK_ZOMBIE_IMPACT_TEST failures=0 trials=4 sounds=12' -Quiet)) {
    throw "Zombie impact verification failed. Inspect $impactLog"
}
}
Step 'chult' {
$chultLog=Join-Path $evidence ('verify-chult-'+(Get-Date -Format 'yyyyMMdd-HHmmss')+'.log')
$chultProcess=Start-Game @('-ChuckChultTest','-windowed','-ResX=1280','-ResY=720',('-abslog="'+$chultLog+'"'))
if($chultProcess.ExitCode -or !(Select-String -LiteralPath $chultLog -Pattern 'CHUCK_CHULT_LANDING .* missing_assets=0' -Quiet) -or
   !(Select-String -LiteralPath $chultLog -Pattern 'CHUCK_CHULT_WATERCOURSE .*missing_assets=0 falls_collision=0' -Quiet) -or
   !(Select-String -LiteralPath $chultLog -Pattern 'CHUCK_CHULT_RIVER .*missing_assets=0 water_collision=0' -Quiet) -or
   !(Select-String -LiteralPath $chultLog -Pattern 'CHUCK_CHULT_RIVER_CHECK failures=0 ' -Quiet) -or
   !(Select-String -LiteralPath $chultLog -Pattern 'CHUCK_CHULT_PATH .*missing_material=0 route_failures=0' -Quiet) -or
   !(Select-String -LiteralPath $chultLog -Pattern 'CHUCK_CHULT_PATH_CHECK failures=0 .*dry_routes=2 bridge_alignment=1 paving_collision=0' -Quiet) -or
   !(Select-String -LiteralPath $chultLog -Pattern 'CHUCK_CHULT_GORGE .*missing_assets=0 falls_collision=0' -Quiet) -or
   !(Select-String -LiteralPath $chultLog -Pattern 'CHUCK_CHULT_GORGE_CHECK failures=0 ' -Quiet) -or
   !(Select-String -LiteralPath $chultLog -Pattern 'CHUCK_CHULT_VISTA .*missing_assets=0 far_floor_changed=0' -Quiet) -or
   !(Select-String -LiteralPath $chultLog -Pattern 'CHUCK_CHULT_VISTA_CHECK failures=0 .*land_in_gorge=0 land_over_floor=0 gorge_failures=0' -Quiet) -or
   !(Select-String -LiteralPath $chultLog -Pattern 'CHUCK_CHULT_VISTA_REVIEW_COMPLETE failures=0 views=7' -Quiet) -or
   !(Select-String -LiteralPath $chultLog -Pattern 'CHUCK_CHULT_RIVER_TEST failures=0 trials=3' -Quiet) -or
   !(Select-String -LiteralPath $chultLog -Pattern 'CHUCK_CHULT_WATERCOURSE_CHECK failures=0 ' -Quiet) -or
   !(Select-String -LiteralPath $chultLog -Pattern 'CHUCK_CHULT_WATERCOURSE_TEST failures=0 trials=3' -Quiet) -or
   !(Select-String -LiteralPath $chultLog -Pattern 'CHUCK_CHULT_CANYON .*missing_assets=0 deck_collision=0 rope_collision=0' -Quiet) -or
   !(Select-String -LiteralPath $chultLog -Pattern 'CHUCK_CHULT_CANYON_CHECK failures=0 .*bridge_failures=0 active_crossing=1' -Quiet) -or
   !(Select-String -LiteralPath $chultLog -Pattern 'CHUCK_CHULT_CANYON_TEST_COMPLETE failures=0 trials=3 gorge_return=bridge' -Quiet) -or
   !(Select-String -LiteralPath $chultLog -Pattern 'CHUCK_CHULT_BRIDGE slots=166 grips=31 .*missing_assets=0 deck_collision=0 rope_collision=0' -Quiet) -or
   !(Select-String -LiteralPath $chultLog -Pattern 'CHUCK_CHULT_BRIDGE_CHECK failures=0 grips=31 registered=31 ' -Quiet) -or
   !(Select-String -LiteralPath $chultLog -Pattern 'CHUCK_CHULT_OVERGROWTH .*missing_assets=0 foliage_collision=0 rock_collision=1 existing_removed=0' -Quiet) -or
   !(Select-String -LiteralPath $chultLog -Pattern 'CHUCK_CHULT_LOW_MIST pools=12 height_layer=1 cool_sun=1 collision=0' -Quiet) -or
   !(Select-String -LiteralPath $chultLog -Pattern 'CHUCK_CHULT_CLIFFS .* missing_material=0 .*northeast_open=1' -Quiet) -or
   !(Select-String -LiteralPath $chultLog -Pattern 'CHUCK_CHULT_CLIFF_CHECK failures=0 ' -Quiet) -or
   !(Select-String -LiteralPath $chultLog -Pattern 'CHUCK_CHULT_CLIFF_TEST_COMPLETE failures=0 trials=3' -Quiet) -or
   !(Select-String -LiteralPath $chultLog -Pattern 'CHUCK_CHULT_EXPANSION .* missing_assets=0 .*water_collision=0' -Quiet) -or
   !(Select-String -LiteralPath $chultLog -Pattern 'CHUCK_CHULT_EXPANSION_CHECK failures=0 ' -Quiet) -or
   !(Select-String -LiteralPath $chultLog -Pattern 'CHUCK_CHULT_EXPANSION_TEST_COMPLETE failures=0 trials=3' -Quiet) -or
   !(Select-String -LiteralPath $chultLog -Pattern 'CHUCK_CHULT_GROVE_GROUND failures=0 capsule_segments=11' -Quiet) -or
   !(Select-String -LiteralPath $chultLog -Pattern 'CHUCK_CHULT_CANOPY trees=8 chains=8 grips=74 spurs=14 spur_grips=53 registered_grips=127 lianas=8' -Quiet) -or
   !(Select-String -LiteralPath $chultLog -Pattern 'CHUCK_CHULT_CANOPY_LAYOUT failures=0 branch_jumps=8 hand_gap=180 grip_over=98 .* missing_assets=0' -Quiet) -or
   !(Select-String -LiteralPath $chultLog -Pattern 'CHUCK_CHULT_CANOPY_CHECK failures=0 grips=127 leaps=105 limb_samples=253 forks=8 lianas=8 spurs=14' -Quiet) -or
   !(Select-String -LiteralPath $chultLog -Pattern 'CHUCK_CHULT_UPRIVER .*missing_assets=0 water_collision=0' -Quiet) -or
   !(Select-String -LiteralPath $chultLog -Pattern 'CHUCK_CHULT_UPRIVER_CHECK failures=0 .*respawn_map=4 giant_failures=0' -Quiet) -or
   !(Select-String -LiteralPath $chultLog -Pattern 'CHUCK_CHULT_GIANTS trees=12 chains=11 .*lianas=1 ' -Quiet) -or
   !(Select-String -LiteralPath $chultLog -Pattern 'CHUCK_CHULT_GIANTS_LAYOUT failures=0 .* missing_assets=0' -Quiet) -or
   !(Select-String -LiteralPath $chultLog -Pattern 'CHUCK_CHULT_GIANTS_CHECK failures=0 ' -Quiet) -or
   !(Select-String -LiteralPath $chultLog -Pattern 'CHUCK_CHULT_SCREEN trees=15 chains=0 grips=0 spurs=0 spur_grips=0 registered_grips=0 lianas=0 ' -Quiet) -or
   !(Select-String -LiteralPath $chultLog -Pattern 'CHUCK_CHULT_SCREEN_LAYOUT failures=0 .* missing_assets=0' -Quiet) -or
   !(Select-String -LiteralPath $chultLog -Pattern 'CHUCK_CHULT_SCREEN_CLEARING trees=15 crown_masses=75 ' -Quiet) -or
   !(Select-String -LiteralPath $chultLog -Pattern 'CHUCK_CHULT_FAR_CANOPY crowns=[1-9][0-9][0-9] ' -Quiet) -or
   !(Select-String -LiteralPath $chultLog -Pattern 'CHUCK_CHULT_TEMPLE tiers=4 pyramids=2 levels=3 .*stakes=8 serpents=6 stelae=4 .*statues=30 missing_assets=0' -Quiet) -or
   !(Select-String -LiteralPath $chultLog -Pattern 'CHUCK_CHULT_TEMPLE_CHECK failures=0 ' -Quiet) -or
   !(Select-String -LiteralPath $chultLog -Pattern 'CHUCK_CHULT_TEMPLE_ROOMS_CHECK failures=0 rooms=8 jars=30 urns=10 breaks=2' -Quiet) -or
   !(Select-String -LiteralPath $chultLog -Pattern 'CHUCK_CHULT_TEMPLE_INTERIOR spaces=40 .*spike_bands=5 launchers=8 slabs=3 grips=5 axes=6 jets=11 saws=16 .*wind_tears=24 wind_glows=56 missing_assets=0 missing_sounds=0 ' -Quiet) -or
   !(Select-String -LiteralPath $chultLog -Pattern 'CHUCK_CHULT_TEMPLE_INTERIOR_CHECK failures=0 .*intrusions=0 .*spawns=21 grips=5 bands=5 launchers=8 slabs=3 ' -Quiet) -or
   !(Select-String -LiteralPath $chultLog -Pattern 'CHUCK_CHULT_WRECK cog=1 crew=0 .*ruptures=9 rupture_lights=9 .*missing_assets=0' -Quiet) -or
   !(Select-String -LiteralPath $chultLog -Pattern 'CHUCK_CHULT_WRECK_CHECK failures=0 rifts_open=9/9 ' -Quiet) -or
   !(Select-String -LiteralPath $chultLog -Pattern 'CHUCK_CHULT_CHECK failures=0 ' -Quiet) -or
   !(Select-String -LiteralPath $chultLog -Pattern 'CHUCK_CHULT_RESPAWN failures=0 entrance=1' -Quiet) -or
   !(Select-String -LiteralPath $chultLog -Pattern 'CHUCK_CHULT_TEST_COMPLETE' -Quiet) -or
   !(Select-String -LiteralPath $chultLog -Pattern 'CHUCK_CHULT_MUSIC_CHECK failures=0 looping=1 playing_after_boundary=1' -Quiet) -or
   !(Select-String -LiteralPath $chultLog -Pattern 'CHUCK_CHULT_WET_DRESSING materials=1 moss_strands=735 puddles=9 rocks=27 .*foliage_collision=0 water_collision=0' -Quiet) -or
   !(Select-String -LiteralPath $chultLog -Pattern 'CHUCK_CHULT_NATURE ferns=[1-9][0-9]* fern_variants=4 background_trees=18 tree_collision=1 foliage_collision=0 missing_assets=0' -Quiet) -or
   !(Select-String -LiteralPath $chultLog -Pattern 'CHUCK_CHULT_SCAN_ROCKS instances=27 variants=6 missing_assets=0 visible_mesh_collision=1' -Quiet) -or
   !(Select-String -LiteralPath $chultLog -Pattern 'CHUCK_CHULT_RUINS .* missing_materials=0 climb_gap=120 jump_gap=100 causeway_top=650 cliffs=0' -Quiet) -or
   !(Select-String -LiteralPath $chultLog -Pattern 'CHUCK_CHULT_RUINS_FINISH rounded_blocks=544 gray_scan=1 moss_layers=1 shared_materials_changed=0' -Quiet) -or
   !(Select-String -LiteralPath $chultLog -Pattern 'CHUCK_CHULT_RUINS_GEOMETRY failures=0 standing_tops=12' -Quiet) -or
   !(Select-String -LiteralPath $chultLog -Pattern 'CHUCK_CHULT_RUINS_TEST_COMPLETE failures=0 trials=5' -Quiet) -or
   (Select-String -LiteralPath $chultLog -Pattern 'Fatal error:|Failed to compile Material|Default Material will be used in game' -Quiet)) {
    throw "Chult landing verification failed. Inspect $chultLog"
}
$ruinSetup=Select-String -LiteralPath $chultLog -Pattern 'CHUCK_CHULT_RUINS_BUILD ms=([0-9.]+) vertices=109888'
if(!$ruinSetup -or [double]::Parse($ruinSetup.Matches[0].Groups[1].Value,[Globalization.CultureInfo]::InvariantCulture) -gt 10000) {
    throw "Rounded ruin setup exceeded its 10-second budget. Inspect $chultLog"
}
}
Step 'path' {
$pathLog=Join-Path $evidence ('verify-chult-path-'+(Get-Date -Format 'yyyyMMdd-HHmmss')+'.log')
$pathProcess=Start-Game @('-ChuckChultTest','-ChuckPathReview','-windowed','-ResX=1280','-ResY=720',('-abslog="'+$pathLog+'"'))
if($pathProcess.ExitCode -or !(Select-String -LiteralPath $pathLog -Pattern 'CHUCK_CHULT_PATH_CHECK failures=0 ' -Quiet) -or
   !(Select-String -LiteralPath $pathLog -Pattern 'CHUCK_CHULT_PATH_REVIEW_COMPLETE failures=0 views=6' -Quiet) -or
   !(Select-String -LiteralPath $pathLog -Pattern 'CHUCK_CHULT_PATH_TEST failures=0 trials=10' -Quiet)) {
    throw "Ancient jungle road verification failed. Inspect $pathLog"
}
}
# Upriver (Claude, 2026-10-15): the extended far bank, source fall, giant trees and deep jungle in cooked views.
Step 'upriver' {
$upriverLog=Join-Path $evidence ('verify-chult-upriver-'+(Get-Date -Format 'yyyyMMdd-HHmmss')+'.log')
$upriverProcess=Start-Game @('-ChuckChultTest','-ChuckUpriverReview','-windowed','-ResX=1280','-ResY=720',('-abslog="'+$upriverLog+'"'))
if($upriverProcess.ExitCode -or !(Select-String -LiteralPath $upriverLog -Pattern 'CHUCK_CHULT_UPRIVER_CHECK failures=0 ' -Quiet) -or
   !(Select-String -LiteralPath $upriverLog -Pattern 'CHUCK_CHULT_UPRIVER_REVIEW_COMPLETE failures=0 views=12' -Quiet)) {
    throw "Upriver verification failed. Inspect $upriverLog"
}
}
# The temple exterior (Claude, 2026-10-15): cooked views, then the real character
# runs up the road (the temple score's swell must meet the reveal, 2026-10-17;
# its loop is exercised from 2 s before the end) and climbs into the sanctuary,
# then walks across the top terrace up the steps into a shrine (2026-10-18).
Step 'temple' {
$templeLog=Join-Path $evidence ('verify-chult-temple-'+(Get-Date -Format 'yyyyMMdd-HHmmss')+'.log')
$templeProcess=Start-Game @('-ChuckChultTest','-ChuckTempleReview','-ChuckTempleMusicTest','-windowed','-ResX=1280','-ResY=720',('-abslog="'+$templeLog+'"'))
if($templeProcess.ExitCode -or !(Select-String -LiteralPath $templeLog -Pattern 'CHUCK_CHULT_TEMPLE_CHECK failures=0 ' -Quiet) -or
   !(Select-String -LiteralPath $templeLog -Pattern 'CHUCK_CHULT_TEMPLE_APPROACH failures=0 ' -Quiet) -or
   !(Select-String -LiteralPath $templeLog -Pattern 'CHUCK_CHULT_TEMPLE_MUSIC_CHECK failures=0 looping=1 playing_after_boundary=1' -Quiet) -or
   !(Select-String -LiteralPath $templeLog -Pattern 'CHUCK_CHULT_TEMPLE_ROOMS_CHECK failures=0 rooms=8 jars=30 urns=10 breaks=2' -Quiet) -or
   !(Select-String -LiteralPath $templeLog -Pattern 'CHUCK_CHULT_TEMPLE_TEST failures=0 climb=1 legs=6' -Quiet)) {
    throw "Temple verification failed. Inspect $templeLog"
}
}
# The temple interior (Claude, 2026-10-20): cooked views, then the real character walks in through
# the sanctuary, down the hidden stair and round the well into the Great Hall; times the spike bands
# (then stands in one), runs the collapsing slabs (then stops on one and falls), swings the rings over
# the rift, times the dart gallery (then stands in a dart line) and runs off the well's gallery.
Step 'interior' {
$interiorLog=Join-Path $evidence ('verify-chult-temple-interior-'+(Get-Date -Format 'yyyyMMdd-HHmmss')+'.log')
$interiorProcess=Start-Game @('-ChuckChultTest','-ChuckTempleInteriorReview','-ChuckTempleInteriorMusicTest','-windowed','-ResX=1280','-ResY=720',('-abslog="'+$interiorLog+'"'))
if($interiorProcess.ExitCode -or !(Select-String -LiteralPath $interiorLog -Pattern 'CHUCK_CHULT_TEMPLE_INTERIOR_CHECK failures=0 ' -Quiet) -or
   !(Select-String -LiteralPath $interiorLog -Pattern 'CHUCK_CHULT_TEMPLE_INTERIOR_TEST failures=0 descent=1 spikes=1 slab_run=1 slab_fall=1 rings=1 darts=1 well_fall=1 hearing=1' -Quiet) -or
   !(Select-String -LiteralPath $interiorLog -Pattern 'CHUCK_CHULT_TEMPLE_INTERIOR_MUSIC_CHECK failures=0 looping=1 playing_after_boundary=1' -Quiet)) {
    throw "Temple interior verification failed. Inspect $interiorLog"
}
}
# The temple trap run (Claude, 2026-10-22; docs/CHULT-TEMPLE-RUN.md): stills, then the real character up the
# rubble and the wall-jump chimney, side and chained wall runs over the spike pits (a sprint leap and a single
# side run fall short), the axes and the fire read and run, rolls under the saws, a deliberate hit from each,
# the gauntlet in one go, and once more on its beat without a stop.
Step 'run' {
$runLog=Join-Path $evidence ('verify-temple-run-'+(Get-Date -Format 'yyyyMMdd-HHmmss')+'.log')
$runProcess=Start-Game @('-ChuckChultTest','-ChuckTempleRunTest','-windowed','-ResX=1280','-ResY=720',('-abslog="'+$runLog+'"'))
if($runProcess.ExitCode -or !(Select-String -LiteralPath $runLog -Pattern 'CHUCK_CHULT_TEMPLE_INTERIOR_CHECK failures=0 ' -Quiet) -or
   !(Select-String -LiteralPath $runLog -Pattern 'CHUCK_TEMPLE_RUN_TEST failures=0 climb=1 pit_single=1 pit_chain=1 pit_twist=1 pit_fall=1 leap_short=1 side_short=1 axes=1 axe_hit=1 fire=1 fire_strip=1 fire_hit=1 saws=1 saw_hit=1 gauntlet=1 gauntlet_flow=1' -Quiet) -or
   !(Select-String -LiteralPath $runLog -Pattern 'CHUCK_TEMPLE_RUN_FLOW_RESULT leg=4 deaths=0 axe_hits=0 jet_hits=0 saw_hits=0 ' -Quiet) -or
   !(Select-String -LiteralPath $runLog -Pattern 'CHUCK_TEMPLE_RUN_TRIAL name=axe_hit pass=1 .* gait=Thrown' -Quiet)) {
    throw "Temple trap run verification failed. Inspect $runLog"
}
}
# The Astral wind and the sanctum (Claude, 2026-10-22; docs/CHULT-TEMPLE-WIND.md): stills, then the real character over
# each spike pit on wall runs kicked back and forth (one kick fewer falls short; leg 3 started on its broken wall falls),
# into a rupture (an Astral death, back at its bend's start), round every bend's ruptures, down the sanctum's stair onto
# its dais, and the whole way from the antechamber to the sanctum's gallery.
# Since 2026-10-24 the sanctum's floor is broken: a sprint leap off the stair's head lands in the pool and dies, the same
# leap from 5 m down clears it, and the sea tear by the wizard is a fall death; every hole is open and its rim holds.
Step 'wind' {
$windLog=Join-Path $evidence ('verify-temple-wind-'+(Get-Date -Format 'yyyyMMdd-HHmmss')+'.log')
$windProcess=Start-Game @('-ChuckChultTest','-ChuckTempleWindTest','-ChuckTempleRunMusicTest','-ChuckSanctumMusicTest','-windowed','-ResX=1280','-ResY=720',('-abslog="'+$windLog+'"'))
if($windProcess.ExitCode -or !(Select-String -LiteralPath $windLog -Pattern 'CHUCK_CHULT_TEMPLE_INTERIOR_CHECK failures=0 ' -Quiet) -or
   !(Select-String -LiteralPath $windLog -Pattern 'CHUCK_TEMPLE_WIND_CHECK lanes=8 ' -Quiet) -or
   !(Select-String -LiteralPath $windLog -Pattern 'CHUCK_TEMPLE_WIND_TEST failures=0 pit1=1 pit2=1 pit2_one_kick=1 pit3=1 pit3_wrong_wall=1 pit4=1 pit4_short=1 tear_fall=1 bends=1 stairs=1 top_leap=1 mid_leap=1 sea_fall=1 full=1' -Quiet) -or
   !(Select-String -LiteralPath $windLog -Pattern 'CHUCK_SANCTUM_HOLES_CHECK holes=9 ' -Quiet) -or
   !(Select-String -LiteralPath $windLog -Pattern 'CHUCK_CHULT_TEMPLE_RUN_MUSIC_CHECK failures=0 looping=1 playing_after_boundary=1' -Quiet) -or
   !(Select-String -LiteralPath $windLog -Pattern 'CHUCK_CHULT_TEMPLE_BOSS_MUSIC_CHECK failures=0 looping=1 playing_after_boundary=1' -Quiet)) {
    throw "Temple Astral wind verification failed. Inspect $windLog"
}
}
# The temple heroes (Claude, 2026-10-23; docs/CHULT-TEMPLE-HEROES.md): cooked, the battle spawns with every
# asset, each of the fighter's blows lands on a skeleton (and the level cut takes its skull), a blow on his
# shield and one on his back, the ranger's arrows and the wizard's bolt, then the battle runs. Since
# 2026-10-23 the beholder hangs over the dais (docs/CHULT-TEMPLE-BEHOLDER.md): it must spawn whole and live.
# 2026-10-25 it fights: its five rays (a skeleton disintegrated), a ray through Chuck, the bite, the cone (Chuck hit in its
# path, missed off its line, sheltered behind a pier) and a minute of its own fight with every kind of move. The same
# day the wizard seals the sea tear: the web knits, the tear surges and he strains, the beholder's cone shatters it.
# The cone never throws Chuck into the rupture or onto a pier's island in it (cone_edge, user 2026-10-25: trapped on one).
# Also 2026-10-25, the heroes' voiced lines (TempleHeroTalk.cpp): all eight cooked and heard in order, subtitled, jaws moving, the music ducked.
# 2026-10-26, the cutscenes (TempleSanctumScene.h): the entrance's three shots and control back; the Fireball from the
# argument to the blast, Chuck thrown into the rubble map at half Sanity with control back; the same skipped with Esc.
# 2026-10-27, entrance_wait: walked in from the last leg, the entrance waits until he has been on his feet in the hall a while.
Step 'hero' {
$heroLog=Join-Path $evidence ('verify-temple-heroes-'+(Get-Date -Format 'yyyyMMdd-HHmmss')+'.log')
$heroProcess=Start-Game @('-ChuckSanctumTest','-windowed','-ResX=1280','-ResY=720',('-abslog="'+$heroLog+'"'))
if($heroProcess.ExitCode -or !(Select-String -LiteralPath $heroLog -Pattern 'CHUCK_SANCTUM_BATTLE heroes=3 beholder=1 skeletons=12 meshes=3 clips=22 sounds=64 arrow=1 skull=1 fx=5 near_holes=0 beholder_fx=4 seal=1' -Quiet) -or
   !(Select-String -LiteralPath $heroLog -Pattern 'CHUCK_BEHOLDER_FX ready=1' -Quiet) -or
   !(Select-String -LiteralPath $heroLog -Pattern 'CHUCK_SANCTUM_TRIAL trial=beholder_rays pass=1' -Quiet) -or
   !(Select-String -LiteralPath $heroLog -Pattern 'CHUCK_SANCTUM_TRIAL trial=beholder_chuck pass=1' -Quiet) -or
   !(Select-String -LiteralPath $heroLog -Pattern 'CHUCK_SANCTUM_TRIAL trial=beholder_bite pass=1' -Quiet) -or
   !(Select-String -LiteralPath $heroLog -Pattern 'CHUCK_SANCTUM_TRIAL trial=beholder_cone pass=1' -Quiet) -or
   !(Select-String -LiteralPath $heroLog -Pattern 'CHUCK_SANCTUM_TRIAL trial=cone_edge pass=1' -Quiet) -or
   !(Select-String -LiteralPath $heroLog -Pattern 'CHUCK_SANCTUM_TRIAL trial=beholder_fight pass=1' -Quiet) -or
   !(Select-String -LiteralPath $heroLog -Pattern 'CHUCK_SANCTUM_TRIAL trial=wizard_seal pass=1' -Quiet) -or
   !(Select-String -LiteralPath $heroLog -Pattern 'CHUCK_HERO_TALK_READY lines=8 sounds=8' -Quiet) -or
   !(Select-String -LiteralPath $heroLog -Pattern 'CHUCK_SANCTUM_TRIAL trial=hero_talk pass=1' -Quiet) -or
   !(Select-String -LiteralPath $heroLog -Pattern 'CHUCK_SANCTUM_SCENE_READY fx=1 camera=1' -Quiet) -or
   !(Select-String -LiteralPath $heroLog -Pattern 'CHUCK_SANCTUM_TRIAL trial=entrance pass=1' -Quiet) -or
   !(Select-String -LiteralPath $heroLog -Pattern 'CHUCK_SANCTUM_TRIAL trial=entrance_wait pass=1' -Quiet) -or
   !(Select-String -LiteralPath $heroLog -Pattern 'CHUCK_SANCTUM_TRIAL trial=fireball pass=1' -Quiet) -or
   !(Select-String -LiteralPath $heroLog -Pattern 'CHUCK_SANCTUM_TRIAL trial=fireball_skip pass=1' -Quiet) -or
   !(Select-String -LiteralPath $heroLog -Pattern 'CHUCK_SANCTUM_TRIAL trial=talk_floor pass=1' -Quiet) -or
   !(Select-String -LiteralPath $heroLog -Pattern 'CHUCK_BEHOLDER_SPAWN mesh=1 bones=81 stalks=10 eye_mat=1' -Quiet) -or
   !(Select-String -LiteralPath $heroLog -Pattern 'CHUCK_SANCTUM_TRIAL trial=beholder pass=1' -Quiet) -or
   !(Select-String -LiteralPath $heroLog -Pattern 'CHUCK_SANCTUM_TRIAL trial=cut_flat pass=1 .* decap=1' -Quiet) -or
   !(Select-String -LiteralPath $heroLog -Pattern 'CHUCK_SANCTUM_TEST_COMPLETE failures=0' -Quiet) -or
   (Select-String -LiteralPath $heroLog -Pattern 'Fatal error:|bUsedWithInstancedStaticMeshes|bUsedWithSkeletalMesh' -Quiet)) {
    throw "Temple heroes verification failed. Inspect $heroLog"
}
}
# The rubble map (Claude, 2026-10-26; docs/CHULT-TEMPLE-RUBBLE.md): stills, then the real character walks the lane from where
# the Fireball throws him to the crevice, crawls the crevice on all fours to its end and back out (standing again), and
# walks into a rupture (an Astral death, back where he came to).
Step 'rubble' {
$rubbleLog=Join-Path $evidence ('verify-temple-rubble-'+(Get-Date -Format 'yyyyMMdd-HHmmss')+'.log')
$rubbleProcess=Start-Game @('-ChuckChultTest','-ChuckTempleRubbleTest','-windowed','-ResX=1280','-ResY=720',('-abslog="'+$rubbleLog+'"'))
if($rubbleProcess.ExitCode -or !(Select-String -LiteralPath $rubbleLog -Pattern 'CHUCK_CHULT_TEMPLE_INTERIOR_CHECK failures=0 .* spawns=21 ' -Quiet) -or
   !(Select-String -LiteralPath $rubbleLog -Pattern 'CHUCK_TEMPLE_RUBBLE_TEST failures=0 floating=0 heard=0 lane=1 crawl=1 rift_fall=1' -Quiet)) {
    throw "Temple rubble verification failed. Inspect $rubbleLog"
}
}
# The pirate ship, milestone 1 (Claude, 2026-11-01; docs/SHIP.md): the real character crawls to the rubble crevice's end
# and the escape plays onto the ship; the ship's checks; stills of every space; then aboard: through the doors to the
# galley and through the crew quarters to the cabin, down the ladder into the hold and back up, over the side into the sea
# (an Astral death, back in the compartment), and back into the crawlway through the masonry and out. Milestone 2
# (2026-11-02): the weather deck's checks (rail, main top, ladders, grips, sails, sea); up and down the companion ladder
# and the quarterdeck's; up the main shrouds' ratlines to the main top, onto the main yard and out to the yardarm, into the sea and
# back on deck; the drop from the yard onto the deck; the rail holds him; across, down and off the ratlines, the topmast shrouds (2026-11-05).
Step 'ship' {
$shipLog=Join-Path $evidence ('verify-ship-'+(Get-Date -Format 'yyyyMMdd-HHmmss')+'.log')
$shipProcess=Start-Game @('-ChuckChultTest','-ChuckShipTest','-windowed','-ResX=1280','-ResY=720',('-abslog="'+$shipLog+'"'))
if($shipProcess.ExitCode -or !(Select-String -LiteralPath $shipLog -Pattern 'CHUCK_SHIP_ESCAPE_TEST pass=1 plays=1 finishes=1 out=1 space=Arrival shots=3' -Quiet) -or
   !(Select-String -LiteralPath $shipLog -Pattern 'CHUCK_SHIP_CHECK failures=0 missing=0' -Quiet) -or
   !(Select-String -LiteralPath $shipLog -Pattern 'CHUCK_SHIP_MUSIC_CHECK failures=0 looping=1 playing_after_boundary=1' -Quiet) -or
   !(Select-String -LiteralPath $shipLog -Pattern 'CHUCK_SHIP_COURSE crossings=0 .* pass=1' -Quiet) -or
   !(Select-String -LiteralPath $shipLog -Pattern 'CHUCK_SHIP_MASTS solid=8 of=8' -Quiet) -or
   !(Select-String -LiteralPath $shipLog -Pattern 'CHUCK_SHIP_TRIAL name=mast_climb pass=1' -Quiet) -or
   !(Select-String -LiteralPath $shipLog -Pattern 'CHUCK_SHIP_TRIAL name=rail_climb pass=1' -Quiet) -or
   !(Select-String -LiteralPath $shipLog -Pattern 'CHUCK_SHIP_TEST failures=0 trials=22 passed=22 ship_check=0 rats=16 jars=23 ladders=4 ' -Quiet)) {
    throw "Ship verification failed. Inspect $shipLog"
}
}
# The ship's storm ending (Claude, 2026-11-08; docs/regions/SHIP-STORM-ENDING.md): the 61 voiced lines' sounds; the orders and
# the guidance; both yardarms tied; the fore ratlines carried away; a jump without the leaf short of the fore top; the leaf;
# the long leap from both lanes onto the fore top; up the fore topmast shrouds; the cutscene into the burning rupture.
Step 'ending' {
$endingLog=Join-Path $evidence ('verify-ship-ending-'+(Get-Date -Format 'yyyyMMdd-HHmmss')+'.log')
$endingProcess=Start-Game @('-ChuckChultTest','-ChuckShipEndingTest','-windowed','-ResX=1280','-ResY=720',('-abslog="'+$endingLog+'"'))
if($endingProcess.ExitCode -or !(Select-String -LiteralPath $endingLog -Pattern 'CHUCK_SHIP_ENDING_LINES lines=61 sounds=61 pass=1' -Quiet) -or
   !(Select-String -LiteralPath $endingLog -Pattern 'CHUCK_SHIP_ENDING_TEST failures=0 trials=orders=1 reef_starboard=1 reef_larboard=1 fore_carry=1 jump_no_leaf=1 leaf=1 leap_starboard=1 leap_port=1 fore_climb=1 scene=1' -Quiet)) {
    throw "Ship ending verification failed. Inspect $endingLog"
}
}
# Phlegethos (Claude, 2026-11-14; docs/regions/PHLEGETHOS.md): the fall from the burning rupture to the plain and its handoff;
# then the real character through every challenge: the road's hops and sprint leap past the geysers, all 21 column hops, the
# chained wall run between the slabs, the gorge's wall run and drop, the chains, the ramp, the crumbling steps, the
# chimney, the last leap, the walk along the wastes' winding path (2026-11-16) and the shut gate; the trio's battle; the bus
# stop's commuter and a fall into its rupture, and the Feywild bleedthrough to the river's sweep (2026-11-17).
Step 'hell' {
$hellLog=Join-Path $evidence ('verify-hell-fall-'+(Get-Date -Format 'yyyyMMdd-HHmmss')+'.log')
$hellProcess=Start-Game @('-ChuckChultTest','-ChuckHellFallTest','-windowed','-ResX=1280','-ResY=720',('-abslog="'+$hellLog+'"'))
if($hellProcess.ExitCode -or !(Select-String -LiteralPath $hellLog -Pattern 'CHUCK_HELL_FALL_END at=6[0-9]\.[0-9]+ skipped=0 landed=1 vanished=1 summoned=1 erupted=1 exhales=2' -Quiet) -or
   !(Select-String -LiteralPath $hellLog -Pattern 'CHUCK_HELL_FALL_TEST failures=0 handoff=1' -Quiet)) {
    throw "Fall to Phlegethos verification failed. Inspect $hellLog"
}
}
# The river into the Feywild (Claude, 2026-11-19, FeyRiverScene.h): the dark, the score at 3.5 s (2026-12-30: the user's arrival track), the plunge, washed up on the
# pond's shore and back on his feet, then playable there. (2026-12-01: the recorded water sounds load; his paws splash on
# his strokes, at least 30 of them.)
Step 'feyRiver' {
$feyRiverLog=Join-Path $evidence ('verify-fey-river-'+(Get-Date -Format 'yyyyMMdd-HHmmss')+'.log')
$feyRiverProcess=Start-Game @('-ChuckChultTest','-ChuckFeyRiverTest','-windowed','-ResX=1280','-ResY=720',('-abslog="'+$feyRiverLog+'"'))
if($feyRiverProcess.ExitCode -or !(Select-String -LiteralPath $feyRiverLog -Pattern 'CHUCK_FEY_RIVER_START music=1 rush=1 roar=1 under=1 splashes=[1-9] paddles=[1-9]' -Quiet) -or
   !(Select-String -LiteralPath $feyRiverLog -Pattern 'CHUCK_FEY_RIVER_SCORE at=3\.5' -Quiet) -or
   !(Select-String -LiteralPath $feyRiverLog -Pattern 'CHUCK_FEY_RIVER_END at=56\.[0-9]+ skipped=0 surfacings=5 washed=1 rose=1 music_playing=[01] strokes=([3-9][0-9]|[1-9][0-9][0-9])' -Quiet) -or
   !(Select-String -LiteralPath $feyRiverLog -Pattern 'CHUCK_FEY_RIVER_TEST failures=0 handoff=1 .* missing=0' -Quiet)) {
    throw "Feywild river cutscene verification failed. Inspect $feyRiverLog"
}
}
# The rough Feywild map (Claude, 2026-11-19, FeyMap.h): walked from the shore through the first threshold to the orchard,
# never stuck or late, at most two districts standing, the riverbank dropped behind him.
Step 'feyMap' {
$feyMapLog=Join-Path $evidence ('verify-fey-map-'+(Get-Date -Format 'yyyyMMdd-HHmmss')+'.log')
$feyMapProcess=Start-Game @('-ChuckChultTest','-ChuckFeyMapTest=short','-windowed','-ResX=1280','-ResY=720',('-abslog="'+$feyMapLog+'"'))
if($feyMapProcess.ExitCode -or !(Select-String -LiteralPath $feyMapLog -Pattern 'CHUCK_FEY_DISTRICT_DROPPED name=Riverbank' -Quiet) -or
   !(Select-String -LiteralPath $feyMapLog -Pattern 'CHUCK_FEY_MAP_TEST failures=0 stuck=0 void=0 late=0 max_loaded=[12] checkpoints_failed=0 missing=0 short=1' -Quiet)) {
    throw "Feywild map verification failed. Inspect $feyMapLog"
}
}
# (2026-11-21) The Feywild's stage 5 mechanics: the flower opens its vines and he walks into the nook, pollen slows him, an
# orchid's seed and a moth's touch cost Sanity (FeyLife.h).
Step 'feyLife' {
$feyLifeLog=Join-Path $evidence ('verify-fey-life-'+(Get-Date -Format 'yyyyMMdd-HHmmss')+'.log')
$feyLifeProcess=Start-Game @('-ChuckChultTest','-ChuckFeyMapTest=life','-windowed','-ResX=1280','-ResY=720',('-abslog="'+$feyLifeLog+'"'))
if($feyLifeProcess.ExitCode -or !(Select-String -LiteralPath $feyLifeLog -Pattern 'CHUCK_FEY_LIFE_TEST failures=0 ' -Quiet)) {
    throw "Feywild life verification failed. Inspect $feyLifeLog"
}
}
# (2026-12-29) The desert's sand skates (SandSkateTest.cpp): on with F and with a jump, cruise, run, carve, pops with a spin, a grab and a
# flip, the barchan's face and the hub's trough as a half pipe, a crest, the edges it will not cross, a fall, snow, ice, home again.
Step 'skate' {
$skateLog=Join-Path $evidence ('verify-skate-'+(Get-Date -Format 'yyyyMMdd-HHmmss')+'.log')
$skateProcess=Start-Game @('-ChuckChultTest','-ChuckSkateTest','-windowed','-ResX=1280','-ResY=720',('-abslog="'+$skateLog+'"'))
if($skateProcess.ExitCode -or !(Select-String -LiteralPath $skateLog -Pattern 'CHUCK_SKATE_TEST failures=0 skates=23 ' -Quiet)) {
    throw "Sand skate verification failed. Inspect $skateLog"
}
}
# (2027-01-01) The canyons' lone raven (DesertRaven.cpp): every canyon known; over he comes, wheels, calls and goes.
Step 'raven' {
$ravenLog=Join-Path $evidence ('verify-raven-'+(Get-Date -Format 'yyyyMMdd-HHmmss')+'.log')
$ravenProcess=Start-Game @('-ChuckChultTest','-ChuckRavenTest','-windowed','-ResX=1280','-ResY=720',('-abslog="'+$ravenLog+'"'))
if($ravenProcess.ExitCode -or !(Select-String -LiteralPath $ravenLog -Pattern 'CHUCK_RAVEN_TEST_COMPLETE failures=0 canyons=6 visits=1 ' -Quiet)) {
    throw "Raven verification failed. Inspect $ravenLog"
}
}
# (2027-01-01) The help text's three amounts (ChuckTips.h): every place found, no names he could not know, every line fits.
Step 'tips' {
$tipsLog=Join-Path $evidence ('verify-tips-'+(Get-Date -Format 'yyyyMMdd-HHmmss')+'.log')
$tipsProcess=Start-Game @('-ChuckChultTest','-ChuckTipsReview','-windowed','-ResX=1280','-ResY=720',('-abslog="'+$tipsLog+'"'))
if($tipsProcess.ExitCode -or !(Test-AtLeast $tipsLog 'CHUCK_TIPS_REVIEW_COMPLETE failures=0 tips=(?<tips>\d+) essential=(?<essential>\d+) places=(?<places>\d+) drawn=\d+ misfits=0 bad=0' @{tips=130;essential=13;places=95})) {
    throw "Help text verification failed. Inspect $tipsLog"
}
}
# (2026-12-29) The Crossroads trio's three recordings in their order and Zephyros' muttering (FeyVoiceTest.cpp).
Step 'feyVoices' {
$feyVoiceLog=Join-Path $evidence ('verify-fey-voices-'+(Get-Date -Format 'yyyyMMdd-HHmmss')+'.log')
$feyVoiceProcess=Start-Game @('-ChuckChultTest','-ChuckFeyVoiceTest','-windowed','-ResX=1280','-ResY=720',('-abslog="'+$feyVoiceLog+'"'))
if($feyVoiceProcess.ExitCode -or !(Select-String -LiteralPath $feyVoiceLog -Pattern 'CHUCK_FEY_VOICE_TEST failures=0 talks=5 mutters=2' -Quiet)) {
    throw "Feywild voices verification failed. Inspect $feyVoiceLog"
}
}
# (2026-12-08) Zephyros' throw into the rainy city (CityThrow.h): from his desk through the whole scene to the night street,
# playable by the curbside bin, Sanity whole, the rain falling, and a few steps under his own control (CityTest.cpp).
Step 'cityThrow' {
$cityLog=Join-Path $evidence ('verify-city-throw-'+(Get-Date -Format 'yyyyMMdd-HHmmss')+'.log')
$cityProcess=Start-Game @('-ChuckChultTest','-ChuckCityThrowTest','-windowed','-ResX=1280','-ResY=720',('-abslog="'+$cityLog+'"'))
if($cityProcess.ExitCode -or
   !(Select-String -LiteralPath $cityLog -Pattern 'CHUCK_CITY_THROW_END at=58\.[0-9]+ skipped=0 hit=1 landed=1 vanished=1 summoned=1 exhales=2 ' -Quiet) -or
   !(Select-String -LiteralPath $cityLog -Pattern 'CHUCK_CITY_THROW_TEST talk ok=1 wind=0\.00 lines=22 ' -Quiet) -or
   !(Select-String -LiteralPath $cityLog -Pattern 'CHUCK_CITY_THROW_TEST failures=0 handoff=1 walked=[0-9]+ music_region=60 ' -Quiet)) {
    throw "City throw verification failed. Inspect $cityLog"
}
}
# (2026-12-08) The night city's layout (CITY.md): each spot on the ground with its own respawn, the build complete, and a
# fire-escape ladder climbed from the sidewalk onto its landing (CityTest.cpp ReviewCityTour). (65 ladders since the sewer shaft, 2026-12-09.)
Step 'cityTour' {
$tourLog=Join-Path $evidence ('verify-city-tour-'+(Get-Date -Format 'yyyyMMdd-HHmmss')+'.log')
$tourProcess=Start-Game @('-ChuckChultTest','-ChuckCityTourTest','-windowed','-ResX=1280','-ResY=720',('-abslog="'+$tourLog+'"'))
if($tourProcess.ExitCode -or
   (@(Select-String -LiteralPath $tourLog -Pattern 'CHUCK_CITY_TOUR_SPOT key=\w+ pass=1 ').Count -lt 6) -or
   (Select-String -LiteralPath $tourLog -Pattern 'CHUCK_CITY_TOUR_SPOT key=\w+ pass=0 ' -Quiet) -or
   !(Test-AtLeast $tourLog 'CHUCK_CITY_TOUR_BUILD lots=(?<lots>\d+) ladders=(?<ladders>\d+) .* missing=0' @{lots=80;ladders=65}) -or
   !(Select-String -LiteralPath $tourLog -Pattern 'CHUCK_CITY_TOUR_TEST failures=0 ladder_grab=1 ladder_top=1 ' -Quiet)) {
    throw "Night city tour verification failed. Inspect $tourLog"
}
}
# (2026-12-08) The night city's summits (CITY.md "Summits"): each one's last climb to its top, and the Art Deco tower's
# first chimney climbed by wall jumps (CityTest.cpp ReviewCitySummits).
Step 'citySummit' {
$summitLog=Join-Path $evidence ('verify-city-summit-'+(Get-Date -Format 'yyyyMMdd-HHmmss')+'.log')
$summitProcess=Start-Game @('-ChuckChultTest','-ChuckCitySummitTest','-windowed','-ResX=1280','-ResY=720',('-abslog="'+$summitLog+'"'))
if($summitProcess.ExitCode -or
   !(Select-String -LiteralPath $summitLog -Pattern 'CHUCK_CITY_SUMMIT_TEST failures=0 summits=(9|\d\d+) reached=\1 chimney=1' -Quiet)) {
    throw "Night city summit verification failed. Inspect $summitLog"
}
}
# (2026-12-09) The night city's raccoons (CityRaccoon.h): placed, a bite after the tell, three slashes, the climb onto a
# dumpster after him, and all home and alive again when he dies (CityTest.cpp ReviewCityRaccoons).
Step 'cityRaccoon' {
$raccoonLog=Join-Path $evidence ('verify-city-raccoon-'+(Get-Date -Format 'yyyyMMdd-HHmmss')+'.log')
$raccoonProcess=Start-Game @('-ChuckChultTest','-ChuckCityRaccoonTest','-windowed','-ResX=1280','-ResY=720',('-abslog="'+$raccoonLog+'"'))
if($raccoonProcess.ExitCode -or
   !(Test-AtLeast $raccoonLog 'CHUCK_CITY_RACCOON_TEST failures=0 placed=(?<placed>\d+) bitten=1 windup=1 killed=1 climbed=1 reset=1' @{placed=8})) {
    throw "Night city raccoon verification failed. Inspect $raccoonLog"
}
}
# (2026-12-09) The highway's traffic (CityTraffic.h): eight lanes moving, every lane's gaps fair, a hit that sounds the horn,
# throws him clear and costs two Sanity (CityTest.cpp ReviewCityTraffic). (2026-12-12) The day avenue's four lanes too: moving,
# a car going down into the Astral at D1's end, a hit that throws him onto the sidewalk.
Step 'cityTraffic' {
$trafficLog=Join-Path $evidence ('verify-city-traffic-'+(Get-Date -Format 'yyyyMMdd-HHmmss')+'.log')
$trafficProcess=Start-Game @('-ChuckChultTest','-ChuckCityTrafficTest','-windowed','-ResX=1280','-ResY=720',('-abslog="'+$trafficLog+'"'))
if($trafficProcess.ExitCode -or
   !(Test-AtLeast $trafficLog 'CHUCK_CITY_TRAFFIC_TEST failures=0 lanes=(?<lanes>\d+) vehicles=(?<vehicles>\d+) moving=1 gaps=1 hit=1 thrown=1 clear=1 day_lanes=4 day_moving=1 day_sinks=1 day_hit=1 day_thrown=1 day_clear=1' @{lanes=8;vehicles=66})) {
    throw "Night city traffic verification failed. Inspect $trafficLog"
}
}
# (2026-12-09) The awning bounce (CityAwnings.h): a drop onto a shop awning throws him higher than he fell, higher with
# jump held; up the crates onto the stall and the chain's three wall awnings onto the billboard building's roof.
Step 'cityAwning' {
$awningLog=Join-Path $evidence ('verify-city-awning-'+(Get-Date -Format 'yyyyMMdd-HHmmss')+'.log')
$awningProcess=Start-Game @('-ChuckChultTest','-ChuckCityAwningTest','-windowed','-ResX=1280','-ResY=720',('-abslog="'+$awningLog+'"'))
if($awningProcess.ExitCode -or
   !(Test-AtLeast $awningLog 'CHUCK_CITY_AWNING_TEST failures=0 sheets=(?<sheets>\d+) bounce=1 higher=1 held=1 crates=1 stall=1 chain=(\d+) of=\1 roof=1 sag=1' @{sheets=16})) {
    throw "Night city awning verification failed. Inspect $awningLog"
}
# (2027-01-01) a struck sheet's far edge once had no number for its height, and the whole cloth went for the bounce
if(Select-String -LiteralPath $awningLog -Pattern 'NaNs found on Bounds' -Quiet) { throw "An awning's sheet lost its shape as it bounced. Inspect $awningLog" }
}
Step 'citySewer' {
$sewerLog=Join-Path $evidence ('verify-city-sewer-'+(Get-Date -Format 'yyyyMMdd-HHmmss')+'.log')
$sewerProcess=Start-Game @('-ChuckChultTest','-ChuckCitySewerTest','-windowed','-ResX=1280','-ResY=720',('-abslog="'+$sewerLog+'"'))
if($sewerProcess.ExitCode -or
   !(Select-String -LiteralPath $sewerLog -Pattern 'CHUCK_CITY_SEWER_TEST failures=0 cigarettes=1 hung=1 dropped=1 below=1 alive=1 climbed=1' -Quiet)) {
    throw "Night city sewer entrance verification failed. Inspect $sewerLog"
}
}
Step 'citySewerWalk' {
$walkLog=Join-Path $evidence ('verify-city-sewer-walk-'+(Get-Date -Format 'yyyyMMdd-HHmmss')+'.log')
$walkProcess=Start-Game @('-ChuckChultTest','-ChuckCitySewerWalkTest','-windowed','-ResX=1280','-ResY=720',('-abslog="'+$walkLog+'"'))
if($walkProcess.ExitCode -or
   !(Select-String -LiteralPath $walkLog -Pattern 'CHUCK_CITY_SEWER_WALK_TEST failures=0 reached=(\d+) of=\1 rats=\d+ music=1 swallowed=1 reformed=1' -Quiet) -or
   !(Test-AtLeast $walkLog 'CHUCK_CITY_SEWER_START route=(\d+) rats=(\d+)' @{1=19;2=10})) {
    throw "City sewer walk verification failed. Inspect $walkLog"
}
}
# (2026-12-10, CITY.md S3) The toxic works: the ramp, the sludge channels, the cistern's jumps at a run, the sludge's slowing
# and burns, and a fall into the Astral re-forming him at the cistern's spot.
Step 'citySewerToxic' {
$toxicLog=Join-Path $evidence ('verify-city-sewer-toxic-'+(Get-Date -Format 'yyyyMMdd-HHmmss')+'.log')
$toxicProcess=Start-Game @('-ChuckChultTest','-ChuckCityToxicTest','-windowed','-ResX=1280','-ResY=720',('-abslog="'+$toxicLog+'"'))
if($toxicProcess.ExitCode -or
   !(Select-String -LiteralPath $toxicLog -Pattern 'CHUCK_CITY_TOXIC_TEST failures=0 reached=(\d+) of=\1 jumps=\d+ sludge_slow=1 burns=[1-9]\d* fell=1 reformed=1' -Quiet) -or
   !(Test-AtLeast $toxicLog 'CHUCK_CITY_TOXIC_START route=(\d+) jumps=(\d+)' @{1=29;2=20})) {
    throw "City sewer toxic works verification failed. Inspect $toxicLog"
}
}
# (2026-12-10, the look pass) Every fire escape's roof ladder from its top landing, and eight escapes climbed whole (street,
# drop ladder, every stair, the walk to the roof ladder, the roof); the dressing's counts (neon, trees, tags, steam).
Step 'cityEscape' {
$roofLog=Join-Path $evidence ('verify-city-roof-'+(Get-Date -Format 'yyyyMMdd-HHmmss')+'.log')
$roofProcess=Start-Game @('-ChuckChultTest','-ChuckCityRoofTest','-windowed','-ResX=1280','-ResY=720',('-abslog="'+$roofLog+'"'))
if($roofProcess.ExitCode -or
   !(Select-String -LiteralPath $roofLog -Pattern 'CHUCK_CITY_ROOF_TEST failures=0 tried=(\d+) reached=\1' -Quiet) -or
   !(Test-AtLeast $roofLog 'CHUCK_CITY_ROOF_TEST failures=0 tried=(\d+)' @{1=30}) -or
   !(Test-AtLeast $roofLog 'CHUCK_CITY_DRESSING neon=(\d+) pictures=\d+ trees=(\d+) tags=(\d+) steam=(\d+)' @{1=30;2=40;3=60;4=7})) {
    throw "City roof ladder verification failed. Inspect $roofLog"
}
$escLog=Join-Path $evidence ('verify-city-escape-'+(Get-Date -Format 'yyyyMMdd-HHmmss')+'.log')
$escProcess=Start-Game @('-ChuckChultTest','-ChuckCityEscapeTest','-windowed','-ResX=1280','-ResY=720',('-abslog="'+$escLog+'"'))
if($escProcess.ExitCode -or
   !(Select-String -LiteralPath $escLog -Pattern 'CHUCK_CITY_ESCAPE_TEST failures=0 tried=8 reached=8' -Quiet)) {
    throw "City fire escape verification failed. Inspect $escLog"
}
}
# (2026-12-10, CITY.md S4) The alligator's reach: through it over the broken bridge and up the maintenance ladder, across
# the fallen slabs, then the alligator: noticed, its tell, a two-Sanity bite, outrun at a run, given up, killed, reset.
Step 'cityGator' {
$gatorLog=Join-Path $evidence ('verify-city-gator-'+(Get-Date -Format 'yyyyMMdd-HHmmss')+'.log')
$gatorProcess=Start-Game @('-ChuckChultTest','-ChuckCityGatorTest','-windowed','-ResX=1280','-ResY=720',('-abslog="'+$gatorLog+'"'))
if($gatorProcess.ExitCode -or
   !(Select-String -LiteralPath $gatorLog -Pattern 'CHUCK_CITY_GATOR_TEST failures=0 walked=1 climbed=1 stones=1 noticed=1 windup=1 bitten=1 shaken=1 escaped=1 gave_up=1 killed=1 reset=1 music=1' -Quiet) -or
   !(Test-AtLeast $gatorLog 'CHUCK_CITY_GATOR_START route=(\d+) stones=(\d+)' @{1=9;2=6})) {
    throw "City alligator verification failed. Inspect $gatorLog"
}
}
# (2026-12-10) The tricycle in N3's east alley: the prompt, on with F, pedalled at 240 and run at 470 (under the hare's 550)
# with its squeaks, round a turn, off with F, on with a jump at it, off with a roll; back where it stood after his death.
Step 'cityTrike' {
$trikeLog=Join-Path $evidence ('verify-city-trike-'+(Get-Date -Format 'yyyyMMdd-HHmmss')+'.log')
$trikeProcess=Start-Game @('-ChuckChultTest','-ChuckCityTrikeTest','-windowed','-ResX=1280','-ResY=720',('-abslog="'+$trikeLog+'"'))
if($trikeProcess.ExitCode -or
   !(Select-String -LiteralPath $trikeLog -Pattern 'CHUCK_CITY_TRIKE_TEST failures=0 prompt=1 mounted=1 .* off=1 jump_on=1 roll_off=1 reset=1' -Quiet)) {
    throw "City tricycle verification failed. Inspect $trikeLog"
}
}
# (2026-12-13, CITY.md D6 slice 2) The collided street's raptor attack: it starts; over 45 s at least four businessmen taken
# down, men up and running again, no woman taken, at least eight screams, the crowd loops playing; the tricycle ridden
# through it; a raptor mauling a man ignores Chuck, the one by the tear goes for him, and he gets past it unhurt. (Slices 3-4, 2026-12-13:) the T-rex feeds over its man through the
# watch, the police fire (the spinner too, some shots stopped by the street, none hitting him while spared), an officer aims
# at him and fires, the T-rex stays at its kill (2026-12-14, the user: it does not target him), and he walks into the tear.
# (2026-12-14) Dropped into a floating Astral block he dies an Astral death; the day city's own track plays there.
Step 'cityCarnage' {
$carnageLog=Join-Path $evidence ('verify-city-carnage-'+(Get-Date -Format 'yyyyMMdd-HHmmss')+'.log')
$carnageProcess=Start-Game @('-ChuckChultTest','-ChuckCityCarnageTest','-windowed','-ResX=1280','-ResY=720',('-abslog="'+$carnageLog+'"'))
if($carnageProcess.ExitCode -or
   !(Select-String -LiteralPath $carnageLog -Pattern 'CHUCK_CITY_CARNAGE_WATCH ok=1 ' -Quiet) -or
   !(Select-String -LiteralPath $carnageLog -Pattern 'CHUCK_CITY_CARNAGE_IGNORED ok=1 ' -Quiet) -or
   !(Select-String -LiteralPath $carnageLog -Pattern 'CHUCK_CITY_CARNAGE_PAST ok=1 ' -Quiet) -or
   !(Select-String -LiteralPath $carnageLog -Pattern 'CHUCK_CITY_CARNAGE_SLICE3_WATCH rex_ok=1 .* cops_ok=1 ' -Quiet) -or
   !(Select-String -LiteralPath $carnageLog -Pattern 'CHUCK_CITY_FLOATING_ASTRAL blocks=\d+ died=1 roof_safe=1' -Quiet) -or
   !(Select-String -LiteralPath $carnageLog -Pattern 'CHUCK_CITY_CARNAGE_MUSIC region=62' -Quiet) -or
   !(Select-String -LiteralPath $carnageLog -Pattern 'CHUCK_CITY_CARNAGE_TEST failures=0 started=1 .* women_down=0 .* turned_on_him=1 .* rex_back=1 .* tear=1' -Quiet)) {
    throw "City carnage verification failed. Inspect $carnageLog"
}
}
# (2026-12-10, CITY.md "Day city layout") The climb out of the sewer into the day city: S4's lid ladder, the day's light and
# track on D1, (2026-12-11) a run up D2 through the arch into D3's plaza, a fall off D1's west end into the Astral and back
# at the day's spot, still in the day.
Step 'cityDay' {
$dayLog=Join-Path $evidence ('verify-city-day-'+(Get-Date -Format 'yyyyMMdd-HHmmss')+'.log')
$dayProcess=Start-Game @('-ChuckChultTest','-ChuckCityDayTest','-windowed','-ResX=1280','-ResY=720',('-abslog="'+$dayLog+'"'))
if($dayProcess.ExitCode -or
   !(Select-String -LiteralPath $dayLog -Pattern 'CHUCK_CITY_DAY_SHAFT quiet=1 ' -Quiet) -or
   !(Select-String -LiteralPath $dayLog -Pattern 'CHUCK_CITY_DAY_TEST failures=0 climbed=1 day=1 music=1 ground=1 fell=1 back=1 lots=\d+ plaza=1 vista=1 down=1' -Quiet) -or
   !(Test-AtLeast $dayLog 'CHUCK_CITY_DAY_BUILT lots=(\d+) posts=(\d+) trees=(\d+) .* banners=(\d+) arcades=(\d+)' @{1=30;2=25;3=20;4=6;5=3})) {
    throw "City day verification failed. Inspect $dayLog"
}
}
# (2026-12-13, CITY.md building order 5-6) The day city's walking people and officers: the lady in red and the black suits
# round the fountain, Animal Control's net (caught, held four seconds, let go; outrun), the plaza's officer (the light, the
# shot, nothing when he is out of sight).
Step 'cityDayLife' {
$dayLifeLog=Join-Path $evidence ('verify-city-daylife-'+(Get-Date -Format 'yyyyMMdd-HHmmss')+'.log')
$dayLifeProcess=Start-Game @('-ChuckChultTest','-ChuckCityDayLifeTest','-windowed','-ResX=1280','-ResY=720',('-abslog="'+$dayLifeLog+'"'))
if($dayLifeProcess.ExitCode -or
   !(Select-String -LiteralPath $dayLifeLog -Pattern 'CHUCK_CITY_DAYLIFE_PLAZA ok=1 ' -Quiet) -or
   !(Select-String -LiteralPath $dayLifeLog -Pattern 'CHUCK_CITY_DAYLIFE_NET ok=1 ' -Quiet) -or
   !(Select-String -LiteralPath $dayLifeLog -Pattern 'CHUCK_CITY_DAYLIFE_OUTRUN ok=1 ' -Quiet) -or
   !(Select-String -LiteralPath $dayLifeLog -Pattern 'CHUCK_CITY_DAYLIFE_TEST failures=0 net=1 outrun=1 police=1 hidden=1' -Quiet)) {
    throw "City day life verification failed. Inspect $dayLifeLog"
}
}
# (2026-12-11, CITY.md building order 3) D4's scaffolds and rooftop links: every scaffold from the lane or alley to its top
# deck, and the long way up the south-west scaffold and round four roofs over three plank bridges.
Step 'cityQuarter' {
$quarterLog=Join-Path $evidence ('verify-city-quarter-'+(Get-Date -Format 'yyyyMMdd-HHmmss')+'.log')
$quarterProcess=Start-Game @('-ChuckChultTest','-ChuckCityEscapeTest','-ChuckEscapeDay','-windowed','-ResX=1280','-ResY=720',('-abslog="'+$quarterLog+'"'))
if($quarterProcess.ExitCode -or
   !(Select-String -LiteralPath $quarterLog -Pattern 'CHUCK_CITY_ESCAPE_TEST failures=0 tried=(\d+) reached=\1' -Quiet) -or
   !(Test-AtLeast $quarterLog 'CHUCK_CITY_ESCAPE_TEST failures=0 tried=(\d+)' @{1=6}) -or
   !(Select-String -LiteralPath $quarterLog -Pattern 'CHUCK_CITY_ESCAPE route=\d+ reached=1 .*chains=[2-9]' -Quiet) -or
   !(Test-AtLeast $quarterLog 'CHUCK_CITY_DAY_BUILT .* scaffolds=(\d+) links=(\d+) routes=\d+ cranes=(\d+)' @{1=4;2=3;3=1})) {
    throw "City scaffold quarter verification failed. Inspect $quarterLog"
}
}
# (2026-12-13) The overpass and the day city's high points (CityHeights.cpp), each from the street to its end: the broken road's
# leaps, girders, wall run and adrift slabs to its gantry; the clock tower; the statue's column; the glass tower by its
# cradle; the tallest tower by its hoist and the climb over it; and the overpass' two respawn spots.
Step 'cityHigh' {
$highLog=Join-Path $evidence ('verify-city-high-'+(Get-Date -Format 'yyyyMMdd-HHmmss')+'.log')
$highProcess=Start-Game @('-ChuckChultTest','-ChuckCityEscapeTest','-ChuckEscapeHigh','-windowed','-ResX=1280','-ResY=720',('-abslog="'+$highLog+'"'))
if($highProcess.ExitCode -or
   !(Select-String -LiteralPath $highLog -Pattern 'CHUCK_CITY_ESCAPE_TEST failures=0 tried=([5-9]) reached=\1 done=1 high=\d+ rides=[2-9]' -Quiet) -or
   !(Test-AtLeast $highLog 'CHUCK_CITY_HEIGHTS routes=(\d+) summits=(\d+) lifts=(\d+) missing=0' @{1=5;2=9;3=2}) -or
   !(Select-String -LiteralPath $highLog -Pattern 'CHUCK_CITY_INTERCHANGE cars=3 route=\d+ crumbles=8 arms=11' -Quiet)) {
    throw "City overpass and high points verification failed. Inspect $highLog"
}
}
# (2026-12-14) The cabin: from the collided street's tear through the burnt fir, up the drive, over the porches and through the
# room, round the fire, the shed and the side; its six spots; off the Astral's side and back to a spot.
Step 'cabin' {
$cabinLog=Join-Path $evidence ('verify-cabin-'+(Get-Date -Format 'yyyyMMdd-HHmmss')+'.log')
$cabinProcess=Start-Game @('-ChuckChultTest','-ChuckCabinTest','-windowed','-ResX=1280','-ResY=720',('-abslog="'+$cabinLog+'"'))
if($cabinProcess.ExitCode -or
   !(Select-String -LiteralPath $cabinLog -Pattern 'CHUCK_CABIN_TEST failures=0 reached=(2\d|[3-9]\d) spots=([6-9]|\d\d) .*fell=1 back=1 music_region=70 .*missing=0 .*acting=1 walls=5 hidden=1 show_saves=[1-9]\d* show_deaths=0 whole_open=1 one_track=1 nod_after=1 awaken=1 gap_falls=\d+ portal_through=[1-9] .*arrival=1 arrival_ground=1 arrival_music=1' -Quiet)) {
    throw "Cabin verification failed. Inspect $cabinLog"
}
}
# (2026-12-16) The Collided Desert, slice 1: out of the portal onto the arrival dune's slipface and down it; the sightline audit
# (from every 3 m of the opening area's sand, at his eye and the camera's, none of the collision's or the Astral's marks shows);
# from the hub out to the camp's canyon, the oasis cove, the ruins' pan and through the slot canyon east.
# (2026-12-18) the sand in motion too: his steps' dust and prints, a landing's and the slide's sand, the wind's sheets (sand_fx).
# (2026-12-19) E3: built, over the rift's four sod islands, the cap's bounce onto the butte, the far bank; redcaps on their turf; a fall into the rift.
Step 'desert' {
$desertLog=Join-Path $evidence ('verify-desert-'+(Get-Date -Format 'yyyyMMdd-HHmmss')+'.log')
$desertProcess=Start-Game @('-ChuckChultTest','-ChuckDesertTest','-windowed','-ResX=1280','-ResY=720',('-abslog="'+$desertLog+'"'))
if (!(Select-String -LiteralPath $desertLog -Pattern 'CHUCK_DESERT_TEST failures=0 .* e4_hops=4 e4_wall=1 e4_shimmy=1 e4_devils=4 e4_cross=1 e4_lava=1 e4_ok=1' -Quiet)) {
    throw "Desert Phlegethos crossing or lava recovery failed. Inspect $desertLog"
}
# (2026-12-24) a tick dependency loop warns every frame (a 22 MB log, the tests still passing)
if (Select-String -LiteralPath $desertLog -Pattern 'because it would form a cycle' -Quiet) { throw "Desert tick dependency loop. Inspect $desertLog" }
# (2026-12-22) E5: the courtyard built, the knights walk their rounds, one comes for him, a scratch skids off; in at the gate, up the
# banner, the walls and a tower, along the ship's yard over the tear, the deck, down the sail; a fall off the yard back on the battlements.
if (!(Select-String -LiteralPath $desertLog -Pattern 'CHUCK_DESERT_TEST failures=0 .* veil_regions=8 .* e5_knights=5 .* e5_climbs=2 e5_patrol=[45] e5_strides=[45] e5_notice=1 e5_chase_legs=\d+ e5_scratch_immune=1 e5_floored=1 e5_run_through=1 e5_back=1 e5_no_throw=1 e5_sword_clear=\d+ e5_banner=1 e5_walls=1 e5_spar=1 e5_sail=1 e5_down=1 e5_cross=1 e5_spar_fall=1 e5_ok=1 .*e6_built=1 .*e6_snowfall=1 e6_climb=1 e6_slide=1 .*e6_dragon=1 .*e6_quick=1 .*e6_long=1 .*longer=1 e6_ok=1 e7_built=1 e7_life=6 e7_pass=1 e7_hops=5 e7_wall=1 e7_climb=1 e7_vines=1 .*e7_bounce=1 e7_line=1 e7_back=1 e7_fall=1 e7_lava=1 e7_ok=1 e8_built=1 e8_causeway=1 e8_turn=1 turn_slip=\d+\.\d e8_carry=1 slip=\d+\.\d e8_adrift=1 e8_wind=1 e8_wall=1 e8_leaf=1 e8_leap=1 e8_last=1 e8_line=1 e8_climb=1 e8_grove=1 e8_deck=1 e8_fall=1 e8_short=1 e8_ok=1' -Quiet)) {
    throw "Desert courtyard (E5), frozen world (E6) or nine worlds (E7) crossing failed. Inspect $desertLog"
}
if($desertProcess.ExitCode -or
   !(Select-String -LiteralPath $desertLog -Pattern 'CHUCK_DESERT_TEST failures=0 samples=([3-9]\d{3}|\d{5}) lines=\d+ seen=0 slide=\d+\.\d reached=4 mesas=([2-9]\d\d) triangles=\d+ missing=0 .* plumes=1 crests=\d+ plumes_made=\d+ motes_made=\d+ wind_on=1 .* sand_fx=1 sand_steps=\d+ prints=\d+ sand_landings=[1-9]\d* slide_sprays=[1-9]\d* drift=[1-9]\d* .* sand_missing=0 .* tents=3 fires=4 palms=(2[4-9]|3\d) .* orcs=7 skeletons=10 sacks=10 .* chests=1 sack_split=1 chest_open=1 orc_notice=1 .* orc_down=1 .* skeleton_notice=1 .* pool_wade=1 .* e1_built=1 .* e1_cross=1 .* rain_on=1 rain_shown=\d+ rain_out=0 rain_heard=1 rain_away=0 tear_fall=1 .*e2_built=1 .*snakes=8 .*e2_cross=1 .*scar_fall=1 .*e3_built=1 .*redcaps=6 .*e3_leap=1 .*e3_cross=1 redcaps_ground=7/7 rift_fall=1' -Quiet)) {
    throw "Desert verification failed. Inspect $desertLog"
}
}
# (2026-12-30) an orc's weapon stroke: axe, club and a front hit land and fling him, a sidestep is missed; left alone they choose it often.
Step 'desertOrc' {
$orcLog=Join-Path $evidence ('verify-desert-orc-'+(Get-Date -Format 'yyyyMMdd-HHmmss')+'.log')
$orcProcess=Start-Game @('-ChuckChultTest','-ChuckDesertTest','-ChuckDesertOrc','-windowed','-ResX=1280','-ResY=720',('-abslog="'+$orcLog+'"'))
if($orcProcess.ExitCode -or !(Select-String -LiteralPath $orcLog -Pattern 'CHUCK_DESERT_TEST failures=0 ' -Quiet)) { throw "An orc's weapon stroke failed. Inspect $orcLog" }
}
# (2026-12-30) the joins between the desert's grounds: no more slits or places the eye gets under than the reviewed ones.
Step 'desertGaps' {
$gapsLog=Join-Path $evidence ('verify-desert-gaps-'+(Get-Date -Format 'yyyyMMdd-HHmmss')+'.log')
$gapsProcess=Start-Game @('-ChuckChultTest','-ChuckDesertTest','-ChuckDesertGaps','-windowed','-ResX=1280','-ResY=720',('-abslog="'+$gapsLog+'"'))
if($gapsProcess.ExitCode -or !(Select-String -LiteralPath $gapsLog -Pattern 'CHUCK_DESERT_TEST failures=0 ' -Quiet) -or !(Select-String -LiteralPath $gapsLog -Pattern 'CHUCK_DESERT_UNDERS n=\d+ .*skirts=\d{4,}' -Quiet)) { throw "The desert's joins have opened. Inspect $gapsLog" }
}
# (2026-12-25) the last fight's floor: his foot starts its clock; the west goes to the Sea, the east to the rift (never what is under him,
# nor the heroes' shelf), then the worlds change over; the orcs come, one costs him a point; a death does not turn the clock back.
# Then the blast takes him: the flight with all nine worlds, each gone by its end, and the docks loaded afresh, as clean as the first time.
Step 'desertTrio' {
$trioLog=Join-Path $evidence ('verify-desert-trio-'+(Get-Date -Format 'yyyyMMdd-HHmmss')+'.log')
$trioProcess=Start-Game @('-ChuckChultTest','-ChuckDesertTest','-ChuckDesertTrio','-windowed','-ResX=1280','-ResY=720',('-abslog="'+$trioLog+'"'))
if($trioProcess.ExitCode -or
   !(Select-String -LiteralPath $trioLog -Pattern 'CHUCK_DESERT_TEST failures=0 .* missing=0 .* trio_built=1 trio_start=1 trio_touch=1 trio_front=1 trio_death=1 trio_rift=1 siege_burnt_him=1 siege_dodge=1 trio_shelf=1 trio_taken=1 trio_churn=1 trio_fight=1 trio_hold=1 .* siege_ok=1 .* trio_again=1 trio_blast=1 trio_ok=1' -Quiet) -or
   !(Select-String -LiteralPath $trioLog -Pattern 'CHUCK_MUSIC_REGION desert_trio=1 score=1' -Quiet) -or
   !(Select-String -LiteralPath $trioLog -Pattern 'CHUCK_DESERT_TRIO_TALK_DONE said=30 of=30 heard=30 ' -Quiet) -or
   !(Select-String -LiteralPath $trioLog -Pattern 'CHUCK_DESERT_RED_DRAGON_HEARD roars=[1-9]\d* growls=[1-9]\d* intakes=[1-9]\d* bursts=[1-9]\d* tails=[1-9]\d* flybys=[1-9]\d* landings=[1-9]\d* spits=[1-9]\d* wings=[1-9]' -Quiet) -or   # (2026-12-31) its own sounds
   !(Select-String -LiteralPath $trioLog -Pattern 'CHUCK_DESERT_BLAST_FLIGHT pieces=162 worlds=9 ' -Quiet) -or
   !(Select-String -LiteralPath $trioLog -Pattern 'CHUCK_DESERT_BLAST_END .* skipped=0 pieces=162 left=0 .* mended=2 films=(\d+)/\1 late=0 missing=0 song=1' -Quiet) -or
   !(Select-String -LiteralPath $trioLog -Pattern 'CHUCK_DOCKS_RETURN_START skipped=0 .* song=1 ' -Quiet) -or
   !(Select-String -LiteralPath $trioLog -Pattern 'CHUCK_DOCKS_RETURN_TEST failures=0 ' -Quiet)) {
    throw "The desert's last fight, the blast or the return to the docks failed. Inspect $trioLog"
}
$blastLog=Join-Path $evidence ('verify-desert-blast-skip-'+(Get-Date -Format 'yyyyMMdd-HHmmss')+'.log')
$blastProcess=Start-Game @('-ChuckChultTest','-ChuckDesertTest','-ChuckDesertBlast','-ChuckBlastSkip','-windowed','-ResX=1280','-ResY=720',('-abslog="'+$blastLog+'"'))
if($blastProcess.ExitCode -or
   !(Select-String -LiteralPath $blastLog -Pattern 'CHUCK_DESERT_BLAST_END .* skipped=1 ' -Quiet) -or
   !(Select-String -LiteralPath $blastLog -Pattern 'CHUCK_DOCKS_RETURN_TEST failures=0 ' -Quiet)) {
    throw "Skipping the desert's blast failed. Inspect $blastLog"
}
}
# (2026-12-12) The sewer's storm drain: the run from the reach to the manhole's landing (three chained wall runs over the
# Astral, the steam main, the catwalk, the gates, the 9.7 m chimney) with its traps held, then each trap tried on him (a
# steam jet and a gate stood under hurt him; rolled under a dropping gate he comes out unhurt); every death point along it
# respawns at its own spot (the user's bucket is gone, 2026-12-12).
Step 'citySewerRun' {
$sewerRunLog=Join-Path $evidence ('verify-city-sewer-run-'+(Get-Date -Format 'yyyyMMdd-HHmmss')+'.log')
$sewerRunProcess=Start-Game @('-ChuckChultTest','-ChuckCityEscapeTest','-ChuckEscapeSewer','-windowed','-ResX=1280','-ResY=720',('-abslog="'+$sewerRunLog+'"'))
if($sewerRunProcess.ExitCode -or
   !(Select-String -LiteralPath $sewerRunLog -Pattern 'CHUCK_CITY_ESCAPE_TEST failures=0 tried=1 reached=1 done=1 probes_failed=0' -Quiet) -or
   !(Select-String -LiteralPath $sewerRunLog -Pattern 'CHUCK_CITY_ESCAPE route=\d+ reached=1 .*chains=[1-9]' -Quiet) -or
   !(Select-String -LiteralPath $sewerRunLog -Pattern 'CHUCK_CITY_ESCAPE_TEST failures=0 .* spots=7/7 wet_air=0' -Quiet) -or
   !(Test-AtLeast $sewerRunLog 'CHUCK_CITY_SEWER_RUN pits=(\d+) vents=(\d+) gates=(\d+)' @{1=3;2=5;3=2})) {
    throw "City sewer run verification failed. Inspect $sewerRunLog"
}
}
# (2026-12-12, the user's D6 approach) The crane's golden-leaf leap: on the leaf, off the counter-jib's end he lands on the
# collided street's landing building; without it he falls short into the Astral and comes back on the building site's side.
Step 'cityCraneLeap' {
$leapLog=Join-Path $evidence ('verify-city-crane-leap-'+(Get-Date -Format 'yyyyMMdd-HHmmss')+'.log')
$leapProcess=Start-Game @('-ChuckChultTest','-ChuckCityEscapeTest','-ChuckEscapeLeap','-windowed','-ResX=1280','-ResY=720',('-abslog="'+$leapLog+'"'))
$noLeafLog=Join-Path $evidence ('verify-city-crane-noleaf-'+(Get-Date -Format 'yyyyMMdd-HHmmss')+'.log')
$noLeafProcess=Start-Game @('-ChuckChultTest','-ChuckCityEscapeTest','-ChuckEscapeLeap','-ChuckLeapNoLeaf','-windowed','-ResX=1280','-ResY=720',('-abslog="'+$noLeafLog+'"'))
if($leapProcess.ExitCode -or $noLeafProcess.ExitCode -or
   !(Select-String -LiteralPath $leapLog -Pattern 'CHUCK_CITY_ESCAPE_TEST failures=0 tried=1 reached=1 done=1 leaps=1 landings=1' -Quiet) -or
   !(Select-String -LiteralPath $leapLog -Pattern 'CHUCK_CITY_COLLIDED_BUILT breaches=2 chult=1' -Quiet) -or
   !(Select-String -LiteralPath $noLeafLog -Pattern 'CHUCK_CITY_ESCAPE_TEST failures=0 .*noleaf=1 ok=1 leaps=0 landings=0' -Quiet)) {
    throw "City crane leap verification failed. Inspect $leapLog and $noLeafLog"
}
}
Step 'phleg' {
$phlegLog=Join-Path $evidence ('verify-phlegethos-'+(Get-Date -Format 'yyyyMMdd-HHmmss')+'.log')
$phlegProcess=Start-Game @('-ChuckChultTest','-ChuckPhlegethosTest','-windowed','-ResX=1280','-ResY=720',('-abslog="'+$phlegLog+'"'))
if($phlegProcess.ExitCode -or !(Select-String -LiteralPath $phlegLog -Pattern 'CHUCK_PHLEGETHOS_BUILD pass=1 missing=0' -Quiet) -or
   !(Select-String -LiteralPath $phlegLog -Pattern 'CHUCK_PHLEGETHOS_TEST failures=0 passed=23 ' -Quiet)) {
    throw "Phlegethos verification failed. Inspect $phlegLog"
}
}
# Props (Claude, 2026-10-27; docs/CHULT-PROP-AUDIT.md): every tree's foot on its ground (none over a drop), the fallen
# logs solid and on the ground, no jar or urn inside the masonry; then the see-through undergrowth round Chuck.
Step 'prop' {
$propLog=Join-Path $evidence ('verify-chult-props-'+(Get-Date -Format 'yyyyMMdd-HHmmss')+'.log')
$propProcess=Start-Game @('-ChuckChultTest','-ChuckPropAudit','-windowed','-ResX=1280','-ResY=720',('-abslog="'+$propLog+'"'))
if($propProcess.ExitCode -or !(Select-String -LiteralPath $propLog -Pattern 'CHUCK_CHULT_GROUNDING trees=[1-9]' -Quiet) -or
   !(Select-String -LiteralPath $propLog -Pattern 'CHUCK_PROP_AUDIT_COUNTS .*floating_trees=0 .*ledge_trees=0 logs=2 logs_walk_through=0 logs_floating=0 .*jars_in_stone=0 jars_floating=0 jars_touching=0' -Quiet) -or
   !(Select-String -LiteralPath $propLog -Pattern 'CHUCK_PROP_AUDIT failures=0 ' -Quiet)) {
    throw "Chult prop audit failed. Inspect $propLog"
}
}
Step 'fade' {
$fadeLog=Join-Path $evidence ('verify-foliage-fade-'+(Get-Date -Format 'yyyyMMdd-HHmmss')+'.log')
$fadeProcess=Start-Game @('-ChuckChultTest','-ChuckFoliageFadeReview','-windowed','-ResX=1280','-ResY=720',('-abslog="'+$fadeLog+'"'))
if($fadeProcess.ExitCode -or !(Select-String -LiteralPath $fadeLog -Pattern 'CHUCK_FOLIAGE_FADE_REVIEW failures=0 collection=1 strength_on=1.00' -Quiet)) {
    throw "Foliage fade verification failed. Inspect $fadeLog"
}
}
# The jungle wreck (Claude, 2026-10-18): cooked views, then the real character walks the road
# past it, drops in at the breach and climbs out over the deck, walks into the cabin and into a rupture.
Step 'wreck' {
$wreckLog=Join-Path $evidence ('verify-chult-wreck-'+(Get-Date -Format 'yyyyMMdd-HHmmss')+'.log')
$wreckProcess=Start-Game @('-ChuckChultTest','-ChuckWreckReview','-windowed','-ResX=1280','-ResY=720',('-abslog="'+$wreckLog+'"'))
if($wreckProcess.ExitCode -or !(Select-String -LiteralPath $wreckLog -Pattern 'CHUCK_CHULT_WRECK_CHECK failures=0 ' -Quiet) -or
   !(Select-String -LiteralPath $wreckLog -Pattern 'CHUCK_CHULT_WRECK_TEST failures=0 legs=4 road=1 hold_loop=1 cabin=1 rupture=1' -Quiet)) {
    throw "Jungle wreck verification failed. Inspect $wreckLog"
}
}
# The macaws (Claude, 2026-10-19): clearance of every flight, stills, then the real character
# crosses the bridge (the flock crosses in view, the pair passes close), runs up to the temple's
# reveal (the flock goes up into the gyre) and stands on the avenue (pairs swoop across his view).
Step 'bird' {
$birdLog=Join-Path $evidence ('verify-chult-birds-'+(Get-Date -Format 'yyyyMMdd-HHmmss')+'.log')
$birdProcess=Start-Game @('-ChuckChultTest','-ChuckBirdReview','-windowed','-ResX=1280','-ResY=720',('-abslog="'+$birdLog+'"'))
if($birdProcess.ExitCode -or !(Select-String -LiteralPath $birdLog -Pattern 'CHUCK_CHULT_BIRDS_CHECK failures=0 birds=48 missing_meshes=0 clearance_hits=0 ' -Quiet) -or
   !(Select-String -LiteralPath $birdLog -Pattern 'CHUCK_CHULT_BIRDS_BRIDGE failures=0 crossed=1 ' -Quiet) -or
   !(Select-String -LiteralPath $birdLog -Pattern 'CHUCK_CHULT_BIRDS_REVEAL failures=0 ' -Quiet) -or
   !(Select-String -LiteralPath $birdLog -Pattern 'CHUCK_CHULT_BIRDS_SWOOPS failures=0 ' -Quiet) -or
   !(Select-String -LiteralPath $birdLog -Pattern 'CHUCK_CHULT_BIRDS_TEST failures=0' -Quiet)) {
    throw "Chult bird verification failed. Inspect $birdLog"
}
}
if (!$NoCapture) { $arguments+='-ChuckCapture' }
if ($NoGroom) { $arguments+='-ChuckNoGroom' }
if ($MotionCapture) {
    $arguments+='-ChuckMotionCapture'
    # Capture speed can change the final frame count. Remove only old generated
    # frame PNGs so a shorter run cannot leave stale frames in the review.
    foreach($view in 0..3) {
        $frames=Join-Path $PackageRoot "Chuck3D\Saved\Screenshots\Windows\Motion\View$view"
        if(Test-Path -LiteralPath $frames) {
            Get-ChildItem -LiteralPath $frames -Filter 'frame*.png' -File | ForEach-Object { Remove-Item -LiteralPath $_.FullName }
        }
    }
}
Step 'demo' {
$demoLog=Join-Path $evidence ('verify-demo-end-'+(Get-Date -Format 'yyyyMMdd-HHmmss')+'.log')
$demoProcess=Start-Game @('-ChuckDemoEndTest','-windowed','-ResX=1280','-ResY=720',('-abslog="'+$demoLog+'"'))
if($demoProcess.ExitCode -or !(Select-String -LiteralPath $demoLog -Pattern 'CHUCK_DEMO_END_TEST failures=0 sky_ends=1 floor_and_astral_continue=1 reset_blocked=1' -Quiet) -or
   !(Select-String -LiteralPath $demoLog -Pattern 'CHUCK_DEMO_SKIP_TEST failures=0 landing=1' -Quiet) -or
   !(Select-String -LiteralPath $demoLog -Pattern 'CHUCK_CHULT_INPUT_TEST failures=0 moved=1 local_reset=1' -Quiet) -or
   (Select-String -LiteralPath $demoLog -Pattern 'CHUCK_CHULT_INPUT_TEST failures=1|Fatal error:' -Quiet)) {
    throw "Cutscene skip, playable landing or local reset verification failed. Inspect $demoLog"
}
}
# The fall to Chult played through (Claude, FallCutscene.h): music and cloud,
# the crash, the astral death and return, two drags, then playable Chult.
Step 'fall' {
$fallLog=Join-Path $evidence ('verify-fall-cutscene-'+(Get-Date -Format 'yyyyMMdd-HHmmss')+'.log')
$fallProcess=Start-Game @('-ChuckFallCutsceneTest','-windowed','-ResX=1280','-ResY=720',('-abslog="'+$fallLog+'"'))
if($fallProcess.ExitCode -or !(Select-String -LiteralPath $fallLog -Pattern 'CHUCK_FALL_CUTSCENE_START .* music=1 wind=1 crashes=3 flap=1 whistle=1 thud=1' -Quiet) -or
   !(Select-String -LiteralPath $fallLog -Pattern 'CHUCK_FALL_CUTSCENE_MUSIC playing=1' -Quiet) -or
   !(Select-String -LiteralPath $fallLog -Pattern 'CHUCK_FALL_CUTSCENE_SCORE at=0\.0' -Quiet) -or
   !(Select-String -LiteralPath $fallLog -Pattern 'CHUCK_FALL_CUTSCENE_END at=4[0-9.]+ skipped=0 landed=1 vanished=1 summoned=1 exhales=2' -Quiet) -or
   !(Select-String -LiteralPath $fallLog -Pattern 'CHUCK_FALL_CUTSCENE_TEST failures=0 landing=1' -Quiet) -or
   !(Select-String -LiteralPath $fallLog -Pattern 'CHUCK_FALL_CUTSCENE_LEAVES after=2 airborne=0 ' -Quiet) -or
   (Select-String -LiteralPath $fallLog -Pattern 'Fatal error:' -Quiet)) {
    throw "Fall-to-Chult cutscene verification failed. Inspect $fallLog"
}
}
Step 'pantry' {
$pantryLog=Join-Path $evidence ('verify-pantry-adjustments-'+(Get-Date -Format 'yyyyMMdd-HHmmss')+'.log')
$pantryArguments=@('-ChuckPantryAdjustmentsTest','-windowed','-ResX=1280','-ResY=720',('-abslog="'+$pantryLog+'"'))
$pantryProcess=Start-Game $pantryArguments
if($pantryProcess.ExitCode -or !(Select-String -LiteralPath $pantryLog -Pattern 'CHUCK_PANTRY_ADJUSTMENTS_CHECK failures=0 oil_rims=6 noncolliding=1 cheese_blocks=1 cellar_talk=0 surface_talk=1' -Quiet)) {
    throw "Cellar talk, oil rims or cheese collision verification failed. Inspect $pantryLog"
}
if(!(Select-String -LiteralPath $pantryLog -Pattern 'CHUCK_PANTRY_ISLAND_CHECK failures=0 floor=1 underfloor_clear=1' -Quiet)) {
    throw "Suspended cellar floor verification failed. Inspect $pantryLog"
}
}
Step 'leap' {
$leapLog=Join-Path $evidence ('verify-leap-rift-'+(Get-Date -Format 'yyyyMMdd-HHmmss')+'.log')
$leapArguments=@('-ChuckLeapRiftTest','-windowed','-ResX=1280','-ResY=720',('-abslog="'+$leapLog+'"'))
if (!$NoCapture) { $leapArguments+='-ChuckLeapRiftMotionCapture' }
$leapProcess=Start-Game $leapArguments
if ($leapProcess.ExitCode -or !(Select-String -LiteralPath $leapLog -Pattern 'CHUCK_LEAPRIFT_TEST_COMPLETE failures=0 trials=6 sprint=1 ordinary=3 wall_assisted=2 bypass_allowed=1' -Quiet)) {
    throw "Astral floor gap traversal verification failed. Inspect $leapLog"
}
}
# Lamp alleys (user 2026-10-09): chimney climbs caught at the eave and pulled up
# onto each alley's roof, a wall jump caught by a lantern ring, brachiation down
# the alley and back, and a kick off a ring into a chimney climb to the roof.
Step 'swing' {
$swingLog=Join-Path $evidence ('verify-lamp-swing-'+(Get-Date -Format 'yyyyMMdd-HHmmss')+'.log')
$swingArguments=@('-ChuckLampSwingTest','-windowed','-ResX=1280','-ResY=720',('-abslog="'+$swingLog+'"'))
$swingProcess=Start-Game $swingArguments
if ($swingProcess.ExitCode -or !(Select-String -LiteralPath $swingLog -Pattern 'CHUCK_LAMPSWING_TEST_COMPLETE failures=0 trials=8 chimneys=3 catch=1 swings=2 kick=1 locked=1' -Quiet)) {
    throw "Lamp-alley climb and brachiation verification failed. Inspect $swingLog"
}
}
# Chult canopy (Claude, 2026-10-13): the real character climbs a liana, catches
# and brachiates all four chains tree to tree (branch-gap leaps, step-down
# dismounts, crotch crossings), reverses, lets go to the ground, climbs down,
# swings out to the tip of every side branch (spur) and back, and follows the
# line of trees into the open ground to its last tree and down its liana; dies
# in a tree, under the line and on the landing loop and comes back in the right place.
Step 'canopy' {
$canopyLog=Join-Path $evidence ('verify-canopy-'+(Get-Date -Format 'yyyyMMdd-HHmmss')+'.log')
$canopyProcess=Start-Game @('-ChuckCanopyTest','-windowed','-ResX=1280','-ResY=720',('-abslog="'+$canopyLog+'"'))
if ($canopyProcess.ExitCode -or !(Select-String -LiteralPath $canopyLog -Pattern 'CHUCK_CANOPY_TEST_COMPLETE failures=0 trials=48 static_failures=0' -Quiet)) {
    throw "Chult canopy brachiation verification failed. Inspect $canopyLog"
}
}
# The giant trees upriver (Claude, 2026-10-15): from the first giant's crotch along
# every chain to the last, stepping down at each, down its liana, deaths in a tree
# and under them returning to the giants' spawn, and out to every spur's tip and back.
Step 'giant' {
$giantLog=Join-Path $evidence ('verify-giant-canopy-'+(Get-Date -Format 'yyyyMMdd-HHmmss')+'.log')
$giantProcess=Start-Game @('-ChuckGiantCanopyTest','-windowed','-ResX=1280','-ResY=720',('-abslog="'+$giantLog+'"'))
if ($giantProcess.ExitCode -or !(Select-String -LiteralPath $giantLog -Pattern 'CHUCK_GIANT_CANOPY_TEST_COMPLETE failures=0 .*static_failures=0 chains=11' -Quiet)) {
    throw "Giant canopy brachiation verification failed. Inspect $giantLog"
}
}
# The giants' T-rex (Claude, 2026-10-15): its loop clear of the trunks, its patrol,
# a roar, chase and the one killing bite with the return to the Giant Trees spawn,
# safe up in a giant while it stalks below, and it staying in its stretch.
Step 'trex' {
$trexLog=Join-Path $evidence ('verify-trex-'+(Get-Date -Format 'yyyyMMdd-HHmmss')+'.log')
$trexProcess=Start-Game @('-ChuckTRexTest','-windowed','-ResX=1280','-ResY=720',('-abslog="'+$trexLog+'"'))
if ($trexProcess.ExitCode -or !(Select-String -LiteralPath $trexLog -Pattern 'CHUCK_TREX_TEST_COMPLETE failures=0 trials=4' -Quiet) -or
    !(Select-String -LiteralPath $trexLog -Pattern 'CHUCK_TREX_ROUTE failures=0 segments=20 liana_exit_safe=1' -Quiet) -or
    !(Select-String -LiteralPath $trexLog -Pattern 'CHUCK_TREX_SOUNDS steps=3 roar=2 snap=1 growl=1' -Quiet) -or
    !(Select-String -LiteralPath $trexLog -Pattern 'CHUCK_TREX_SPAWN .* clips=6 mesh=1' -Quiet)) {
    throw "Chult T-rex verification failed. Inspect $trexLog"
}
}
# The canopy raptor (Claude, 2026-10-14): its round, noticing him, the chase, tell
# and bite, a roll through the tell, escaping up a tree and across a chain over it,
# its territory, a death and the ruin-top return, ten scratches, and its sounds.
Step 'raptor' {
$raptorLog=Join-Path $evidence ('verify-raptor-'+(Get-Date -Format 'yyyyMMdd-HHmmss')+'.log')
$raptorProcess=Start-Game @('-ChuckRaptorTest','-windowed','-ResX=1280','-ResY=720',('-abslog="'+$raptorLog+'"'))
if ($raptorProcess.ExitCode -or !(Select-String -LiteralPath $raptorLog -Pattern 'CHUCK_RAPTOR_TEST_COMPLETE failures=0 trials=8' -Quiet) -or
    !(Select-String -LiteralPath $raptorLog -Pattern 'CHUCK_RAPTOR_ROUTE failures=0 segments=8' -Quiet) -or
    !(Select-String -LiteralPath $raptorLog -Pattern 'CHUCK_RAPTOR_SOUNDS steps=3 hiss=1 snap=2 call=1 death=1' -Quiet) -or
    !(Select-String -LiteralPath $raptorLog -Pattern 'CHUCK_RAPTOR_SPAWN .* clips=6 mesh=1' -Quiet)) {
    throw "Chult raptor verification failed. Inspect $raptorLog"
}
}
# The temple skeletons (Claude, 2026-10-21; docs/CHULT-TEMPLE-SKELETONS.md): the seventeen posts,
# waking and the chase, each attack landing by its bones, a step back and a roll beating the kick,
# a corridor skeleton kept to its gap, none reaching him on the rings, ten scratches and the fall.
# Nine clips since 2026-11-12 (Throw: the grab's pitch by the leg).
Step 'skeleton' {
$skeletonLog=Join-Path $evidence ('verify-skeletons-'+(Get-Date -Format 'yyyyMMdd-HHmmss')+'.log')
$skeletonProcess=Start-Game @('-ChuckSkeletonTest','-windowed','-ResX=1280','-ResY=720',('-abslog="'+$skeletonLog+'"'))
if ($skeletonProcess.ExitCode -or !(Select-String -LiteralPath $skeletonLog -Pattern 'CHUCK_TEMPLE_SKELETON_TEST_COMPLETE failures=0 trials=10' -Quiet) -or
    !(Select-String -LiteralPath $skeletonLog -Pattern 'CHUCK_TEMPLE_SKELETONS spawned=17 of=17 lying=11' -Quiet) -or
    !(Select-String -LiteralPath $skeletonLog -Pattern 'CHUCK_TEMPLE_SKELETON_SPAWN .* clips=9 mesh=1 sounds=16' -Quiet)) {
    throw "Temple skeleton verification failed. Inspect $skeletonLog"
}
}
# The temple snakes (Claude, 2026-10-21; docs/CHULT-TEMPLE-SNAKES.md): twenty coiled in the snake chamber,
# the chase and the crawl keeping to its track, a strike landing, a roll and a step aside beating it,
# one scratch killing, the chamber keeping them.
Step 'snake' {
$snakeLog=Join-Path $evidence ('verify-snakes-'+(Get-Date -Format 'yyyyMMdd-HHmmss')+'.log')
$snakeProcess=Start-Game @('-ChuckSnakeTest','-windowed','-ResX=1280','-ResY=720',('-abslog="'+$snakeLog+'"'))
if ($snakeProcess.ExitCode -or !(Select-String -LiteralPath $snakeLog -Pattern 'CHUCK_TEMPLE_SNAKE_TEST_COMPLETE failures=0 trials=7' -Quiet) -or
    !(Select-String -LiteralPath $snakeLog -Pattern 'CHUCK_TEMPLE_SNAKES spawned=20 of=20' -Quiet) -or
    !(Select-String -LiteralPath $snakeLog -Pattern 'CHUCK_TEMPLE_SNAKE_SPAWN bones=33 .* sounds=12 mesh=1' -Quiet)) {
    throw "Temple snake verification failed. Inspect $snakeLog"
}
}
# The canyon's broken rope bridge (Claude, 2026-10-14): the real character catches
# the first surviving plank, brachiates plank to plank to the far bank and steps
# down, comes back steering with the stick, lets go over the gorge and returns
# to the near bank, and can't stand on a plank; its own score over the bridge.
Step 'bridge' {
$bridgeLog=Join-Path $evidence ('verify-bridge-'+(Get-Date -Format 'yyyyMMdd-HHmmss')+'.log')
$bridgeProcess=Start-Game @('-ChuckBridgeTest','-windowed','-ResX=1280','-ResY=720',('-abslog="'+$bridgeLog+'"'))
if ($bridgeProcess.ExitCode -or !(Select-String -LiteralPath $bridgeLog -Pattern 'CHUCK_BRIDGE_TEST_COMPLETE failures=0 trials=11 static_failures=0 grips=31 music_far=1 music_back=1' -Quiet) -or
    !(Select-String -LiteralPath $bridgeLog -Pattern 'CHUCK_CHULT_BRIDGE_MUSIC_CHECK failures=0 looping=1 playing_after_boundary=1' -Quiet)) {
    throw "Chult bridge brachiation verification failed. Inspect $bridgeLog"
}
}
# Chult's hostile life (Claude, 2026-10-14): fifteen zombies on the landing's side,
# clear of the brachiation trees, idle until he comes near; five raptors on the trees' round.
Step 'life' {
$lifeLog=Join-Path $evidence ('verify-jungle-life-'+(Get-Date -Format 'yyyyMMdd-HHmmss')+'.log')
$lifeProcess=Start-Game @('-ChuckJungleLifeTest','-windowed','-ResX=1280','-ResY=720',('-abslog="'+$lifeLog+'"'))
if ($lifeProcess.ExitCode -or !(Select-String -LiteralPath $lifeLog -Pattern 'CHUCK_CHULT_LIFE_TEST_COMPLETE failures=0' -Quiet) -or
    !(Select-String -LiteralPath $lifeLog -Pattern 'CHUCK_CHULT_LIFE zombies=15 ' -Quiet)) {
    throw "Chult jungle life verification failed. Inspect $lifeLog"
}
}
# (2027-01-02) The lost tiefling at the old road's dead end (ChultTiefling.h): there, on the ground, wandering and at a loss.
Step 'tiefling' {
$tieflingLog=Join-Path $evidence ('verify-tiefling-'+(Get-Date -Format 'yyyyMMdd-HHmmss')+'.log')
$tieflingProcess=Start-Game @('-ChuckTieflingTest','-windowed','-ResX=1280','-ResY=720',('-abslog="'+$tieflingLog+'"'))
if ($tieflingProcess.ExitCode -or !(Select-String -LiteralPath $tieflingLog -Pattern 'CHUCK_TIEFLING_TEST_COMPLETE failures=0 there=1' -Quiet)) {
    throw "Lost tiefling verification failed. Inspect $tieflingLog"
}
}
# The zombie grab (Claude, 2026-10-14; forced every time here, 1 in 4 in play): seized,
# lifted to its face with both hands on him, bitten to zero sanity, gone from its hands,
# summoned back whole at the landing, and it lets go.
Step 'grab' {
$grabLog=Join-Path $evidence ('verify-zombie-grab-'+(Get-Date -Format 'yyyyMMdd-HHmmss')+'.log')
$grabProcess=Start-Game @('-ChuckZombieGrabTest','-windowed','-ResX=1280','-ResY=720',('-abslog="'+$grabLog+'"'))
if ($grabProcess.ExitCode -or !(Select-String -LiteralPath $grabLog -Pattern 'CHUCK_ZOMBIE_GRAB_TEST_COMPLETE failures=0' -Quiet)) {
    throw "Zombie grab verification failed. Inspect $grabLog"
}
}
Step 'interrupt' {
# (2026-12-06) Rolls, jumps, slashes and hits cut into holds and throws: he always ends upright on his feet (ChuckInterruptTest.cpp).
$intLog=Join-Path $evidence ('verify-interrupt-'+(Get-Date -Format 'yyyyMMdd-HHmmss')+'.log')
$intProcess=Start-Game @('-ChuckInterruptTest','-windowed','-ResX=1280','-ResY=720',('-abslog="'+$intLog+'"'))
if ($intProcess.ExitCode -or !(Select-String -LiteralPath $intLog -Pattern 'CHUCK_INTERRUPT_TEST_COMPLETE failures=0' -Quiet)) {
    throw "Interrupt verification failed. Inspect $intLog"
}
}
Step 'body' {
# (2026-12-30, the user: "Chuck's whole body still routinely gets all squiggly") Walks, stops on either paw, turns, jumps, rolls, slashes: no
# joint of his ever leaves its place (ChuckBodyCapture.cpp). Only the package can show it: a name's case is not kept there.
$bodyLog=Join-Path $evidence ('verify-body-'+(Get-Date -Format 'yyyyMMdd-HHmmss')+'.log')
$bodyProcess=Start-Game @('-ChuckBodyCapture','-windowed','-ResX=1280','-ResY=720',('-abslog="'+$bodyLog+'"'))
if ($bodyProcess.ExitCode -or !(Select-String -LiteralPath $bodyLog -Pattern 'CHUCK_BODY_TEST failures=0 ' -Quiet)) {
    throw "Body verification failed. Inspect $bodyLog"
}
}
Step 'title' {
# (2026-12-30, the user: Chuck leaning and smoking on the start screen, against a wall of the region he was saved in) A save in each of
# these, the title over it, then Continue; and a new game from a title in another region (fresh docks). In a save slot of its own.
foreach ($case in @('Waterdeep Continue','Night NewGame','ChultTempleHall Continue','ChultTempleHall NewGame','ShipHold Continue','FeyCrossroads NewGame','CityArrival Continue')) {
    $point,$then=$case -split ' '
    $titleLog=Join-Path $evidence ('verify-title-'+$point+'-'+$then+'-'+(Get-Date -Format 'yyyyMMdd-HHmmss')+'.log')
    $titleProcess=Start-Game @('-ChuckSaveSlot=TitleTest',('-TitleTest='+$point),('-TitleThen='+$then),'-windowed','-ResX=1280','-ResY=720',('-abslog="'+$titleLog+'"'))
    if ($titleProcess.ExitCode -or !(Select-String -LiteralPath $titleLog -Pattern "CHUCK_TITLE_TEST failures=0 point=$point then=$then" -Quiet)) {
        throw "Title verification failed ($case). Inspect $titleLog"
    }
}
}
Step 'idle' {
# (2026-12-27) Left standing he smokes his cigarette, leaning on a wall if one is close, and any move ends it at once (ChuckIdleTest.cpp).
$idleLog=Join-Path $evidence ('verify-idle-'+(Get-Date -Format 'yyyyMMdd-HHmmss')+'.log')
$idleProcess=Start-Game @('-ChuckIdleTest','-ChuckIdleAfter=2','-windowed','-ResX=1280','-ResY=720',('-abslog="'+$idleLog+'"'))
if ($idleProcess.ExitCode -or !(Select-String -LiteralPath $idleLog -Pattern 'CHUCK_IDLE_TEST_COMPLETE failures=0' -Quiet)) {
    throw "Idle verification failed. Inspect $idleLog"
}
}
Step 'ward' {
# (2026-12-28) The Merchants' Ward (DockQuarterTest.cpp): on the return its ways up at the controls; at the start shut, no gap in its edges.
$wardLog=Join-Path $evidence ('verify-ward-'+(Get-Date -Format 'yyyyMMdd-HHmmss')+'.log')
$wardProcess=Start-Game @('-ChuckWardTest','-ChuckReturned','-windowed','-ResX=1280','-ResY=720',('-abslog="'+$wardLog+'"'))
if ($wardProcess.ExitCode -or !(Select-String -LiteralPath $wardLog -Pattern 'CHUCK_WARD_EDGES open=1 swept=[1-9][0-9]{3,} gaps=0' -Quiet) -or !(Select-String -LiteralPath $wardLog -Pattern 'CHUCK_WARD_SHIPS open=[01] ok=1 ' -Quiet) -or !(Select-String -LiteralPath $wardLog -Pattern 'CHUCK_WARD_TEST_COMPLETE failures=0 reached=5 of=5' -Quiet)) {
    throw "Ward verification failed. Inspect $wardLog"
}
# (2026-12-30) and its sounds: the beds, the seven places and the now-and-then ones, all found and playing.
if (!(Select-String -LiteralPath $wardLog -Pattern 'CHUCK_WARD_SOUND open=1 ok=1' -Quiet) -or !(Select-String -LiteralPath $wardLog -Pattern 'CHUCK_WARD_HEARD ok=1' -Quiet)) { throw "The ward's sounds failed. Inspect $wardLog" }
}
Step 'wardshut' {
$shutLog=Join-Path $evidence ('verify-wardshut-'+(Get-Date -Format 'yyyyMMdd-HHmmss')+'.log')
$shutProcess=Start-Game @('-ChuckWardTest','-windowed','-ResX=1280','-ResY=720',('-abslog="'+$shutLog+'"'))
if ($shutProcess.ExitCode -or !(Select-String -LiteralPath $shutLog -Pattern 'CHUCK_WARD_EDGES open=0 swept=[1-9][0-9]{3,} gaps=0' -Quiet) -or !(Select-String -LiteralPath $shutLog -Pattern 'CHUCK_WARD_SHIPS open=[01] ok=1 ' -Quiet)) {
    throw "Shut ward verification failed. Inspect $shutLog"
}
}
Step 'credits' {
# (2026-12-28) The return at midday, Bobert, the credits to THE END, and free to run about after (DockEnding.cpp).
$endLog=Join-Path $evidence ('verify-ending-'+(Get-Date -Format 'yyyyMMdd-HHmmss')+'.log')
$endProcess=Start-Game @('-ChuckEndingTest','-ChuckReturned','-windowed','-ResX=1280','-ResY=720',('-abslog="'+$endLog+'"'))
if ($endProcess.ExitCode -or !(Select-String -LiteralPath $endLog -Pattern 'CHUCK_ENDING_TEST_COMPLETE failures=0' -Quiet) -or (Select-String -LiteralPath $endLog -Pattern 'CHUCK_(ENDING|MIDDAY)_MISSING' -Quiet)) {
    throw "Ending verification failed. Inspect $endLog"
}
}
Step 'smoke' {
$process=Start-Game $arguments
if (!(Test-Path -LiteralPath $log)) { throw "Game did not produce its test log: $log" }
$failed=Select-String -LiteralPath $log -Pattern 'CHUCK_TEST FAIL|Failed to compile Material|valid ShaderMap|Default Material will be used in game|Fatal error:'
$completed=Select-String -LiteralPath $log -Pattern 'CHUCK_TEST_COMPLETE failures=0'
$leapGeometry=Select-String -LiteralPath $log -Pattern 'CHUCK_LEAPRIFT_GEOMETRY failures=0 floor_holes=9 solid_camera_walls=26 length_cm=260 after_chamber=1'
$worldCompleted=Select-String -LiteralPath $log -Pattern 'CHUCK_WORLD_CHECK_COMPLETE failures=0 '
$wallLampsCompleted=Select-String -LiteralPath $log -Pattern 'CHUCK_WALLLAMPS_CHECK failures=0 lamps=15 grips=15 swing_grips=15 clear_swings=12 collision=0'
$streetCompleted=Select-String -LiteralPath $log -Pattern 'CHUCK_DOCKSTREET_CHECK failures=0 floors=10 routes=9 buildings=8 boundary=1'
$sideGateCompleted=Select-String -LiteralPath $log -Pattern 'CHUCK_SIDEGATE_CHECK failures=0 gate_closed=1 grate_open=1 approach_clear=1'
$courtPierCompleted=Select-String -LiteralPath $log -Pattern 'CHUCK_COURTPIER_CHECK failures=0 floors=10 routes=9'
$dockPropsCompleted=Select-String -LiteralPath $log -Pattern 'CHUCK_DOCKPROPS_CHECK failures=0 barrels=5 planks=4 boundaries=2'
$plazaCompleted=Select-String -LiteralPath $log -Pattern 'CHUCK_PLAZA_CHECK failures=0 floor_samples=14 capsule_routes=11 sewer_closed=1'
$harborWaterCompleted=Select-String -LiteralPath $log -Pattern 'CHUCK_HARBOR_WATER_CHECK failures=0 sheets=7 collision=0 open_shafts=2 single_surface_samples=6'
$surfaceWaterCompleted=Select-String -LiteralPath $log -Pattern 'CHUCK_SURFACE_WATER_CHECK failures=0 materials=3 jet_drops=24 splash_drops=48'
$musicCompleted=Select-String -LiteralPath $log -Pattern 'CHUCK_MUSIC_CHECK failures=0 looping=1 playing_after_boundary=1'
$chimneyCompleted=Select-String -LiteralPath $log -Pattern 'CHUCK_CHIMNEY_COLLISION failures=0 checked=[1-9]'
$hatchCompleted=Select-String -LiteralPath $log -Pattern 'CHUCK_OPENHATCH_CHECK failures=0 shaft=3 surrounds=3 raised_lid=1'
$sewerCompleted=Select-String -LiteralPath $log -Pattern 'CHUCK_SEWER_GEOMETRY failures=0 samples=[1-9]'
$astralCompleted=Select-String -LiteralPath $log -Pattern 'CHUCK_ASTRAL_HAZARDS failures=0 holes=33 purple_lights=33 torches=0 large=13 small=20'
$nightMusicCompleted=Select-String -LiteralPath $log -Pattern 'CHUCK_NIGHT_MUSIC_CHECK failures=0 looping=1 playing_after_boundary=1'
$smallStreamCompleted=Select-String -LiteralPath $log -Pattern 'CHUCK_SMALL_RIFT_STREAM failures=0 checked=20 clearance_cm=10'
$caveCompleted=Select-String -LiteralPath $log -Pattern 'CHUCK_CAVE_CHECK failures=0 wall_traces=[1-9]'
$tavernCompleted=Select-String -LiteralPath $log -Pattern 'CHUCK_TAVERN_CHECK failures=0 floors=5 routes=3 furniture=2 roof=1 doorway_initially_closed=1'
$pantryCompleted=Select-String -LiteralPath $log -Pattern 'CHUCK_PANTRY_CHECK failures=0 floors=5 routes=4 shaft=1 walls=4 open_holes=4'
$streamAudio=Select-String -LiteralPath $log -Pattern 'CHUCK_STREAM_AUDIO loaded=6'
$fireCompleted=Select-String -LiteralPath $log -Pattern 'CHUCK_FIRE_CHECK failures=0 flames=[1-9][0-9]* flicker_lights=[1-9][0-9]* legacy_primitives=0'
$narrowCompleted=Select-String -LiteralPath $log -Pattern 'CHUCK_SEWER_NARROW failures=0 samples=11 nominal_width_cm=140'
$wallRiftCompleted=Select-String -LiteralPath $log -Pattern 'CHUCK_WALLRIFT_GEOMETRY failures=0 after_chamber=1 floor_holes=6 length_cm=195 width_cm=140'
$rubbleCompleted=Select-String -LiteralPath $log -Pattern 'CHUCK_SLIDE_RUBBLE rocks=44 collision=1'
$forgeCompleted=Select-String -LiteralPath $log -Pattern 'CHUCK_FORGE_DRESSING failures=0 materials=4 solid_samples=4 clear_routes=3'
$smithCompleted=Select-String -LiteralPath $log -Pattern 'CHUCK_SMITH_SPAWNED anvil=1 hammer=1 tongs=1 sounds=12'
$keeperCompleted=Select-String -LiteralPath $log -Pattern 'CHUCK_KEEPER_SPAWNED tankard=1 rag=1'
$sailorCompleted=Select-String -LiteralPath $log -Pattern 'CHUCK_SAILOR_SPAWNED pipe=1 smoke=1 puff=1'
$dwarfVoice=Select-String -LiteralPath $log -Pattern 'CHUCK_NPC_VOICE Dwarf lines=1 sounds=1'
$guardVoice=Select-String -LiteralPath $log -Pattern 'CHUCK_NPC_VOICE GuardWoman lines=1 sounds=1'
$plazaGuardVoice=Select-String -LiteralPath $log -Pattern 'CHUCK_NPC_VOICE Guard lines=1 sounds=1'
$sideGuardVoice=Select-String -LiteralPath $log -Pattern 'CHUCK_NPC_VOICE SideGuard lines=1 sounds=1'
$sailorVoice=Select-String -LiteralPath $log -Pattern 'CHUCK_NPC_VOICE Sailor lines=1 sounds=1'
$workerVoice=Select-String -LiteralPath $log -Pattern 'CHUCK_NPC_VOICE Worker lines=1 sounds=1'
$elfVoice=Select-String -LiteralPath $log -Pattern 'CHUCK_NPC_VOICE ElfElder lines=1 sounds=1'
$marketVoice=Select-String -LiteralPath $log -Pattern 'CHUCK_NPC_VOICE MarketWoman lines=1 sounds=1'
$alchemistVoice=Select-String -LiteralPath $log -Pattern 'CHUCK_NPC_VOICE GnomeAlchemist lines=1 sounds=1'
$smithVoice=Select-String -LiteralPath $log -Pattern 'CHUCK_NPC_VOICE Blacksmith lines=1 sounds=1'
$bobertCompleted=Select-String -LiteralPath $log -Pattern 'CHUCK_BOBERT_SPAWNED body=1 barrel=1'
$passed=@(Select-String -LiteralPath $log -Pattern 'CHUCK_TEST PASS:').Count
$expected=if($NoCapture) {179} else {180}
if (!$leapGeometry) { throw "Astral floor gap geometry verification failed. Inspect $log" }
if(!(Select-String -LiteralPath $log -Pattern 'CHUCK_LEAP_OIL_CHECK failures=0 depth_cm=30.5 noncolliding=1 vertical_fade=1' -Quiet)) {
    throw "Sewer oil film verification failed. Inspect $log"
}
if (!$wallLampsCompleted) { throw "Wall lamp geometry verification failed. Inspect $log" }
if ($process.ExitCode -or $failed -or !$completed -or !$worldCompleted -or !$streetCompleted -or !$sideGateCompleted -or !$courtPierCompleted -or !$dockPropsCompleted -or !$plazaCompleted -or !$harborWaterCompleted -or !$surfaceWaterCompleted -or !$musicCompleted -or !$nightMusicCompleted -or !$chimneyCompleted -or !$hatchCompleted -or !$sewerCompleted -or !$astralCompleted -or !$smallStreamCompleted -or !$caveCompleted -or !$tavernCompleted -or !$pantryCompleted -or !$streamAudio -or !$fireCompleted -or !$narrowCompleted -or !$wallRiftCompleted -or !$rubbleCompleted -or !$forgeCompleted -or !$smithCompleted -or !$dwarfVoice -or !$guardVoice -or !$plazaGuardVoice -or !$sideGuardVoice -or !$sailorVoice -or !$workerVoice -or !$elfVoice -or !$marketVoice -or !$alchemistVoice -or !$smithVoice -or !$keeperCompleted -or !$sailorCompleted -or !$bobertCompleted -or $passed -lt $expected) {
    if($failed) { $failed | ForEach-Object {$_.Line} }
    throw "Package verification failed (exit $($process.ExitCode), $passed passes; expected at least $expected). Inspect $log"
}
$script:SmokePasses=$passed
}
Complete-Steps
# The full run's marker, which Write-BuildReceipt.ps1 requires before a promotion (a completion run names the full run it
# finished, the steps it reran and the script diff; the receipt records them).
if($script:Supplement) {
    Add-Content -LiteralPath $log -Value "CHUCK_PACKAGE_VERIFIED_ALL steps=$($script:Supplement.Steps) retried=$($script:Retried -join ',') fingerprint=$($script:Fingerprint) completed_from=$($script:Supplement.Prior) supplement=$($Only -join ',') script_diff=$($script:Supplement.Diff)"
} else {
    Add-Content -LiteralPath $log -Value "CHUCK_PACKAGE_VERIFIED_ALL steps=$($script:StepResults.Count) retried=$($script:Retried -join ',') fingerprint=$($script:Fingerprint)"
}
Write-Output "CHUCK_PACKAGE_VERIFIED passes=$script:SmokePasses log=$log retried=$($script:Retried -join ',')"
if (!$NoCapture) { Write-Output ('Captures: '+(Join-Path $PackageRoot 'Chuck3D\Saved\Screenshots\Windows')) }
$global:ChuckLastVerificationLog=$log
