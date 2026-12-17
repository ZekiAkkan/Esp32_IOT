#include <WiFi.h>
#include <WebServer.h>
#include <WiFiClientSecure.h>
#include <HTTPClient.h>
#include <ArduinoJson.h>      // Kütüphane: "ArduinoJson" (Benoit Blanchon)

const char* ssid     = "A54Z";
const char* password = "maker12345";

#define RGB_PIN 48            // Bazı kartlarda 38 veya 21 olabilir

const char* API_ADRESI = "https://finans.truncgil.com/v4/today.json";

WebServer server(80);

float gramAlis = 0, gramSatis = 0, gramDegisim = 0;
float ceyrekSatis = 0, dolarSatis = 0;
String guncellemeZamani = "-";
unsigned long sonCekme = 0;
const unsigned long CEKME_ARALIGI = 5UL * 60 * 1000;   // 5 dakika

// API'deki değer bazen sayı, bazen metin olarak gelir; ikisini de sayıya çevir
float sayiyaCevir(JsonVariant v) {
  String s = v.as<String>();
  s.replace("%", "");
  s.replace(",", ".");
  return s.toFloat();
}

bool fiyatlariCek() {
  WiFiClientSecure istemci;
  istemci.setInsecure();               // sertifika kontrolü yok (eğitim için yeterli)

  HTTPClient http;
  http.begin(istemci, API_ADRESI);
  http.setUserAgent("ESP32-MakerCenter");
  int kod = http.GET();

  if (kod != 200) {
    Serial.print("API hatasi, HTTP kodu: ");
    Serial.println(kod);
    http.end();
    return false;
  }

  String cevap = http.getString();
  http.end();

  // Sadece ihtiyacımız olan alanları al (hafıza tasarrufu)
  JsonDocument filtre;
  filtre["Update_Date"] = true;
  filtre["GRA"] = true;              // Gram Altın
  filtre["CEYREKALTIN"] = true;      // Çeyrek Altın
  filtre["USD"] = true;              // Dolar

  JsonDocument veri;
  DeserializationError hata = deserializeJson(veri, cevap, DeserializationOption::Filter(filtre));
  if (hata) {
    Serial.print("JSON hatasi: ");
    Serial.println(hata.c_str());
    return false;
  }

 
}

void anaSayfa() {
  String renk = gramDegisim >= 0 ? "green" : "red";
  String ok   = gramDegisim >= 0 ? "▲" : "▼";

  String html = "<!DOCTYPE html><html><head>";
  html += "<meta charset='UTF-8'>";
  html += "<meta name='viewport' content='width=device-width, initial-scale=1'>";
  html += "<meta http-equiv='refresh' content='60'>";       // 1 dakikada bir yenile
  html += "<title>Maker Center Altın</title></head>";
  html += "<body style='text-align:center; font-family:sans-serif'>";
  html += "<h1>Maker Center Altın Takip</h1>";
  html += "<h2>Gram Altın: " + String(gramSatis, 2) + " TL</h2>";
  html += "<h3 style='color:" + renk + "'>" + ok + " %" + String(gramDegisim, 2) + "</h3>";
  html += "<p>Alış: " + String(gramAlis, 2) + " TL</p>";
  html += "<p>Çeyrek Altın: " + String(ceyrekSatis, 2) + " TL</p>";
  html += "<p>Dolar: " + String(dolarSatis, 4) + " TL</p>";
  html += "<p style='color:gray'>Son güncelleme: " + guncellemeZamani + "</p>";
  html += "</body></html>";
  server.send(200, "text/html", html);
}

void setup() {
  Serial.begin(115200);
  delay(1500);
  neopixelWrite(RGB_PIN, 0, 0, 0);

  WiFi.mode(WIFI_STA);
  WiFi.begin(ssid, password);
  Serial.print("WiFi'ye baglaniliyor");
  while (WiFi.status() != WL_CONNECTED) {
    delay(500);
    Serial.print(".");
  }
  Serial.println();
  Serial.print("Baglandi! IP: http://");
  Serial.println(WiFi.localIP());

  fiyatlariCek();                      // açılışta bir kez çek

  server.on("/", anaSayfa);
  server.begin();
  sonCekme = millis();
}

void loop() {
  server.handleClient();

  if (millis() - sonCekme > CEKME_ARALIGI) {
    sonCekme = millis();
    fiyatlariCek();
  }
}
