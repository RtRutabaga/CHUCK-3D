# CC0 sand and wind recordings for the desert's look pass (Claude, 2026-12-18; the user: "better send effects such as when
# walking and natural subtle wind on the sand and better realistic sand effects when going down the dunes ... if any free
# resources would be helpful download and implement whatever would help"); no software installation. Freesound sounds
# marked Creative Commons 0 (each page checked for the CC0 deed), their public high-quality MP3 previews, into
# SourceAssets/Audio/SFX/Desert/Source/Freesound/ (not committed), each with its page, URL and SHA-256 in manifest.json.
# Tools/build_desert_sfx.py cuts them into SFX_DesertStep*, SFX_DesertSlide_Loop, SFX_DesertSandPour_*, SFX_DesertWind_Loop.
$ErrorActionPreference = 'Stop'
$ProgressPreference = 'SilentlyContinue'
$root = Split-Path $PSScriptRoot -Parent
$folder = Join-Path $root 'SourceAssets/Audio/SFX/Desert/Source/Freesound'
New-Item -ItemType Directory -Force -Path $folder | Out-Null
$manifestPath = Join-Path (Split-Path $folder -Parent) 'manifest.json'
$headers = @{ 'User-Agent' = 'Mozilla/5.0 asset-fetch-script' }
$wanted = @(
    @{ id = 705743; user = 'felix.blume'; title = 'Footsteps wearing sneakers and jeans walking on dry sand'; url = 'https://cdn.freesound.org/previews/705/705743_1661766-hq.mp3' },
    @{ id = 383490; user = 'Daphne_in_Wonderland'; title = 'Footsteps on sand'; url = 'https://cdn.freesound.org/previews/383/383490_667113-hq.mp3' },
    @{ id = 851733; user = 'IENBA'; title = 'Thick Sand Movements'; url = 'https://cdn.freesound.org/previews/851/851733_9616576-hq.mp3' },
    @{ id = 627070; user = 'nicoproson'; title = 'SAND POUR'; url = 'https://cdn.freesound.org/previews/627/627070_457982-hq.mp3' },
    @{ id = 467301; user = 'XfiXy8'; title = 'Sand slidding out of shovel slowly'; url = 'https://cdn.freesound.org/previews/467/467301_9895957-hq.mp3' },
    @{ id = 697217; user = 'dhallcomposer'; title = 'Looping Gentle Wind Ambience on an Open Desert Plain'; url = 'https://cdn.freesound.org/previews/697/697217_7678208-hq.mp3' },
    @{ id = 402710; user = 'KasDonatov'; title = 'Desert wind stereo'; url = 'https://cdn.freesound.org/previews/402/402710_7791228-hq.mp3' }
)
$records = @()
foreach ($w in $wanted) {
    $file = "fs_$($w.id).mp3"; $target = Join-Path $folder $file
    if (!(Test-Path -LiteralPath $target)) { Invoke-WebRequest -Headers $headers -Uri $w.url -OutFile $target; Start-Sleep -Milliseconds 400 }
    $hash = (Get-FileHash -LiteralPath $target -Algorithm SHA256).Hash.ToLower()
    $records += [pscustomobject][ordered]@{ file = "Freesound/$file"; title = $w.title; author = "$($w.user) (Freesound)"; license = 'CC0 1.0';
        page = "https://freesound.org/people/$($w.user)/sounds/$($w.id)/"; url = $w.url; bytes = (Get-Item -LiteralPath $target).Length; sha256 = $hash
        downloaded = '2026-12-18 (Claude, at the user''s request)' }
    Write-Output "CHUCK_DESERT_SOUND_SOURCE $file bytes=$((Get-Item -LiteralPath $target).Length)"
}
[IO.File]::WriteAllText($manifestPath, ($records | ConvertTo-Json -Depth 4) + "`n")
