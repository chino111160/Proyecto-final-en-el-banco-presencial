# Corrige el server.py del ot-lab después de cada «Guardar y reiniciar opcua-py» (ver corregir_server.py).
$PF = Split-Path $PSScriptRoot -Parent
$PFwsl = (wsl -d Ubuntu -- wslpath -a ($PF -replace '\\', '/')).Trim()
wsl -d Ubuntu -- bash -lc "python3 '$PFwsl/scripts/corregir_server.py' ~/ot-lab/opcua/server.py && docker restart opcua-py"
