# Al terminar: guarda el modelo OPC UA usado como evidencia y detiene el Odoo de la presencial.
$PF = Split-Path $PSScriptRoot -Parent
$PFwsl = (wsl -d Ubuntu -- wslpath -a ($PF -replace '\\', '/')).Trim()
wsl -d Ubuntu -- bash -lc "cp ~/ot-lab/opcua/modelo.json '$PFwsl/opcua/modelo_exportado.json'"
docker stop pfpres-odoo pfpres-odoo-db | Out-Null
Write-Host 'Modelo exportado a opcua\modelo_exportado.json y Odoo de la presencial detenido (sus datos se conservan).'
Write-Host 'Para volver al banco virtual 3D (Odoo, Node-RED y nodo LoRa emulados): .\scripts\reanudar_virtual.ps1'
