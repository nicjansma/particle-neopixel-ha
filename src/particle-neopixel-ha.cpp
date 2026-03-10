/******************************************************/
//       THIS IS A GENERATED FILE - DO NOT EDIT       //
/******************************************************/

#include "Particle.h"
#line 1 "/Users/nicjansma/src/particle-neopixel-ha/src/particle-neopixel-ha.ino"
//
// Includes
//
#include <neopixel.h>
#include <MQTT.h>

//
// Constants
//
void setup();
void configureTopic(char* topic, int topicLen, const char* entityType, const char* name, const char* type);
void loop();
void parseHexColor(const char* hex, uint8_t* r, uint8_t* g, uint8_t* b);
void updateStrip();
void setBrightness(int brightness);
void mqttSend(const char* topic, const char* payload);
#line 10 "/Users/nicjansma/src/particle-neopixel-ha/src/particle-neopixel-ha.ino"
#define DELAY 1000
#define NUM_PIXELS 24
#define PIXEL_OFFSET 12
#define BRIGHTNESS 50
#define NEOPIXEL_PIN 6
#define DEVICE_NAME "particle_neopixel"
#define FRIENDLY_NAME "Particle Neopixel"
#define NUM_GAUGES 5

// How often to print heartbeat
#define HEARTBEAT_PRINT_INTERVAL 10

// Watchdog timeout - should be greater than CHECK_INTERVAL
#define WATCHDOG_TIMEOUT 300000

// Automatically reboots after this many seconds (1 day)
#define AUTO_REBOOT_INTERVAL 86400

// MQTT server
#define MQTT_SERVER "192.168.0.150"
#define MQTT_PORT 1883
#define MQTT_KEEPALIVE_TIMEOUT 300
#define MQTT_DEVICE_MODEL "Photon"
#define MQTT_TOPIC "homeassistant"
#define MQTT_RECONNECT_INTERVAL 30

// Max payload size (MQTT, HTTP POST, Particle.publish, etc.)
#define MAX_PAYLOAD_SIZE 600

// reset types
#define RESET_DAILY 0
#define RESET_WATCHDOG 1

//
// Globals
//
Adafruit_NeoPixel strip = Adafruit_NeoPixel(NUM_PIXELS, NEOPIXEL_PIN);

// current brightness of the strip (0-255)
int stripBrightness = BRIGHTNESS;

// Gauge data structure
struct Gauge {
    int count;         // number of LEDs for this gauge (0-24)
    uint8_t r, g, b;   // RGB color
    char configTopicCount[64];
    char stateTopicCount[64];
    char commandTopicCount[64];
    char configTopicColor[80];
    char stateTopicColor[80];
    char commandTopicColor[80];
};

Gauge gauges[NUM_GAUGES];

// Default colors for each gauge (Red, Green, Yellow, Blue, Purple)
const uint8_t defaultColors[NUM_GAUGES][3] = {
    {255, 0, 0},     // Red
    {0, 255, 0},     // Green
    {255, 255, 0},   // Yellow
    {0, 0, 255},     // Blue
    {128, 0, 128}    // Purple
};

// for HTTP POST, Particle.publish, and MQTT payloads
char payload[MAX_PAYLOAD_SIZE];

// MQTT client
void mqttCallback(char* topic, byte* payload, unsigned int length);
MQTT mqttClient(MQTT_SERVER, MQTT_PORT, MAX_PAYLOAD_SIZE, MQTT_KEEPALIVE_TIMEOUT, mqttCallback);
bool mqttSentDiscovery = false;
char mqttConfigTopicBrightness[64];
char mqttStateTopicBrightness[64];
char mqttCommandTopicBrightness[64];
char mqttDevice[256];

// last time since we printed something to serial
uint32_t lastSerialPrint = 0;

// how long the system has been up
int uptime = 0;

// ApplicationWatchdog
ApplicationWatchdog *wd;

//
// Function declarations
//
void watchdogHandler();

//
// Functions
//
void setup() {
    // initialize neopixel strip
    strip.begin();
    strip.show();

    setBrightness(stripBrightness);

    // initialize serial connection for debugging
    Serial.begin(115200);

    // delay so that the serial monitor can be opened before we start printing
    delay(1000);
    Serial.println("Starting up...");
    
    snprintf(mqttDevice,
        256,
        "\"device\":{\"identifiers\":[\"%s\"],\"manufacturer\":\"Particle\",\"model\":\"%s\",\"name\":\"%s\",\"sw_version\":\"1.0\"}",
        DEVICE_NAME,
        MQTT_DEVICE_MODEL,
        FRIENDLY_NAME);

    // MQTT brightness topics
    configureTopic(mqttConfigTopicBrightness, 64, "number", "brightness", "config");
    configureTopic(mqttStateTopicBrightness, 64, "number", "brightness", "state");
    configureTopic(mqttCommandTopicBrightness, 64, "number", "brightness", "set");

    // Initialize gauges
    for (int i = 0; i < NUM_GAUGES; i++) {
        gauges[i].count = 0;
        gauges[i].r = defaultColors[i][0];
        gauges[i].g = defaultColors[i][1];
        gauges[i].b = defaultColors[i][2];

        char countName[16];
        char colorName[16];
        snprintf(countName, 16, "gauge%d", i + 1);
        snprintf(colorName, 16, "gauge%d_color", i + 1);

        configureTopic(gauges[i].configTopicCount, 64, "number", countName, "config");
        configureTopic(gauges[i].stateTopicCount, 64, "number", countName, "state");
        configureTopic(gauges[i].commandTopicCount, 64, "number", countName, "set");

        configureTopic(gauges[i].configTopicColor, 80, "text", colorName, "config");
        configureTopic(gauges[i].stateTopicColor, 80, "text", colorName, "state");
        configureTopic(gauges[i].commandTopicColor, 80, "text", colorName, "set");
    }

    // connect to MQTT server
    mqttClient.connect(DEVICE_NAME);

    // start watchdog
    wd = new ApplicationWatchdog(WATCHDOG_TIMEOUT, watchdogHandler, 1536);
}

void configureTopic(char* topic, int topicLen, const char* entityType, const char* name, const char* type) {
    snprintf(topic,
            topicLen,
            "%s/%s/%s_%s/%s",
            MQTT_TOPIC,
            entityType,
            DEVICE_NAME,
            name,
            type);
}

void watchdogHandler() {
  // Do as little as possible in this function, preferably just
  // calling System.reset().
  System.reset(RESET_WATCHDOG, RESET_NO_WAIT);
}

void loop() {
    Serial.println("Loop...");

    uint32_t now = Time.now();
    uptime = System.uptime();

    // Always service MQTT, even between sensor readings
    if (!mqttClient.isConnected()) {
        // Only retry every 30 seconds
        static uint32_t lastMqttRetry = 0;

        if (now - lastMqttRetry > MQTT_RECONNECT_INTERVAL) {
            Serial.println("Retrying MQTT connection...");

            mqttClient.connect(DEVICE_NAME);

            lastMqttRetry = now;
        }
    } else {
        if (!mqttSentDiscovery) {
            Serial.println("Sending MQTT discovery...");

            //
            // Discovery - Gauges
            //
            for (int i = 0; i < NUM_GAUGES; i++) {
                // gauge count (number entity)
                snprintf(payload,
                        MAX_PAYLOAD_SIZE,
                        "{\"unique_id\":\"gauge%d\",\"name\":\"Gauge %d\",\"state_topic\":\"%s\",\"command_topic\":\"%s\",\"min\":0,\"max\":%d,\"icon\":\"mdi:led-on\",%s}",
                        i + 1,
                        i + 1,
                        gauges[i].stateTopicCount,
                        gauges[i].commandTopicCount,
                        NUM_PIXELS,
                        mqttDevice);

                mqttSend(gauges[i].configTopicCount, payload);

                // gauge color (text entity)
                snprintf(payload,
                        MAX_PAYLOAD_SIZE,
                        "{\"unique_id\":\"gauge%d_color\",\"name\":\"Gauge %d Color\",\"state_topic\":\"%s\",\"command_topic\":\"%s\",\"icon\":\"mdi:palette\",\"pattern\":\"^[0-9A-Fa-f]{6}$\",%s}",
                        i + 1,
                        i + 1,
                        gauges[i].stateTopicColor,
                        gauges[i].commandTopicColor,
                        mqttDevice);

                mqttSend(gauges[i].configTopicColor, payload);

                // initial state - count
                snprintf(payload, MAX_PAYLOAD_SIZE, "%d", gauges[i].count);
                mqttSend(gauges[i].stateTopicCount, payload);

                // initial state - color
                snprintf(payload, MAX_PAYLOAD_SIZE, "%02X%02X%02X", gauges[i].r, gauges[i].g, gauges[i].b);
                mqttSend(gauges[i].stateTopicColor, payload);

                // subscribe to commands
                mqttClient.subscribe(gauges[i].commandTopicCount);
                mqttClient.subscribe(gauges[i].commandTopicColor);
            }

            //
            // Discovery - Brightness
            //
            snprintf(payload,
                    MAX_PAYLOAD_SIZE,
                    "{\"unique_id\":\"brightness\",\"name\":\"Brightness\",\"state_topic\":\"%s\",\"command_topic\":\"%s\",\"min\":0,\"max\":255,\"icon\":\"mdi:brightness-percent\",%s}",
                    mqttStateTopicBrightness,
                    mqttCommandTopicBrightness,
                    mqttDevice);

            mqttSend(mqttConfigTopicBrightness, payload);

            snprintf(payload, MAX_PAYLOAD_SIZE, "%d", stripBrightness);
            mqttSend(mqttStateTopicBrightness, payload);

            mqttClient.subscribe(mqttCommandTopicBrightness);

            // done with discovery for now
            mqttSentDiscovery = true;
        }

        mqttClient.loop();
    }

    // only run sensors every CHECK_INTERVAL seconds
    if (now - lastSerialPrint > HEARTBEAT_PRINT_INTERVAL) {
        Serial.print("loop() heartbeat @ ");
        Serial.println(now);

        lastSerialPrint = now;
    }

    // check in for the Watchdog
    ApplicationWatchdog::checkin();

    // auto reboot if we've been up for too long to prevent potential memory leaks or other issues
    if (AUTO_REBOOT_INTERVAL != 0) {
        if (uptime > AUTO_REBOOT_INTERVAL) {
            Serial.println("Auto rebooting due to uptime...");

            System.reset(RESET_DAILY);
        }
    }

    // check in for the Watchdog
    ApplicationWatchdog::checkin();

    // delay at the end of the loop so that we don't run it too often
    delay(DELAY);
}

/**
 * Callback function for when an MQTT message is received.
 *
 * Parses the topic and payload, and updates the strip accordingly.
 *
 * @param topic The MQTT topic of the received message
 * @param payload The payload of the received message
 * @param length The length of the payload
 */
void mqttCallback(char* topic, byte* payload, unsigned int length) {
    // print received message to serial for debugging
    Serial.print("Received MQTT message:");
    Serial.print(topic);
    Serial.print(", payload: ");
    Serial.write(payload, length);
    Serial.println();

    // copy to temporary buffer and null terminate
    char p[length + 1];
    memcpy(p, payload, length);
    p[length] = '\0';

    // check brightness command
    if (!strcmp(topic, mqttCommandTopicBrightness)) {
        setBrightness(atoi(p));
        updateStrip();
        return;
    }

    // check gauge commands
    for (int i = 0; i < NUM_GAUGES; i++) {
        if (!strcmp(topic, gauges[i].commandTopicCount)) {
            gauges[i].count = atoi(p);

            Serial.print("Gauge ");
            Serial.print(i + 1);
            Serial.print(" count: ");
            Serial.println(gauges[i].count);

            // publish state update
            snprintf(::payload, MAX_PAYLOAD_SIZE, "%d", gauges[i].count);
            mqttSend(gauges[i].stateTopicCount, ::payload);

            updateStrip();
            return;
        }

        if (!strcmp(topic, gauges[i].commandTopicColor)) {
            parseHexColor(p, &gauges[i].r, &gauges[i].g, &gauges[i].b);

            Serial.print("Gauge ");
            Serial.print(i + 1);
            Serial.print(" color: ");
            Serial.print(gauges[i].r);
            Serial.print(",");
            Serial.print(gauges[i].g);
            Serial.print(",");
            Serial.println(gauges[i].b);

            // publish state update
            snprintf(::payload, MAX_PAYLOAD_SIZE, "%02X%02X%02X", gauges[i].r, gauges[i].g, gauges[i].b);
            mqttSend(gauges[i].stateTopicColor, ::payload);

            updateStrip();
            return;
        }
    }
}

/**
 * Parses a 6-character hex color string (e.g. "FF0000") into RGB components.
 *
 * @param hex The hex color string (must be 6 characters)
 * @param r Pointer to store the red component
 * @param g Pointer to store the green component
 * @param b Pointer to store the blue component
 */
void parseHexColor(const char* hex, uint8_t* r, uint8_t* g, uint8_t* b) {
    unsigned long color = strtoul(hex, NULL, 16);
    *r = (color >> 16) & 0xFF;
    *g = (color >> 8) & 0xFF;
    *b = color & 0xFF;
}

/**
 * Updates the LED strip based on all gauge values.
 *
 * Iterates through each gauge sequentially, lighting up each gauge's
 * LEDs in its configured color starting where the previous gauge left off.
 * Applies PIXEL_OFFSET so the visual start is at the desired position.
 */
void updateStrip() {
    // turn off all pixels first
    for (int i = 0; i < NUM_PIXELS; i++) {
        strip.setPixelColor(i, 0);
    }

    // fill pixels sequentially for each gauge
    int pos = 0;
    for (int g = 0; g < NUM_GAUGES; g++) {
        uint32_t color = strip.Color(gauges[g].r, gauges[g].g, gauges[g].b);
        for (int j = 0; j < gauges[g].count && pos < NUM_PIXELS; j++) {
            strip.setPixelColor((pos + PIXEL_OFFSET) % NUM_PIXELS, color);
            pos++;
        }
    }

    strip.show();
}

/**
 * Sets the brightness of the strip and updates the stripBrightness variable.
 * 
 * Also prints the new brightness to serial for debugging.
 *
 * @param brightness The new brightness value (0-255)
 */
void setBrightness(int brightness) {
    stripBrightness = brightness;

    // print to serial for debugging
    Serial.print("Setting brightness to: ");
    Serial.println(stripBrightness);

    // set the brightness of the strip
    strip.setBrightness(stripBrightness);

    // update the MQTT state topic for brightness
    snprintf(payload, MAX_PAYLOAD_SIZE, "%d", stripBrightness);
    mqttSend(mqttStateTopicBrightness, payload);
}

/**
 * Publishes a message to the MQTT server if connected.
 *
 * @param topic The MQTT topic to publish to
 * @param payload The message payload to publish
 */
void mqttSend(const char* topic, const char* payload) {
    if (!mqttClient.isConnected()) {
        return;
    }

    mqttClient.publish(topic, payload, true);
}
