# CC0 earth-rumble recordings for ground that breaks away (Claude, 2026-12-19; the user: the Phlegethos falling sound "sounds a
# little too much like rocks hitting rocks ... download and implement a more fitting rumbling earth sound" for Phlegethos and the
# city). Freesound sounds marked Creative Commons 0 (each page checked for the CC0 deed), their public high-quality MP3 previews,
# into SourceAssets/Audio/SFX/Rumble/Source/Freesound/ (not committed), each with its page, URL and SHA-256 in manifest.json.
# Tools/build_rumble_sfx.py cuts them into SFX_EarthRumble_00..03.
$ErrorActionPreference = 'Stop'
$ProgressPreference = 'SilentlyContinue'
$root = Split-Path $PSScriptRoot -Parent
$folder = Join-Path $root 'SourceAssets/Audio/SFX/Rumble/Source/Freesound'
New-Item -ItemType Directory -Force -Path $folder | Out-Null
$manifestPath = Join-Path (Split-Path $folder -Parent) 'manifest.json'
$headers = @{ 'User-Agent' = 'Mozilla/5.0 asset-fetch-script' }
$wanted = @(
    @{ id = 222521; user = 'uagadugu'; title = 'Cracking Earthquake (cracking soil, cracking stone)'; url = 'https://cdn.freesound.org/previews/222/222521_255863-hq.mp3' },
    @{ id = 668067; user = 'EKVelika'; title = 'Earth tectonic movements'; url = 'https://cdn.freesound.org/previews/668/668067_1137749-hq.mp3' }
)
$records = @()
foreach ($w in $wanted) {
    $file = "fs_$($w.id).mp3"; $target = Join-Path $folder $file
    if (!(Test-Path -LiteralPath $target)) { Invoke-WebRequest -Headers $headers -Uri $w.url -OutFile $target; Start-Sleep -Milliseconds 400 }
    $hash = (Get-FileHash -LiteralPath $target -Algorithm SHA256).Hash.ToLower()
    $records += [pscustomobject][ordered]@{ file = "Freesound/$file"; title = $w.title; author = "$($w.user) (Freesound)"; license = 'CC0 1.0';
        page = "https://freesound.org/people/$($w.user)/sounds/$($w.id)/"; url = $w.url; bytes = (Get-Item -LiteralPath $target).Length; sha256 = $hash
        downloaded = '2026-12-19 (Claude, at the user''s request)' }
    Write-Output "CHUCK_RUMBLE_SOUND_SOURCE $file bytes=$((Get-Item -LiteralPath $target).Length)"
}
[IO.File]::WriteAllText($manifestPath, ($records | ConvertTo-Json -Depth 4) + "`n")
