# Fase 2, paso 15: desconexión del cable Ethernet del Controllino (21-12-2026)

| Momento | Observado |
|---|---|
| 12:05:55,7 | Última hora de origen actualizada por el servidor OPC UA |
| 12:05:56 | El PC deja de recibir respuesta del PLC (ping) |
| ~12:06:18 | UaExpert: Presion 614, estado Good, sin ningún aviso (captura uaexpert_sin_cable) |
| 12:06:44 | Las cuatro variables: último valor, estado Good, hora de origen detenida en 12:05:55,7 |
| 12:07:09 | El PLC responde de nuevo (cable reconectado) |
| 12:07:12,8 | Valores con hora de origen al día |

Recuperación: unos 4 s después de que el PLC responde, sin reiniciar nada.

## Comparación con la predicción (b)
No se cumplió. Se esperaba estado Bad; el servidor mantiene el último valor con estado Good.
La parte del tablero todavía no está probada (Fase 4).

## Causa
En `server.py`, cuando el PLC no responde, `leer_modbus` devuelve `None` y no se escribe la variable:
se conserva el último valor y su calidad. Solo la hora de origen delata que el dato es viejo.
En UaExpert ni eso se ve: la suscripción avisa cuando cambian el valor o el estado.

## Sobre los registros
`fallo_opcua_20261221_1204.log` se cortó al desconectar el cable (el cliente perdió la sesión OPC UA);
`fallo_opcua_b_*.log` es el registro relanzado con reconexión, desde las 12:06:44.

## Parte del tablero (segunda desconexión, probada después)
| Momento | Observado |
|---|---|
| 13:47:46 | Se desconecta el cable del Controllino |
| 13:48:08 aprox. | Tablero, bomba: "SIN DATOS (límite 5 s)", antigüedad 22 s. OPC UA sigue en Good con origen 13:47:45 |
| 13:48:08 aprox. | Tablero, tanque (radio): "al día" |
| 13:48:24 | El PLC vuelve a responder |

En el tablero la predicción (b) sí se cumplió: avisa que no hay datos, porque calcula la antigüedad
con la hora de origen y no se fía del estado Good.
