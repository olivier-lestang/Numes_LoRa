// DOIT ESP32 DEVKIT V1

//Bibliothèques pour la requête HTTP
#include <WiFi.h>
#include <HTTPClient.h>

#define WIFI_NETWORK_1 ""
#define WIFI_PASSWORD_1 ""
#define WIFI_NETWORK_2 ""
#define WIFI_PASSWORD_2 ""
const char* host = "https://1-2-7-8.company"; // hostname of web server:
const char* path = "/aCceSs/api_new.php/v2/powerHeartBeat/";
const char* liveToken = "IU2zHWJh0hwtU1DLvCrl-nnxls76YcaQVQC8qabjr-6rjdWfuCdTBBFK14M4qk-Sp6o2DaSkzm50lrUVMOv-tZr1Q0pH32cxGi1UaM4v";
#define WIFI_TIMEOUT_MS 20000

long unsigned lastSendTime = 0;
const int interval = 45000;  // millisecondes
const int watchdogDuration = 60000000; // microsecondes
hw_timer_t *watchdogTimer = NULL;
long looptime = 0;
unsigned int time_;
const String id_ = "eh7t";
const String message = "OK";

void post(){
  HTTPClient http;
  String url = String(host) + String(path);
  http.begin(url);
  http.setConnectTimeout(1500);  // Durée maximale de la tentative de connexion
  http.setTimeout(1500);  // Durée maximale lorsqu'on est déjà connecté au serveur

  http.addHeader("Content-Type", "application/x-www-form-urlencoded"); // application/x-www-form-urlencoded multipart/form-data

  // message.replace("'", "\\\'");
  // message.replace("\"", "\\\"");
  
  String payload = String("token=") + String(liveToken) + String("&") + String("id=") + String(id_) + String("&") + String("message=") + String(message);
  // + String("&") + String("int_temp_c=") +  String(temp_c);
  // + String("&") + String("int_temp_f=") +  String(temp_f);
  int httpResponseCode = http.POST(payload); //Make the request
  
  if (httpResponseCode > 0) { //Check for the returning code
    String response = http.getString();  //Get the response to the request
  
    Serial.println(httpResponseCode);   //Print return code
    Serial.println(response);           //Print request answer
  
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

void interruptReboot()
{
  Serial.print("Redémarrage\n\n");
  esp_restart();
}

void setup() {
  Serial.begin(115200);
  Serial.println("Démarrage WiFi");
  
  watchdogTimer = timerBegin(0, 80, true); //timer 0 divisor 80
  timerAlarmWrite(watchdogTimer, watchdogDuration, false); // durée en uS à réinitialiser avant redémarrage
  timerAttachInterrupt(watchdogTimer, & interruptReboot, true);
  timerAlarmEnable(watchdogTimer);  // activer l'interruption
  Serial.print("Démarrage du watchdog avec un intervalle de ");
  Serial.print(watchdogDuration/1000000);
  Serial.println(" secondes.");
  
  WiFi.mode(WIFI_STA);
  WiFi.begin(WIFI_NETWORK_1, WIFI_PASSWORD_1);
  connectToWiFi();
  if(WiFi.status() != WL_CONNECTED){
     WiFi.mode(WIFI_STA);
    WiFi.begin(WIFI_NETWORK_2, WIFI_PASSWORD_2);
    connectToWiFi();
    }else{
      Serial.println("Connecté");
  delay(500);
  lastSendTime = millis();
  }
}

void loop() {
  if (millis() - lastSendTime > interval) {
    timerWrite(watchdogTimer, 0); // reset timer feed dog
    looptime = millis();

    lastSendTime = millis();
    if(WiFi.status() != WL_CONNECTED){
      setup();
    }else{
      post();
    }
      
    looptime = millis() - looptime;  // réinitialisation du watchdog
    Serial.print("Durée dans la boucle : ");  // Durée de la précédente boucle
    Serial.print(looptime);
    Serial.println(" ms\n\n");
    
  }
  if (time_ > 43200000) {interruptReboot();}  // Redémarre toutes les 12 heures
}
