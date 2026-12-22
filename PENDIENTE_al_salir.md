# Montar y desmontar el banco (notas para el día de la validación)

## Pendiente del 21-12-2026
- **Pasarela HT-M7603** (ID 40D63CFFFE8113AD): estaba en DHCP y se le puso IP fija 192.168.10.70. **No está
  confirmado que haya vuelto a DHCP.** Para devolverla: Wi-Fi HT-M7603-13AD, http://192.168.8.1, *Status > Eth IP
  Setting*, **DHCP**, *Apply*. Lo demás no se cambió (servidor 192.168.10.1, puertos 1700, US915, canales 8-15 y 65).
- La red de la computadora ya quedó como estaba (solo automática).

## Para volver a montar
1. PC, PowerShell como administrador:
   `netsh interface ipv4 set interface Ethernet dhcpstaticipcoexistence=enabled`
   `netsh interface ipv4 add address name=Ethernet address=192.168.10.1 mask=255.255.255.0`
2. Pasarela: *Eth IP Setting* en **STATIC**, 192.168.10.70, máscara 255.255.255.0.
3. Contenedores: `scripts\arrancar.ps1`
4. Si el tablero dice «SIN DATOS» en la bomba: en Node-RED (:1880), flecha de *Deploy > Full > Deploy*.
5. Cambiar la presión (no hay P1): monitor serie del Controllino, 115200, escribir `8.5` y Enter.
6. Nodo del tanque: en la carpeta `presencial`, `python scripts\nodo.py`. Pone la hora solo (no hay DS3231);
   para cambiar el nivel (no hay P2) escribir `nivel 15` y Enter; `salir` al terminar. No usar a la vez el monitor serie.
   Si una placa se reinicia: la presión vuelve a 3,0 bar y el nodo pierde la hora hasta volver a ejecutar esto.
7. Rearme de la alarma de la bomba: presión bajo 7 bar y pulsar I18.

## Al terminar
1. Pasarela de vuelta a **DHCP** y *Apply*.
2. PC, PowerShell como administrador:
   `netsh interface ipv4 delete address name=Ethernet address=192.168.10.1`
   `netsh interface ipv4 set interface Ethernet dhcpstaticipcoexistence=disabled`
3. `scripts\parar.ps1` y, para volver al banco virtual, `scripts\reanudar_virtual.ps1`.
