
#include <WiFi.h>
#include <WebServer.h>
#include <Preferences.h>
#include <SPI.h>
#include <MFRC522.h>
#include <time.h>

// ---------- AYARLAR ----------
const char* WIFI_SSID  = "WIFI_ADINIZ";
const char* WIFI_SIFRE = "WIFI_SIFRENIZ";

#define SCK_PIN  12
#define MISO_PIN 13
#define MOSI_PIN 11
#define SS_PIN   10
#define RST_PIN  9

// DevKitC-1 üzerindeki RGB LED (GPIO 48; bazı kartlarda 38)
#ifdef RGB_BUILTIN
  #define LED_PIN RGB_BUILTIN
#else
  #define LED_PIN 48
#endif
#define LOG_BOYUT 20      // web sayfasında tutulacak son okuma sayısı
// -----------------------------

MFRC522 rfid(SS_PIN, RST_PIN);
WebServer server(80);
Preferences prefs;

struct Okuma {
  String uid;
  bool   yetkili;
  String zaman;
};
Okuma kayitlar[LOG_BOYUT];
int kayitSayisi = 0;      // toplam okuma sayısı
String sonUid = "";

String yetkiliListe;      // "UID1;UID2;..." şeklinde

// ---------- Yardımcılar ----------
String zamanAl() {
  struct tm t;
  if (getLocalTime(&t, 10)) {
    char buf[20];
    strftime(buf, sizeof(buf), "%d.%m.%Y %H:%M:%S", &t);
    return String(buf);
  }
  return "+" + String(millis() / 1000) + " sn";
}

String uidOku() {
  String uid = "";
  for (byte i = 0; i < rfid.uid.size; i++) {
    if (rfid.uid.uidByte[i] < 0x10) uid += "0";
    uid += String(rfid.uid.uidByte[i], HEX);
    if (i < rfid.uid.size - 1) uid += " ";
  }
  uid.toUpperCase();
  return uid;
}

bool yetkiliMi(const String& uid) {
  return (";" + yetkiliListe + ";").indexOf(";" + uid + ";") >= 0;
}

void listeyiKaydet() {
  prefs.putString("kartlar", yetkiliListe);
}

void kartEkle(const String& uid) {
  if (uid.length() == 0 || yetkiliMi(uid)) return;
  if (yetkiliListe.length() > 0) yetkiliListe += ";";
  yetkiliListe += uid;
  listeyiKaydet();
}

void kartSil(const String& uid) {
  String yeni = "";
  int bas = 0;
  while (bas <= (int)yetkiliListe.length()) {
    int son = yetkiliListe.indexOf(';', bas);
    if (son < 0) son = yetkiliListe.length();
    String k = yetkiliListe.substring(bas, son);
    if (k.length() > 0 && k != uid) {
      if (yeni.length() > 0) yeni += ";";
      yeni += k;
    }
    bas = son + 1;
  }
  yetkiliListe = yeni;
  listeyiKaydet();
}

void kayitEkle(const String& uid, bool ok) {
  kayitlar[kayitSayisi % LOG_BOYUT] = { uid, ok, zamanAl() };
  kayitSayisi++;
  sonUid = uid;
}

// ---------- Web sayfası ----------
const char SAYFA[] PROGMEM = R"rawliteral(
<!DOCTYPE html>
<html lang="tr">
<head>
<meta charset="utf-8">
<meta name="viewport" content="width=device-width, initial-scale=1">
<title>RFID Okuyucu</title>
<style>
  body{font-family:system-ui,sans-serif;max-width:720px;margin:20px auto;padding:0 12px;background:#f4f5f7;color:#222}
  h1{font-size:1.4em} h2{font-size:1.1em;margin-top:28px}
  .kart{background:#fff;border-radius:10px;padding:14px;box-shadow:0 1px 3px rgba(0,0,0,.1)}
  #son{font-size:1.3em;font-weight:600}
  table{width:100%;border-collapse:collapse}
  td,th{padding:7px;border-bottom:1px solid #eee;text-align:left;font-size:.95em}
  .ok{color:#18794e;font-weight:600} .red{color:#c62828;font-weight:600}
  button{border:0;border-radius:6px;padding:6px 10px;cursor:pointer}
  .ekle{background:#18794e;color:#fff} .sil{background:#c62828;color:#fff}
  .gri{color:#888;font-size:.85em}
</style>
</head>
<body>
<h1>📇 ESP32 RFID Okuyucu</h1>

<div class="kart">
  <div class="gri">Son okunan kart</div>
  <div id="son">—</div>
  <div id="sonDurum"></div>
  <button class="ekle" id="sonEkle" style="display:none;margin-top:8px">Bu kartı yetkilendir</button>
</div>

<h2>Son okumalar</h2>
<div class="kart"><table>
  <thead><tr><th>Zaman</th><th>UID</th><th>Durum</th></tr></thead>
  <tbody id="log"><tr><td colspan="3" class="gri">Henüz okuma yok</td></tr></tbody>
</table></div>

<h2>Yetkili kartlar</h2>
<div class="kart"><table><tbody id="yetkili"></tbody></table></div>

<p class="gri" id="durum"></p>

<script>
async function yukle(){
  try{
    const r = await fetch('/api/durum');
    const d = await r.json();

    document.getElementById('son').textContent = d.son || '—';
    const sonOk = d.son && d.yetkili.includes(d.son);
    document.getElementById('sonDurum').innerHTML = d.son
      ? (sonOk ? '<span class="ok">Yetkili</span>' : '<span class="red">Yetkisiz</span>') : '';
    const b = document.getElementById('sonEkle');
    b.style.display = (d.son && !sonOk) ? 'inline-block' : 'none';
    b.onclick = () => islem('/api/ekle', d.son);

    const log = document.getElementById('log');
    log.innerHTML = d.log.length ? d.log.map(o =>
      `<tr><td>${o.zaman}</td><td>${o.uid}</td><td>${o.ok
        ? '<span class="ok">Verildi</span>' : '<span class="red">Reddedildi</span>'}</td></tr>`
    ).join('') : '<tr><td colspan="3" class="gri">Henüz okuma yok</td></tr>';

    const y = document.getElementById('yetkili');
    y.innerHTML = d.yetkili.length ? d.yetkili.map(u =>
      `<tr><td>${u}</td><td style="text-align:right">
        <button class="sil" onclick="islem('/api/sil','${u}')">Sil</button></td></tr>`
    ).join('') : '<tr><td class="gri">Yetkili kart yok</td></tr>';

    document.getElementById('durum').textContent = 'Toplam okuma: ' + d.toplam + ' · Güncellendi: ' + new Date().toLocaleTimeString('tr-TR');
  }catch(e){
    document.getElementById('durum').textContent = 'Bağlantı hatası, tekrar deneniyor...';
  }
}
async function islem(yol, uid){
  await fetch(yol + '?uid=' + encodeURIComponent(uid), {method:'POST'});
  yukle();
}
yukle();
setInterval(yukle, 2000);
</script>
</body>
</html>
)rawliteral";

// ---------- Web uç noktaları ----------
void anaSayfa() {
  server.send_P(200, "text/html; charset=utf-8", SAYFA);
}

void apiDurum() {
  String json = "{\"son\":\"" + sonUid + "\",\"toplam\":" + String(kayitSayisi) + ",\"log\":[";
  int adet = min(kayitSayisi, LOG_BOYUT);
  for (int i = 0; i < adet; i++) {           // en yeniden eskiye
    const Okuma& o = kayitlar[(kayitSayisi - 1 - i) % LOG_BOYUT];
    if (i) json += ",";
    json += "{\"uid\":\"" + o.uid + "\",\"ok\":" + (o.yetkili ? "true" : "false") +
            ",\"zaman\":\"" + o.zaman + "\"}";
  }
  json += "],\"yetkili\":[";
  int bas = 0; bool ilk = true;
  while (bas < (int)yetkiliListe.length()) {
    int son = yetkiliListe.indexOf(';', bas);
    if (son < 0) son = yetkiliListe.length();
    String k = yetkiliListe.substring(bas, son);
    if (k.length()) { if (!ilk) json += ","; json += "\"" + k + "\""; ilk = false; }
    bas = son + 1;
  }
  json += "]}";
  server.send(200, "application/json", json);
}

void apiEkle() { kartEkle(server.arg("uid"));  server.send(200, "text/plain", "ok"); }
void apiSil()  { kartSil(server.arg("uid"));   server.send(200, "text/plain", "ok"); }

// ---------- Kurulum ----------
void setup() {
  Serial.begin(115200);
  pinMode(LED_PIN, OUTPUT);

  prefs.begin("rfid", false);
  yetkiliListe = prefs.getString("kartlar", "");

  SPI.begin(SCK_PIN, MISO_PIN, MOSI_PIN, SS_PIN);
  rfid.PCD_Init();
  delay(50);
  rfid.PCD_DumpVersionToSerial();

  WiFi.mode(WIFI_STA);
  WiFi.begin(WIFI_SSID, WIFI_SIFRE);
  Serial.print("WiFi'ye bağlanılıyor");
  while (WiFi.status() != WL_CONNECTED) {
    delay(500);
    Serial.print(".");
  }
  Serial.println();
  Serial.print("Bağlandı! Tarayıcıda açın: http://");
  Serial.println(WiFi.localIP());

  // Türkiye saati (UTC+3)
  configTzTime("<+03>-3", "pool.ntp.org", "time.google.com");

  server.on("/", anaSayfa);
  server.on("/api/durum", apiDurum);
  server.on("/api/ekle", HTTP_POST, apiEkle);
  server.on("/api/sil",  HTTP_POST, apiSil);
  server.begin();

  Serial.println("Kartı okutun...");
}

// ---------- Döngü ----------
void loop() {
  server.handleClient();

  if (!rfid.PICC_IsNewCardPresent()) return;
  if (!rfid.PICC_ReadCardSerial())   return;

  String uid = uidOku();
  bool ok = yetkiliMi(uid);
  kayitEkle(uid, ok);

  Serial.printf("Kart: %s -> %s\n", uid.c_str(), ok ? "ERİŞİM VERİLDİ" : "REDDEDİLDİ");

  if (ok) {
    digitalWrite(LED_PIN, HIGH);
    delay(1000);
    digitalWrite(LED_PIN, LOW);
  } else {
    for (int i = 0; i < 3; i++) {
      digitalWrite(LED_PIN, HIGH); delay(100);
      digitalWrite(LED_PIN, LOW);  delay(100);
    }
  }

  rfid.PICC_HaltA();
  rfid.PCD_StopCrypto1();
}
