# Vuelve al banco virtual 3D tal como estaba el 20-12-2026 a la 1:05 p. m. despues de usar la presencial.
# No borra nada: detiene el Odoo de la presencial, arranca lo que arrancar.ps1 pauso y deja las perillas como estaban.
# Autor: Efrain Adolfo Alvarado Plasencia
docker info *> $null
if ($LASTEXITCODE -ne 0) { Write-Host 'Abre Docker Desktop y vuelve a ejecutar.' -ForegroundColor Red; exit 1 }

Write-Host '1/5 Detiene el Odoo de la presencial (comparten el puerto 8069; sus datos se conservan)'
docker stop pfpres-odoo pfpres-odoo-db 2>$null | Out-Null

Write-Host '2/5 Odoo del banco virtual'
docker start l11-odoo-db l11-odoo | Out-Null
$listo = $false
for ($i = 0; $i -lt 30; $i++) {
    try { if ((Invoke-WebRequest http://localhost:8069/web/login -UseBasicParsing -TimeoutSec 5).StatusCode -eq 200) { $listo = $true; break } } catch { Start-Sleep 3 }
}
if ($listo) { Write-Host '    Odoo responde' } else { Write-Host '    Odoo aun no responde: espera un minuto y repite este script' -ForegroundColor Yellow }

Write-Host '3/5 Nodo LoRa y pasarela LoRa emulados'
docker start tab-lora tab1-esp32plc | Out-Null

Write-Host '4/5 Node-RED del banco virtual (despues de Odoo: al arrancar inicia sesion en Odoo)'
docker start tab-nodered | Out-Null

Write-Host '5/5 Perillas como el 20-12-2026 a la 1:05 p. m.: T2 65 %, A0 205 (20 C), A1 1023'
Start-Sleep 12
$ordenes = @(
    '{"t":"orden","equipo":"t2.esp32plc","orden":{"cmd":"analogica","i":2,"v":2662}}',
    '{"t":"orden","equipo":"t1.controllino","orden":{"cmd":"analogica","i":0,"v":205}}',
    '{"t":"orden","equipo":"t1.controllino","orden":{"cmd":"analogica","i":1,"v":1023}}'
)
try {
    $tcp = New-Object System.Net.Sockets.TcpClient('127.0.0.1', 7070)
    $w = New-Object System.IO.StreamWriter($tcp.GetStream())
    foreach ($o in $ordenes) { $w.WriteLine($o); $w.Flush(); Start-Sleep -Milliseconds 400 }
    $tcp.Close()
    Write-Host '    ordenes enviadas'
} catch { Write-Host '    no se pudo hablar con la pasarela (127.0.0.1:7070): abre el portal con iniciar.cmd y repite' -ForegroundColor Yellow }

Start-Sleep 5
try {
    $e = (Invoke-RestMethod http://localhost:8090/api/estado -TimeoutSec 8).pasarela.equipos
    Write-Host ('    entradas del tablero 1 (A0, A1, A2): ' + ($e.'t1.controllino'.ai[0..2] -join ', ') + '   (esperado 205, 1023, 0)')
} catch { Write-Host '    no pude leer el estado del portal' -ForegroundColor Yellow }
Write-Host ''
Write-Host 'Comprueba: Planta http://localhost:1890/dashboard/planta (Bombeo 6.5 bar, ENLAZADO) y Odoo http://localhost:8069 sin solicitudes abiertas.'
Write-Host 'Si el 3D muestra T2 distinto de 65, escribe 65 en T2 y pulsa Enter.'
