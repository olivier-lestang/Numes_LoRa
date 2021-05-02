// TTGO LoRa32-OLED v2.1.6

//Bibliothèques pour LoRa
#include <SPI.h>
#include <LoRa.h>

//Bibliothèques pour l'écran OLED
#include <Wire.h>
#include "SSD1306.h"

//Définition des pins utilisés par l'émetteur/receveur LoRa
#define SCK     5    // GPIO5  -- SCK
#define MISO    19   // GPIO19 -- MISO
#define MOSI    27   // GPIO27 -- MOSI
#define SS      18   // GPIO18 -- CS
#define RST     23   // GPIO14 -- RESET (If Lora does not work, replace it with GPIO14)
#define DI0     26   // GPIO26 -- IRQ(Interrupt Request)
#define BAND    869647000 // 868E6 869720000 869640000
// Décision 2006/771/CE modifiée
// Par coefficient d’utilisation, on entend le rapport de temps, sur une heure, 
// durant lequel un dispositif particulier émet effectivement.
// Les conditions moins restrictives au sens de l’article 3, paragraphe 3 signifient que 
// les États membres peuvent autoriser une valeur supérieure pour le coefficient d’utilisation.
// https://www.anfr.fr/fileadmin/mediatheque/documents/tnrbf/TNRBF_2020-03-16.pdf p253

SSD1306 display(0x3c, 21, 22);
String rssi = "RSSI --";
String packSize = "--";
String packet ;

const int csPin = 18;          // LoRa radio chip select
const int resetPin = 23;       // LoRa radio reset
const int irqPin = 26;         // change for your board; must be a hardware interrupt pin

const byte localAddress = 0x3F;
const String localAddressString = "f";
const byte destinationAddress = 0x0F;
const int txPower = 20;
const String id_ = "i8ut";
const String messageDefaut = "OK";
const String messageAucuneReception = "Non reçu";
String messageDynamique = "\n";
String incoming;
int yy = 0;
String erreur;
long unsigned lastSendTime = 0;
const int intervalle = 90000;  // 90"
const int watchdogDuration = 105000000; // microsecondes soit 105"
hw_timer_t *watchdogTimer = NULL;
long looptime = 0;
unsigned int time_;
String rssi_;
String outgoingTotal;


void sendMessage(String outgoing) {
  delay(100);
  lastSendTime = millis();
  LoRa.beginPacket();
  LoRa.write(destinationAddress);
  LoRa.write(localAddress);
  String outgoingTotal = id_ + ";" + outgoing;
  LoRa.write(outgoingTotal.length());
  LoRa.print(outgoingTotal);
  LoRa.endPacket();
  Serial.println("Message envoyé : " + String(outgoingTotal));
}

void receiveMessage(int packetSize) {
  timerWrite(watchdogTimer, 0); // reset timer feed dog
  looptime = millis();
  
  if (packetSize == 0) return;

  int recipient = LoRa.read();
  byte sender = LoRa.read();
  byte incomingLength = LoRa.read();

  String incoming = "";

  while (LoRa.available()) {
    incoming += (char)LoRa.read();
  }

  if (incomingLength != incoming.length()) {
    String erreur = "Longueur correspond pas.";
    displayErreur(erreur, rssi);
    return;
  }

  if (recipient != localAddress) {
    String erreur = "Destinataire correspond pas.";
    displayErreur(erreur, rssi);
    return;
  }
  
  int rssi = LoRa.packetRssi();
  String rssi_ = String(rssi);
  float snr = LoRa.packetSnr();
  long freqErr = LoRa.packetFrequencyError();
  
  Serial.print("Données reçues : " + incoming);
  Serial.print(" depuis 0x" + String(sender, HEX));
  Serial.println(" vers 0x" + String(recipient, HEX));
  messageDynamique = "[(RSSI, " + rssi_ + ")" + "]";
  sendMessage(messageDynamique);
  displayMessage(incoming, rssi_);
  
  looptime = millis() - looptime;  // Durée dans la boucle
  Serial.print("Durée dans la boucle : ");
  Serial.print(looptime);
  Serial.println(" ms \n\n");
  Serial.println("RSSI : " + String(rssi));
  Serial.println("SNR : " + String(snr));
  Serial.println("Erreurs : " + String(freqErr));
}

void interruptReboot()
{
  Serial.print("Redémarrage\n\n");
  esp_restart();
}

void displayErreur(String erreur, String rssi_) {
    Serial.println("Erreur : " + erreur);
    time_ = millis();
    display.clear();
    display.drawString(0, -10 + yy, "T : " + String(time_));
    display.drawString(0, 0 + yy, erreur);
    display.drawString(0, 10 + yy, "RSSI : " + rssi_);
    display.drawString(0, 24 + yy, "conseil.syndical.numes");
    display.drawString(0, 34 + yy, " .panorama@gmail.com");
    display.drawString(0, 44 + yy, "T : " + String(time_));
    display.display();
    yyCalc();
}

void yyCalc() {
  // On fait défiler le texte vers le bas
  // pour éviter de laisser une image statique sur l'écran OLED.
  yy += 5;
  if (yy >= 20) {
    yy = 0;
  }
}

void displayMessage(String incoming, String rssi_) {
  time_ = millis();
  display.clear();
  display.drawString(0, -10 + yy, "T : " + String(time_));
  display.drawString(0, 0 + yy, "Message reçu : " + incoming);
  display.drawString(0, 10 + yy, "RSSI : " + rssi_);
  display.drawString(0, 20 + yy, "conseil.syndical.numes");
  display.drawString(0, 30 + yy, " .panorama@gmail.com");
  display.drawString(0, 40 + yy, "T : " + String(time_));
  display.display();
  yyCalc();
}

void displayAutoIndep() {
  // Message envoyé automatiquement si aucun n'est reçu
  time_ = millis();
  display.clear();
  display.drawString(0, -10 + yy, "T : " + String(time_));
  display.drawString(0, 0 + yy, "Aucun message reçu");
  display.drawString(0, 20 + yy, "conseil.syndical.numes");
  display.drawString(0, 30 + yy, " .panorama@gmail.com");
  display.drawString(0, 40 + yy, "T : " + String(time_));
  display.display();
  yyCalc();
}

void setup() {
  Serial.begin(115200);

  Serial.print("Setup : Exécution sur le cœur : ");
  Serial.println(xPortGetCoreID());
  
  watchdogTimer = timerBegin(0, 80, true); //timer 0 divisor 80
  timerAlarmWrite(watchdogTimer, watchdogDuration, false); // durée en uS à réinitialiser avant redémarrage
  timerAttachInterrupt(watchdogTimer, & interruptReboot, true);
  timerAlarmEnable(watchdogTimer);  // activer l'interruption
  Serial.print("Démarrage du watchdog avec un intervalle de ");
  Serial.print(watchdogDuration/1000000);
  Serial.println(" secondes.");
  Serial.println("Démarrage LoRa duplex");
  Serial.print("Adresse locale : ");
  Serial.println(String(localAddress, HEX));
  Serial.print("Adresse de destination : ");
  Serial.println(String(destinationAddress, HEX));

  display.init();
  display.flipScreenVertically();  
  display.setFont(ArialMT_Plain_10);
  display.drawString(0, 10, "LoRa duplex : client " + localAddressString);
  display.drawString(0, 40, "conseil.syndical.numes");
  display.drawString(0, 50, " .panorama@gmail.com");
  display.display();

  LoRa.setPins(csPin, resetPin, irqPin);

  if (!LoRa.begin(BAND)) {
    Serial.println("L'initialisation du LoRa a échoué. Veuillez vérifier vos connexions.");
    while (true) {}
  }
  LoRa.setTxPower(txPower); // (100mW)
  delay(100);
  lastSendTime = millis();
}

void loop() {
  receiveMessage(LoRa.parsePacket());
  if (millis() - lastSendTime > intervalle) {  // Si aucune donnée n'est reçue après 90 secondes, envoi automatique.
    timerWrite(watchdogTimer, 0); // reset timer feed dog
    sendMessage(messageAucuneReception);
    displayAutoIndep();
    }
  if (time_ > 43200000) {interruptReboot();}  // Redémarre toutes les 12 heures
}
