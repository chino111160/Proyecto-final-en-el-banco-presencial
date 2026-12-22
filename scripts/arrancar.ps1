# Fase 0: arranca el entorno de la variante presencial (no toca los datos de la virtual).
# Autor: Efraín Adolfo Alvarado Plasencia
$PF = Split-Path $PSScriptRoot -Parent
$B = (Resolve-Path (Join-Path $PF '..\..\Laboratorio_L10_LoRa\Practicas-Banco-Deet')).Path
$PFwsl = (wsl -d Ubuntu -- wslpath -a ($PF -replace '\\', '/')).Trim()

docker info *> $null
if ($LASTEXITCODE -ne 0) { Write-Host 'Abre Docker Desktop y vuelve a ejecutar.' -ForegroundColor Red; exit 1 }

Write-Host '0/6 Pausa lo emulado del banco virtual 3D (su Node-RED, su nodo LoRa y su pasarela LoRa usan los mismos topicos y el mismo ChirpStack; sus datos se conservan)'
$activos = docker ps --format '{{.Names}}'
foreach ($c in 'tab-nodered', 'tab1-esp32plc', 'tab-lora') {
    if ($activos -contains $c) { docker stop $c | Out-Null; Write-Host "    pausado $c" }
}

Write-Host '1/6 Copia de tu modelo OPC UA y tus flujos (solo la primera vez)'
wsl -d Ubuntu --exec bash -lc 'cd ~/ot-lab && for f in opcua/modelo.json opcua/server.py nodered-data/flows.json; do [ -f $f.antes_pf ] || cp $f $f.antes_pf; done'

Write-Host '2/6 ot-lab: node-red, opcua-py y opcua-explorer'
wsl -d Ubuntu -- bash -lc 'cd ~/ot-lab && docker compose up -d --no-deps node-red opcua-py opcua-explorer'
if ($LASTEXITCODE -ne 0) {
    Write-Host '    (un contenedor apuntaba a una red borrada: se vuelven a crear los tres; no se pierden datos)'
    wsl -d Ubuntu -- bash -lc 'cd ~/ot-lab && docker compose up -d --no-deps --force-recreate node-red opcua-py opcua-explorer'
}

Write-Host '3/6 Banco virtual (solo red interna y broker; no pulses «Preparar el tablero»)'
& "$B\iniciar.cmd"
& "$B\iniciar.cmd" otlab
# iniciar.cmd vuelve a crear y arrancar todo el banco virtual: se pausan otra vez los emulados
foreach ($c in 'tab-lora', 'tab1-esp32plc') { docker stop $c | Out-Null; Write-Host "    pausado de nuevo $c" }

Write-Host '4/6 ChirpStack con el puerto 1700 publicado para la pasarela física'
docker compose -p l10 -f "$B\tablero\run\pc\l10\docker-compose.yml" -f "$PF\red\docker-compose.puerto1700.yml" up -d

Write-Host '5/6 Odoo de la presencial (se detiene el de la virtual: comparten el puerto 8069)'
docker stop l11-odoo l11-odoo-db 2>$null | Out-Null
docker compose -f "$PF\odoo\docker-compose.yml" --env-file "$PF\odoo\.env" up -d

Write-Host '6/6 Configuración de Odoo para Node-RED'
if (Test-Path "$PF\nodered\pf_odoo.json") {
    wsl -d Ubuntu -- bash -lc "cp '$PFwsl/nodered/pf_odoo.json' ~/ot-lab/nodered-data/pf_odoo.json"
    Write-Host '    copiada'
    # Node-RED ya estaba corriendo cuando se copió: pulsar «al arrancar» para que cargue el acceso a Odoo.
    # Antes hay que esperar a Odoo: si aún no responde, Node-RED se queda sin sesión y no crea solicitudes.
    for ($i = 0; $i -lt 40; $i++) {
        try { Invoke-WebRequest http://localhost:8069/web/login -UseBasicParsing -TimeoutSec 5 | Out-Null; break } catch { Start-Sleep 3 }
    }
    for ($i = 0; $i -lt 20; $i++) {
        try { Invoke-WebRequest -Method Post http://localhost:1880/inject/pf_ini -UseBasicParsing -TimeoutSec 5 | Out-Null; Write-Host '    Node-RED cargó el acceso a Odoo'; break } catch { Start-Sleep 3 }
    }
} else {
    Write-Host '    falta nodered\pf_odoo.json (créalo en la Fase 5 y vuelve a ejecutar este script)' -ForegroundColor Yellow
}

Write-Host ''
Write-Host 'Para volver al banco virtual 3D al terminar:  .\scripts\reanudar_virtual.ps1'
Write-Host 'ChirpStack  http://localhost:8089      Odoo        http://localhost:8069'
Write-Host 'Node-RED    http://localhost:1880      Explorador  http://localhost:8600'
Write-Host 'Tablero     http://localhost:1880/dashboard/planta'
