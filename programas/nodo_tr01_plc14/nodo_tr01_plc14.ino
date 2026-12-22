/* =====================================================================
   Proyecto final M8 «Del campo al ERP» - variante presencial
   Nodo del tanque TR-01: ESP32 PLC 14 + RN2903, LoRaWAN clase A,
   US915 sub-banda 2 (canales 8-15 y 65), unión OTAA.
   Autor: Efraín Adolfo Alvarado Plasencia

   Es el programa de la práctica L10 (partes I a III) con un solo cambio de
   función: en lugar de consultar al Controllino por RS-485, el PLC 14 lee sus
   propias entradas (nivel en I0.7) y calcula las alarmas. El banco no tiene
   DS3231: la hora la lleva el reloj interno del ESP32 (orden «hora <unix>»).

   Trama de 9 B, big-endian, puerto 10 (la misma de L10):
     byte 0      b7-b4 = 1 (versión) | b3 alarma T | b2 alarma nivel
     bytes 1-2   temperatura en décimas de °C (valor FIJO declarado en el informe)
     bytes 3-4   nivel en décimas de %
     bytes 5-8   hora Unix (UTC) del nodo; 0 si el reloj no está en hora

   IDE de Arduino: placa «14 IOS PLC Family», modelo «ESP32 PLC 14»,
   Extension module 1 = «LoRa (America)».
   ANTENA de 915 MHz en el slot LORA ANTES de alimentar el PLC.

   Órdenes por el monitor serie (115200, fin de línea LF):
     estado | enviar | periodo <s> | dr <0-3> | unir | hora <unix>
     nivel <0-100>   NIVEL SIMULADO: el banco no tiene potenciómetro
     min  (con P2 al mínimo)   max  (con P2 al máximo)   -> calibra el nivel
   ===================================================================== */
#include <HardwareSerialPIC.h>
#include <Wire.h>
#include <Preferences.h>
#include <time.h>
#include <sys/time.h>
#include "credenciales.h"       // APP_KEY_HEX (ver credenciales.ejemplo.h; no se versiona)

#if !defined(EXPANSION_MODULE_LORA_AMERICA)
  #error "Selecciona en el IDE: Herramientas > Extension module 1 > LoRa (America)"
#endif

#if defined(PLC14IOS_V4) && !defined(PLC14IOS_SMARTLIGHT)
  #define PIN_NIVEL I0_7_V      // en la versión v4 la entrada de tensión tiene su propio nombre
#else
  #define PIN_NIVEL I0_7
#endif

#define TEMP_FIJA_DECIMAS 200   // 20,0 °C: valor fijo, no hay sensor de temperatura
#define NIVEL_SIMULADO    1     // 1 = nivel por monitor serie; 0 = potenciómetro en I0.7
#define SUB_BANDA         2     // us915_1 en ChirpStack
#define FPORT             10
#define DR_INICIAL        3     // SF7/125 kHz: banco y pasarela a pocos metros
#define PWRIDX            7     // US915: 30 - 2*7 = 16 dBm (suficiente en el laboratorio)
#define PERIODO_S         30    // para demostrar en clase sin esperas largas
#define DS3231_DIR        0x68

Preferences ajustes;
uint16_t crudoMin = 0, crudoMax = 4095;   // calibración del nivel (se guarda en el PLC)

uint16_t simNivel = 500;                  // nivel simulado en décimas de % (50,0 %)

bool     unido = false;
int      drActual = DR_INICIAL;
uint32_t periodoMs = PERIODO_S * 1000UL;
uint32_t tUltimoEnvio = 0;
uint32_t envios = 0, enviosOk = 0;
String   hweui;
String   lineaSerie;

// ------------------------------------------------------------- Entradas
uint16_t leerCrudo() {
  uint32_t suma = 0;
  for (int i = 0; i < 8; i++) { suma += analogRead(PIN_NIVEL); delay(2); }
  return suma / 8;
}

uint16_t nivelDecimas() {                 // 0..1000 = 0,0..100,0 %
#if NIVEL_SIMULADO
  return simNivel;
#endif
  long n = (long)(leerCrudo() - (long)crudoMin) * 1000L / max(1L, (long)crudoMax - (long)crudoMin);
  return constrain(n, 0L, 1000L);
}

// ------------------------------------------------------------- Reloj DS3231 (UTC)
uint8_t aBcd(int v)   { return ((v / 10) << 4) | (v % 10); }
int     deBcd(uint8_t b) { return (b >> 4) * 10 + (b & 0x0F); }

long diasDesde1970(int a, int m, int d) {
  a -= m <= 2;
  long era = a / 400;
  unsigned aoe = a - era * 400;
  unsigned doy = (153 * (m + (m > 2 ? -3 : 9)) + 2) / 5 + d - 1;
  unsigned doe = aoe * 365 + aoe / 4 - aoe / 100 + doy;
  return era * 146097L + (long)doe - 719468L;
}

bool leerRegistros(uint8_t reg, uint8_t* destino, uint8_t n) {
  Wire.beginTransmission(DS3231_DIR);
  Wire.write(reg);
  if (Wire.endTransmission() != 0) return false;
  if (Wire.requestFrom((uint8_t)DS3231_DIR, n) != n) return false;
  for (uint8_t i = 0; i < n; i++) destino[i] = Wire.read();
  return true;
}

uint32_t horaDS3231() {                    // 0 = sin reloj o sin poner en hora
  uint8_t estado, r[7];
  if (!leerRegistros(0x0F, &estado, 1) || (estado & 0x80)) return 0;   // el oscilador se detuvo
  if (!leerRegistros(0x00, r, 7)) return 0;
  int s = deBcd(r[0]), mi = deBcd(r[1]), h = deBcd(r[2] & 0x3F);
  int d = deBcd(r[4]), mes = deBcd(r[5] & 0x1F), a = 2000 + deBcd(r[6]);
  uint32_t t = diasDesde1970(a, mes, d) * 86400UL + h * 3600UL + mi * 60UL + s;
  return t > 1700000000UL ? t : 0;
}

bool ponerHora(uint32_t unix) {
  long z = unix / 86400UL + 719468L;
  uint32_t seg = unix % 86400UL;
  long era = z / 146097L;
  unsigned doe = z - era * 146097L;
  unsigned aoe = (doe - doe / 1460 + doe / 36524 - doe / 146096) / 365;
  unsigned doy = doe - (365 * aoe + aoe / 4 - aoe / 100);
  unsigned mp = (5 * doy + 2) / 153;
  int d = doy - (153 * mp + 2) / 5 + 1;
  int mes = mp < 10 ? mp + 3 : mp - 9;
  int a = aoe + era * 400 + (mes <= 2);

  Wire.beginTransmission(DS3231_DIR);
  Wire.write((uint8_t)0x00);
  Wire.write(aBcd(seg % 60));
  Wire.write(aBcd((seg / 60) % 60));
  Wire.write(aBcd(seg / 3600));            // formato de 24 h
  Wire.write((uint8_t)1);                  // día de la semana (no se usa)
  Wire.write(aBcd(d));
  Wire.write(aBcd(mes));
  Wire.write(aBcd(a - 2000));
  if (Wire.endTransmission() != 0) return false;

  uint8_t estado = 0;
  leerRegistros(0x0F, &estado, 1);
  Wire.beginTransmission(DS3231_DIR);
  Wire.write((uint8_t)0x0F);
  Wire.write((uint8_t)(estado & 0x7F));    // borra la marca «oscilador detenido»
  return Wire.endTransmission() == 0;
}

// ------------------------------------------------------------- Hora del nodo
// DS3231 si responde; si no, el reloj interno del ESP32. El reloj interno se
// pone con «hora <unix>» y se pierde al reiniciar el PLC.
uint32_t horaNodo() {                      // 0 = sin poner en hora
  uint32_t t = horaDS3231();
  if (t) return t;
  time_t ahora = time(nullptr);
  return ahora > 1700000000L ? (uint32_t)ahora : 0;
}

// ------------------------------------------------------------- RN2903
String leerLinea(uint32_t ms) {
  String s; uint32_t t0 = millis();
  while (millis() - t0 < ms) {
    while (SerialPIC.available()) {
      char ch = (char)SerialPIC.read();
      if (ch == '\n') { s.trim(); return s; }
      if (ch != '\r') s += ch;
    }
    delay(2);
  }
  s.trim();
  return s;
}

String cmd(const String& c, uint32_t ms = 2000) {
  delay(50);
  while (SerialPIC.available()) SerialPIC.read();
  SerialPIC.print(c); SerialPIC.print("\r\n");
  return leerLinea(ms);
}

bool cfg(const String& c, const char* mostrar = nullptr) {   // debe responder "ok"
  String r = cmd(c);
  if (r != "ok") {
    Serial.printf("!! '%s' -> '%s'\n", mostrar ? mostrar : c.c_str(), r.c_str());
    return false;
  }
  return true;
}

bool arrancarRadio() {
  pinMode(LORA_RST, OUTPUT);
  digitalWrite(LORA_RST, HIGH); delay(10);
  digitalWrite(LORA_RST, LOW);  delay(10);
  digitalWrite(LORA_RST, HIGH); delay(10);
  SerialPIC.begin(57600);
  delay(1000);
  for (int i = 0; i < 10; i++) {                // autobaud: break + 0x55
    SerialPIC.write((uint8_t)0x00); SerialPIC.write((uint8_t)0x55); SerialPIC.print("\r\n");
    delay(300);
    String v = cmd("sys get ver");
    if (v.startsWith("RN2903")) { Serial.printf("Modulo: %s\n", v.c_str()); return true; }
    delay(700);
  }
  Serial.println("[ERROR] el RN2903 no responde: Extension module 1 = LoRa (America), modulo y antena.");
  return false;
}

void configurarMac() {
  bool ok = cfg("mac reset");
  ok = cfg("mac set deveui " + hweui) && ok;
  ok = cfg("mac set appeui 0000000000000000") && ok;
  ok = cfg(String("mac set appkey ") + APP_KEY_HEX, "mac set appkey ****") && ok;   // la clave no se imprime
  ok = cfg(String("mac set pwridx ") + PWRIDX) && ok;
  ok = cfg("mac set adr off") && ok;
  ok = cfg("mac set ar off") && ok;
  const int primero = (SUB_BANDA - 1) * 8, ch500 = 64 + (SUB_BANDA - 1);
  int errores = 0;
  for (int ch = 0; ch < 72; ch++) {
    bool on = (ch >= primero && ch <= primero + 7) || ch == ch500;
    if (cmd(String("mac set ch status ") + ch + (on ? " on" : " off"), 600) != "ok") errores++;
  }
  Serial.printf("MAC configurada (%s): sub-banda %d = canales %d-%d + %d, %d errores de canal\n",
                ok ? "ok" : "con errores", SUB_BANDA, primero, primero + 7, ch500, errores);
}

bool claveVacia() { return String(APP_KEY_HEX) == "00000000000000000000000000000000"; }

bool unirse() {
  unido = false;
  if (claveVacia()) {
    Serial.printf("[SIN CLAVE] registra el DevEUI %s en ChirpStack y pon su AppKey en credenciales.h\n", hweui.c_str());
    return false;
  }
  for (int i = 1; i <= 5; i++) {
    uint32_t t0 = millis();
    String r1 = cmd("mac join otaa", 3000);
    if (r1 != "ok") { Serial.printf("JOIN,%d,rechazo_inmediato,%s\n", i, r1.c_str()); delay(2000); continue; }
    String r2 = leerLinea(20000);
    Serial.printf("JOIN,%d,%s,%lu ms\n", i, r2.length() ? r2.c_str() : "sin_respuesta", (unsigned long)(millis() - t0));
    if (r2 == "accepted") {
      cfg(String("mac set dr ") + drActual);
      Serial.printf("Union OTAA completada: DevAddr %s, DR%d\n", cmd("mac get devaddr").c_str(), drActual);
      unido = true;
      return true;
    }
    delay(1500);
  }
  return false;
}

// ------------------------------------------------------------- Trama y envío
void enviar() {
  if (!unido && !unirse()) return;

  uint16_t temp = TEMP_FIJA_DECIMAS;
  uint16_t niv  = nivelDecimas();
  bool aT = temp < 50 || temp > 300;       // fuera de [5, 30] °C
  bool aN = niv < 200 || niv > 900;        // fuera de [20, 90] %
  uint32_t ts = horaNodo();

  uint8_t t[9];
  t[0] = (1 << 4) | (aT ? 0x08 : 0) | (aN ? 0x04 : 0);
  t[1] = temp >> 8; t[2] = temp & 0xFF;
  t[3] = niv >> 8;  t[4] = niv & 0xFF;
  t[5] = ts >> 24;  t[6] = ts >> 16; t[7] = ts >> 8; t[8] = ts & 0xFF;
  char hex[19];
  for (int i = 0; i < 9; i++) sprintf(hex + 2 * i, "%02X", t[i]);

  String fcnt = cmd("mac get upctr");
  String r1;
  for (int i = 0; i < 3; i++) {
    r1 = cmd(String("mac tx uncnf ") + FPORT + " " + hex, 3000);
    if (r1 != "busy") break;
    delay(1000);
  }
  String r2 = (r1 == "ok") ? leerLinea(15000) : r1;   // mac_tx_ok | mac_rx ... | mac_err
  envios++;
  if (r2 == "mac_tx_ok" || r2.startsWith("mac_rx")) enviosOk++;
  if (r1 == "not_joined" || r1 == "frame_counter_err_rejoin_needed") unido = false;
  // TX,fcnt,dr,temp,nivel,aT,aN,hora,trama,resultado
  Serial.printf("TX,%s,%d,%u.%u,%u.%u,%d,%d,%lu,%s,%s\n", fcnt.c_str(), drActual, temp / 10, temp % 10,
                niv / 10, niv % 10, aT, aN, (unsigned long)ts, hex, r2.length() ? r2.c_str() : "sin_respuesta");
}

// ------------------------------------------------------------- Órdenes
void estado() {
  uint16_t c = leerCrudo(), n = nivelDecimas();
  Serial.printf("HWEUI (DevEUI) %s | unido %d | DR%d | periodo %lu s | envios %lu (ok %lu)\n", hweui.c_str(), unido,
                drActual, (unsigned long)(periodoMs / 1000), (unsigned long)envios, (unsigned long)enviosOk);
  Serial.printf("Nivel%s: crudo %u | %u.%u %% | calibracion min=%u max=%u\n", NIVEL_SIMULADO ? " SIMULADO" : "",
                c, n / 10, n % 10, crudoMin, crudoMax);
#if defined(PLC14IOS_V4) && !defined(PLC14IOS_SMARTLIGHT)
  Serial.printf("v4: crudo I0_7_V=%d | crudo I0_7_MA=%d\n", analogRead(I0_7_V), analogRead(I0_7_MA));
#endif
  Serial.printf("Hora del nodo: %lu (Unix UTC; 0 = sin poner en hora) | DS3231: %s\n",
                (unsigned long)horaNodo(), horaDS3231() ? "responde" : "no hay");
}

void calibrar(bool esMaximo) {
  uint16_t c = leerCrudo();
  if (esMaximo) crudoMax = c; else crudoMin = c;
  ajustes.putUShort(esMaximo ? "max" : "min", c);
  Serial.printf("Calibrado %s = %u\n", esMaximo ? "100 %" : "0 %", c);
}

void comando(String l) {
  l.trim();
  if (l == "enviar") enviar();
  else if (l == "estado") estado();
  else if (l == "unir") { configurarMac(); unirse(); }
  else if (l == "min") calibrar(false);
  else if (l == "max") calibrar(true);
  else if (l.startsWith("dr ")) {
    int d = l.substring(3).toInt();
    if (d >= 0 && d <= 3 && cfg(String("mac set dr ") + d)) { drActual = d; Serial.printf("DR%d\n", d); }
  }
  else if (l.startsWith("periodo ")) {
    long s = l.substring(8).toInt();
    if (s == 0 || s >= 10) { periodoMs = s * 1000UL; Serial.printf("periodo %ld s\n", s); }
  }
  else if (l.startsWith("nivel ")) {
    String v = l.substring(6); v.trim(); v.replace(',', '.');
    float p = v.toFloat();
    if (v.length() && isDigit(v[0]) && p >= 0 && p <= 100) {
      simNivel = (uint16_t)(p * 10 + 0.5f);
      Serial.printf("Nivel simulado: %u.%u %% (sale en el proximo envio)\n", simNivel / 10, simNivel % 10);
    } else Serial.println("Escribe: nivel <0-100>");
  }
  else if (l.startsWith("hora ")) {
    uint32_t u = strtoul(l.c_str() + 5, nullptr, 10);
    if (u > 1700000000UL) {
      timeval tv = { (time_t)u, 0 };
      settimeofday(&tv, nullptr);
      Serial.println(ponerHora(u) ? "Nodo y DS3231 en hora" : "Nodo en hora (reloj interno, sin DS3231)");
    } else Serial.println("Escribe: hora <segundos Unix>");
  }
  else Serial.println("estado | enviar | periodo <s> | dr <0-3> | unir | hora <unix> | nivel <0-100>");
}

void setup() {
  Serial.begin(115200);
  delay(1500);
  Serial.println("\n=== Nodo TR-01: ESP32 PLC 14 -> LoRaWAN (RN2903, US915 sub-banda 2) ===");
  Wire.begin();

  ajustes.begin("tr01");
  crudoMin = ajustes.getUShort("min", 0);
  crudoMax = ajustes.getUShort("max", 4095);

  if (horaNodo() == 0) Serial.println("[AVISO] nodo sin hora: envia 'hora <unix>'");
  if (arrancarRadio()) {
    hweui = cmd("sys get hweui");
    Serial.printf("HWEUI de fabrica (registralo como DevEUI en ChirpStack): %s\n", hweui.c_str());
    configurarMac();
    unirse();
  }
  tUltimoEnvio = millis() - periodoMs + 5000;   // primer envío a los 5 s
}

void loop() {
  while (Serial.available()) {
    char ch = (char)Serial.read();
    if (ch == '\r') continue;
    if (ch == '\n') { if (lineaSerie.length()) comando(lineaSerie); lineaSerie = ""; }
    else if (lineaSerie.length() < 80) lineaSerie += ch;
  }

  if (periodoMs && millis() - tUltimoEnvio >= periodoMs) {
    tUltimoEnvio = millis();
    enviar();
  }
}
