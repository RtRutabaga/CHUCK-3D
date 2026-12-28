# Waterdeep's better sea front, stone and buildings, its new quarter and its return at midday (Claude, 2026-12-28; the user:
# "Feel free to download and use any free resources that would be helpful"). No software installation; every file is CC0 1.0
# from Poly Haven (https://polyhaven.com):
#  - textures, 2K colour, DirectX normal and roughness/AO/metal pack: walls, paving, roofs, plaster ($textures);
#  - models, 2K glTF: the merchant ship at the pier and those out in the bay, flowers, planters, a statue, a gate ($models);
#  - skies, 4K EXR: the midday clouds and the dawn's ($skies).
# Into SourceAssets/Props/Waterdeep/{Textures,Models,Skies}, with SHA-256s in manifest.json (the files themselves are not
# committed; this script gets them again). Tools/build_waterdeep_kit.py and Tools/create_waterdeep_assets.py use them.
$ErrorActionPreference = 'Stop'; $ProgressPreference = 'SilentlyContinue'
$folder = Join-Path (Split-Path $PSScriptRoot -Parent) 'SourceAssets/Props/Waterdeep'
$textures = 'rustic_stone_wall','white_sandstone_blocks_02','medieval_blocks_05','cobblestone_floor_08','cobblestone_square','roof_slates_03','clay_roof_tiles_03','roof_slates_02','painted_plaster_wall','worn_mossy_plasterwall'
$models = 'dutch_ship_medium','ship_pinnace','dutch_ship_large_01','periwinkle_plant','flower_gazania','flower_heliophila','planter_box_02','potted_plant_01','potted_plant_02','gothic_statue','large_castle_door','jacaranda_tree','wicker_basket_01','wicker_basket_02','wine_barrel_01','wooden_bucket_01','painted_wooden_bench'
$skies = 'kloofendal_48d_partly_cloudy_puresky','kloppenheim_06_puresky'
$jobs = [Collections.Generic.List[object]]::new()
function Files($id) { Invoke-RestMethod -UserAgent 'asset-fetch-script' -Uri "https://api.polyhaven.com/files/$id" }
foreach ($id in $textures) { $f = Files $id
    foreach ($map in @(@('Diffuse','diff'),@('nor_dx','nor_dx'),@('arm','arm'))) { $u = $f.($map[0]).'2k'.jpg.url; if (!$u) { throw "$id has no 2k $($map[0])" }; $jobs.Add(@{ id=$id; url=$u; to="Textures/${id}_$($map[1])_2k.jpg" }) } }
foreach ($id in $models) { $g = (Files $id).gltf.'2k'.gltf; $jobs.Add(@{ id=$id; url=$g.url; to="Models/$id/$id.gltf" })
    foreach ($p in $g.include.PSObject.Properties) { $jobs.Add(@{ id=$id; url=$p.Value.url; to="Models/$id/$($p.Name)" }) } }
foreach ($id in $skies) { $jobs.Add(@{ id=$id; url=(Files $id).hdri.'4k'.exr.url; to="Skies/${id}_4k.exr" }) }
foreach ($j in $jobs) { New-Item -ItemType Directory -Force (Split-Path (Join-Path $folder $j.to)) | Out-Null }
$jobs | ForEach-Object -Parallel { $o = Join-Path $using:folder $_.to; if (!(Test-Path -LiteralPath $o)) { Invoke-WebRequest -UserAgent 'asset-fetch-script' -Uri $_.url -OutFile $o } } -ThrottleLimit 6
$kept = foreach ($j in $jobs) { $o = Join-Path $folder $j.to; [ordered]@{ file=$j.to; source=$j.url; provider="https://polyhaven.com/a/$($j.id)"; bytes=(Get-Item -LiteralPath $o).Length; sha256=(Get-FileHash -LiteralPath $o).Hash.ToLower() } }
[IO.File]::WriteAllText((Join-Path $folder 'manifest.json'), ([ordered]@{ license='CC0-1.0'; downloaded='2026-12-28 (Claude, at the user''s request)'; files=$kept } | ConvertTo-Json -Depth 4) + "`n")
"CHUCK_WATERDEEP_FETCHED files=$($jobs.Count) MB=$([math]::Round((($kept | ForEach-Object { $_.bytes }) | Measure-Object -Sum).Sum/1MB))"
