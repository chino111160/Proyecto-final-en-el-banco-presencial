/* =====================================================================
   Proyecto final M8 «Del campo al ERP» - variante presencial
   PLC de bombeo EB-01: Controllino Mega, servidor Modbus TCP
   192.168.10.11, puerto 502, unidad 1.
   Autor: Efraín Adolfo Alvarado Plasencia

   Base: esqueleto del Taller 3b (lámina 17), reescrito para que la lectura
   de entradas, la lógica y la protección corran en cada ciclo, haya o no un
   cliente conectado (la protección no depende de la red).

   Holding registers (base 0):
     0  presión de impulsión, 0-1023 (0-10 bar)      SIMULADA (o P1 en A0)
     1  bomba realmente en marcha (0/1)              lectura de R0
     4  orden de la bomba (0/1), admite FC6          relé R0
     5  baliza de alarma (0/1)                       relé R1
   Pulsadores: I16 marcha, I17 paro, I18 rearme de la alarma.
   Pilotos del panel (copia de los relés): D0 bomba, D2 alarma.

   PRESIÓN SIMULADA: el banco no tiene potenciómetro. En el monitor serie
   (115200) se escribe la presión en bar, de 0 a 10 (ej.: 8.5) y Enter.
   Dispara con 8.1 o más; rearma (I18) con 6.9 o menos. Al abrir el monitor
   el Controllino se reinicia y vuelve a 3,0 bar.

   IDE de Arduino: placa «CONTROLLINO MEGA». Librerías: CONTROLLINO,
   Ethernet, ArduinoModbus y ArduinoRS485.
   ===================================================================== */
#include <Controllino.h>
#include <SPI.h>
#include <Ethernet.h>
#include <ArduinoRS485.h>
#include <ArduinoModbus.h>

// 1 = la presión se escribe en el monitor serie; 0 = se lee P1 en A0.
#define PRESION_SIMULADA 1
const uint16_t SIM_INICIAL = 307;      // 3,0 bar

// Calibración: lectura de A0 con P1 al máximo. Se ve como «crudo=» en el
// monitor serie. Si con P1 al máximo marca menos de 1023, escribir aquí ese valor.
const uint16_t A0_CRUDO_MAX = 1023;

const uint16_t UMBRAL_DISPARO = 818;   // presión > 818 cuentas (8,0 bar)
const uint16_t UMBRAL_REARME  = 716;   // rearme solo con presión < 716 (7,0 bar)

enum { REG_PRESION = 0, REG_MARCHA = 1, REG_ORDEN = 4, REG_ALARMA = 5, N_REG = 6 };

byte mac[] = {0xDE, 0xAD, 0xBE, 0xEF, 0x00, 0x11};
IPAddress ip(192, 168, 10, 11);

EthernetServer servidor(502);
EthernetClient cliente;        // global: ModbusTCPServer guarda un puntero a este objeto
ModbusTCPServer modbus;

bool orden = false;            // orden vigente de la bomba (registro 4)
bool alarma = false;           // alarma enclavada (registro 5)
uint16_t crudo = 0, presion = 0;
uint16_t simCuentas = SIM_INICIAL;   // presión simulada, 0-1023

// Lee del monitor serie la presión en bar (acepta punto o coma).
void leerPresionSimulada() {
  static char linea[12];
  static uint8_t n = 0;
  static unsigned long tUltimo = 0;
  bool fin = false;
  while (Serial.available() && !fin) {
    char c = Serial.read();
    tUltimo = millis();
    if (c == '\n' || c == '\r') fin = true;
    else if (n < sizeof(linea) - 1) linea[n++] = (c == ',') ? '.' : c;
  }
  if (n == 0 || (!fin && millis() - tUltimo < 200UL)) return;
  linea[n] = 0;
  n = 0;
  char* resto;
  double bar = strtod(linea, &resto);
  if (resto != linea && *resto == 0 && bar >= 0.0 && bar <= 10.0) {
    simCuentas = (uint16_t)(bar * 102.3 + 0.5);
    Serial.print(F("Presion simulada: ")); Serial.print(bar, 1); Serial.println(F(" bar"));
  } else {
    Serial.println(F("Escribe la presion en bar, de 0 a 10 (ej.: 8.5)"));
  }
}

// Atiende como mucho un cliente. El más nuevo reemplaza al anterior: así la
// pasarela puede reconectar aunque la conexión vieja quedara colgada al
// desenchufar el cable.
void atenderRed() {
  EthernetClient nuevo = servidor.accept();
  if (nuevo) {
    if (cliente) cliente.stop();
    cliente = nuevo;
    cliente.setConnectionTimeout(100);   // que cerrar una conexión muerta no frene la lógica
    modbus.accept(cliente);
  }
  if (!cliente) return;
  if (!cliente.connected()) { cliente.stop(); return; }

  modbus.poll();
  long escrito = modbus.holdingRegisterRead(REG_ORDEN);
  if (escrito != (orden ? 1 : 0)) orden = (escrito != 0);   // escritura FC6 desde la red
}

void logicaLocal() {
#if PRESION_SIMULADA
  crudo = simCuentas;
  presion = simCuentas;
#else
  crudo = analogRead(CONTROLLINO_A0);
  uint32_t escalado = (uint32_t)crudo * 1023UL / A0_CRUDO_MAX;
  presion = escalado > 1023UL ? 1023 : (uint16_t)escalado;
#endif

  if (digitalRead(CONTROLLINO_I16)) orden = true;     // marcha
  if (digitalRead(CONTROLLINO_I17)) orden = false;    // paro (tiene prioridad sobre marcha)

  if (presion > UMBRAL_DISPARO) {
    alarma = true;
  } else if (alarma && digitalRead(CONTROLLINO_I18) && presion < UMBRAL_REARME) {
    alarma = false;                                    // rearme: I18 y presión baja
  }

  if (alarma) orden = false;                           // la protección prevalece sobre toda orden

  digitalWrite(CONTROLLINO_R0, orden ? HIGH : LOW);
  digitalWrite(CONTROLLINO_R1, alarma ? HIGH : LOW);
  digitalWrite(CONTROLLINO_D0, orden ? HIGH : LOW);    // piloto del panel: bomba
  digitalWrite(CONTROLLINO_D2, alarma ? HIGH : LOW);   // piloto del panel: alarma
}

void publicarRegistros() {
  modbus.holdingRegisterWrite(REG_PRESION, presion);
  modbus.holdingRegisterWrite(REG_MARCHA, digitalRead(CONTROLLINO_R0) ? 1 : 0);
  modbus.holdingRegisterWrite(REG_ORDEN, orden ? 1 : 0);
  modbus.holdingRegisterWrite(REG_ALARMA, alarma ? 1 : 0);
}

void trazaSerie() {
  static unsigned long ultimo = 0;
  if (millis() - ultimo < 1000UL) return;
  ultimo = millis();
#if PRESION_SIMULADA
  Serial.print(F("[SIM] "));
#endif
  Serial.print(F("crudo="));     Serial.print(crudo);
  Serial.print(F(" presion="));  Serial.print(presion);
  Serial.print(F(" orden="));    Serial.print(orden);
  Serial.print(F(" alarma="));   Serial.print(alarma);
  Serial.print(F(" cliente="));  Serial.println(cliente && cliente.connected() ? 1 : 0);
}

void setup() {
  Serial.begin(115200);

  pinMode(CONTROLLINO_I16, INPUT);
  pinMode(CONTROLLINO_I17, INPUT);
  pinMode(CONTROLLINO_I18, INPUT);
  pinMode(CONTROLLINO_R0, OUTPUT);
  pinMode(CONTROLLINO_R1, OUTPUT);
  digitalWrite(CONTROLLINO_R0, LOW);   // al arrancar, bomba parada
  digitalWrite(CONTROLLINO_R1, LOW);
  pinMode(CONTROLLINO_D0, OUTPUT);
  pinMode(CONTROLLINO_D2, OUTPUT);

  Ethernet.begin(mac, ip);
  servidor.begin();
  if (!modbus.begin(1)) Serial.println(F("ERROR: no arranca el servidor Modbus TCP"));
  modbus.configureHoldingRegisters(0, N_REG);

  Serial.println(F("EB-01 listo: Modbus TCP 192.168.10.11:502, unidad 1"));
}

void loop() {
  atenderRed();
#if PRESION_SIMULADA
  leerPresionSimulada();
#endif
  logicaLocal();
  publicarRegistros();
  trazaSerie();
}
