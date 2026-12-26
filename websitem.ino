// ===== ÖDEV: ESP32 ile Kendi Web Sitemi Tasarlıyorum =====
// Bu dosya başlangıç şablonudur. Yazıları, renkleri ve sayfaları
// kendi sitene göre değiştir. "BURAYI DEĞİŞTİR" yazan yerlere bak!

#include <WiFi.h>
#include <WebServer.h>

const char* ssid     = "A54Z";          // BURAYI DEĞİŞTİR
const char* password = "maker12345";    // BURAYI DEĞİŞTİR

#define RGB_PIN 48                      // Bazı kartlarda 38 veya 21 olabilir

WebServer server(80);
int ziyaretci = 0;

// ---------- Bütün sayfalarda ortak tasarım (CSS) ----------
String ustKisim(String baslik) {
  String h = "<!DOCTYPE html><html><head><meta charset='UTF-8'>";
  h += "<meta name='viewport' content='width=device-width, initial-scale=1'>";
  h += "<title>" + baslik + "</title><style>";
  // BURAYI DEĞİŞTİR: renkler, yazı tipi, kenar boşlukları
  h += "body{font-family:sans-serif;background:#f2f6ff;color:#222;margin:0;text-align:center}";
  h += "nav{background:#2f6fd0;padding:12px}";
  h += "nav a{color:#fff;margin:0 10px;text-decoration:none;font-weight:bold}";
  h += ".kutu{background:#fff;margin:16px;padding:16px;border-radius:12px}";
  h += "button{padding:12px 20px;margin:6px;border:none;border-radius:8px;font-size:16px}";
  h += "</style></head><body>";
  h += "<nav><a href='/'>Ana Sayfa</a><a href='/hakkimda'>Hakkımda</a></nav>";
  return h;
}

// ---------- Ana sayfa ----------
void anaSayfa() {
  ziyaretci++;
  String h = ustKisim("Benim Sitem");
  h += "<h1>Merhaba, ben ...!</h1>";                       // BURAYI DEĞİŞTİR
  h += "<div class='kutu'><p>Bu site ESP32 kartımın içinde çalışıyor.</p>";
  h += "<p>Kart " + String(millis() / 1000) + " saniyedir açık.</p>";
  h += "<p>Ziyaretçi sayısı: " + String(ziyaretci) + "</p></div>";

  h += "<div class='kutu'><h2>Işık Kontrolü</h2>";
  h += "<a href='/kirmizi'><button style='background:#e53935;color:#fff'>Kırmızı</button></a>";
  h += "<a href='/kapat'><button>Kapat</button></a></div>";
  h += "</body></html>";
  server.send(200, "text/html", h);
}

// ---------- Hakkımda sayfası ----------
void hakkimda() {
  String h = ustKisim("Hakkımda");
  h += "<h1>Hakkımda</h1><div class='kutu'>";
  h += "<p>Kendini burada tanıt.</p>";                     // BURAYI DEĞİŞTİR
  h += "<ul style='text-align:left'><li>Hobim: ...</li><li>Sevdiğim oyun: ...</li></ul>";
  h += "</div></body></html>";
  server.send(200, "text/html", h);
}

// ---------- LED komutları ----------
void kirmizi() {
  neopixelWrite(RGB_PIN, 50, 0, 0);
  server.sendHeader("Location", "/");                      // ana sayfaya geri dön
  server.send(303);
}

void kapat() {
  neopixelWrite(RGB_PIN, 0, 0, 0);
  server.sendHeader("Location", "/");
  server.send(303);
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
  Serial.print("Sitem hazir: http://");
  Serial.println(WiFi.localIP());

  server.on("/", anaSayfa);
  server.on("/hakkimda", hakkimda);
  server.on("/kirmizi", kirmizi);
  server.on("/kapat", kapat);
  // Yeni sayfa veya buton eklersen buraya da server.on(...) eklemeyi unutma!
  server.begin();
}

void loop() {
  server.handleClient();
}
