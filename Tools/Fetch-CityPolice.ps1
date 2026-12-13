# CC0 sounds for D6's police (Claude, 2026-12-13; the 2D game's City Day 6: "police officers firing toward the dinosaurs");
# no software installation. Freesound sounds marked Creative Commons 0 (each page checked for the CC0 deed; public HQ MP3
# previews) and BigSoundBank (Joseph Sardin, CC0) into SourceAssets/Audio/SFX/City/Source/{Freesound,BigSoundBank}/, with
# pages, URLs and SHA-256 in manifest-police.json. Tools/build_city_police_sfx.py cuts them into SFX_PoliceShot_*,
# SFX_ShellCase_* and SFX_SirenLoop_00.
$ErrorActionPreference = 'Stop'
$ProgressPreference = 'SilentlyContinue'
$root = Split-Path $PSScriptRoot -Parent
$base = Join-Path $root 'SourceAssets/Audio/SFX/City/Source'
New-Item -ItemType Directory -Force -Path (Join-Path $base 'Freesound'), (Join-Path $base 'BigSoundBank') | Out-Null
$headers = @{ 'User-Agent' = 'Mozilla/5.0 asset-fetch-script' }
$wanted = @(
    @{ file = 'Freesound/fs_163456.mp3'; title = 'Pistol Shot'; author = 'LeMudCrab (Freesound)'; page = 'https://freesound.org/people/LeMudCrab/sounds/163456/'; url = 'https://cdn.freesound.org/previews/163/163456_2263027-hq.mp3' },
    @{ file = 'Freesound/fs_371440.mp3'; title = 'Single Pistol Gunshot 2'; author = 'morganpurkis (Freesound)'; page = 'https://freesound.org/people/morganpurkis/sounds/371440/'; url = 'https://cdn.freesound.org/previews/371/371440_5937039-hq.mp3' },
    @{ file = 'Freesound/fs_391328.mp3'; title = 'Single Pistol Gunshot 4'; author = 'morganpurkis (Freesound)'; page = 'https://freesound.org/people/morganpurkis/sounds/391328/'; url = 'https://cdn.freesound.org/previews/391/391328_5937039-hq.mp3' },
    @{ file = 'Freesound/fs_253736.mp3'; title = 'Pistol Shot'; author = 'Kodack (Freesound)'; page = 'https://freesound.org/people/Kodack/sounds/253736/'; url = 'https://cdn.freesound.org/previews/253/253736_2276808-hq.mp3' },
    @{ file = 'Freesound/fs_668348.mp3'; title = 'handgun-one-shot'; author = 'DeltaCode (Freesound)'; page = 'https://freesound.org/people/DeltaCode/sounds/668348/'; url = 'https://cdn.freesound.org/previews/668/668348_3271378-hq.mp3' },
    @{ file = 'Freesound/fs_458566.mp3'; title = 'Police Car_Siren_USA'; author = 'imagery2 (Freesound)'; page = 'https://freesound.org/people/imagery2/sounds/458566/'; url = 'https://cdn.freesound.org/previews/458/458566_887851-hq.mp3' },
    @{ file = 'Freesound/fs_543658.mp3'; title = 'Police siren drive by'; author = 'unklebats (Freesound)'; page = 'https://freesound.org/people/unklebats/sounds/543658/'; url = 'https://cdn.freesound.org/previews/543/543658_9915496-hq.mp3' },
    @{ file = 'BigSoundBank/bsb_0438.mp3'; title = 'Shot in 357 Magnum 9 mm'; author = 'Joseph Sardin (BigSoundBank)'; page = 'https://bigsoundbank.com/shot-in-357-magnum-9-mm-s0438.html'; url = 'https://bigsoundbank.com/UPLOAD/mp3/0438.mp3' },
    @{ file = 'BigSoundBank/bsb_1355.mp3'; title = 'Bullet case 9 mm on concrete 1'; author = 'Joseph Sardin (BigSoundBank)'; page = 'https://bigsoundbank.com/bullet-case-9-mm-on-concrete-1-s1355.html'; url = 'https://bigsoundbank.com/UPLOAD/mp3/1355.mp3' },
    @{ file = 'BigSoundBank/bsb_1356.mp3'; title = 'Bullet case 9 mm on concrete 2'; author = 'Joseph Sardin (BigSoundBank)'; page = 'https://bigsoundbank.com/bullet-case-9-mm-on-concrete-2-s1356.html'; url = 'https://bigsoundbank.com/UPLOAD/mp3/1356.mp3' }
)
$records = @()
foreach ($w in $wanted) {
    $target = Join-Path $base $w.file
    if (!(Test-Path -LiteralPath $target)) { Invoke-WebRequest -Headers $headers -Uri $w.url -OutFile $target; Start-Sleep -Milliseconds 400 }
    $records += [pscustomobject][ordered]@{ file = $w.file; title = $w.title; author = $w.author; license = 'CC0 1.0'; page = $w.page; url = $w.url
        bytes = (Get-Item -LiteralPath $target).Length; sha256 = (Get-FileHash -LiteralPath $target -Algorithm SHA256).Hash.ToLower(); downloaded = '2026-12-13 (Claude)' }
    Write-Output "CHUCK_CITY_POLICE_SOURCE $($w.file) bytes=$((Get-Item -LiteralPath $target).Length)"
}
[IO.File]::WriteAllText((Join-Path $base 'manifest-police.json'), ($records | ConvertTo-Json -Depth 4) + "`n")
