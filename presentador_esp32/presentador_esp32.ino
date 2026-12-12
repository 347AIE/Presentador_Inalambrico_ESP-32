// Presentador inalámbrico - ESP32 + Virtuino 6 + UDP a Python
// Librería: VirtuinoCM (descargar desde virtuino.com, ejemplo "ESP32 WiFi")
// En la app Virtuino 6: servidor tipo "Virtuino ESP32/ESP8266",
//   IP 192.168.4.1, puerto 80, botones en modo "Push" sobre V0..V6

#include <WiFi.h>          // ESP32 (NO ESP8266WiFi.h)
#include <WiFiUdp.h>
#include "VirtuinoCM.h"

// ---------- WiFi (Punto de acceso) ----------
const char* ssid     = "Presentador";
const char* password = "01234567";

// ---------- UDP hacia la PC ----------
WiFiUDP udp;
IPAddress ipBroadcast(192, 168, 4, 255); 
const uint16_t PUERTO_PC = 5005;

// ---------- Virtuino ----------
WiFiServer server(80);
VirtuinoCM virtuino;
#define V_memory_count 32
float V[V_memory_count];
bool debug = true;

// --- MAPA DE BOTONES ORDENADO (V0 a V6) ---
struct Boton { uint8_t v; const char* cmd; };
Boton botones[] = {
  {0, "EXIT"},    // V0: Salir (ESC)
  {1, "MENU"},    // V1: Menú (ESC o G)
  {2, "OK"},      // V2: OK (Enter)
  {3, "RIGHT"},   // V3: Derecha (Flecha derecha)
  {4, "DOWN"},    // V4: Abajo (Flecha abajo)
  {5, "LEFT"},    // V5: Izquierda (Flecha izquierda)
  {6, "UP"}       // V6: Arriba (Flecha arriba)
};
const int N_BOTONES = sizeof(botones) / sizeof(botones[0]);
float anterior[V_memory_count] = {0};

// ---------- Callbacks de Virtuino ----------
void onReceived(char variableType, uint8_t variableIndex, String valueAsText) {
  if (variableType == 'V' && variableIndex < V_memory_count) {
    V[variableIndex] = valueAsText.toFloat();
  }
}

String onRequested(char variableType, uint8_t variableIndex) {
  if (variableType == 'V' && variableIndex < V_memory_count) {
    return String(V[variableIndex]);
  }
  return "";
}

void virtuinoRun() {
  WiFiClient client = server.available();
  if (!client) return;
  unsigned long timeout = millis() + 3000;
  while (!client.available() && millis() < timeout) delay(1);
  if (millis() > timeout) { client.stop(); return; }

  virtuino.readBuffer = "";
  while (client.available() > 0) {
    char c = client.read();
    virtuino.readBuffer += c;
  }
  if (debug) Serial.println(virtuino.readBuffer);  
  String* response = virtuino.getResponse();
  client.print(*response);
  client.flush();
  delay(10);
  client.stop();
}

// ---------- Registro de la PC ----------
IPAddress ipPC;
uint16_t puertoPC = PUERTO_PC;
bool pcRegistrada = false;

void escucharPC() {
  int tam = udp.parsePacket();
  if (tam <= 0) return;
  char buf[32];
  int n = udp.read(buf, sizeof(buf) - 1);
  buf[n > 0 ? n : 0] = '\0';
  if (strncmp(buf, "HOLA", 4) == 0) {
    if (!pcRegistrada || ipPC != udp.remoteIP()) {
      Serial.print("PC registrada: ");
      Serial.print(udp.remoteIP());
      Serial.print(":");
      Serial.println(udp.remotePort());
    }
    ipPC = udp.remoteIP();
    puertoPC = udp.remotePort();
    pcRegistrada = true;
  }
}

// ---------- Envío UDP ----------
void enviar(const char* cmd) {
  if (pcRegistrada) udp.beginPacket(ipPC, puertoPC);           // directo a la PC
  else              udp.beginPacket(ipBroadcast, PUERTO_PC);   // respaldo
  udp.print(cmd);
  udp.endPacket();
  Serial.print("UDP -> ");
  Serial.print(cmd);
  Serial.println(pcRegistrada ? " (a la PC)" : " (broadcast, PC sin registrar)");
}

// Envía el comando solo en el flanco 0 -> 1 (una pulsación = una acción)
void revisar(int idx, const char* cmd) {
  if (V[idx] == 1 && anterior[idx] == 0) enviar(cmd);
  anterior[idx] = V[idx];
}

void setup() {
  Serial.begin(115200);
  WiFi.mode(WIFI_AP);
  WiFi.softAP(ssid, password);
  Serial.print("AP creado. IP: ");
  Serial.println(WiFi.softAPIP());   // debe ser 192.168.4.1

  virtuino.begin(onReceived, onRequested, 256);
  server.begin();
  udp.begin(4210);
}

void loop() {
  virtuinoRun();
  escucharPC();
  for (int i = 0; i < N_BOTONES; i++) {
    revisar(botones[i].v, botones[i].cmd);
  }
}
