# The night city's art pass (Claude, 2026-12-10; the user: "more worn bricks, graffiti here and there ... the autumnal city
# trees ... implement free resources wherever helpful"). No software installation; every file is CC0 1.0.
#  - Poly Haven (https://polyhaven.com, CC0): 2K colour, DirectX normal and roughness of red_brick_03, church_bricks_03,
#    brick_wall_10 (the city's three brick walls), damaged_plaster (render worn to the brick), castle_brick_02_red (the
#    sewer's brick), asphalt_03 (the road), concrete_tiles_02 (the sidewalk's slabs).
#  - ambientCG (https://ambientcg.com, CC0): GraffitiSet001 (16 tags on an alpha atlas), LeafSet028 (autumn maple leaves on
#    an alpha atlas), both 2K PNG: colour, opacity, normal.
# Into SourceAssets/Props/City/Textures/, with each file's SHA-256 in manifest.json. Tools/create_city_assets.py imports them.
$ErrorActionPreference = 'Stop'
$ProgressPreference = 'SilentlyContinue'
$root = Split-Path $PSScriptRoot -Parent
$folder = Join-Path $root 'SourceAssets/Props/City/Textures'
New-Item -ItemType Directory -Force -Path $folder | Out-Null
$headers = @{ 'User-Agent' = 'asset-fetch-script' }
$kept = @()
foreach ($id in 'red_brick_03', 'church_bricks_03', 'brick_wall_10', 'damaged_plaster', 'castle_brick_02_red', 'asphalt_03', 'concrete_tiles_02') {
    $files = Invoke-RestMethod -Headers $headers -Uri "https://api.polyhaven.com/files/$id"
    foreach ($map in @(@('Diffuse', 'diff'), @('nor_dx', 'nor_dx'), @('Rough', 'rough'))) {
        $url = $files.($map[0]).'2k'.jpg.url
        if (!$url) { throw "$id has no 2k $($map[0]) jpg" }
        $name = "$($id)_$($map[1])_2k.jpg"
        $out = Join-Path $folder $name
        if (!(Test-Path -LiteralPath $out)) { Invoke-WebRequest -Headers $headers -Uri $url -OutFile $out }
        $kept += [ordered]@{ file = $name; source = $url; provider = "Poly Haven (https://polyhaven.com/a/$id)"; sha256 = (Get-FileHash -LiteralPath $out -Algorithm SHA256).Hash.ToLower() }
        Write-Output "CHUCK_CITY_TEXTURE $name"
    }
}
foreach ($id in 'GraffitiSet001', 'LeafSet028') {
    $url = "https://ambientcg.com/get?file=$($id)_2K-PNG.zip"
    $zip = Join-Path ([IO.Path]::GetTempPath()) "$($id)_2K-PNG.zip"
    $unpack = Join-Path ([IO.Path]::GetTempPath()) "$($id)_2K-PNG"
    Invoke-WebRequest -Headers $headers -Uri $url -OutFile $zip
    if (Test-Path -LiteralPath $unpack) { Remove-Item -LiteralPath $unpack -Recurse -Force }
    Expand-Archive -LiteralPath $zip -DestinationPath $unpack
    foreach ($map in 'Color', 'Opacity', 'NormalDX') {
        $src = Get-ChildItem -LiteralPath $unpack -Filter "$($id)_2K-PNG_$map.png" | Select-Object -First 1
        if (!$src) { if ($map -eq 'NormalDX') { continue }; throw "$($id): no $map map" }
        Copy-Item -LiteralPath $src.FullName -Destination (Join-Path $folder $src.Name) -Force
        $kept += [ordered]@{ file = $src.Name; source = $url; provider = "ambientCG (https://ambientcg.com/view?id=$id)"; sha256 = (Get-FileHash -LiteralPath (Join-Path $folder $src.Name) -Algorithm SHA256).Hash.ToLower() }
        Write-Output "CHUCK_CITY_TEXTURE $($src.Name)"
    }
    Remove-Item -LiteralPath $zip, $unpack -Recurse -Force
}
$manifest = [ordered]@{ license = 'CC0-1.0'; downloaded = '2026-12-10 (Claude, at the user''s request)'; files = $kept }
[IO.File]::WriteAllText((Join-Path $folder 'manifest.json'), ($manifest | ConvertTo-Json -Depth 4) + "`n")
