
#include <env.h>
#include <WiFi.h>
#include <WiFiClientSecure.h>
#include <UniversalTelegramBot.h>
#include <OneWire.h>
#include <DallasTemperature.h>
#include <Wire.h>
#include <LiquidCrystal_I2C.h>

// ==========================================
//              WIFI CREDENTIALS
// ==========================================

const char* ssid = WIFI_SSID;
const char* password = WIFI_PASSWORD;

WiFiClientSecure secured_client;

UniversalTelegramBot bot(BOT_TOKEN, secured_client);

// ==========================================
//              DS18B20 SENSOR
// ==========================================

#define ONE_WIRE_BUS 4

OneWire oneWire(ONE_WIRE_BUS);
DallasTemperature sensors(&oneWire);

// ==========================================
//              LEDs
// ==========================================

#define GREEN_LED 18
#define RED_LED 19

// ==========================================
//                    LCD
// ==========================================

#define LCD_SDA 21
#define LCD_SCL 22

LiquidCrystal_I2C lcd(0x3F, 16, 2);

// ==========================================
//           TEMPERATURE RANGE
// ==========================================

// CHANGE THESE TWO VALUES AS REQUIRED

float MIN_TEMP = 2.0;
float MAX_TEMP = 27.0;

// ==========================================
//                 VARIABLES
// ==========================================

float temperature = 0.0;

bool sensorOK = false;
bool previousSensorOK = false;

unsigned long lastTempRead = 0;
unsigned long lastBotCheck = 0;
unsigned long lastAutoUpdate = 0;

const unsigned long TEMP_INTERVAL = 2000;
const unsigned long BOT_INTERVAL = 1000;
const unsigned long AUTO_UPDATE_INTERVAL = 30000;

// ==========================================
//              WIFI CONNECTION
// ==========================================

bool connectWiFi() {

  WiFi.mode(WIFI_STA);
  WiFi.setSleep(false);

  Serial.println();
  Serial.println("Connecting to WiFi...");

  WiFi.begin(ssid, password);

  int attempts = 0;

  while (WiFi.status() != WL_CONNECTED && attempts < 30) {

    delay(500);
    Serial.print(".");

    attempts++;
  }

  Serial.println();

  if (WiFi.status() == WL_CONNECTED) {

    Serial.println("WiFi Connected Successfully!");

    Serial.print("IP Address: ");
    Serial.println(WiFi.localIP());

    Serial.print("Signal Strength: ");
    Serial.print(WiFi.RSSI());
    Serial.println(" dBm");

    return true;
  }

  Serial.println("WiFi Connection FAILED!");

  return false;
}

// ==========================================
//              UPDATE LCD
// ==========================================

void updateLCD() {

  String line1;
  String line2;

  if (sensorOK) {

    line1 = "Temp: " + String(temperature, 2) + " C";

    if (temperature >= MIN_TEMP &&
        temperature <= MAX_TEMP) {

      line2 = "IN RANGE";

    }
    else {

      line2 = "OUT OF RANGE";

    }

  }

  else {

    line1 = "Sensor Error!";
    line2 = "Check DS18B20";

  }

  // Pad both lines to prevent leftover characters
  while (line1.length() < 16) line1 += " ";
  while (line2.length() < 16) line2 += " ";

  lcd.setCursor(0, 0);
  lcd.print(line1.substring(0, 16));

  lcd.setCursor(0, 1);
  lcd.print(line2.substring(0, 16));

}

// ==========================================
//                  SETUP
// ==========================================

void setup() {

  Serial.begin(115200);
  Serial.begin(115200);
  // Initialize LCD
  Wire.begin(LCD_SDA, LCD_SCL);

  lcd.init();
  lcd.backlight();

  lcd.setCursor(0, 0);
  lcd.print("Vaccine Storage");

  lcd.setCursor(0, 1);
  lcd.print("Initializing...");

  pinMode(GREEN_LED, OUTPUT);
  pinMode(RED_LED, OUTPUT);
  digitalWrite(GREEN_LED, OUTPUT);
  digitalWrite(RED_LED, OUTPUT);

  

  Serial.println();
  Serial.println("================================");
  Serial.println(" VACCINE COLD STORAGE MONITOR ");
  Serial.println("================================");

  // Initialize DS18B20
  sensors.begin();

  Serial.println("DS18B20 initialized.");

  // Connect WiFi
  if (!connectWiFi()) {

    Serial.println("Restarting ESP32 in 5 seconds...");

    delay(5000);
    ESP.restart();
  }

  // Prototype TLS configuration.
  // Replace with CA certificate validation
  // before real-world deployment.
  secured_client.setInsecure();

  // Read initial temperature
  readTemperature();

  // Send startup notification
  if (sensorOK) {

    bot.sendMessage(
      CHAT_ID,
      "VACCINE COLD STORAGE MONITOR\n\n"
      "ESP32 connected successfully!\n"
      "Temperature monitoring started.\n\n"
      "Current Temperature: " +
      String(temperature, 2) + " C\n\n"
      "Available Commands:\n"
      "/temp - Current temperature\n"
      "/status - System status",
      ""
    );

  }
  else {

    bot.sendMessage(
      CHAT_ID,
      "VACCINE COLD STORAGE MONITOR\n\n"
      "ESP32 connected to WiFi.\n"
      "WARNING: DS18B20 sensor error!",
      ""
    );

  }

  Serial.println("Telegram monitoring initialized.");
}

// ==========================================
//            READ TEMPERATURE
// ==========================================

void readTemperature() {

  sensors.requestTemperatures();

  float temp = sensors.getTempCByIndex(0);

  if (temp == DEVICE_DISCONNECTED_C ||
      temp < -55 || temp > 125) {

    sensorOK = false;

    Serial.println("DS18B20 SENSOR ERROR!");

    digitalWrite(GREEN_LED, LOW);
    digitalWrite(RED_LED, LOW);

    updateLCD();

    if (previousSensorOK) {

      bot.sendMessage(
        CHAT_ID,
        "WARNING!\n"
        "DS18B20 sensor disconnected or faulty.",
        ""
      );

    }

  }

  else {

    temperature = temp;

    sensorOK = true;

    // Check temperature range
    if (temperature >= MIN_TEMP &&
        temperature <= MAX_TEMP) {

      digitalWrite(GREEN_LED, HIGH);
      digitalWrite(RED_LED, LOW);

    }

    else {

      digitalWrite(GREEN_LED, LOW);
      digitalWrite(RED_LED, HIGH);

    }

    // Update LCD
    updateLCD();

    Serial.print("Temperature: ");
    Serial.print(temperature);
    Serial.println(" C");

    if (!previousSensorOK) {

      bot.sendMessage(
        CHAT_ID,
        "DS18B20 sensor is working again!\n"
        "Temperature: " +
        String(temperature, 2) + " C",
        ""
      );

    }

  }

  previousSensorOK = sensorOK;
}

// ==========================================
//           SEND TEMPERATURE
// ==========================================

void sendTemperature(String chat_id) {

  if (sensorOK) {

    String message =
      "CURRENT TEMPERATURE\n\n"
      "Temperature: " +
      String(temperature, 2) + " C";

    bot.sendMessage(chat_id, message, "");

    Serial.println("Temperature sent to Telegram.");

  }

  else {

    bot.sendMessage(
      chat_id,
      "Temperature unavailable!\n"
      "Please check the DS18B20 sensor.",
      ""
    );

  }
}

// ==========================================
//          HANDLE TELEGRAM COMMANDS
// ==========================================

void handleNewMessages(int numNewMessages) {

  for (int i = 0; i < numNewMessages; i++) {

    String chat_id = bot.messages[i].chat_id;

    Serial.print("Actual Telegram Chat ID: ");
    Serial.println(chat_id);

    String text = bot.messages[i].text;

    Serial.print("Received command: ");
    Serial.println(text);

    // Authorize only the configured user
    if (chat_id != CHAT_ID) {

      Serial.println("Unauthorized Telegram user.");

      continue;
    }

    // -------- START COMMAND --------

    if (text == "/start") {

      bot.sendMessage(
        chat_id,
        "Welcome to Vaccine Cold Storage Monitoring!\n\n"
        "Available Commands:\n\n"
        "/temp - View current temperature\n"
        "/status - View system status",
        ""
      );

    }

    // -------- TEMPERATURE COMMAND --------

    else if (text == "/temp") {

      sendTemperature(chat_id);

    }

    // -------- STATUS COMMAND --------

    else if (text == "/status") {

      String message;

      message = "SYSTEM STATUS\n\n";

      if (WiFi.status() == WL_CONNECTED) {

        message += "WiFi: CONNECTED\n";

      }

      else {

        message += "WiFi: DISCONNECTED\n";

      }

      if (sensorOK) {

        message += "Sensor: CONNECTED\n";

        message += "Temperature: ";
        message += String(temperature, 2);
        message += " C\n";

      }

      else {

        message += "Sensor: DISCONNECTED\n";

        message += "Temperature: UNAVAILABLE\n";

      }

      bot.sendMessage(chat_id, message, "");

    }

  }

}

// ==========================================
//                MAIN LOOP
// ==========================================

void loop() {

  unsigned long currentMillis = millis();

  // ----------------------------------------
  // READ TEMPERATURE EVERY 2 SECONDS
  // ----------------------------------------

  if (currentMillis - lastTempRead >= TEMP_INTERVAL) {

    lastTempRead = currentMillis;

    readTemperature();

  }

  // ----------------------------------------
  // CHECK TELEGRAM EVERY SECOND
  // ----------------------------------------

  if (currentMillis - lastBotCheck >= BOT_INTERVAL) {

    lastBotCheck = currentMillis;

    if (WiFi.status() == WL_CONNECTED) {

      int numNewMessages = bot.getUpdates(
        bot.last_message_received + 1
      );

      while (numNewMessages) {

        handleNewMessages(numNewMessages);

        numNewMessages = bot.getUpdates(
          bot.last_message_received + 1
        );

      }

    }

  }

  // ----------------------------------------
  // AUTOMATIC UPDATE EVERY 30 SECONDS
  // ----------------------------------------

  if (currentMillis - lastAutoUpdate >= AUTO_UPDATE_INTERVAL) {

    lastAutoUpdate = currentMillis;

    if (WiFi.status() == WL_CONNECTED) {

      sendTemperature(CHAT_ID);

    }

  }

}
