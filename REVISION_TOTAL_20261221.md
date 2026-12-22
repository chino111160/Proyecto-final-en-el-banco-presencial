# Revisión total del proyecto presencial (21-12-2026, banco 3)

Cotejado con `ii-pf-presencial-v1.pdf`, págs. 13 a 24.

## Entregables (sección de la pág. 18-19)

| N.º | Entregable | Estado | Dónde |
|---|---|---|---|
| 1 | Informe IEEE | Borrador hecho (sin el anexo PF.9, por decisión propia) | `informe/PF_Alvarado_Plasencia.pdf` |
| 2 | Visto bueno del docente F0 a F6 | **Falta** (docente) | Hoja impresa, Tabla PF.9, pág. 20 |
| 3 | Pirámide CIM de una página | Hecha | `PIRAMIDE_banco_presencial.svg` |
| 4 | Programas con autor y sin claves | Hecho | `programas/` |
| 5 | Modelo OPC UA y cuatro capturas del cliente | Hecho | `opcua/`, `evidencias/F2_opcua/` |
| 6 | ChirpStack: pasarela, unión, ascendente, decodificador | Hecho | `evidencias/F3_lorawan/` |
| 7 | Flujos exportados y tablero con dos antigüedades | Hecho | `nodered/`, `evidencias/F4_nodered/` |
| 8 | Odoo: equipos, antes y después, solicitud con campos | Hecho | `evidencias/F5_odoo/` |
| 9 | Tablas PF.7 y PF.8 | Llenas abajo | este archivo |
| 10 | Captura de red Modbus TCP | Hecha | `evidencias/F1_plc/modbus_*.pcapng` |
| 11 | Fotos: montaje con antena, Ethernet, pasarela | Hecho | `evidencias/fotos/` |
| 12 | Repositorio Git con README de réplica, sin claves | Publicado en github.com/chino111160/Proyecto-final-en-el-banco-presencial | `README.md` |

## Tabla PF.7: recorrido de los datos y solicitudes

| Dato | Eslabón | Dónde se mira | ¿Se ve? | Valor leído |
|---|---|---|---|---|
| Presión (bomba) | Controllino, por Modbus TCP | `mbpoll` | Sí | 409 (4,0 bar) y 716 (7,0 bar) |
| | `opcua-py`, por OPC UA | UaExpert | Sí | 409 y 716 |
| | Node-RED | tablero | Sí | 4 bar y 7 bar |
| Nivel (tanque) | ChirpStack, objeto decodificado | su web | Sí | 15 % |
| | Broker MQTT | `mosquitto_sub` | Sí | 15 |
| | Node-RED | tablero | Sí | 15 % |
| Solicitud en Odoo | Alarma de la bomba | Mantenimiento | Sí | «B-101: sobrepresión (R1), 8.5 bar», prioridad 3 |
| | Alarma del tanque | Mantenimiento | Sí | «TR-01: alarma de tanque (R2), nivel 15.0 %», prioridad 2 |
| | Alarma repetida: no se duplica | Mantenimiento | Sí | Con la alarma activa en varios envíos siguió una sola |

## Tabla PF.8: trazabilidad

| Elemento | Nivel CIM | Protocolo | Evidencia |
|---|---|---|---|
| PLC de bombeo | 1 | Modbus TCP, 502 | `F1_plc/mbpoll_*.log`, `modbus_*.pcapng` |
| Servidor OPC UA | 2 | OPC UA, 4840 | `opcua/modelo_exportado.json`, `F2_opcua/` |
| UaExpert | 2 | OPC UA | `F2_opcua/uaexpert_*.jpg` |
| Nodo LoRaWAN del tanque | 1 | LoRaWAN US915, OTAA | `F3_lorawan/chirpstack_union_join.jpg` |
| Pasarela LoRaWAN y ChirpStack | 2 | UDP 1700, MQTT | `F3_lorawan/chirpstack_pasarela_en_linea.jpg` |
| Node-RED (tablero y reglas) | 2 y 3 | OPC UA, MQTT, JSON-RPC | `nodered/flows_exportados_todos_*.json`, `F4_nodered/` |
| Odoo | 4 | HTTP + JSON-RPC, 8069 | `F5_odoo/` |

## Cosas que hay que declarar en el informe

- Presión y nivel **simulados** por puerto serie (aceptado por el docente); temperatura fija de 20 °C.
- El banco no tiene DS3231 (Pasos 16 y 26): `ts_nodo` sale del reloj interno del ESP32, puesto por USB con
  `scripts/nodo.py`; se pierde si el PLC se reinicia. Verificado a las 14:46: `ts_nodo` y la llegada difieren 0 s.
  Las mediciones anteriores a las 14:43 usaron la hora de llegada a ChirpStack.
- Cliente OPC UA usado: UaExpert. Banco 3. Trabajo individual (la rúbrica supone dos integrantes).
- El nodo del tanque se detuvo reteniendo el ESP32 en reinicio, no se le quitó la alimentación.
- Tras reiniciar `opcua-py` hizo falta un Deploy completo en Node-RED.
- En el broker queda un mensaje retenido antiguo del banco virtual en `planta/erp/solicitud`.
- Las predicciones de la sección d) las redactó la IA a pedido mío.
