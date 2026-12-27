// Control multimedia BLE para M5StickC Plus2
// A: play/pausa (mantener: bajar volumen)
// B: siguiente  (mantener: subir volumen)
// C (toque corto): anterior
// Poner la hora desde la consola serial: h18:30
#include <M5Unified.h>
#include <BleKeyboard.h>
#include <NimBLEDevice.h>

BleKeyboard ble("M5 Media", "M5Stack", 100);

const uint32_t APAGAR_PANTALLA_MS = 8000;
const uint8_t BRILLO = 60;
const uint32_t APAGAR_SIN_CONEXION_MS = 2 * 60 * 1000;
const uint32_t APAGAR_SIN_USO_MS = 5 * 60 * 1000;
const uint32_t REPETIR_VOLUMEN_MS = 300;
const int BATERIA_BAJA = 20;
// true: con la pantalla apagada, el primer toque solo la enciende
const bool PRIMER_TOQUE_SOLO_ENCIENDE = false;

uint32_t ultimaActividad = 0;
uint32_t ultimaBateria = 0;
bool pantallaEncendida = true;
bool estabaConectado = false;
bool avisoBateria = false;
uint32_t ultimoVolumen = 0;

int leerBateria() {
  return constrain((int)M5.Power.getBatteryLevel(), 0, 100);
}

M5Canvas lienzo(&M5.Display);   // se dibuja en memoria: sin parpadeo

// Interfaz vertical (135 x 240)
const uint16_t FONDO   = 0x0000;
const uint16_t BORDE   = 0x8410;
const uint16_t TENUE   = 0x630C;
const uint16_t CLARO   = 0xDEFB;
const uint16_t NARANJA = 0xFD20;
const uint16_t AZUL    = 0x022F;

void panel(int x, int y, int w, int h) {
  lienzo.fillSmoothRoundRect(x, y, w, h, 4, BORDE);
  lienzo.fillSmoothRoundRect(x + 2, y + 2, w - 4, h - 4, 3, FONDO);
}

void etiqueta(const char* texto, int x, int y, uint16_t color = BORDE) {
  lienzo.setFont(&fonts::Font0);
  lienzo.setTextDatum(middle_center);
  lienzo.setTextColor(color);
  lienzo.drawString(texto, x, y);
}

void dibujarBateria() {
  int nivel = leerBateria();
  uint16_t color = nivel > 50 ? TFT_GREEN : (nivel > 20 ? NARANJA : TFT_RED);
  panel(104, 4, 27, 58);
  lienzo.fillRect(114, 9, 7, 3, BORDE);
  int barras = (nivel + 19) / 20;              // 0 a 5
  for (int i = 0; i < 5; i++)
    lienzo.fillRect(110, 39 - i * 6, 15, 4, i < barras ? color : 0x2104);
  char texto[8];
  snprintf(texto, sizeof(texto), "%d%%", nivel);
  etiqueta(texto, 118, 52, CLARO);
}

void dibujarReloj() {
  auto hora = M5.Rtc.getTime();
  char reloj[8];
  snprintf(reloj, sizeof(reloj), "%02d:%02d", hora.hours, hora.minutes);
  panel(4, 4, 96, 58);
  etiqueta("HORA", 52, 13);
  lienzo.setFont(&fonts::FreeSansBold18pt7b);
  lienzo.setTextDatum(middle_center);
  lienzo.setTextColor(TFT_WHITE);
  lienzo.drawString(reloj, 52, 39);
}

void iconoDisco(int cx, int cy, bool conectado) {
  lienzo.fillSmoothCircle(cx, cy, 34, 0x2104);
  lienzo.drawCircle(cx, cy, 28, TENUE);
  lienzo.drawCircle(cx, cy, 22, TENUE);
  lienzo.fillSmoothCircle(cx, cy, 14, conectado ? NARANJA : TENUE);
  lienzo.fillSmoothCircle(cx, cy, 3, FONDO);
}

// tipo: 0 anterior, 1 play/pausa, 2 siguiente
void boton(int x, int tipo, bool activo, const char* tecla) {
  const int y = 191;
  lienzo.fillSmoothRoundRect(x - 20, y - 18, 40, 36, 7, activo ? NARANJA : BORDE);
  lienzo.fillSmoothRoundRect(x - 18, y - 16, 36, 32, 6, activo ? NARANJA : FONDO);
  uint16_t c = activo ? FONDO : TFT_WHITE;
  if (tipo == 0) {
    lienzo.fillRect(x - 9, y - 8, 3, 17, c);
    lienzo.fillTriangle(x + 8, y - 8, x + 8, y + 8, x - 5, y, c);
  } else if (tipo == 2) {
    lienzo.fillRect(x + 7, y - 8, 3, 17, c);
    lienzo.fillTriangle(x - 8, y - 8, x - 8, y + 8, x + 5, y, c);
  } else {
    lienzo.fillTriangle(x - 11, y - 8, x - 11, y + 8, x, y, c);
    lienzo.fillRect(x + 3, y - 8, 3, 17, c);
    lienzo.fillRect(x + 9, y - 8, 3, 17, c);
  }
  etiqueta(tecla, x, y + 26, TENUE);
}

void dibujar(const char* accion) {
  bool conectado = ble.isConnected();
  lienzo.fillScreen(FONDO);
  dibujarReloj();
  dibujarBateria();

  panel(4, 66, 127, 102);
  iconoDisco(67, 108, conectado);
  lienzo.setFont(&fonts::Font2);
  lienzo.setTextDatum(middle_center);
  lienzo.setTextColor(CLARO);
  lienzo.drawString(accion, 67, 155);

  boton(24, 0, strcmp(accion, "Anterior") == 0, "C");
  boton(67, 1, strcmp(accion, "Play / Pausa") == 0, "A");
  boton(110, 2, strcmp(accion, "Siguiente") == 0, "B");

  lienzo.fillSmoothRoundRect(4, 224, 127, 14, 4, conectado ? AZUL : TENUE);
  etiqueta(conectado ? "BLUETOOTH OK" : "BUSCANDO...", 67, 231, TFT_WHITE);

  lienzo.pushSprite(0, 0);
}

void despertar(const char* accion) {
  Serial.printf("[%lu ms] %s | BLE: %s | Bateria: %d%%\n", millis(), accion,
                ble.isConnected() ? "conectado" : "desconectado",
                leerBateria());
  if (!pantallaEncendida) M5.Display.wakeup();
  M5.Display.setBrightness(BRILLO);
  pantallaEncendida = true;
  ultimaActividad = millis();
  dibujar(accion);
}

void enviar(const MediaKeyReport tecla, const char* accion) {
  if (ble.isConnected()) {
    ble.write(tecla);
    despertar(accion);
  } else {
    despertar("Sin conexion");
  }
}

void toque(const MediaKeyReport tecla, const char* accion) {
  if (PRIMER_TOQUE_SOLO_ENCIENDE && !pantallaEncendida) despertar("Listo");
  else enviar(tecla, accion);
}

void revisarBateria() {
  int nivel = leerBateria();
  ble.setBatteryLevel(nivel);
  if (nivel <= BATERIA_BAJA && !avisoBateria) {
    avisoBateria = true;
    despertar("Bateria baja");
  } else if (nivel > BATERIA_BAJA + 5) {
    avisoBateria = false;   // margen para que no repita el aviso
  }
}

void leerSerial() {
  if (!Serial.available()) return;
  String linea = Serial.readStringUntil('\n');
  int h, m;
  if (sscanf(linea.c_str(), "h%d:%d", &h, &m) == 2 && h >= 0 && h < 24 && m >= 0 && m < 60) {
    m5::rtc_time_t t;
    t.hours = h;
    t.minutes = m;
    t.seconds = 0;
    M5.Rtc.setTime(t);
    despertar("Hora lista");
  } else {
    Serial.println("Formato: h18:30");
  }
}

void setup() {
  auto cfg = M5.config();
  cfg.internal_imu = false;   // no se usan: ahorro
  cfg.internal_mic = false;
  cfg.internal_spk = false;
  M5.begin(cfg);
  Serial.begin(115200);
  pinMode(4, OUTPUT);
  digitalWrite(4, HIGH);      // mantiene el equipo encendido
  setCpuFrequencyMhz(80);     // ahorro de bateria
  M5.Display.setRotation(0);
  lienzo.setColorDepth(16);
  lienzo.createSprite(135, 240);
  ble.setBatteryLevel(leerBateria());
  ble.begin();
  NimBLEDevice::setPower(ESP_PWR_LVL_N0);  // menos potencia; si se corta, usar P3
  despertar("M5 Media");
  revisarBateria();
}

void loop() {
  M5.update();

  if (M5.BtnA.wasClicked())   toque(KEY_MEDIA_PLAY_PAUSE, "Play / Pausa");
  if (M5.BtnB.wasClicked())   toque(KEY_MEDIA_NEXT_TRACK, "Siguiente");
  if (M5.BtnPWR.wasClicked()) toque(KEY_MEDIA_PREVIOUS_TRACK, "Anterior");

  if (millis() - ultimoVolumen > REPETIR_VOLUMEN_MS) {
    if (M5.BtnA.isHolding()) {
      ultimoVolumen = millis();
      enviar(KEY_MEDIA_VOLUME_DOWN, "Volumen -");
    } else if (M5.BtnB.isHolding()) {
      ultimoVolumen = millis();
      enviar(KEY_MEDIA_VOLUME_UP, "Volumen +");
    }
  }

  leerSerial();

  bool conectado = ble.isConnected();
  if (conectado != estabaConectado) {
    estabaConectado = conectado;
    if (conectado) ble.setBatteryLevel(leerBateria());
    despertar(conectado ? "Listo" : "Desconectado");
  }

  if (millis() - ultimaBateria > 60000) {
    ultimaBateria = millis();
    revisarBateria();
  }

  if (pantallaEncendida && millis() - ultimaActividad > APAGAR_PANTALLA_MS) {
    M5.Display.setBrightness(0);
    M5.Display.sleep();
    pantallaEncendida = false;
  }

  uint32_t limite = conectado ? APAGAR_SIN_USO_MS : APAGAR_SIN_CONEXION_MS;
  if (millis() - ultimaActividad > limite) {
    Serial.println("Apagando por inactividad");
    Serial.flush();
    M5.Power.powerOff();
  }
  delay(pantallaEncendida ? 10 : 30);
}
