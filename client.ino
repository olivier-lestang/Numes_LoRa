//Bibliothèques pour LoRa
#include <SPI.h>
#include <LoRa.h>

//Bibliothèques pour l'écran OLED
#include <Wire.h>
#include <SSD1306.h>

// TTGO LoRa32-OLED v2.1.6
//Définition des pins utilisés par l'émetteur/receveur LoRa V2.1
//#define SCK     5    // GPIO5  -- SCK
//#define MISO    19   // GPIO19 -- MISO
//#define MOSI    27   // GPIO27 -- MOSI
//#define SS      18   // GPIO18 -- CS (LoRa radio chip select)
//#define RST     23   // GPIO23 -- RESET (If Lora does not work, replace it with GPIO14)
//#define DI0     26   // GPIO26 -- IRQ(Interrupt Request)
//#define OLED_SDA    21
//#define OLED_SCL    22
//#define OLED_RST    16
//#define ttgoVersion10 false

// TTGO LoRa32-OLED V1.0
//Définition des pins utilisés par l'émetteur/receveur LoRa V1.0
#define SCK     5    // GPIO5  -- SCK
#define MISO    19   // GPIO19 -- MISO
#define MOSI    27   // GPIO27 -- MOSI
#define SS      18   // GPIO18 -- CS (LoRa radio chip select)
#define RST     14   // GPIO14 -- RESET (If Lora does not work, replace it with GPIO14)
#define DI0     26   // GPIO26 -- IRQ(Interrupt Request)
#define OLED_SDA    4
#define OLED_SCL    15
#define OLED_RST    16
#define ttgoVersion10 true

#define BAND    869647000 // 868E6 869720000 869640000
SSD1306 display(0x3c, OLED_SDA, OLED_SCL);

// Décision 2006/771/CE modifiée
// Par coefficient d’utilisation, on entend le rapport de temps, sur une heure, 
// durant lequel un dispositif particulier émet effectivement.
// Les conditions moins restrictives au sens de l’article 3, paragraphe 3 signifient que 
// les États membres peuvent autoriser une valeur supérieure pour le coefficient d’utilisation.
// https://www.anfr.fr/fileadmin/mediatheque/documents/tnrbf/TNRBF_2020-03-16.pdf p253

// Bâtiment A - V1.0
const String id_ = "eh7t";
const String localAddressString = "a";
const byte localAddress = 0x6A;
// Bâtiment C - V1.0
//const String id_ = "y6xh";
//const String localAddressString = "c";
//const byte localAddress = 0xC5;
// Bâtiment F - V2.1
//const String id_ = "i8ut";
//const String localAddressString = "f";
//const byte localAddress = 0x3F;

String rssi = "RSSI --";
String packSize = "--";
String packet ;
const byte destinationAddress = 0x0F;
const int txPower = 20;
String messageAucuneReception;
String messageDynamique;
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
  timerWrite(watchdogTimer, 0); // reset timer feed dog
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

  // Envoyer la réponse
  messageDynamique = "RSSI : " + rssi_;
  time_ = millis();
  messageDynamique += "\nAllum : " + String(time_);
  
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
  display.clear();
  display.drawString(0, -10 + yy, "T : " + String(time_));
  display.drawString(0, 0 + yy, "Aucun message reçu");
  display.drawString(0, 20 + yy, "conseil.syndical.numes");
  display.drawString(0, 30 + yy, " .panorama@gmail.com");
  display.drawString(0, 40 + yy, "T : " + String(time_));
  display.display();
  yyCalc();
}

void startTtgoVersion10() {
  // Configure the LED an an output
  pinMode(LED_BUILTIN, OUTPUT);

  // Configure OLED by setting the OLED Reset HIGH, LOW, and then back HIGH
  pinMode(OLED_RST, OUTPUT);
  digitalWrite(OLED_RST, HIGH);
  delay(100);
  digitalWrite(OLED_RST, LOW);
  delay(100);
  digitalWrite(OLED_RST, HIGH);
  SPI.begin(SCK, MISO, MOSI, SS);
}


void setup() {
  Serial.begin(115200);

  Serial.print("Setup : Exécution sur le cœur : ");
  Serial.println(xPortGetCoreID());

  // Si on utilise la V1.0 de TTGO, alors on utilise la fonction suivante
  if (ttgoVersion10 == true) {startTtgoVersion10();}
  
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

  LoRa.setPins(SS,RST,DI0);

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
    messageAucuneReception = "Non reçu";
    time_ = millis();
    messageAucuneReception += "\nAllum : " + String(time_);
    sendMessage(messageAucuneReception);
    displayAutoIndep();
    delay(100);
    }
  if (time_ > 86400000) {interruptReboot();}  // Redémarre toutes les 24 heures
}
