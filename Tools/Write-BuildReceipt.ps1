param([string]$PackageRoot,[Parameter(Mandatory=$true)][string]$VerificationLog,[switch]$AstralCameraReview,[switch]$TutorialReview)
$ErrorActionPreference='Stop'
$projectRoot=Split-Path $PSScriptRoot -Parent
if(!$PackageRoot) { $PackageRoot=Join-Path $projectRoot 'Builds\Windows' }
$game=Join-Path $PackageRoot 'Chuck3D\Binaries\Win64\Chuck3D.exe'
$completion=if($TutorialReview) {'CHUCK_TUTORIAL_TEST_COMPLETE failures=0 prompts=11 run_once=1 later_sewer_rats=0 night_rats=0'} elseif($AstralCameraReview) {'CHUCK_ASTRAL_CAMERA_CHECK failures=0 walls=2 camera_samples=6'} else {'CHUCK_TEST_COMPLETE failures=0'}
# (2026-11-19) A full verification run, every step passing (Verify-Package.ps1 writes this only then; -Only runs never).
if(!$TutorialReview -and !$AstralCameraReview -and !(Select-String -LiteralPath $VerificationLog -Pattern 'CHUCK_PACKAGE_VERIFIED_ALL' -Quiet)) { throw 'The log is not from a complete verification run (no CHUCK_PACKAGE_VERIFIED_ALL).' }
if($TutorialReview) {
    foreach($id in 0..10) {if(!(Select-String -LiteralPath $VerificationLog -Pattern ('CHUCK_TUTORIAL_DRAW id='+$id+' rows=\d+ fits=1') -Quiet)) {throw 'A tutorial prompt did not render or fit.'}}
    if(Select-String -LiteralPath $VerificationLog -Pattern 'CHUCK_TUTORIAL_DRAW.*fits=0' -Quiet) {throw 'Tutorial text did not fit.'}
}
# (2026-12-10) A completion run (Verify-Package -CompleteFrom) finishes a full run on the same build: the smoke test's
# results are in whichever of the two ran it last, and the receipt names both runs and the checks' script diff.
$completed=Select-String -LiteralPath $VerificationLog -Pattern 'CHUCK_PACKAGE_VERIFIED_ALL .*completed_from=(\S+) supplement=(\S+) script_diff=(\S+)' | Select-Object -Last 1
$smokeLog=$VerificationLog
if($completed) {
    $priorLog=$completed.Matches[0].Groups[1].Value; $supplement=$completed.Matches[0].Groups[2].Value; $scriptDiff=$completed.Matches[0].Groups[3].Value
    if(!(Test-Path -LiteralPath $priorLog) -or !(Test-Path -LiteralPath $scriptDiff)) { throw 'The completed full run or its script diff is missing.' }
    if(($supplement -split ',') -notcontains 'smoke') { $smokeLog=$priorLog }
}
if(!(Select-String -LiteralPath $smokeLog -Pattern $completion -Quiet) -or
    (Select-String -LiteralPath $smokeLog -Pattern 'CHUCK_TEST FAIL|Fatal error:' -Quiet)) {
    throw 'A successful package verification log is required.'
}
$revision=(& git -C $projectRoot rev-parse HEAD).Trim()
if($LASTEXITCODE) { throw 'Cannot identify source revision.' }
$runtimeRevision=(& git -C $projectRoot log -1 --format=%H -- Unreal/Chuck3D).Trim()
$hashAlgorithm=[Security.Cryptography.SHA256]::Create()
$stream=[IO.File]::OpenRead($game)
try { $executableHash=[BitConverter]::ToString($hashAlgorithm.ComputeHash($stream)).Replace('-','') }
finally { $stream.Dispose(); $hashAlgorithm.Dispose() }
$receipt=[ordered]@{
    sourceRevision=$revision
    runtimeRevision=$runtimeRevision
    verifiedAtUtc=(Get-Date).ToUniversalTime().ToString('o')
    executableSha256=$executableHash
    executableBuiltUtc=(Get-Item -LiteralPath $game).LastWriteTimeUtc.ToString('o')
    verificationLog=[IO.Path]::GetFullPath($VerificationLog)
    verificationScope=$(if($TutorialReview) {'Focused tutorial triggers, one-time behavior, exclusions, and eleven HUD layout checks; full traversal suite not rerun'} elseif($AstralCameraReview) {'Focused Astral camera collision and visual review; full traversal suite not rerun at user request'} elseif($completed) {"Full package verification, completed on the same build by a rerun of: $supplement (stale expectations; see the script diff)"} else {'Full package verification'})
}
if($completed) { $receipt.verificationCompletedFrom=[IO.Path]::GetFullPath($priorLog); $receipt.verificationScriptDiff=[IO.Path]::GetFullPath($scriptDiff) }
$receipt | ConvertTo-Json | Set-Content -LiteralPath (Join-Path $PackageRoot 'chuck-build.json') -Encoding UTF8
Write-Output "CHUCK_BUILD_RECEIPT $revision"
