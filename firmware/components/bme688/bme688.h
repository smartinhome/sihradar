#pragma once
#include <stdint.h>
#include <stdbool.h>

typedef struct {
    bool    online;       // czujnik odpowiada i pomiar jest swiezy
    bool    gas_valid;    // pomiar gazu poprawny (grzalka osiagnela temperature)
    float   temp_c;
    float   hum_pct;
    float   press_hpa;
    float   gas_kohm;     // rezystancja warstwy gazowej (wieksza = czystsze powietrze)
    float   temp_raw_c;   // temperatura przed korekta
    float   temp_off_c;   // korekta temperatury (nagrzewanie od plytki), zwykle ujemna
    float   iaq;          // indeks jakosci powietrza 0-500, -1 = jeszcze brak
    float   gas_pct;      // rezystancja gazu jako % "czystego powietrza"
    uint8_t aq_stage;     // AQ_WARMUP / AQ_LEARN / AQ_CALIB / AQ_READY (aq.h)
    float   bvoc_ppm;     // szacunek lotnych zwiazkow (oddech), -1 = brak
    float   co2_ppm;      // szacunek CO2 z bVOC (nie pomiar), -1 = brak
    uint32_t aq_learned_s;
    uint8_t addr;         // 0x76 / 0x77, 0 = nie znaleziono
    char    chip[8];      // "BME688" / "BME680"
    uint32_t samples;
} bme688_data_t;

// I2C + zadanie pomiarowe (pomiar co 3 s). Brak czujnika nie blokuje startu:
// zadanie szuka go co 10 s, wiec mozna go podlaczyc pozniej.
void bme688_init(int pin_sda, int pin_scl);
void bme688_get(bme688_data_t *out);
// Korekta temperatury -10..+10 °C (zapis w module); wilgotnosc liczona od nowa
const char *bme688_set_temp_offset(float off_c);
// Indeks jakosci powietrza od nowa (np. po przeniesieniu czujnika)
void bme688_aq_reset(void);
