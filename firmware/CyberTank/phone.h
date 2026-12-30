#pragma once
#include <WiFi.h>
#include <WebServer.h>
#include <qrcode.h>
#include "pairing.h"
#include "phone_page.h"

static WebServer controller(80);
static reef::Remote remote;
static reef::PairKey pairButton;
static reef::PairImage pairImage;
static char pairKey[17];
static bool savedEco=true;
static bool fixedPin=false;
static bool loadPin(char (&dest)[17]){
  memset(dest,0,sizeof(dest));
  return storageReady && prefs.isKey("wifiPin") &&
    prefs.getString("wifiPin",dest,sizeof(dest)) && reef::validPin(dest);
}
static void updatePin(const char *pin){
  if(remote.active || !storageReady || !reef::validPin(pin)){
    Serial.println("PIN rejected");return;
  }
  char check[17];
  bool matches=loadPin(check) && strcmp(pin,check)==0;
  if(!matches && prefs.putString("wifiPin",pin)){
    fixedPin=loadPin(check);
    Serial.println(fixedPin && !strcmp(pin,check) ? "PIN saved" : "PIN verify failed");
  }else if(matches){
    fixedPin=true;
    Serial.println("PIN unchanged");
  }else Serial.println("PIN write failed");
  memset(check,0,sizeof(check));
}

static void captureCode(esp_qrcode_handle_t code){
  int n=esp_qrcode_get_size(code);
  if(n<21||n>33)return;
  pairImage.side=n;
  for(int y=0;y<n;y++)for(int x=0;x<n;x++)
    if(esp_qrcode_get_module(code,x,y))pairImage.set(x,y);
}
static void setPairImage(){
  pairImage=reef::PairImage{};
  redraw=true;
  if(remote.page!=reef::Remote::Join && remote.page!=reef::Remote::Open)return;
  char content[72];
  if(remote.page==reef::Remote::Join)
    snprintf(content,sizeof(content),"WIFI:T:WPA;S:Youyu-Desk;P:%s;;",pairKey);
  else strcpy(content,"http://192.168.4.1/");
  esp_qrcode_config_t cfg={captureCode,4,ESP_QRCODE_ECC_MED};
  // The encoder callback is synchronous. Never use its default console output.
  if(esp_qrcode_generate(&cfg,content)!=ESP_OK)pairImage=reef::PairImage{};
}
static void stopPhone(){
  controller.stop();
  WiFi.softAPdisconnect(true);
  WiFi.mode(WIFI_OFF);
  memset(pairKey,0,sizeof(pairKey));
  remote.active=false;remote.page=reef::Remote::Hidden;
  setPairImage();
  Serial.println("Phone control off");
}
static void preparePhone(){
  pinMode(board::PairKey,INPUT_PULLUP);
  fixedPin=storageReady && prefs.isKey("wifiPin");
  remote.lastMotion=millis();
  if(storageReady)savedEco=remote.eco=prefs.getBool("phoneEco",true);
  static const char* headers[]={"X-Tank","X-Tank-Auto"};
  controller.collectHeaders(headers,2);
  controller.on("/",HTTP_GET,[](){
    controller.sendHeader("Cache-Control","no-store");
    controller.sendHeader("X-Frame-Options","DENY");
    controller.send_P(200,"text/html; charset=utf-8",mobile);
  });
  controller.on("/tank",HTTP_POST,[](){
    if(controller.header("X-Tank")!="local"){controller.send(403);return;}
    String cmd=controller.arg("plain");
    bool visible=remote.page!=reef::Remote::Hidden;
    uint32_t now=millis();
    if(cmd.length()>486 || strlen(cmd.c_str())!=cmd.length() ||
       !remote.receive(tank,cmd.c_str(),now,controller.header("X-Tank-Auto")=="1")){
      controller.send(409);return;
    }
    if(visible && remote.page==reef::Remote::Hidden)setPairImage();
    if(cmd.length())redraw=true;
    char json[144];
    remote.status(tank,json,sizeof(json),now);
    controller.sendHeader("Cache-Control","no-store");
    controller.send(200,"application/json",json);
  });
}
static void startPhone(bool fromButton){
  if(!remote.active){
    WiFi.persistent(false);
    bool ok=WiFi.mode(WIFI_AP);
    if(ok && fixedPin)ok=loadPin(pairKey);
    if(ok && !fixedPin)
      snprintf(pairKey,sizeof(pairKey),"%08x%08x",unsigned(esp_random()),unsigned(esp_random()));
    if(ok)ok=WiFi.softAP("Youyu-Desk",pairKey,1,0,1);
    if(!ok){
      WiFi.mode(WIFI_OFF);memset(pairKey,0,sizeof(pairKey));
      Serial.println("Hotspot unavailable");
      if(fromButton){remote.show(reef::Remote::Error,millis());setPairImage();}
      return;
    }
    controller.begin();remote.begin(millis());
    if(!fromButton)
      Serial.printf("Youyu-Desk  %s  http://%s/\n",fixedPin?"fixed":pairKey,WiFi.softAPIP().toString().c_str());
  }else if(!fromButton){
    Serial.println("Already active.");return;
  }
  if(fromButton || fixedPin){
    remote.lastControl=remote.lastMotion=millis();
    remote.show(WiFi.softAPgetStationNum()?reef::Remote::Open:reef::Remote::Join,millis());
    setPairImage();
  }
}
static void servePhone(){
  static bool startedOnPage=false;
  bool wasPressed=pairButton.raw;
  auto press=pairButton.sample(digitalRead(board::PairKey)==LOW,millis());
  if(!wasPressed && pairButton.raw)startedOnPage=remote.page!=reef::Remote::Hidden;
  if(press==reef::PairKey::Hold){
    if(remote.active && remote.page!=reef::Remote::Hidden)stopPhone();
    else startPhone(true);
  }else if(press==reef::PairKey::Tap){
    remote.localTap(tank,millis(),startedOnPage);
    setPairImage();
  }
  uint32_t now=millis();
  if(remote.expired(now)){stopPhone();return;}
  if(remote.page!=reef::Remote::Hidden &&
     remote.updatePage(now,remote.active && WiFi.softAPgetStationNum()>0))setPairImage();
  if(remote.active)controller.handleClient();
}
