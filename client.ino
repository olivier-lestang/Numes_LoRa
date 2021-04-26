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
#define BAND    869720000 // 868E6
// Décision 2006/771/CE modifiée
// Par “coefficient d’utilisation, on entend le rapport de temps, sur une heure, 
// durant lequel un dispositif particulier émet effectivement.
// Les conditions moins restrictives au sens de l’article 3, paragraphe 3 signifient que 
// les États membres peuvent autoriser une valeur supérieure pour le “coefficient d’utilisation.

SSD1306 display(0x3c, 21, 22);
String rssi = "RSSI --";
String packSize = "--";
String packet ;

const int csPin = 18;          // LoRa radio chip select
const int resetPin = 23;       // LoRa radio reset
const int irqPin = 26;         // change for your board; must be a hardware interrupt pin

byte localAddress = 0x3F;
String localAddressString = "f";
byte destinationAddress = 0x0F;
long lastSendTime = 0;
int interval = 2000;
String aucunMessage = "0";
String incoming;
int yy = 0;
String erreur;

void setup() {
  Serial.begin(115200);
  Serial.println("Démarrage LoRa duplex");
  Serial.print("Adresse locale : ");
  Serial.println(String(localAddress, HEX));
  Serial.print("Adresse de destination : ");
  Serial.print(String(destinationAddress, HEX));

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
}

void loop() {
  receiveMessage(LoRa.parsePacket());
}

void sendMessage(String outgoing) {
  LoRa.beginPacket();
  LoRa.write(destinationAddress);
  LoRa.write(localAddress);
  LoRa.write(outgoing.length());
  LoRa.print(outgoing);
  LoRa.endPacket();
  Serial.println("Sending " + outgoing);
}

void receiveMessage(int packetSize) {
  if (packetSize == 0) return;

  int recipient = LoRa.read();
  byte sender = LoRa.read();
  byte incomingLength = LoRa.read();

  String incoming = "";

  while (LoRa.available()) {
    incoming += (char)LoRa.read();
  }

  if (incomingLength != incoming.length()) {
    String erreur = "La longueur du message \nne correspond pas";
    displayErreur(erreur);
    return;
  }

  if (recipient != localAddress) {
    String erreur = "L'adresse du destinataire \nne correspond pas";
    displayErreur(erreur);
    return;
  }

  Serial.print("Données reçues : " + incoming);
  Serial.print(" depuis 0x" + String(sender, HEX));
  Serial.println(" vers 0x" + String(recipient, HEX));

  sendMessage(aucunMessage);
  displayMessage(incoming);
}

void displayErreur(String erreur) {
    Serial.println("Erreur : " + erreur);
    display.clear();
    display.drawString(0, yy, erreur);
    display.drawString(0, 30 + yy, "conseil.syndical.numes");
    display.drawString(0, 40 + yy, " .panorama@gmail.com");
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

void displayMessage(String incoming) {
  display.clear();
  display.drawString(0, yy, "Message reçu : " + incoming);
  display.drawString(0, 20 + yy, "conseil.syndical.numes");
  display.drawString(0, 30 + yy, " .panorama@gmail.com");
  display.display();
  yyCalc();
}
