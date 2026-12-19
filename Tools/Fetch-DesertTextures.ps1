# The desert's look pass (Claude, 2026-12-18; the user: "make desert look much better ... better looking cliffs ... if any
# free resources would be helpful download and implement whatever would help"). No software installation; every file is
# CC0 1.0 from Poly Haven (https://polyhaven.com): 2K colour, DirectX normal and roughness of
#  - aerial_beach_01: wind ripples in beach sand (the dunes' fine ripples and grain, its colour only as a light breakup);
#  - worn_rock_natural_01: weathered yellow sandstone (the cliffs' faces between the beds);
#  - rock_face: eroded red-brown Namaqualand rock (desert varnish streaks and the darker beds).
# Into SourceAssets/Props/Desert/Textures/, with each file's SHA-256 in manifest.json. Tools/create_desert_assets.py imports them.
$ErrorActionPreference = 'Stop'
$ProgressPreference = 'SilentlyContinue'
$root = Split-Path $PSScriptRoot -Parent
$folder = Join-Path $root 'SourceAssets/Props/Desert/Textures'
New-Item -ItemType Directory -Force -Path $folder | Out-Null
$headers = @{ 'User-Agent' = 'asset-fetch-script' }
$kept = @()
foreach ($id in 'aerial_beach_01', 'worn_rock_natural_01', 'rock_face') {
    $files = Invoke-RestMethod -Headers $headers -Uri "https://api.polyhaven.com/files/$id"
    foreach ($map in @(@('Diffuse', 'diff'), @('nor_dx', 'nor_dx'), @('Rough', 'rough'))) {
        $url = $files.($map[0]).'2k'.jpg.url
        if (!$url) { throw "$id has no 2k $($map[0]) jpg" }
        $name = "$($id)_$($map[1])_2k.jpg"
        $out = Join-Path $folder $name
        if (!(Test-Path -LiteralPath $out)) { Invoke-WebRequest -Headers $headers -Uri $url -OutFile $out }
        $kept += [ordered]@{ file = $name; source = $url; provider = "Poly Haven (https://polyhaven.com/a/$id)"; sha256 = (Get-FileHash -LiteralPath $out -Algorithm SHA256).Hash.ToLower() }
        Write-Output "CHUCK_DESERT_TEXTURE $name"
    }
}
$manifest = [ordered]@{ license = 'CC0-1.0'; downloaded = '2026-12-18 (Claude, at the user''s request)'; files = $kept }
[IO.File]::WriteAllText((Join-Path $folder 'manifest.json'), ($manifest | ConvertTo-Json -Depth 4) + "`n")
