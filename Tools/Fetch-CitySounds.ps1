# CC0 recordings for the night city's traffic (Claude, 2026-12-09; the user: "if there's any useful free resources for cars,
# raccoons, or elsewhere, feel free to implement"); no software installation. BigSoundBank (Joseph Sardin;
# https://bigsoundbank.com/licenses.html, CC0 1.0): MP3s into SourceAssets/Audio/SFX/City/Source/BigSoundBank/, each with its
# page, URL and SHA-256 in the manifest. Tools/build_city_traffic_sfx.py cuts them into SFX_Car*.wav. (BigSoundBank has no
# raccoon: the raccoons use the cat growls already fetched for the Feywild, Tools/Fetch-FeySounds.ps1.)
$ErrorActionPreference = 'Stop'
$ProgressPreference = 'SilentlyContinue'
$root = Split-Path $PSScriptRoot -Parent
$folder = Join-Path $root 'SourceAssets/Audio/SFX/City/Source/BigSoundBank'
New-Item -ItemType Directory -Force -Path $folder | Out-Null
$manifestPath = Join-Path (Split-Path $folder -Parent) 'manifest.json'
$headers = @{ 'User-Agent' = 'asset-fetch-script' }
$wanted = [ordered]@{
    '0257' = 'recent-car-horn-1'; '0258' = 'recent-car-horn-2'; '0260' = 'car-horn-4'; '3594' = 'bus-horn'
    '2996' = 'car-passing-50km-h-12'; '2987' = 'car-passing-50km-h-3'
    '0621' = 'night-after-rain'; '0122' = 'highway'
    '2368' = 'screeching-tires-1'; '2369' = 'screeching-tires-2'
}
$records = @()
foreach ($id in $wanted.Keys) {
    $file = "bsb_$id.mp3"; $target = Join-Path $folder $file
    $url = "https://bigsoundbank.com/UPLOAD/mp3/$id.mp3"
    if (!(Test-Path -LiteralPath $target)) { Invoke-WebRequest -Headers $headers -Uri $url -OutFile $target }
    $hash = (Get-FileHash -LiteralPath $target -Algorithm SHA256).Hash.ToLower()
    $records += [pscustomobject][ordered]@{ file = "BigSoundBank/$file"; title = $wanted[$id]; author = 'Joseph Sardin (BigSoundBank)'; license = 'CC0 1.0';
        page = "https://bigsoundbank.com/$($wanted[$id])-s$id.html"; url = $url; bytes = (Get-Item -LiteralPath $target).Length; sha256 = $hash; downloaded = '2026-12-09 (Claude, at the user''s request)' }
    Write-Output "CHUCK_CITY_SOUND_SOURCE $file bytes=$((Get-Item -LiteralPath $target).Length)"
}
[IO.File]::WriteAllText($manifestPath, ($records | ConvertTo-Json -Depth 4) + "`n")
