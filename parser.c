// parser.c
/*
 * Lora Geophone Binary Parser
 * Fungsi: Membaca file channel Dragino (yang mengandung Timestamp, RSSI, dan Payload Biner),
 * kemudian mengekstrak Tipe Pesan (Msg Type), ID Data (dID), dan Panjang Payload.
 */

#include <stdio.h>
#include <stdlib.h>
#include <stdint.h>
#include <string.h>
#include <unistd.h> // Diperlukan untuk beberapa fungsi dasar di OpenWrt

// === STRUKTUR (Hanya untuk Referensi Ukuran/Byte) ===

struct head_message {
    uint8_t msgtype;
    uint8_t dID;
    size_t length;
    // ...
};

struct body_message {
    uint8_t msgtype;
    uint8_t dID;
    // ...
};

struct tail_message {
    uint8_t msgtype;
    uint8_t dID;
    // ...
};

// ===================================================

/*
 * Fungsi utama parser.
 * Input: Path ke file data channel (/var/iot/channels/10009)
 * Output: stdout -> <MsgType> <DataID> <PayloadLength>
 * Return: 0 (Sukses), 1-4 (Error)
 */
int main(int argc, char *argv[]) {
    // Memeriksa argumen
    if (argc < 2) {
        // Output ke stderr agar tidak mengganggu script shell
        fprintf(stderr, "Usage: %s <channel_file_path>\n", argv[0]);
        return 1; 
    }

    // ===============================================
    // 🎯 DEKLARASI & INISIALISASI VARIABEL C
    //    (MEMPERBAIKI ERROR 'UNDECLARED')
    // ===============================================
    FILE *fp;
    // Buffer harus cukup besar untuk Timestamp + RSSI + ID Node + Payload
    char buffer[256]; 
    char *payload_start = NULL;
    size_t payload_len = 0;
    uint8_t msg_type = 0;
    uint8_t data_id = 0;
    int koma_count = 0;
    // ===============================================

    // 1. Buka file channel
    fp = fopen(argv[1], "r");
    if (fp == NULL) {
        // Gagal buka file (mungkin sudah dihapus oleh proses lain)
        return 2; 
    }

    // Baca seluruh isi file ke buffer
    payload_len = fread(buffer, 1, sizeof(buffer), fp);
    fclose(fp);
    
    // Jika file kosong setelah dibaca
    if (payload_len == 0) {
        return 4; 
    }

    // 2. Cari awal payload biner (setelah field ke-3: Timestamp, RSSI, ID_NODE, ...)
    char *payload_start_temp = buffer;
    
    // Iterasi untuk mencari koma ketiga
    while (*payload_start_temp != '\0' && koma_count < 3) {
        if (*payload_start_temp == ',') {
            koma_count++;
        }
        payload_start_temp++;
    }

    // Logika parsing:
    if (koma_count == 3) {
        // Payload dimulai TEPAT setelah koma ketiga yang ditemukan
        payload_start = payload_start_temp;
        
        // Hitung panjang data biner yang tersisa dari titik awal payload
        // payload_len adalah total byte yang dibaca (sebelumnya)
        payload_len -= (payload_start - buffer); 

    } else {
        // Format file rusak (tidak ada 3 koma yang diharapkan)
        return 3; 
    }

    // 3. Validasi & Ekstrak Msg Type (Byte 1) dan Data ID (Byte 2)
    if (payload_len < 2) {
        return 4; // Payload terlalu pendek untuk di-parse
    }

    // Ekstrak data biner (setelah validasi!)
    msg_type = (uint8_t)payload_start[0];
    data_id = (uint8_t)payload_start[1];
    
    // 4. Cetak hasil ke stdout (diproses oleh shell)
    // Format: <MsgType> <DataID> <PayloadLength>
    printf("%u %u %zu", (unsigned int)msg_type, (unsigned int)data_id, payload_len);
    
    return 0;
}