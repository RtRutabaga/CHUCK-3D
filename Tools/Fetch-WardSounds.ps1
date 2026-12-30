# CC0 recordings for the merchants' ward behind Waterdeep's gate (Claude, 2026-12-30; the user: "download and implement suitable
# environmental noises for the merchants ward, background conversations and things like that"); no software installation.
# BigSoundBank (Joseph Sardin; https://bigsoundbank.com/licenses.html, CC0 1.0): MP3s into SourceAssets/Audio/SFX/Ward/Source/, each
# with its page, URL, size and SHA-256 in the manifest. Tools/build_ward_sfx.py cuts them into SFX_Ward*.wav.
$ErrorActionPreference = 'Stop'; $ProgressPreference = 'SilentlyContinue'
$folder = Join-Path (Split-Path $PSScriptRoot -Parent) 'SourceAssets/Audio/SFX/Ward/Source'
New-Item -ItemType Directory -Force -Path $folder | Out-Null
$headers = @{ 'User-Agent' = 'asset-fetch-script' }
$wanted = [ordered]@{
    '2728' = 'outdoor-market-1'; '2730' = 'outdoor-market-3'; '3378' = 'outdoor-market-2'; '3515' = 'crowd-of-50-60-people-1'
    '2968' = 'outside-talks-1'; '2970' = 'outside-talks-3'; '3095' = 'outside-talks-5'; '0684' = 'walla-group-averages-discussions'
    '0480' = 'atmosphere-bar-2'; '1082' = 'parisian-park-children-games'; '0490' = 'laughter'; '0475' = 'laugh'
    '0979' = 'footsteps-of-horses-rue-christine'; '0863' = 'horse-neighing-3'; '1541' = 'horse-neighing-4'; '0287' = 'breath-horse-3'
    '0829' = '4-church-bells'; '3446' = 'bell-1-o-clock'; '0476' = 'flight-of-a-pigeon'; '0840' = 'flight-of-a-pigeon'
    '0163' = 'straw-broom'; '0005' = 'nail-and-hammer-1'; '0194' = 'coins-2'; '2352' = 'old-dog-barking-1'; '1200' = 'stack-of-plates-placed-on-table'
}
$records = @()
foreach ($id in $wanted.Keys) {
    $file = "bsb_$id.mp3"; $target = Join-Path $folder $file; $url = "https://bigsoundbank.com/UPLOAD/mp3/$id.mp3"
    if (!(Test-Path -LiteralPath $target)) { try { Invoke-WebRequest -Headers $headers -Uri $url -OutFile $target -TimeoutSec 90 } catch { Write-Output "CHUCK_WARD_SOUND_FAIL $id $($_.Exception.Message)"; continue } }
    $records += [pscustomobject][ordered]@{ file = "Source/$file"; title = $wanted[$id]; author = 'Joseph Sardin (BigSoundBank)'; license = 'CC0 1.0'; page = "https://bigsoundbank.com/$($wanted[$id])-s$id.html"; url = $url
        bytes = (Get-Item -LiteralPath $target).Length; sha256 = (Get-FileHash -LiteralPath $target -Algorithm SHA256).Hash.ToLower(); downloaded = '2026-12-30 (Claude, at the user''s request)' }
    Write-Output "CHUCK_WARD_SOUND_SOURCE $file bytes=$((Get-Item -LiteralPath $target).Length)"
}
[IO.File]::WriteAllText((Join-Path (Split-Path $folder -Parent) 'manifest.json'), ($records | ConvertTo-Json -Depth 4) + "`n")
