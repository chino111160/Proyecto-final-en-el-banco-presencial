# Del campo al ERP — variante presencial (M8 Informática Industrial)

Efraín Adolfo Alvarado Plasencia, trabajo individual. Universidad de Cuenca, 2026. Docente: Ph.D. Pablo Andrés
Barbecho Bautista. Probado en el banco 3 del laboratorio el 21 de diciembre de 2026.

## Qué hace

Una bomba cercana (por cable) y un tanque lejano (por radio) llegan a un mismo tablero. Cuando una alarma se
mantiene, se crea sola una solicitud de mantenimiento en Odoo, sin duplicados.

```
Bomba B-101:  Controllino ── Modbus TCP ── opcua-py ── OPC UA ──┐
                                                                ├── Node-RED ── tablero «Planta» y Odoo
Tanque TR-01: ESP32 PLC 14 ── LoRaWAN ── HT-M7603 ── ChirpStack ─ MQTT ┘
```

El informe está en [`informe/`](informe/PF_Alvarado_Plasencia.pdf), la pirámide CIM en
[`PIRAMIDE_banco_presencial.svg`](PIRAMIDE_banco_presencial.svg) y el cableado en
[`cableado_banco_presencial.svg`](cableado_banco_presencial.svg).

**Lo que se simula:** el banco no tiene potenciómetros ni reloj DS3231. La presión y el nivel se escriben por puerto
serie, la temperatura es fija (20 °C) y la hora del nodo se le pone desde la computadora. Los PLC, los pulsadores,
los relés, la red y la radio son reales.

## Qué se necesita

- Windows con Docker Desktop y WSL (Ubuntu).
- El [ot-lab](https://github.com/Pbarbecho/ot-lab) en `~/ot-lab`, con `node-red`, `opcua-py` y `opcua-explorer`.
  Node-RED usa las paletas `@flowfuse/node-red-dashboard` y `node-red-contrib-opcua`.
- La pila ChirpStack `l10` y el broker `tab-broker` del banco virtual 3D (práctica de LoRaWAN). `scripts/arrancar.ps1`
  los busca en `../../Laboratorio_L10_LoRa/Practicas-Banco-Deet`: ajusta esa ruta a la tuya.
- Arduino IDE o `arduino-cli`, con las placas CONTROLLINO MEGA e industrialshields «ESP32 PLC 14» (módulo de
  extensión LoRa, América). Bibliotecas: CONTROLLINO, Ethernet, ArduinoModbus y ArduinoRS485.
- Python 3 con `pyserial`, y UaExpert.

## Red

| Equipo | Dirección | Puerto |
|---|---|---|
| Computadora | 192.168.10.1/24 (por cable al switch del banco; el Wi-Fi queda para Internet) | — |
| Controllino | 192.168.10.11 | 502 Modbus TCP, unidad 1 |
| Pasarela HT-M7603 | 192.168.10.70, IP fija | envía a 192.168.10.1:1700/udp |
| OPC UA / Node-RED / ChirpStack / Odoo | localhost | 4840 / 1880 / 8089 / 8069 |

En PowerShell como administrador, para agregar la dirección sin perder la automática:

```powershell
netsh interface ipv4 set interface Ethernet dhcpstaticipcoexistence=enabled
netsh interface ipv4 add address name=Ethernet address=192.168.10.1 mask=255.255.255.0
```

Para quitarla al terminar:

```powershell
netsh interface ipv4 delete address name=Ethernet address=192.168.10.1
netsh interface ipv4 set interface Ethernet dhcpstaticipcoexistence=disabled
```

## Réplica, paso a paso

1. **Claves.** Copia `odoo/.env.ejemplo` como `odoo/.env`, `nodered/pf_odoo.ejemplo.json` como `nodered/pf_odoo.json`
   y `programas/nodo_tr01_plc14/credenciales.ejemplo.h` como `credenciales.h`. Los tres están excluidos de Git.
2. **Arranque.** Con Docker Desktop abierto, desde esta carpeta: `.\scripts\arrancar.ps1`.
3. **Controllino.** Carga `programas/controllino_eb01/controllino_eb01.ino`. Monitor serie a 115200.
4. **OPC UA.** En el explorador (`localhost:8600`, *Editor*) crea el objeto `Bombeo` con cuatro variables `UInt16` de
   solo lectura, origen *pasarela Modbus* (192.168.10.11, 502, unidad 1, *holding registers*): `Presion` (0),
   `BombaMarcha` (1), `Bomba` (4) y `Alarma` (5). Guarda y reinicia, y **después de cada guardado** ejecuta
   `.\scripts\corregir_opcua.ps1` (ver más abajo). El modelo usado está en `opcua/modelo_exportado.json`.
5. **ChirpStack** (`localhost:8089`). Aplicación `banco-l10`, perfil `us915-fsb2-banco` (US915, sub-banda 2, OTAA)
   con el decodificador `programas/decodificador_chirpstack.js`. Da de alta la pasarela con el identificador de su
   etiqueta.
6. **Nodo.** Carga `programas/nodo_tr01_plc14/nodo_tr01_plc14.ino` con la antena puesta. Lee el `HWEUI` en el monitor
   serie, crea el dispositivo en ChirpStack, genera su AppKey, ponla en `credenciales.h` y vuelve a cargar. El nombre
   del dispositivo debe ser el de la clave `dispositivo` de `pf_odoo.json` (en el banco: `nodo-tr01-fisico`).
7. **Pasarela.** IP fija 192.168.10.70, servidor 192.168.10.1, puertos 1700, US915 canales 8–15 y 65. En el banco
   no se unió al servidor hasta ponerle la IP fija.
8. **Odoo** (`localhost:8069`). Crea la base `banco` sin datos de demostración, instala *Mantenimiento* y crea los
   equipos `B-101 Bomba de impulsión` y `TR-01 Tanque de reserva`. Pon su usuario, contraseña e identificadores en
   `pf_odoo.json` y vuelve a ejecutar `arrancar.ps1`.
9. **Node-RED** (`localhost:1880`). Importa `nodered/flows_presencial.json` (pestañas «Supervisión» y «Gestión») y
   pulsa *Deploy*. El tablero está en `localhost:1880/dashboard/planta`.

## Uso

| Qué | Cómo |
|---|---|
| Cambiar la presión | monitor serie del Controllino: `8.5` y Enter |
| Cambiar el nivel y poner la hora al nodo | `python scripts\nodo.py`, luego `nivel 15`; `salir` al terminar |
| Arrancar y parar la bomba, rearmar | pulsadores I16, I17 e I18 |
| Leer el PLC sin OPC UA | `docker stop opcua-py` y `python scripts\plc.py` (el PLC atiende un cliente a la vez) |
| Terminar | `.\scripts\parar.ps1`, y `.\scripts\reanudar_virtual.ps1` si usas el banco virtual |

Si tras reiniciar `opcua-py` el tablero sigue en «SIN DATOS», haz un *Deploy* de tipo *Full* en Node-RED.

## Fallo del editor OPC UA del ot-lab

Con una variable entera leída por «pasarela Modbus», el `server.py` generado se cae al arrancar
(`TypeError: type Variant doesn't define __round__ method`), y también si el equipo Modbus deja de responder.
`scripts/corregir_server.py` arregla el archivo generado sin tocar el laboratorio.

## Contenido

| Carpeta | Contenido |
|---|---|
| `programas/` | Controllino (EB-01), PLC 14 (TR-01) y decodificador de ChirpStack |
| `opcua/` | Modelo del objeto `Bombeo` y proyecto de UaExpert |
| `nodered/` | Flujo del proyecto y exportación completa |
| `odoo/`, `red/` | Archivos de composición |
| `scripts/` | Arranque, parada, consola del nodo, lector Modbus, corrección OPC UA y diagrama |
| `evidencias/` | Registros, capturas y fotos del banco, por fase |
| `informe/` | Informe IEEE (LaTeX y PDF) |

No se versionan `.env`, `pf_odoo.json`, `credenciales.h` ni ninguna contraseña o AppKey.
