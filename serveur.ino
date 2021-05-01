// TTGO LoRa32-OLED v2.1.6

//Bibliothèques pour LoRa
#include <SPI.h>
#include <LoRa.h>

//Bibliothèques pour l'écran OLED
#include <Wire.h>
#include "SSD1306.h"

//Bibliothèques pour la requête HTTP
#include <WiFi.h>
#include <HTTPClient.h>

//Définition des pins utilisés par l'émetteur/receveur LoRa
#define SCK     5    // GPIO5  -- SCK
#define MISO    19   // GPIO19 -- MISO
#define MOSI    27   // GPIO27 -- MOSI
#define SS      18   // GPIO18 -- CS
#define RST     23   // GPIO14 -- RESET (If Lora does not work, replace it with GPIO14)
#define DI0     26   // GPIO26 -- IRQ(Interrupt Request)
#define BAND    869640000 // 868E6 869720000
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



#define WIFI_NETWORK_1 "1-2-7-8-public"
#define WIFI_PASSWORD_1 "Panorama2020"
#define WIFI_NETWORK_2 "1-2-7-8-public"
#define WIFI_PASSWORD_2 "Panorama2020"
const char* host = "https://1-2-7-8.company"; // hostname of web server:
const char* path = "/aCceSs/api_new.php/v2/powerHeartBeat/";
const char* liveToken = "eQ20FszEMDwNGg0Y$bg9-ZEnovsBpZ3lK4P$mQR28-PgffAa2OV7k8vRg4EiA0-I0xOFeF3#MlrX@iL72Wf-niOiTQqWihAgZPl#95E6";
// Le token ne doit pas contenir le caractère "&" en 'application/x-www-form-urlencoded'
#define WIFI_TIMEOUT_MS 20000

const byte localAddress = 0x3F; //0x0F
const String destinationName[] = {"a", "b", "c", "d", "e", "f", "sg"} ;
const byte destinationAddress[] = {0x6A, 0xB7, 0xC5, 0xD6, 0xEB, 0x0F, 0x36}; //0x3F
const int txPower = 20;
int destinationAddressLength;
int isInDestinationAddress;
int destinationAddressCheck;
long unsigned lastSendTime = 0;
const int interval = 10000;
int i = 0;
byte incomingSize;
byte outgoingSize;
const int watchdogDuration = 25000000; // microsecondes
hw_timer_t *watchdogTimer = NULL;
long looptime = 0;
unsigned int time_;
String id_;
String message;

void sendMessage(String outgoing, byte destinationAddress) {
  LoRa.beginPacket();
  LoRa.write(destinationAddress);
  LoRa.write(localAddress);
  LoRa.write(outgoing.length());
  LoRa.print(outgoing);
  LoRa.endPacket();
    
  display.clear();
  display.drawString(0, 0, "Envoi au bâtiment : " + String(outgoing));
  display.drawString(0, 20, "conseil.syndical.numes");
  display.drawString(0, 30, "   .panorama@gmail.com");
  display.drawString(0, 50, "T : " + String(millis()));
  display.display();
  
  outgoingSize = sizeof(outgoing);
  Serial.print("Message envoyé : " + String(outgoing));
  Serial.print(" depuis 0x" + String(localAddress, HEX));
  Serial.println(" à 0x" + String(destinationAddress, HEX));
  Serial.println("Longueur du message envoyé : " + String(outgoingSize) + " bytes");

  time_ = millis();
}

void receiveMessage(int packetSize, String destName) {
  if (packetSize == 0) return;

  int recipient = LoRa.read();
  byte sender = LoRa.read();
  byte incomingLength = LoRa.read();

  String incoming = "";

  while (LoRa.available()) {
    incoming += (char)LoRa.read();
  }

  if (incomingLength != incoming.length()) {
    Serial.println("Erreur : La longueur du message ne correspond pas");
    return;
  }

  if (recipient != localAddress) {
    Serial.println("Erreur: L'adresse du destinataire ne correspond pas");
    return;
  }

  isInDestinationAddress = 0;  // L'envoyeur n'est pas autorisé.
  for(int destinationAddressCheck = 0; destinationAddressCheck < destinationAddressLength; destinationAddressCheck++){
    if (sender == destinationAddress[destinationAddressCheck]){
      isInDestinationAddress = 1;  // L'envoyeur est autorisé.
      break;
    }  // Sinon isInDestinationAddress reste sur 0, l'envoyeur n'est pas autorisé.
  }
  if (isInDestinationAddress == 0) {  // Si l'envoyeur n'est pas autorisé.
    Serial.println("Expéditeur non autorisé : 0x" + String(sender, HEX));
    display.clear();
    display.drawString(0, 0, "Expéditeur non autorisé : \n0x" + String(sender, HEX));
    display.drawString(0, 20, "conseil.syndical.numes");
    display.drawString(0, 30, "   .panorama@gmail.com");
    display.drawString(0, 50, "T : " + String(millis()));
    display.display();
    return;
  }
  
  int rssi = LoRa.packetRssi();
  float snr = LoRa.packetSnr();
  long freqErr = LoRa.packetFrequencyError();

  String id_ = getValue(incoming, ';', 0);
  String message = getValue(incoming, ';', 1);
  
  display.clear();
  display.drawString(0, 0, "conseil.syndical.numes");
  display.drawString(0, 10, "   .panorama@gmail.com");
  display.drawString(0, 20, "Message reçu : " + String(incoming));
  display.drawString(0, 33, "RSSI : " + String(rssi));
  display.drawString(0, 43, "SNR : " + String(snr));
  display.drawString(0, 53, "Erreurs : " + String(freqErr));
  display.display();
  
  incomingSize = sizeof(incoming);
  Serial.println("Longueur du message reçu : " + String(incomingSize) + " bytes");
  Serial.println() * 2;
  Serial.print("Message reçu : " + String(message));
  Serial.print(" depuis 0x" + String(sender, HEX));
  Serial.println(" à 0x" + String(recipient, HEX));
  Serial.println("Token : " + String(id_));
  Serial.println("RSSI : " + String(rssi));
  Serial.println("SNR : " + String(snr));
  Serial.println("Erreurs : " + String(freqErr));

  post(id_, message);
}

String getValue(String data, char separator, int index)
{
    int found = 0;
    int strIndex[] = { 0, -1 };
    int maxIndex = data.length() - 1;

    for (int i = 0; i <= maxIndex && found <= index; i++) {
        if (data.charAt(i) == separator || i == maxIndex) {
            found++;
            strIndex[0] = strIndex[1] + 1;
            strIndex[1] = (i == maxIndex) ? i+1 : i;
        }
    }
    return found > index ? data.substring(strIndex[0], strIndex[1]) : "";
}

void post(String id, String message){
  HTTPClient http;
  String url = String(host) + String(path);
  http.begin(url);
  http.setConnectTimeout(1500);  // Durée maximale de la tentative de connexion
  http.setTimeout(1500);  // Durée maximale lorsqu'on est déjà connecté au serveur

  http.addHeader("Content-Type", "application/x-www-form-urlencoded"); // application/x-www-form-urlencoded multipart/form-data

  // message.replace("'", "\\\'");
  // message.replace("\"", "\\\"");
  
  String payload = String("token=") + String(liveToken) + String("&") + String("id=") + String(id) + String("&") + String("message=") + String(message);
  // + String("&") + String("int_temp_c=") +  String(temp_c);
  // + String("&") + String("int_temp_f=") +  String(temp_f);
  int httpResponseCode = http.POST(payload); //Make the request
  
  if (httpResponseCode > 0) { //Check for the returning code
    String response = http.getString();  //Get the response to the request
  
    Serial.println(httpResponseCode);   //Print return code
    Serial.println(response);           //Print request answer
    display.drawString(85, 33, "HTTP");
    display.drawString(85, 43, "POST");
    display.drawString(85, 53, String(httpResponseCode));
    display.display();
  
  }else{
    Serial.print("Erreur dans l'envoi HTTP POST : ");
    Serial.println(httpResponseCode);
  }
  http.end(); //Free the resources
}
  

bool connectToWiFi(){
  Serial.print("Connexion au WiFi en cours");

  unsigned long startAttemptTime = millis();

  while (WiFi.status() != WL_CONNECTED && millis() - startAttemptTime < WIFI_TIMEOUT_MS) {
        delay(100);
        Serial.print(".");
    }
  
  if(WiFi.status() != WL_CONNECTED){
    Serial.println("Connexion au WiFi échouée");
    // take action
    }else{
      Serial.print("Connecté au WiFi");
      Serial.println(WiFi.localIP());
    }
  }


void screenInit() {
  pinMode(16,OUTPUT);
  pinMode(2,OUTPUT);
  
  digitalWrite(16, LOW);    // set GPIO16 low to reset OLED
  delay(50); 
  digitalWrite(16, HIGH); // while OLED is running, must set GPIO16 in high
  }

void interruptReboot()
{
  Serial.print("Redémarrage\n\n");
  esp_restart();
}

void setup() {
  Serial.begin(115200);
  Serial.println("Démarrage LoRa duplex");
  
  watchdogTimer = timerBegin(0, 80, true); //timer 0 divisor 80
  timerAlarmWrite(watchdogTimer, watchdogDuration, false); // durée en uS à réinitialiser avant redémarrage
  timerAttachInterrupt(watchdogTimer, & interruptReboot, true);
  timerAlarmEnable(watchdogTimer);  // activer l'interruption
  Serial.print("Démarrage du watchdog avec un intervalle de ");
  Serial.print(watchdogDuration/1000000);
  Serial.println(" secondes.");
  
  screenInit();
  
  SPI.begin(SCK,MISO,MOSI,SS);
  LoRa.setPins(csPin, resetPin, irqPin);

  if (!LoRa.begin(BAND)) {
    Serial.println("L'initialisation du LoRa a échoué. Veuillez vérifier vos connexions.");
    while (true) {}
  }
  LoRa.setTxPower(txPower); // (100mW)
  delay(100);
  
  display.init();
  display.flipScreenVertically();  
  display.setFont(ArialMT_Plain_10);
  display.drawString(0, 0, "Démarrage");
  display.drawString(0, 10, "LoRa duplex avec retour");
  display.drawString(0, 20, "Connection au WiFi");
  display.drawString(0, 40, "conseil.syndical.numes");
  display.drawString(0, 50, " .panorama@gmail.com");
  display.display();
  delay(100);

  WiFi.mode(WIFI_STA);
  WiFi.begin(WIFI_NETWORK_1, WIFI_PASSWORD_1);
  connectToWiFi();
  if(WiFi.status() != WL_CONNECTED){
     WiFi.mode(WIFI_STA);
    WiFi.begin(WIFI_NETWORK_2, WIFI_PASSWORD_2);
    connectToWiFi();
    }else{
      Serial.println("Connecté");}

  destinationAddressLength = sizeof(destinationAddress);
  
  delay(500);
  lastSendTime = millis();
}

void loop() {
  if (millis() - lastSendTime > interval) {
    timerWrite(watchdogTimer, 0); // reset timer feed dog
    looptime = millis();

    lastSendTime = millis();
    sendMessage(destinationName[i], destinationAddress[i]);
    i++;
    if (i == destinationAddressLength) {i = 0;}
      
    looptime = millis() - looptime;  // réinitialisation du watchdog
    Serial.print("Durée dans la boucle : ");  // Durée de la précédente boucle
    Serial.print(looptime);
    Serial.println(" ms\n\n");
    
  }
  receiveMessage(LoRa.parsePacket(), destinationName[i]);
  if (time_ > 43200000) {interruptReboot();}  // Redémarre toutes les 12 heures
}
