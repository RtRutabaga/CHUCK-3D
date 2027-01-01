# Films the real worlds mending for the way home's cutscene (Claude, 2027-01-01; WorldHeal.h has the spec files' format).
#   Tools/Film-Worlds.ps1 chult temple            the whole film of each, 60 frames a second, then its .mp4 in Content/Movies/Home
#   Tools/Film-Worlds.ps1 chult -Stills           only the spec's stills, in real time: Local/films/<name>/
#   Tools/Film-Worlds.ps1 montage -EncodeOnly     the cut of all of them (their frames must still be in Saved/Film)
param([Parameter(Mandatory,Position=0,ValueFromRemainingArguments)][string[]]$Names,[switch]$Stills,[switch]$EncodeOnly,[int]$ResX=2560,[int]$ResY=1440,[string]$EngineRoot='C:\Program Files\Epic Games\UE_5.7',[string]$Blender="$env:LOCALAPPDATA\Programs\CHUCK-Tools\blender-4.5.14-windows-x64\blender.exe")
$ErrorActionPreference='Stop'; $root=Split-Path $PSScriptRoot -Parent
if(Get-Process UnrealEditor*,blender,Chuck3D* -ErrorAction SilentlyContinue){throw 'Another Unreal, game or Blender process is running (one at a time on this machine).'}
if($Stills){$ResX=1280;$ResY=720}
foreach($n in $Names){
  if($EncodeOnly){continue}
  $log=Join-Path $root "Local\films\$n.log"; New-Item -ItemType Directory -Force (Split-Path $log)|Out-Null
  $a=@((Join-Path $root 'Unreal\Chuck3D\Chuck3D.uproject'),'-game','-windowed',"-ResX=$ResX","-ResY=$ResY",'-ForceRes','-NoLiveCoding',"-ChuckFilm=$(Join-Path $root "Tools\films\$n.txt")","-abslog=$log")
  Get-Content (Join-Path $root "Tools\films\$n.txt")|%{if($_ -match '^args (.+)$'){$a+=$Matches[1] -split ' '}}
  if($Stills){$a+='-ChuckFilmStills'}else{$a+=@('-UseFixedTimeStep','-FPS=60','-nosound')}
  $t=Get-Date; & "$EngineRoot\Engine\Binaries\Win64\UnrealEditor.exe" @a|Out-Null
  $done=Select-String -LiteralPath $log -Pattern 'CHUCK_FILM_COMPLETE'|Select-Object -Last 1; if(!$done -or $done.Line -notmatch 'failures=0 '){Select-String -LiteralPath $log -Pattern 'CHUCK_FILM'|Select-Object -Last 8|%{$_.Line};throw "Filming $n failed; inspect $log"}
  "$n $($done.Line.Substring($done.Line.IndexOf('frames='))) seconds=$([int]((Get-Date)-$t).TotalSeconds)"
  if($Stills){$to=Join-Path $root "Local\films\$n"; if(Test-Path $to){Remove-Item $to -Recurse -Force}; Copy-Item (Join-Path $root "Unreal\Chuck3D\Saved\Film\$n-stills") $to -Recurse}
}
if(!$Stills){ & $Blender --background --factory-startup --python (Join-Path $PSScriptRoot 'encode_home_films.py') -- @Names 2>&1|Select-String 'CHUCK_HOME|Error|Traceback'|%{$_.Line} }
