#include <Firebase_ESP_Client.h>
#include <ESP8266WiFi.h>
#include <Wire.h>
#include <LiquidCrystal_I2C.h>

// ------------------ FIREBASE CONFIG ------------------
FirebaseData fbdo;
FirebaseAuth auth;
FirebaseConfig config;

#define FIREBASE_HOST "baking-timer-1d4ea-default-rtdb.firebaseio.com"
#define FIREBASE_AUTH "P0lb41K2ljzhDoYTYeol3G6cLGniNhbyA50kf3SY"
#define WIFI_SSID "ESP8266"
#define WIFI_PASSWORD "NodeMcuMicrocontroller"

// ------------------ PINS ------------------
#define pink 2
#define red 12
#define yellow 15
#define green 0
#define BUZZER_PIN 13

// ------------------ LCD ------------------
LiquidCrystal_I2C lcd(0x27, 16, 2);

// ------------------ VARIABLES ------------------
bool countingDown = false;
unsigned long previousMillis = 0;
int countdownValue = 0; 
int color_int = 0;    
String sound_val = "false";
String light_val = "false";
String control_val = "none";  // New variable for Go Back control

void setup() {
  Serial.begin(9600);
  Wire.begin(D2, D1);
  lcd.init();
  lcd.backlight();

  pinMode(pink, OUTPUT);
  pinMode(red, OUTPUT);
  pinMode(yellow, OUTPUT);
  pinMode(green, OUTPUT);
  pinMode(BUZZER_PIN, OUTPUT);

  WiFi.begin(WIFI_SSID, WIFI_PASSWORD);
  Serial.print("Connecting to Wi-Fi");
  lcd.setCursor(0, 0);
  lcd.print("Connecting...");

  while (WiFi.status() != WL_CONNECTED) {
    Serial.print(".");
    delay(500);
  }

  Serial.println();
  Serial.print("Connected with IP: ");
  Serial.println(WiFi.localIP());
  lcd.clear();
  lcd.print("Connected!");
  delay(1000);

  config.database_url = FIREBASE_HOST;
  config.signer.tokens.legacy_token = FIREBASE_AUTH;
  Firebase.begin(&config, &auth);
  Firebase.reconnectWiFi(true);

  lcd.clear();
  lcd.setCursor(0, 0);
  lcd.print("Waiting Timer...");
}

void loop() {
  // Fetch latest control and status values
  if (Firebase.RTDB.getString(&fbdo, "/Control_Status")) { 
    control_val = fbdo.stringData(); 

  control_val.replace("\"", "");
  control_val.replace("\\", ""); // remove backslashes
  control_val.trim();
  }

  if (Firebase.RTDB.getString(&fbdo, "/Light_Status")) { 
    light_val = fbdo.stringData(); 
  } 
  
  if (Firebase.RTDB.getString(&fbdo, "/Color_Status")) { 
    String color_val = fbdo.stringData(); 
    color_int = color_val.toInt(); 
  } 
    
  if (Firebase.RTDB.getString(&fbdo, "/Sound_Status")) { 
    sound_val = fbdo.stringData(); 
    
  sound_val.replace("\"", "");
  sound_val.replace("\\", "");
  sound_val.trim();
  }

  // 🛑 If user pressed Go Back (stop)
  if (control_val == "stop") {
    countingDown = false;
    countdownValue = 0;

    Firebase.RTDB.setInt(&fbdo, "/Countdown_Status", 0);
    Serial.println("Countdown stopped by user (Go Back).");

    lcd.clear();
    lcd.print("Stopped.");
    
    noTone(BUZZER_PIN);
    digitalWrite(pink, LOW);
    digitalWrite(red, LOW);
    digitalWrite(yellow, LOW);
    digitalWrite(green, LOW);

    // Reset control to neutral to avoid loops
    Firebase.RTDB.setString(&fbdo, "/Control_Status", "none");
  }

  // 1️⃣ Fetch Timer_Status from Firebase
  if (!countingDown && Firebase.RTDB.getString(&fbdo, "/Timer_Status")) {
    String timer_val = fbdo.stringData();
    int newTimerValue = timer_val.toInt();

    if (newTimerValue > 0 && control_val == "start") {
      countdownValue = newTimerValue;
      countingDown = true;
      Serial.print("Starting countdown from: ");
      Serial.println(countdownValue);

      Firebase.RTDB.setInt(&fbdo, "/Timer_Status", 0);
      lcd.clear();
      lcd.print("Countdown start!");
    }
  }

  // 2️⃣ Countdown every 1 second
  if (countingDown && millis() - previousMillis >= 1000) {
    previousMillis = millis();
    countdownValue--;

    Firebase.RTDB.setInt(&fbdo, "/Countdown_Status", countdownValue);
    Serial.print("Countdown: ");
    Serial.println(countdownValue);

    lcd.clear();
    lcd.setCursor(0, 0);
    lcd.print("Time left:");
    lcd.setCursor(0, 1);
    lcd.print(countdownValue);

    // LED + buzzer control
    if (light_val == "true") {
      if (color_int == 4) digitalWrite(green, HIGH);
      else if (color_int == 3) digitalWrite(yellow, HIGH);
      else if (color_int == 2) digitalWrite(red, HIGH);
      else digitalWrite(pink, HIGH);
    }

    if (sound_val == "true") {
      tone(BUZZER_PIN, 2000, 1000);
      delay(1000);
      noTone(BUZZER_PIN);
    }

    delay(100);
    digitalWrite(pink, LOW);
    digitalWrite(red, LOW);
    digitalWrite(yellow, LOW);
    digitalWrite(green, LOW);

    // Stop at zero
    if (countdownValue <= 0) {
      countdownValue = 0;
      countingDown = false;
      Firebase.RTDB.setInt(&fbdo, "/Countdown_Status", 0);
      Serial.println("Countdown finished!");
      lcd.clear();
      lcd.print("Time's up!");
 
      // Final long beep
      tone(BUZZER_PIN, 1500, 2000);
      delay(2000);
      noTone(BUZZER_PIN);

      digitalWrite(pink, LOW);
      digitalWrite(red, LOW);
      digitalWrite(yellow, LOW);
      digitalWrite(green, LOW);
    }
  }
}
