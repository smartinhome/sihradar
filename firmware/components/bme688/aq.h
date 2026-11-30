#pragma once
#include <stdbool.h>
#include <stdint.h>

// Wlasny indeks jakosci powietrza z BME688 (bez biblioteki Bosch BSEC -
// jej licencja nie pozwala rozpowszechniac skompilowanego firmware).
//
// Rezystancja warstwy gazowej spada, gdy w powietrzu sa lotne zwiazki
// organiczne (oddech, gotowanie, farby, srodki czystosci). Wartosc
// bezwzgledna rozni sie miedzy egzemplarzami czujnika, wiec liczy sie
// stosunek do nauczonego "czystego powietrza" (baza):
// - baza szybko rosnie, gdy powietrze jest czystsze niz dotad,
// - powoli (ok. 2 dni) opada, zeby nadazac za starzeniem sie czujnika.
// Indeks 0-500 jak w BSEC (0-50 bardzo dobre, 51-100 dobre, ...):
// 75% wagi ma gaz (stosunek do bazy), 25% wilgotnosc (najlepiej 40%).
//
// Bez zaleznosci od ESP-IDF - testowane na komputerze.

#define AQ_WARMUP_S  300          // nagrzewanie warstwy gazowej po starcie

enum {
    AQ_WARMUP = 0,                // nagrzewanie - indeksu jeszcze nie ma
    AQ_LEARN  = 1,                // baza uczona krocej niz 1 h - niepewny
    AQ_CALIB  = 2,                // krocej niz 24 h - kalibracja
    AQ_READY  = 3,                // skalibrowany
};

typedef struct {
    float    base;                // rezystancja czystego powietrza (Ohm), 0 = brak
    uint32_t learned_s;           // jak dlugo baza jest uczona (po nagrzaniu)
    uint32_t run_s;               // od startu czujnika
    float    iaq;                 // wygladzony indeks
    bool     iaq_init;
} aq_state_t;

typedef struct {
    float   iaq;                  // 0-500, -1 = jeszcze brak
    float   gas_pct;              // rezystancja jako % bazy (100 = czyste powietrze)
    uint8_t stage;                // AQ_*
} aq_out_t;

// base/learned_s: zapisane w module (0 = od nowa)
void  aq_init(aq_state_t *s, float base, uint32_t learned_s);
void  aq_update(aq_state_t *s, float gas_ohm, bool gas_ok, float hum_pct, float dt_s, aq_out_t *o);
// Wilgotnosc po korekcie temperatury (czujnik grzany przez plytke mierzy za
// wysoka temperature i za niska wilgotnosc). Wzor Magnusa.
float aq_rh_corr(float rh, float t_meas, float t_corr);
