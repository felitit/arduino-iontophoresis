#include <Wire.h>
#include <Adafruit_GFX.h>
#include <Adafruit_SSD1306.h>
#include <Adafruit_INA219.h>

// --- PİN TANIMLAMALARI ---
#define SCREEN_WIDTH 128
#define SCREEN_HEIGHT 64
#define CLK_PIN 2
#define DT_PIN 3
#define SW_PIN 4
#define R1_PIN 5      // 1. Röle (Yön 1 / Ana Akım)
#define R2_PIN 6      // 2. Röle (Yön 2)
#define VOLTAJ_PIN A0 // Voltaj Modülü Girişi

// --- NESNELER ---
Adafruit_SSD1306 display(SCREEN_WIDTH, SCREEN_HEIGHT, &Wire, -1);
Adafruit_INA219 ina219;

// --- DEĞİŞKENLER ---
volatile int tedaviSuresi = 20; 
int sonTedaviSuresi = 0;
volatile unsigned long sonKesmeZamani = 0;

int cihazDurumu = 0; // 0: Menü, 1: Tedavi Aktif
unsigned long baslangicZamani = 0;
int toplamSaniye = 0;
int kalanSaniye = 0;
float akim_mA = 0;
float pilVoltaj = 0;
int pilYuzdesi = 0;

bool yonSagdanSola = true; 
bool kutupDegisti = false;

// --- KURULUM ---
void setup() {
  Serial.begin(9600);

  pinMode(CLK_PIN, INPUT_PULLUP);
  pinMode(DT_PIN, INPUT_PULLUP);
  pinMode(SW_PIN, INPUT_PULLUP);
  
  // Röle pinleri çıkış yapılıyor ve kapalı tutuluyor
  pinMode(R1_PIN, OUTPUT);
  pinMode(R2_PIN, OUTPUT);
  digitalWrite(R1_PIN, LOW);
  digitalWrite(R2_PIN, LOW);

  // Encoder Kesmesi
  attachInterrupt(digitalPinToInterrupt(CLK_PIN), encoderOku, FALLING);

  // Modülleri Başlat
  if(!display.begin(SSD1306_SWITCHCAPVCC, 0x3C)) for(;;);
  ina219.begin();

  // İlk pil okumasını yap
  pilBilgisiGuncelle();

  // --- AÇILIŞ EKRANI ---
  display.clearDisplay();
  display.setTextColor(SSD1306_WHITE);
  
  pilGostergesiCiz();

  display.setTextSize(1);
  display.setCursor(45, 25);
  display.print("SISTEM");
  display.setCursor(25, 40);
  display.print("BASLATILIYOR");
  display.display();
  
  delay(2000);
  ekraniGuncelle(); 
}

// --- ANA DÖNGÜ ---
void loop() {
  // 5 saniyede bir pil ve debug güncellemesi
  static unsigned long sonGuncelleme = 0;
  if (millis() - sonGuncelleme > 5000) {
    pilBilgisiGuncelle();
    Serial.print("Debug -> Volt: "); Serial.print(pilVoltaj);
    Serial.print("V | Pil: %"); Serial.println(pilYuzdesi);
    sonGuncelleme = millis();
  }

  // --- DURUM 0: MENÜ ---
  if (cihazDurumu == 0) {
    if (tedaviSuresi != sonTedaviSuresi) {
      if (tedaviSuresi < 1) tedaviSuresi = 1;
      if (tedaviSuresi > 40) tedaviSuresi = 40;
      ekraniGuncelle();
      sonTedaviSuresi = tedaviSuresi;
    }
  } 
  
  // --- DURUM 1: TEDAVİ ---
  else if (cihazDurumu == 1) {
    unsigned long suAn = millis();
    int gecenSaniye = (suAn - baslangicZamani) / 1000;
    kalanSaniye = toplamSaniye - gecenSaniye;

    // --- OTOMATİK POLARİTE DEĞİŞİMİ (H-KÖPRÜSÜ GEÇİŞİ) ---
    if (kalanSaniye <= (toplamSaniye / 2) && !kutupDegisti) {
      yonSagdanSola = false;
      
      // 1. Önce mevcut akımı kes (Güvenlik)
      digitalWrite(R1_PIN, LOW); 
      digitalWrite(R2_PIN, LOW);
      
      // 2. Dead-Time (Ölü Zaman) - Röle kontaklarının fiziken ayrılması için beklenir
      delay(50); 
      
      // 3. Ters Kutuplamayı Başlat (Sadece R2 aktif)
      digitalWrite(R2_PIN, HIGH); 
      
      kutupDegisti = true;
    }

    // Akımı oku (Hangi yönde akarsa aksın INA219 hep pozitif okuyacak)
    akim_mA = ina219.getCurrent_mA();

    if (kalanSaniye <= 0) tedaviyiBitir();
    else tedaviEkraniniGuncelle();
    
    delay(250); 
  }

  // --- BUTON KONTROLÜ ---
  if (digitalRead(SW_PIN) == LOW) {
    delay(200); // Debounce
    if (digitalRead(SW_PIN) == LOW) {
      if (cihazDurumu == 0) {
        if(pilVoltaj > 12.8) tedaviyiBaslat(); 
        else pilUyarisiGoster();
      }
      else tedaviyiDurdur(); 
    }
  }
}

// --- FONKSİYONLAR ---

void pilBilgisiGuncelle() {
  int hamDeger = analogRead(VOLTAJ_PIN);
  // Kalibre edilmiş altın çarpan: 22.553
  pilVoltaj = (hamDeger * 22.553) / 1024.0;
  
  // 4S Pil Haritalama (13.2V - 16.8V)
  pilYuzdesi = map(pilVoltaj * 100, 1320, 1680, 0, 100);
  if (pilYuzdesi > 100) pilYuzdesi = 100;
  if (pilYuzdesi < 0) pilYuzdesi = 0;
}

void pilGostergesiCiz() {
  display.setTextSize(1);
  display.setCursor(95, 0); 
  display.print("%");
  display.print(pilYuzdesi);
}

void encoderOku() {
  unsigned long suAnkiZaman = millis();
  if (suAnkiZaman - sonKesmeZamani > 15) { 
    if (digitalRead(DT_PIN) == HIGH) tedaviSuresi++;
    else tedaviSuresi--;
    sonKesmeZamani = suAnkiZaman;
  }
}

void ekraniGuncelle() {
  display.clearDisplay();
  pilGostergesiCiz();

  // Üst Başlık
  display.setTextSize(1);
  display.setCursor(25, 12);
  display.print("- SURE AYARI -");
  
  // Alt Başlık
  display.setCursor(28, 28);
  display.print("Hedef Zaman:");
  
  // Büyük Puntolu Süre Gösterimi (V1.7 Stili)
  display.setTextSize(2);
  display.setCursor(35, 45);
  display.print(tedaviSuresi);
  display.print(" dk");
  
  display.display();
}
void tedaviyiBaslat() {
  cihazDurumu = 1;
  baslangicZamani = millis();
  toplamSaniye = tedaviSuresi * 60;
  yonSagdanSola = true;
  kutupDegisti = false;

  // H-Köprüsü 1. Aşama: Sadece R1 Aktif
  digitalWrite(R2_PIN, LOW);
  digitalWrite(R1_PIN, HIGH);
}

void tedaviEkraniniGuncelle() {
  display.clearDisplay();
  pilGostergesiCiz();

  // Geri Sayım
  int dak = kalanSaniye / 60;
  int san = kalanSaniye % 60;
  display.setTextSize(2);
  display.setCursor(35, 10);
  if(dak < 10) display.print("0");
  display.print(dak);
  display.print(":");
  if(san < 10) display.print("0");
  display.print(san);

  // Akım Bilgisi
  display.setTextSize(1);
  display.setCursor(15, 32);
  display.print("AKIM:");
  display.setCursor(85, 32);
  display.print(akim_mA, 1);
  display.print("mA");

  // Yön Bilgisi
  display.setCursor(4, 48);
  if (yonSagdanSola) display.print("YON: SAG(+) > SOL(-)");
  else               display.print("YON: SOL(+) > SAG(-)");

  // İlerleme Çubuğu
  int barGenislik = map(kalanSaniye, 0, toplamSaniye, 0, 128);
  display.fillRect(0, 61, 128 - barGenislik, 3, SSD1306_WHITE);

  display.display();
}

void pilUyarisiGoster() {
  display.clearDisplay();
  display.setCursor(15, 30);
  display.print("DUSUK PIL! %");
  display.print(pilYuzdesi);
  display.display();
  delay(2000);
  ekraniGuncelle();
}

void tedaviyiDurdur() {
  cihazDurumu = 0;
  // Güvenlik Koruması: Her iki röleyi de tamamen kapat
  digitalWrite(R1_PIN, LOW);
  digitalWrite(R2_PIN, LOW);
  
  display.clearDisplay();
  display.setCursor(35, 30);
  display.print("DURDURULDU");
  display.display();
  delay(1500);
  ekraniGuncelle();
}

void tedaviyiBitir() {
  cihazDurumu = 0;
  // Güvenlik Koruması: Her iki röleyi de tamamen kapat
  digitalWrite(R1_PIN, LOW);
  digitalWrite(R2_PIN, LOW);
  
  display.clearDisplay();
  display.setTextSize(2);
  display.setCursor(4, 30);
  display.print("SURE DOLDU");
  display.display();
  delay(4000);
  ekraniGuncelle();
}