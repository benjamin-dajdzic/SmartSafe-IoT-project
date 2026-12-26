#include <Arduino.h>
#include <ESP8266WiFi.h>
#include <Firebase_ESP_Client.h>

#include "addons/TokenHelper.h"
#include "addons/RTDBHelper.h"

// WIFI
#define WIFI_SSID "YOUR_WIFI"
#define WIFI_PASSWORD "YOU_PASSWORD"

// FIREBASE
#define API_KEY "AIzaSyDfEz2QUiCie4BT9ce0znIgJutM21HUtPo"
#define DATABASE_URL "https://smartsafe-faeb3-default-rtdb.europe-west1.firebasedatabase.app"

// PINOVI
#define BUTTON_1 D5
#define BUTTON_2 D1
#define BUTTON_3 D2
#define BUTTON_RESET D3

#define PIR_SENSOR D6

#define LED_RED D7
#define LED_GREEN D8

// FIREBASE OBJEKTI
FirebaseData fbdo;
FirebaseAuth auth;
FirebaseConfig config;

bool signupOK = false;

// POSTAVKE SISTEMA
bool systemEnabled = true;
String correctPassword = "111";
String enteredPassword = "";

// STANJA SISTEMA
enum SystemState
{
  WAITING_FOR_MOTION,
  ENTERING_PASSWORD,
  WAITING_FOR_PIR_CLEAR
};

SystemState currentState = WAITING_FOR_MOTION;

// PRETHODNA STANJA DUGMADI
int lastButton1 = HIGH;
int lastButton2 = HIGH;
int lastButton3 = HIGH;
int lastButtonReset = HIGH;

// PIR VREMENSKA PROVJERA
unsigned long motionStartTime = 0;
const unsigned long motionConfirmationTime = 500;

// FIREBASE VREMENSKA PROVJERA
unsigned long lastFirebaseCheck = 0;
const unsigned long firebaseCheckInterval = 1000;

// PAMCENJE PRETHODNOG STANJA SISTEMA
bool previousSystemEnabled = true;

// PROVJERA DA LI JE SIFRA ISPRAVNA
bool validPassword(String password)
{
  if (password.length() != 3)
    return false;

  for (int i = 0; i < password.length(); i++)
  {
    if (password[i] < '1' || password[i] > '3')
      return false;
  }

  return true;
}

// SLANJE STATUSA U FIREBASE
void updateFirebaseStatus()
{
  if (!Firebase.ready() || !signupOK)
    return;

  String stateName;

  if (!systemEnabled)
    stateName = "SYSTEM_OFF";
  else if (currentState == WAITING_FOR_MOTION)
    stateName = "WAITING_FOR_MOTION";
  else if (currentState == ENTERING_PASSWORD)
    stateName = "ENTERING_PASSWORD";
  else
    stateName = "WAITING_FOR_PIR_CLEAR";

  Firebase.RTDB.setString(
    &fbdo, "/currentState", stateName
  );

  Firebase.RTDB.setInt(
    &fbdo, "/systemEnabled", systemEnabled ? 1 : 0
  );

  Firebase.RTDB.setInt(
    &fbdo, "/redLed",
    digitalRead(LED_RED)
  );

  Firebase.RTDB.setInt(
    &fbdo, "/greenLed",
    digitalRead(LED_GREEN)
  );
}

// UCITAVANJE POSTAVKI IZ FIREBASE
void readFirebaseSettings()
{
  if (!Firebase.ready() || !signupOK)
    return;

  // UCITAVANJE STATUSA SISTEMA
  if (Firebase.RTDB.getInt(&fbdo, "/systemEnabled"))
  {
    systemEnabled = (fbdo.intData() == 1);
  }

  // UCITAVANJE SIFRE
  if (Firebase.RTDB.getString(&fbdo, "/correctPassword"))
  {
    String newPassword = fbdo.stringData();

    if (validPassword(newPassword))
    {
      correctPassword = newPassword;
    }
  }

  // PROVJERA JE LI SE PROMIJENILO STANJE SISTEMA
  if (systemEnabled != previousSystemEnabled)
  {
    previousSystemEnabled = systemEnabled;

    enteredPassword = "";
    motionStartTime = 0;

    if (systemEnabled)
    {
      Serial.println("SISTEM JE UKLJUCEN!");

      currentState = WAITING_FOR_MOTION;

      digitalWrite(LED_RED, LOW);
      digitalWrite(LED_GREEN, HIGH);
    }
    else
    {
      Serial.println("SISTEM JE ISKLJUCEN!");

      currentState = WAITING_FOR_MOTION;

      digitalWrite(LED_RED, LOW);
      digitalWrite(LED_GREEN, LOW);
    }

    updateFirebaseStatus();
  }
}

// FUNKCIJA ZA REGISTROVANJE JEDNOG PRITISKA
bool buttonPressed(int pin, int &lastState)
{
  int currentButtonState = digitalRead(pin);

  if (lastState == HIGH && currentButtonState == LOW)
  {
    delay(40);

    if (digitalRead(pin) == LOW)
    {
      lastState = LOW;
      return true;
    }
  }

  if (currentButtonState == HIGH)
  {
    lastState = HIGH;
  }

  return false;
}

void setup()
{
  Serial.begin(115200);

  pinMode(BUTTON_1, INPUT_PULLUP);
  pinMode(BUTTON_2, INPUT_PULLUP);
  pinMode(BUTTON_3, INPUT_PULLUP);
  pinMode(BUTTON_RESET, INPUT_PULLUP);

  pinMode(PIR_SENSOR, INPUT);

  pinMode(LED_RED, OUTPUT);
  pinMode(LED_GREEN, OUTPUT);

  digitalWrite(LED_RED, LOW);
  digitalWrite(LED_GREEN, LOW);

  Serial.println("POKRETANJE SISTEMA...");

  // WIFI POVEZIVANJE
  WiFi.begin(WIFI_SSID, WIFI_PASSWORD);

  Serial.print("Povezivanje na Wi-Fi");

  while (WiFi.status() != WL_CONNECTED)
  {
    delay(300);
    Serial.print(".");
  }

  Serial.println();
  Serial.println("Wi-Fi povezan!");
  Serial.println(WiFi.localIP());

  // FIREBASE KONFIGURACIJA
  config.api_key = API_KEY;
  config.database_url = DATABASE_URL;

  // ANONIMNA FIREBASE AUTENTIFIKACIJA
  if (Firebase.signUp(&config, &auth, "", ""))
  {
    Serial.println("Firebase prijava uspjesna!");
    signupOK = true;
  }
  else
  {
    Serial.printf(
      "Firebase greska: %s\n",
      config.signer.signupError.message.c_str()
    );
  }

  config.token_status_callback = tokenStatusCallback;

  Firebase.begin(&config, &auth);
  Firebase.reconnectWiFi(true);

  Serial.println("SISTEM POKRENUT!");
}

void loop()
{
  // PROVJERA FIREBASE POSTAVKI SVAKU SEKUNDU
  if (millis() - lastFirebaseCheck >= firebaseCheckInterval)
  {
    lastFirebaseCheck = millis();

    readFirebaseSettings();
  }

  // AKO JE SISTEM ISKLJUCEN, NE IZVRSAVAMO LOGIKU SENZORA
  if (!systemEnabled)
  {
    return;
  }

  // 1. CEKANJE NA POKRET
  if (currentState == WAITING_FOR_MOTION)
  {
    if (digitalRead(PIR_SENSOR) == HIGH)
    {
      if (motionStartTime == 0)
      {
        motionStartTime = millis();
      }

      if (millis() - motionStartTime >= motionConfirmationTime)
      {
        Serial.println("POKRET DETEKTOVAN!");
        Serial.println("Unesite sifru:");

        digitalWrite(LED_RED, HIGH);
        digitalWrite(LED_GREEN, LOW);

        enteredPassword = "";

        currentState = ENTERING_PASSWORD;
        motionStartTime = 0;

        Firebase.RTDB.setInt(
          &fbdo, "/motionDetected", 1
        );

        updateFirebaseStatus();
      }
    }
    else
    {
      motionStartTime = 0;
    }
  }

  // 2. UNOS SIFRE
  else if (currentState == ENTERING_PASSWORD)
  {
    if (buttonPressed(BUTTON_1, lastButton1))
    {
      enteredPassword += "1";
      Serial.println("Uneseno: " + enteredPassword);
    }

    else if (buttonPressed(BUTTON_2, lastButton2))
    {
      enteredPassword += "2";
      Serial.println("Uneseno: " + enteredPassword);
    }

    else if (buttonPressed(BUTTON_3, lastButton3))
    {
      enteredPassword += "3";
      Serial.println("Uneseno: " + enteredPassword);
    }

    else if (buttonPressed(BUTTON_RESET, lastButtonReset))
    {
      enteredPassword = "";
      Serial.println("Unos resetovan. Pokusajte ponovo.");
    }

    // PROVJERA SIFRE
    if (enteredPassword.length() == 3)
    {
      if (enteredPassword == correctPassword)
      {
        Serial.println("==================");
        Serial.println("ISPRAVNA SIFRA!");
        Serial.println("PRISTUP ODOBREN!");
        Serial.println("==================");

        digitalWrite(LED_RED, LOW);
        digitalWrite(LED_GREEN, HIGH);

        enteredPassword = "";

        currentState = WAITING_FOR_PIR_CLEAR;

        Firebase.RTDB.setInt(
          &fbdo, "/accessGranted", 1
        );

        updateFirebaseStatus();
      }
      else
      {
        Serial.println("POGRESNA SIFRA!");

        enteredPassword = "";

        Firebase.RTDB.setInt(
          &fbdo, "/accessGranted", 0
        );

        Serial.println("Pokusajte ponovo:");
      }
    }
  }

  // 3. CEKANJE DA PIR PRESTANE DETEKTOVATI POKRET
  else if (currentState == WAITING_FOR_PIR_CLEAR)
  {
    if (digitalRead(PIR_SENSOR) == LOW)
    {
      Serial.println("Sistem ponovo aktivan.");
      Serial.println("Cekanje na pokret...");

      currentState = WAITING_FOR_MOTION;
      motionStartTime = 0;

      Firebase.RTDB.setInt(
        &fbdo, "/motionDetected", 0
      );

      Firebase.RTDB.setInt(
        &fbdo, "/accessGranted", 0
      );

      updateFirebaseStatus();
    }
  }
}
 