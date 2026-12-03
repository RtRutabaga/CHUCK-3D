# Tree rings for the Feywild's logs (Claude, 2026-12-02; the user: "implement free resource to give tree trunks proper tree
# rings"); no software installation. ambientCG TreeEnd002 (a photographed log end: growth rings, a crack, its bark rim;
# https://ambientcg.com/view?id=TreeEnd002, CC0 1.0) at 2K: colour, DirectX normal and roughness into
# SourceAssets/Props/Feywild/TreeEnd/, with the zip's and each file's SHA-256 in the manifest. Tools/create_feywild_assets.py
# imports them and builds M_FeyTreeEnd on them (CHUCK_FEY_ONLY=M_FeyTreeEnd).
$ErrorActionPreference = 'Stop'
$ProgressPreference = 'SilentlyContinue'
$root = Split-Path $PSScriptRoot -Parent
$folder = Join-Path $root 'SourceAssets/Props/Feywild/TreeEnd'
New-Item -ItemType Directory -Force -Path $folder | Out-Null
$headers = @{ 'User-Agent' = 'asset-fetch-script' }
$zip = Join-Path ([IO.Path]::GetTempPath()) 'TreeEnd002_2K-JPG.zip'
$url = 'https://ambientcg.com/get?file=TreeEnd002_2K-JPG.zip'
Invoke-WebRequest -Headers $headers -Uri $url -OutFile $zip
$zipHash = (Get-FileHash -LiteralPath $zip -Algorithm SHA256).Hash.ToLower()
$unpack = Join-Path ([IO.Path]::GetTempPath()) 'TreeEnd002_2K'
if (Test-Path -LiteralPath $unpack) { Remove-Item -LiteralPath $unpack -Recurse -Force }
Expand-Archive -LiteralPath $zip -DestinationPath $unpack
$kept = @()
foreach ($map in 'Color', 'NormalDX', 'Roughness', 'Opacity') {
    $src = Get-ChildItem -LiteralPath $unpack -Filter "TreeEnd002_2K-JPG_$map.jpg" | Select-Object -First 1
    if (!$src) { if ($map -eq 'Opacity') { continue }; throw "TreeEnd002: no $map map" }
    Copy-Item -LiteralPath $src.FullName -Destination (Join-Path $folder $src.Name) -Force
    $kept += [ordered]@{ file = $src.Name; sha256 = (Get-FileHash -LiteralPath (Join-Path $folder $src.Name) -Algorithm SHA256).Hash.ToLower() }
    Write-Output "CHUCK_FEY_TREEEND_SOURCE $($src.Name)"
}
Remove-Item -LiteralPath $zip, $unpack -Recurse -Force
$manifest = [ordered]@{ provider = 'ambientCG (https://ambientcg.com/view?id=TreeEnd002)'; license = 'CC0-1.0'; source = $url; zip_sha256 = $zipHash; downloaded = '2026-12-02 (Claude, at the user''s request)'; files = $kept }
[IO.File]::WriteAllText((Join-Path $folder 'manifest.json'), ($manifest | ConvertTo-Json -Depth 4) + "`n")
