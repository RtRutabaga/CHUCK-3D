# The desert's fused woodland castle (Claude, 2026-12-23; the user: "using whatever free resources are helpful make it look more
# like this was a woodland castle area fused here with castle stone with some moss"). No software installation; every file is
# CC0 1.0 from Poly Haven (https://polyhaven.com): 2K colour and DirectX normal of
#  - stone_wall_04: grey rubble-coursed blocks (the walls and towers);
#  - medieval_blocks_03: large dressed blocks (plinths, corbels, merlons, the stair);
#  - mossy_cobblestone: cobbles with moss in the joints (the yard's paving);
#  - grey_roof_tiles_02: slates (the tower roofs);
#  - forrest_ground_01: moss, roots and needles (the woodland's floor).
# Into SourceAssets/Props/Desert/Castle/, with each file's SHA-256 in manifest.json. Tools/create_desert_assets.py imports them.
$ErrorActionPreference = 'Stop'
$ProgressPreference = 'SilentlyContinue'
$root = Split-Path $PSScriptRoot -Parent
$folder = Join-Path $root 'SourceAssets/Props/Desert/Castle'
New-Item -ItemType Directory -Force -Path $folder | Out-Null
$headers = @{ 'User-Agent' = 'asset-fetch-script' }
$kept = @()
foreach ($id in 'stone_wall_04', 'medieval_blocks_03', 'mossy_cobblestone', 'grey_roof_tiles_02', 'forrest_ground_01') {
    $files = Invoke-RestMethod -Headers $headers -Uri "https://api.polyhaven.com/files/$id"
    $info = Invoke-RestMethod -Headers $headers -Uri "https://api.polyhaven.com/info/$id"
    foreach ($map in @(@('Diffuse', 'diff'), @('nor_dx', 'nor_dx'))) {
        $url = $files.($map[0]).'2k'.jpg.url
        if (!$url) { throw "$id has no 2k $($map[0]) jpg" }
        $name = "$($id)_$($map[1])_2k.jpg"
        $out = Join-Path $folder $name
        if (!(Test-Path -LiteralPath $out)) { Invoke-WebRequest -Headers $headers -Uri $url -OutFile $out }
        $kept += [ordered]@{ file = $name; source = $url; provider = "Poly Haven (https://polyhaven.com/a/$id)"; size_mm = $info.dimensions; sha256 = (Get-FileHash -LiteralPath $out -Algorithm SHA256).Hash.ToLower() }
        Write-Output "CHUCK_CASTLE_TEXTURE $name $([Math]::Round((Get-Item $out).Length / 1MB, 1)) MB size_mm=$($info.dimensions -join 'x')"
    }
}
$manifest = [ordered]@{ license = 'CC0-1.0'; downloaded = '2026-12-23 (Claude, at the user''s request)'; files = $kept }
[IO.File]::WriteAllText((Join-Path $folder 'manifest.json'), ($manifest | ConvertTo-Json -Depth 4) + "`n")
