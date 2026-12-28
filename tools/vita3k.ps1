# Arranca un VPK en el Vita3K de ESTE proyecto (work/vita3k), espera a que acabe o al limite y cierra solo ese proceso.
param([string]$Vpk="build/vita/musgo.vpk",[int]$Segundos=60)
$raiz=(Resolve-Path "$PSScriptRoot/..").Path; $v="$raiz/work/vita3k"; $d="$v/fs/ux0/data/fading"
if(Test-Path "$d/registro.txt"){ Move-Item "$d/registro.txt" "$d/registro_anterior.txt" -Force }
$p=Start-Process "$v/emu/Vita3K.exe" -PassThru -WorkingDirectory $v -RedirectStandardOutput "$v/salida.log" -RedirectStandardError "$v/error.log" -ArgumentList @('--frontend','sdl','--load-config','--keep-config','--config-location',"`"$v/config.yml`"","`"$raiz/$Vpk`"")
$null=$p.Handle; for($q=0;$q -lt $Segundos -and !$p.HasExited;$q++){ Start-Sleep 1; if((Test-Path "$d/registro.txt") -and (Select-String -Path "$d/registro.txt" -Pattern '\[resumen\]' -Quiet)){ Start-Sleep 2; break } }
"vivo $(!$p.HasExited) tras $q s, codigo $(if($p.HasExited){$p.ExitCode})"; if(!$p.HasExited){ Stop-Process -Id $p.Id -Force }
