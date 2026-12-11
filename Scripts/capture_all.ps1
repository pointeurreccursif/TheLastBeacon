# Captures every screen of the demo offscreen (no window) into Saved/Shots.
$p = "$env:USERPROFILE\Documents\Unreal Projects\TheLastBeacon"
$ue = "C:\Users\gabbo\Epic Games\UE_5.8\Engine\Binaries\Win64\UnrealEditor.exe"
Remove-Item "$p\Saved\Shots" -Recurse -Force -ErrorAction SilentlyContinue
$runs = @(
  @{ prefix = "menu";    args = @("-shots=4") },
  @{ prefix = "howto";   args = @("-startphase=howto", "-shots=3") },
  @{ prefix = "n1";      args = @("-autoplay", "-startnight=1", "-shots=6_14_22") },
  @{ prefix = "n3";      args = @("-autoplay", "-startnight=3", "-shots=12_22") },
  @{ prefix = "n4";      args = @("-autoplay", "-startnight=4", "-shots=14_22_30") },
  @{ prefix = "n5";      args = @("-autoplay", "-startnight=5", "-shots=14_24") },
  @{ prefix = "dawn";    args = @("-startphase=dawn", "-shots=4") },
  @{ prefix = "upgrade"; args = @("-startphase=upgrade", "-shots=3") }
)
foreach ($r in $runs) {
  $a = @("`"$p\TheLastBeacon.uproject`"", "-game", "-RenderOffScreen", "-ResX=1920", "-ResY=1080", "-ForceRes",
         "-ExecCmds=`"r.SetRes 1920x1080`"", "-shotprefix=$($r.prefix)", "-log=shots_$($r.prefix).log", "-unattended") + $r.args
  $proc = Start-Process $ue -ArgumentList $a -PassThru
  if (-not $proc.WaitForExit(240000)) { $proc.Kill(); "TIMEOUT $($r.prefix)" } else { "DONE $($r.prefix)" }
}
Get-ChildItem "$p\Saved\Shots" | Select-Object Name, Length
