# CC0 screams for D6, the collided street's raptor attack (Claude, 2026-12-13; the user: "if you can download and implement
# some screaming in the background that would be a nice touch"); no software installation. Freesound sounds marked
# Creative Commons 0 (each page checked for the CC0 deed), their public high-quality MP3 previews, into
# SourceAssets/Audio/SFX/City/Source/Freesound/, each with its page, URL and SHA-256 in manifest-screams.json.
# Tools/build_city_scream_sfx.py cuts them into SFX_Scream*.wav and SFX_CrowdPanicLoop_00.wav.
$ErrorActionPreference = 'Stop'
$ProgressPreference = 'SilentlyContinue'
$root = Split-Path $PSScriptRoot -Parent
$folder = Join-Path $root 'SourceAssets/Audio/SFX/City/Source/Freesound'
New-Item -ItemType Directory -Force -Path $folder | Out-Null
$manifestPath = Join-Path (Split-Path $folder -Parent) 'manifest-screams.json'
$headers = @{ 'User-Agent' = 'Mozilla/5.0 asset-fetch-script' }
$wanted = @(
    @{ id = 220818; user = 'EricSueiro'; title = 'Man frightened yelling'; url = 'https://cdn.freesound.org/previews/220/220818_3559284-hq.mp3' },
    @{ id = 220819; user = 'EricSueiro'; title = 'Man screaming being murdered'; url = 'https://cdn.freesound.org/previews/220/220819_3559284-hq.mp3' },
    @{ id = 221544; user = 'joseppujol'; title = 'Wounded man scream'; url = 'https://cdn.freesound.org/previews/221/221544_4096172-hq.mp3' },
    @{ id = 222582; user = 'queen_westeros'; title = 'MAN SCREAM'; url = 'https://cdn.freesound.org/previews/222/222582_4079747-hq.mp3' },
    @{ id = 460036; user = 'AlpacaGuy'; title = 'Man Screaming in Pain'; url = 'https://cdn.freesound.org/previews/460/460036_4499454-hq.mp3' },
    @{ id = 759458; user = 'akridiy'; title = 'A single scream of a young male'; url = 'https://cdn.freesound.org/previews/759/759458_3955440-hq.mp3' },
    @{ id = 220814; user = 'EricSueiro'; title = 'woman scream'; url = 'https://cdn.freesound.org/previews/220/220814_3559284-hq.mp3' },
    @{ id = 222585; user = 'queen_westeros'; title = 'WOMAN SCREAM'; url = 'https://cdn.freesound.org/previews/222/222585_4079747-hq.mp3' },
    @{ id = 222528; user = 'queen_westeros'; title = 'WOMAN SCREAM'; url = 'https://cdn.freesound.org/previews/222/222528_4079747-hq.mp3' },
    @{ id = 609973; user = 'starnezio'; title = 'woman scream'; url = 'https://cdn.freesound.org/previews/609/609973_10386673-hq.mp3' },
    @{ id = 491405; user = 'IENBA'; title = 'Crowd in panic'; url = 'https://cdn.freesound.org/previews/491/491405_9616576-hq.mp3' },
    @{ id = 435716; user = 'belthazarus'; title = 'CrowdPanic'; url = 'https://cdn.freesound.org/previews/435/435716_3140040-hq.mp3' },
    @{ id = 459101; user = 'DigestContent'; title = 'Crowd Screaming'; url = 'https://cdn.freesound.org/previews/459/459101_8541784-hq.mp3' },
    @{ id = 173945; user = 'JohnsonBrandEditing'; title = 'human male scream small crowd panic fear'; url = 'https://cdn.freesound.org/previews/173/173945_3229685-hq.mp3' },
    @{ id = 547964; user = 'Klangkobold'; title = 'Panic-stricken screaming #2'; url = 'https://cdn.freesound.org/previews/547/547964_6229882-hq.mp3' },
    @{ id = 249671; user = 'oozlum'; title = 'Group of women and man screaming'; url = 'https://cdn.freesound.org/previews/249/249671_1712614-hq.mp3' }
)
$records = @()
foreach ($w in $wanted) {
    $file = "fs_$($w.id).mp3"; $target = Join-Path $folder $file
    if (!(Test-Path -LiteralPath $target)) { Invoke-WebRequest -Headers $headers -Uri $w.url -OutFile $target; Start-Sleep -Milliseconds 400 }
    $hash = (Get-FileHash -LiteralPath $target -Algorithm SHA256).Hash.ToLower()
    $records += [pscustomobject][ordered]@{ file = "Freesound/$file"; title = $w.title; author = "$($w.user) (Freesound)"; license = 'CC0 1.0';
        page = "https://freesound.org/people/$($w.user)/sounds/$($w.id)/"; url = $w.url; bytes = (Get-Item -LiteralPath $target).Length; sha256 = $hash
        downloaded = '2026-12-13 (Claude, at the user''s request)' }
    Write-Output "CHUCK_CITY_SCREAM_SOURCE $file bytes=$((Get-Item -LiteralPath $target).Length)"
}
[IO.File]::WriteAllText($manifestPath, ($records | ConvertTo-Json -Depth 4) + "`n")
