# CC0 recordings for the red dragon of the trio's last fight (Claude, 2026-12-31; the user: "Find and implement more impressive
# cinematic sounds for the dragon in the final encounter"); no software installation. BigSoundBank (Joseph Sardin,
# https://bigsoundbank.com/licenses.html) and OpenGameArt (each page's licence read before: CC0), into SourceAssets/Audio/SFX/RedDragon/Source/, each with its page, URL,
# size and SHA-256 in the manifest. Tools/build_red_dragon_sfx.py makes SFX_RedDragon*.wav of them.
$ErrorActionPreference = 'Stop'; $ProgressPreference = 'SilentlyContinue'
$folder = Join-Path (Split-Path $PSScriptRoot -Parent) 'SourceAssets/Audio/SFX/RedDragon/Source'
New-Item -ItemType Directory -Force -Path $folder | Out-Null
$bsb = [ordered]@{
    '1166' = 'glass-tunnel-of-lions-of-thoiry-zoo'; '1340' = 'gasoline-fire-1'; '1341' = 'gasoline-fire-2'; '1342' = 'gasoline-fire-3'; '0930' = 'blowtorch'
    '1023' = 'explosion-far-away'; '1806' = 'explosion-far-away-2'; '1807' = 'explosion-1'; '1808' = 'explosion-2'; '3113' = 'thunder-2'; '3114' = 'thunder-3'; '3179' = 'thunder-6'
    '1632' = 'flag-in-the-wind-1'; '1787' = 'flag-1'; '1789' = 'flag-3'; '1793' = 'flag-7'; '0572' = 'whoosh-1'; '0573' = 'whoosh-2'; '0546' = 'cow-moos'; '1659' = 'grumpy-pig-2'; '1547' = 'dogs-breathing'; '1881' = 'cat-roar-1'
}
$oga = @(
    @('monster_roar.wav', 'CC0 Deep Monster Roar', 'trazzz123', 'content/cc0-deep-monster-roar'), @('dragonflap.wav', 'Dragon Flap', 'VishwaJai', 'node/129587')
    @('monster_sfx_pack.zip', 'Monster Sound Effects Pack', 'Ogrebane', 'content/monster-sound-effects-pack'), @('80-CC0-creature-SFX_0.zip', '80 CC0 creature SFX', 'rubberduck', 'content/80-cc0-creature-sfx'), @('80-CC0-creature-sfx-2.zip', '80 CC0 creture SFX #2', 'rubberduck', 'content/80-cc0-creture-sfx-2')
)
$wanted = @(foreach ($id in $bsb.Keys) { , @("bsb_$id.mp3", $bsb[$id], 'Joseph Sardin (BigSoundBank)', "https://bigsoundbank.com/$($bsb[$id])-s$id.html", "https://bigsoundbank.com/UPLOAD/mp3/$id.mp3") }) +
    @(foreach ($o in $oga) { , @("oga_$($o[0])", $o[1], "$($o[2]) (OpenGameArt)", "https://opengameart.org/$($o[3])", "https://opengameart.org/sites/default/files/$($o[0])") })
$records = $wanted | ForEach-Object -ThrottleLimit 5 -Parallel {
    $w = $_; $target = Join-Path $using:folder $w[0]
    if (!(Test-Path -LiteralPath $target)) { try { Invoke-WebRequest -Headers @{ 'User-Agent' = 'asset-fetch-script' } -Uri $w[4] -OutFile $target -TimeoutSec 90 } catch { Write-Warning "CHUCK_RED_DRAGON_SOUND_FAIL $($w[0]) $($_.Exception.Message)"; return } }
    [pscustomobject][ordered]@{ file = "Source/$($w[0])"; title = $w[1]; author = $w[2]; license = 'CC0 1.0'; page = $w[3]; url = $w[4]; bytes = (Get-Item -LiteralPath $target).Length; sha256 = (Get-FileHash -LiteralPath $target -Algorithm SHA256).Hash.ToLower(); downloaded = '2026-12-31 (Claude, at the user''s request)' }
} | Sort-Object file
$records | ForEach-Object { "CHUCK_RED_DRAGON_SOUND_SOURCE $($_.file) bytes=$($_.bytes)" }
[IO.File]::WriteAllText((Join-Path (Split-Path $folder -Parent) 'manifest.json'), ($records | ConvertTo-Json -Depth 4) + "`n")
