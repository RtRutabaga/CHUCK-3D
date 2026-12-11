# CC0 recordings for the city's tricycle (Claude, 2026-12-10; the user: "download squeaky tricycle wheel audio for it (not
# too loud)"); no software installation. BigSoundBank (Joseph Sardin; https://bigsoundbank.com/licenses.html, CC0 1.0):
# MP3s into SourceAssets/Audio/SFX/City/Source/BigSoundBank/ (not committed), recorded with page, URL and SHA-256 in
# SourceAssets/Audio/SFX/City/Source/manifest-trike.json. Tools/build_city_trike_sfx.py cuts them into SFX_Trike*.wav.
$ErrorActionPreference = 'Stop'
$ProgressPreference = 'SilentlyContinue'
$root = Split-Path $PSScriptRoot -Parent
$folder = Join-Path $root 'SourceAssets/Audio/SFX/City/Source/BigSoundBank'
New-Item -ItemType Directory -Force -Path $folder | Out-Null
$manifestPath = Join-Path (Split-Path $folder -Parent) 'manifest-trike.json'
$headers = @{ 'User-Agent' = 'asset-fetch-script' }
$wanted = [ordered]@{ '3324' = 'repetitive-squeaking-2'; '1275' = 'plastic-pedal-tractor' }
$records = @()
foreach ($id in $wanted.Keys) {
    $file = "bsb_$id.mp3"; $target = Join-Path $folder $file
    $url = "https://bigsoundbank.com/UPLOAD/mp3/$id.mp3"
    if (!(Test-Path -LiteralPath $target)) { Invoke-WebRequest -Headers $headers -Uri $url -OutFile $target }
    $hash = (Get-FileHash -LiteralPath $target -Algorithm SHA256).Hash.ToLower()
    $records += [pscustomobject][ordered]@{ file = "BigSoundBank/$file"; title = $wanted[$id]; author = 'Joseph Sardin (BigSoundBank)'; license = 'CC0 1.0';
        page = "https://bigsoundbank.com/$($wanted[$id])-s$id.html"; url = $url; bytes = (Get-Item -LiteralPath $target).Length; sha256 = $hash; downloaded = '2026-12-10 (Claude, at the user''s request)' }
    Write-Output "CHUCK_TRIKE_SOUND_SOURCE $file bytes=$((Get-Item -LiteralPath $target).Length)"
}
[IO.File]::WriteAllText($manifestPath, ($records | ConvertTo-Json -Depth 4) + "`n")
