# Motion capture for the human NPCs (user approved downloads; source chosen by
# Claude, 2026-10-01): a few takes from the CMU Graphics Lab Motion Capture
# Database in B. Hahne's Motionbuilder-friendly BVH conversion (2010), whose
# bones Tools/build_npc_mocap.py maps by name onto the humans' rig. "Free to use worldwide for any
# purpose" (CMU / cgspeed). Individual files from the una-dinosauria/cmu-mocap
# mirror of that release; the descriptions are its index. No installation.
# Tried and dropped: 140_06/07 "Idle" (a crouched ready stance), 113_21 (head
# tipped far back), 141_20 "Waiting" (fidgety), 76_06 "avoid stepping on
# something" (a cartoonish hop); see Tools/build_npc_mocap.py.
$ErrorActionPreference='Stop'
$projectRoot=Split-Path $PSScriptRoot -Parent
$destination=Join-Path $projectRoot 'SourceAssets\Mocap\CMU'
New-Item -ItemType Directory -Force -Path $destination | Out-Null
$takes=[ordered]@{
    '111_28'='Standing still'; '77_02'='standing'; '18_08'='conversation - explain with hand gestures';
    '79_73'='scared';
    # The sewer zombie (user 2026-10-03): standing, its shamble, and its collapse. Tried and
    # dropped for it: 104_41 "ZombieWalk" (arms held out, the film cliche), 91_24 "HurtLegWalk"
    # (upright, a 6 s cycle), 104_13 "StumbleWalk" (acrobatic), 90_16 "fall on face" (a dive).
    '137_33'='Old Man Walk'; '113_08'='Lay down and get up';
    # The temple skeletons (Claude, 2026-10-21; Tools/build_temple_skeleton.py). Also tried there and
    # dropped: 139_29/31 "Sneaking" (staggered), 136_09 "Walk Crouched" (too low), 76_01/02 punches (high,
    # over the rat), 139_07, 74_04/05 (shorter kicks), 56_02 "smash against wall", 139_16 "Get Up".
    '140_06'='Idle'; '74_01'='stiff walk'; '74_03'='kick'; '139_06'='Poking Around On The Ground';
    '76_05'='swatting at pesky bug'; '140_08'='Get Up From Ground Laying on Back';
    # The sanctum skeletons' blow at the heroes (Claude, 2026-10-22; docs/CHULT-TEMPLE-HEROES.md).
    '02_05'='punch/strike';
    # The pirate crew (Claude, 2026-11-02; docs/SHIP.md, milestone 3): the deck hands' idle and the chef's jog.
    # Also tried for them and dropped (see Tools/build_npc_mocap.py): 137_13, 137_16, 02_07-09, 93_06, 142_08,
    # 79_69, 09_01, 13_09.
    '137_15'='Drunk Wait'; '16_35'='run/jog';
    # The skeleton's throw (Claude, 2026-11-12). Also looked at and dropped: 113_24 "Throw" and 111_33 "Throwing" (gentle
    # lobs, 3-5 m/s at the hand), 69_70 (a squat and pick-up; the Grab clip already crouches).
    '124_01'='Baseball Pitch';
    # The city's walkers (Claude, 2026-12-16; the user approved the download): ordinary walks to replace 74_01's "stiff walk"
    # (the user: "overly ridged and their feet stick up"), and two for the lady in red's stroll.
    '07_01'='walk'; '08_01'='walk'; '16_15'='walk'; '35_01'='walk'; '02_01'='walk'; '08_04'='slow walk';
    '93_07'='Casual Walk'; '104_19'='CasualWalk'; '137_24'='Graceful Lady Walk'; '82_08'='stand still; casual walk forward'
}
$records=@()
foreach ($take in $takes.Keys) {
    $subject=$take.Split('_')[0]
    $url="https://raw.githubusercontent.com/una-dinosauria/cmu-mocap/master/data/$('{0:d3}' -f [int]$subject)/$take.bvh"
    $target=Join-Path $destination "$take.bvh"
    if (!(Test-Path -LiteralPath $target)) {
        try { Invoke-WebRequest -Uri $url -OutFile $target -UseBasicParsing }
        catch { $url=$url.Replace("/data/$('{0:d3}' -f [int]$subject)/","/data/$subject/"); Invoke-WebRequest -Uri $url -OutFile $target -UseBasicParsing }
    }
    $records += [ordered]@{file="$take.bvh"; description=$takes[$take]; source=$url; license='CMU Graphics Lab Motion Capture Database (mocap.cs.cmu.edu): free for any use; BVH conversion by B. Hahne (cgspeed.com)'; sha256=(Get-FileHash -LiteralPath $target -Algorithm SHA256).Hash; bytes=(Get-Item -LiteralPath $target).Length}
}
[IO.File]::WriteAllText((Join-Path $destination 'manifest.json'),([ordered]@{provider='CMU Graphics Lab Motion Capture Database, Motionbuilder-friendly BVH release 2010'; takes=$records} | ConvertTo-Json -Depth 6)+"`n")
$records | ForEach-Object { [pscustomobject]$_ } | Select-Object file,bytes,description
