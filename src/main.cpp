#include <WiFi.h>
#include <PubSubClient.h>
#include <FastLED.h>

#define LED_PIN 2          // GPIO2 FUNCIONA EN ESP32-C3
#define NUM_LEDS 7
#define COLOR_ORDER GRB
#define LED_TYPE WS2812B

CRGB leds[NUM_LEDS];

// WiFi
const char* ssid = "POCOM5s";
const char* password = "6xbqurtb39k2at9";

// MQTT
const char* mqtt_server = "test.mosquitto.org";
const char* mqtt_topic = "home/esp32c3/leds";

WiFiClient espClient;
PubSubClient client(espClient);

char activeCommand = 0;

// ---------------------------------------------------------------------
// EFECTOS AJUSTADOS A SOLAMENTE 7 LEDs
// ---------------------------------------------------------------------

void efectoReversa() {   // Parpadeo blanco en extremos
  static unsigned long t = 0;
  if (millis() - t > 400) {
    t = millis();
    static bool on = false;
    on = !on;

    fill_solid(leds, NUM_LEDS, CRGB::Black);
    if (on) {
      leds[0] = CRGB::White;
      leds[6] = CRGB::White;
    }
    FastLED.show();
  }
}

void efectoIntermitentes() {  // Ambar en extremos
  static unsigned long t = 0;
  if (millis() - t > 400) {
    t = millis();
    static bool on = false;
    on = !on;

    fill_solid(leds, NUM_LEDS, CRGB::Black);
    if (on) {
      CRGB amber = CRGB(255, 191, 0);
      leds[0] = amber;
      leds[6] = amber;
    }
    FastLED.show();
  }
}

void efectoIzquierda() {   // Barrido con 2 leds
  static int pos = 0;
  fill_solid(leds, NUM_LEDS, CRGB::Black);

  leds[pos] = CRGB::Yellow;
  leds[(pos + 1) % NUM_LEDS] = CRGB::Yellow;

  pos = (pos + 1) % NUM_LEDS;
  FastLED.show();
  delay(70);
}

void efectoDerecha() {   // Barrido con 2 leds
  static int pos = NUM_LEDS - 1;
  fill_solid(leds, NUM_LEDS, CRGB::Black);

  leds[pos] = CRGB::Yellow;
  leds[(pos - 1 + NUM_LEDS) % NUM_LEDS] = CRGB::Yellow;

  pos = (pos - 1 + NUM_LEDS) % NUM_LEDS;
  FastLED.show();
  delay(70);
}

void efectoAlto() {      // Rojo en extremos
  fill_solid(leds, NUM_LEDS, CRGB::Black);
  leds[0] = CRGB::Red;
  leds[6] = CRGB::Red;
  FastLED.show();
}

void rainbow() {         // Animación por defecto
  static uint8_t hue = 0;
  for (int i = 0; i < NUM_LEDS; i++) leds[i] = CHSV(hue + i * 30, 255, 255);
  FastLED.show();
  hue++;
  delay(20);
}

// ---------------------------------------------------------------------
// MQTT CALLBACK
// ---------------------------------------------------------------------
void callback(char* topic, byte* message, unsigned int length) {
  char cmd = (char)message[0];

  if (activeCommand == cmd) {
    activeCommand = 0;  // Desactiva si vuelves a enviar el mismo comando
    return;
  }

  activeCommand = cmd;
}

// ---------------------------------------------------------------------
// WIFI + MQTT
// ---------------------------------------------------------------------
void reconnectMQTT() {
  while (!client.connected()) {
    if (client.connect("ESP32C3_LED_Client")) {
      client.subscribe(mqtt_topic);
    } else {
      delay(1000);
    }
  }
}

void setup() {
  FastLED.addLeds<LED_TYPE, LED_PIN, COLOR_ORDER>(leds, NUM_LEDS);
  FastLED.setBrightness(120);

  WiFi.begin(ssid, password);
  while (WiFi.status() != WL_CONNECTED) delay(300);

  client.setServer(mqtt_server, 1883);
  client.setCallback(callback);
}

// ---------------------------------------------------------------------
// LOOP PRINCIPAL
// ---------------------------------------------------------------------
void loop() {
  if (!client.connected()) reconnectMQTT();
  client.loop();

  switch (activeCommand) {
    case 'B': efectoReversa(); break;
    case 'I': efectoIntermitentes(); break;
    case 'L': efectoIzquierda(); break;
    case 'R': efectoDerecha(); break;
    case 'S': efectoAlto(); break;
    default: rainbow(); break;
  }
}
