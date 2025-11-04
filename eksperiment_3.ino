/*
 * LoRa_Sender_Geophone:
 * EKSPLORASI THROUGHPUT MAKSIMUM (1 MENIT) - VERSI FINAL.
 * * Target: Mengirim Head/Body/Tail setiap 100ms dan berhenti total 
 * (memerlukan reset fisik) setelah 60 detik.
 */

#include <SPI.h>
#include <LoRa.h>

// PIN LoRa Anda (Sesuaikan dengan hardware Anda)
#define SS      D8      // NSS
#define RST     D3      // RESET
#define DIO0    D0      // IRQ

// ===================================
// 3. DATA STRUCTURE & TRANSMISSION
// ===================================
#define CHUNKSIZE        200      // Payload Body (200 byte)
#define DATASIZE         100      // Jumlah sampel (100 * 2 byte = 200 byte)
#define MSG_TYPE_HEAD    1
#define MSG_TYPE_BODY    2
#define MSG_TYPE_TAIL    3

// --- Durasi Uji Coba (60 detik = 60000 ms) ---
#define TEST_DURATION_MS 60000 

// Buffer data simulasi 
int16_t simulated_samples[DATASIZE]; 

// --- HEADER ---
struct head_message {
  uint8_t msgtype;
  uint8_t dID;
  size_t length;
  uint8_t dtype;
  uint32_t tsample;
  double timestamp;
  int32_t aux;
} head;

// --- CHUNK DATA BODY ---
struct body_message {
  uint8_t msgtype;
  uint8_t dID;
  uint8_t length;
  uint16_t chunk;
  uint16_t checksum;
  uint8_t data[CHUNKSIZE];
} body;

// --- TAIL ---
struct tail_message {
  uint8_t msgtype;
  uint8_t dID;
  uint16_t chunk;
  size_t length;
} tail;

// Variabel Kontrol
uint8_t current_dID = 0;        
int device_id = 10009;          
unsigned long totalTxPackets = 0; 
unsigned long startTime = 0;    
bool testFinished = false;      

void generate_dummy_data() {
  for (int i = 0; i < DATASIZE; i++) {
    simulated_samples[i] = random(-32768, 32767);
  }
}

void setup() {
  Serial.begin(9600);
  LoRa.setPins(SS, RST, DIO0);

  Serial.println("LoRa Geophone Sender (THROUGHPUT TEST)");

  if (!LoRa.begin(433E6)) {
    Serial.println("Starting LoRa failed!");
    while (1);
  }
  LoRa.setSyncWord(0x34);
  randomSeed(analogRead(0)); 
  
  startTime = millis();
  Serial.println("Experiment started. Sending data rapidly...");
}

void loop() {
  
  // ===============================================
  // 🎯 CEK DURASI DAN PENGHENTI PERMANEN
  // ===============================================
  if (millis() - startTime >= TEST_DURATION_MS) {
    if (!testFinished) {
      Serial.println("\n=============================================");
      Serial.println("TEST DURATION REACHED.");
      Serial.print("FINAL Tx Packets: ");
      Serial.println(totalTxPackets);
      Serial.println(">>> RESET NODE UNTUK MEMULAI LAGI. <<<");
      Serial.println("=============================================");
      testFinished = true;
    }
    // PENGHENTI PERMANEN: Lock Node di sini. WDT seharusnya tidak memicu reset karena loop ini singkat.
    while(true) {
      yield(); // Memberi makan WDT secara minimal, mencegah crash/reset.
    }
  }
  // ===============================================

  generate_dummy_data(); 
  current_dID++;
  if (current_dID == 0) current_dID = 1; 

  Serial.print("Sending Data ID: ");
  Serial.println(current_dID);

  // 1. Persiapan dan Kirim HEADER
  head.msgtype = MSG_TYPE_HEAD;
  head.dID = current_dID;
  head.length = sizeof(body_message) + sizeof(tail_message); 
  head.dtype = 2; 
  head.tsample = 10; 
  head.timestamp = (double)millis() / 1000.0; 
  head.aux = 3300; 
  LoRa.beginPacket();
  LoRa.print(device_id); 
  LoRa.print(",");
  LoRa.write((uint8_t *)&head, sizeof(head)); 
  LoRa.endPacket();
  totalTxPackets++; 
  yield(); // Memberi makan WDT setelah operasi LoRa
  delay(10); 

  // 2. Persiapan dan Kirim BODY 
  body.msgtype = MSG_TYPE_BODY;
  body.dID = current_dID;
  body.length = CHUNKSIZE;
  body.chunk = 1; 
  body.checksum = 0; 
  memcpy(body.data, simulated_samples, CHUNKSIZE); 
  LoRa.beginPacket();
  LoRa.print(device_id);
  LoRa.print(",");
  LoRa.write((uint8_t *)&body, sizeof(body));
  LoRa.endPacket();
  totalTxPackets++; 
  yield(); // Memberi makan WDT setelah operasi LoRa
  delay(10); 

  // 3. Persiapan dan Kirim TAIL
  tail.msgtype = MSG_TYPE_TAIL;
  tail.dID = current_dID;
  tail.chunk = 1; 
  tail.length = sizeof(body_message) + sizeof(tail_message);
  LoRa.beginPacket();
  LoRa.print(device_id);
  LoRa.print(",");
  LoRa.write((uint8_t *)&tail, sizeof(tail));
  LoRa.endPacket();
  totalTxPackets++; 
  yield(); // Memberi makan WDT setelah operasi LoRa
  
  // LOGGING
  Serial.print("Total Tx Count: ");
  Serial.println(totalTxPackets);

  // Interval Pengiriman Utama
  delay(80); 
}