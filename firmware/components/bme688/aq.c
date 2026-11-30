#include "aq.h"
#include <math.h>
#include <string.h>

#define RISE        0.05f         // baza w gore: 5% roznicy na pomiar (co 3 s)
#define TAU_DOWN_S  172800.0f     // baza w dol: stala czasowa 2 dni
#define SMOOTH      0.25f         // wygladzenie indeksu (ok. 12 s)
#define HUM_IDEAL   40.0f
#define GAS_W       75.0f
#define HUM_W       25.0f

void aq_init(aq_state_t *s, float base, uint32_t learned_s) {
    memset(s, 0, sizeof(*s));
    if (base > 0 && isfinite(base)) {
        s->base = base;
        s->learned_s = learned_s;
    }
}

static uint8_t stage_of(const aq_state_t *s) {
    if (s->run_s < AQ_WARMUP_S || s->base <= 0) return AQ_WARMUP;
    if (s->learned_s < 3600) return AQ_LEARN;
    if (s->learned_s < 86400) return AQ_CALIB;
    return AQ_READY;
}

void aq_update(aq_state_t *s, float gas, bool gas_ok, float hum, float dt, aq_out_t *o) {
    s->run_s += (uint32_t)(dt + 0.5f);
    o->iaq = s->iaq_init ? s->iaq : -1;
    o->gas_pct = s->base > 0 ? fminf(gas / s->base, 1.0f) * 100.0f : 0;
    o->stage = stage_of(s);
    // Po starcie grzalka i warstwa gazowa potrzebuja kilku minut - pomiary
    // sa wtedy zanizone i nie moga trafic do bazy
    if (!gas_ok || !(gas > 0) || s->run_s < AQ_WARMUP_S) {
        if (s->run_s < AQ_WARMUP_S) o->stage = AQ_WARMUP;
        return;
    }
    if (s->base <= 0) s->base = gas;
    if (gas > s->base) s->base += (gas - s->base) * RISE;
    else s->base += (gas - s->base) * fminf(dt / TAU_DOWN_S, 1.0f);
    s->learned_s += (uint32_t)(dt + 0.5f);

    float ratio = fminf(gas / s->base, 1.0f);
    float gas_score = ratio * GAS_W;
    float off = hum - HUM_IDEAL, hum_score;
    if (off > 0) hum_score = (100.0f - HUM_IDEAL - off) / (100.0f - HUM_IDEAL) * HUM_W;
    else hum_score = (HUM_IDEAL + off) / HUM_IDEAL * HUM_W;
    if (hum_score < 0) hum_score = 0;
    float raw = (100.0f - gas_score - hum_score) * 5.0f;
    if (raw < 0) raw = 0;
    if (raw > 500) raw = 500;
    if (!s->iaq_init) { s->iaq = raw; s->iaq_init = true; }
    else s->iaq += (raw - s->iaq) * SMOOTH;

    o->iaq = s->iaq;
    o->gas_pct = ratio * 100.0f;
    o->stage = stage_of(s);
}

static float es(float t) { return 6.112f * expf(17.62f * t / (243.12f + t)); }

float aq_rh_corr(float rh, float tm, float tc) {
    float r = rh * es(tm) / es(tc);
    return r < 0 ? 0 : (r > 100 ? 100 : r);
}
