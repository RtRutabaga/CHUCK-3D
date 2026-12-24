# CC0 recordings for the desert's knights (Claude, 2026-12-23; the user: "download and implement better sound for them"); no
# software installation. Vrymaa's knight footsteps from Freesound (each page checked here for the CC0 deed before its public
# high-quality MP3 preview is taken) and StarNinjas' sword swings and clashes from OpenGameArt (CC0), into
# SourceAssets/Audio/SFX/Desert/Source/Knight/ (not committed), each with its page, URL and SHA-256 in manifest-knight.json.
# Tools/build_knight_sfx.py cuts them into SFX_Knight*.wav.
$ErrorActionPreference = 'Stop'
$ProgressPreference = 'SilentlyContinue'
$folder = Join-Path (Split-Path $PSScriptRoot -Parent) 'SourceAssets/Audio/SFX/Desert/Source/Knight'
New-Item -ItemType Directory -Force -Path $folder | Out-Null
$headers = @{ 'User-Agent' = 'asset-fetch-script' }
$deed = 'creativecommons.org/publicdomain/zero/1.0'
$wanted = @()
foreach ($s in @(@(770065, 'Footstep Armor - Knight'), @(770066, 'Footsteps Knight - Castle corridor, tiles'), @(770068, 'Footsteps Knight - Walk & run, courtyard'))) {
    $wanted += @{ file = "fs_$($s[0]).mp3"; title = $s[1]; author = 'Vrymaa (Freesound)'; page = "https://freesound.org/people/Vrymaa/sounds/$($s[0])/"; url = "https://cdn.freesound.org/previews/770/$($s[0])_13973196-hq.mp3" }
}
$oga = 'https://opengameart.org/content/20-sword-sound-effects-attacks-and-clashes'
$wanted += @{ file = 'swords.zip'; title = '20 sword sound effects: attacks'; author = 'StarNinjas (OpenGameArt)'; page = $oga; url = 'https://opengameart.org/sites/default/files/sword_-_starninjas_1.zip' }
$wanted += @{ file = 'clashes.zip'; title = '20 sword sound effects: clashes'; author = 'StarNinjas (OpenGameArt)'; page = $oga; url = 'https://opengameart.org/sites/default/files/sword_clash_-_starninjas_0.zip' }
$records = @()
foreach ($w in $wanted) {
    $target = Join-Path $folder $w.file
    if (!(Test-Path -LiteralPath $target)) {
        if ((Invoke-WebRequest -Headers $headers -Uri $w.page).Content -notmatch [regex]::Escape($deed)) { throw "No CC0 deed on $($w.page)" }
        Invoke-WebRequest -Headers $headers -Uri $w.url -OutFile $target; Start-Sleep -Milliseconds 400
    }
    if ($w.file -like '*.zip') { $to = Join-Path $folder ([IO.Path]::GetFileNameWithoutExtension($w.file)); if (!(Test-Path $to)) { Expand-Archive -LiteralPath $target -DestinationPath $to } }
    $records += [pscustomobject][ordered]@{ file = $w.file; title = $w.title; author = $w.author; license = 'CC0 1.0'; page = $w.page; url = $w.url; bytes = (Get-Item -LiteralPath $target).Length
        sha256 = (Get-FileHash -LiteralPath $target -Algorithm SHA256).Hash.ToLower(); downloaded = '2026-12-23 (Claude, at the user''s request)' }
    Write-Output "CHUCK_KNIGHT_SOUND_SOURCE $($w.file) bytes=$((Get-Item -LiteralPath $target).Length)"
}
[IO.File]::WriteAllText((Join-Path (Split-Path $folder -Parent) 'manifest-knight.json'), ($records | ConvertTo-Json -Depth 4) + "`n")
