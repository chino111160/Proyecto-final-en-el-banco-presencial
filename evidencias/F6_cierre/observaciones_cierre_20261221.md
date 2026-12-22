# Observaciones del cierre (21-12-2026)

- P38: con la pasarela OPC UA detenida, plc.py leyó 716 cuentas (7,0 bar) y 409 (4,0 bar); UaExpert y tablero
  mostraron los mismos valores (capturas P38_*).
- Al volver a arrancar opcua-py, Node-RED quedó reintentando la sesión OPC UA y no entregó datos en la comprobación
  hecha unos 25 s después. Se recuperó al reiniciar los flujos (Deploy completo). No se midió si se habría
  recuperado solo esperando más.
- P40, nodo del tanque: se detuvo reteniendo el ESP32 en reinicio por USB (no se le quitó la alimentación), de
  14:12:30 a 14:14:51. El tablero marcó "SIN DATOS (límite 75 s)" en el tanque y "al día" en la bomba. Al soltarlo
  se unió de nuevo (14:15:05) y volvió a enviar.
- Presión y nivel simulados (órdenes por USB); el docente lo acepta.
