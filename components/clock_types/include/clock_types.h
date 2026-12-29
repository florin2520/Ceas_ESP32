#pragma once

#include <stdbool.h>
#include <stdint.h>

// Copie completă, fără pointeri. Ordinea logică este U1–U4, independentă de RAM-ul U7.
typedef struct {
    int64_t buzzer_until_us;  // Termen absolut pe ceasul monoton, 0 în repaus.
    uint8_t segments[4];      // Câte un octet pentru a–g și punct.
    uint8_t brightness;       // HT16K33, 0–15. Nivelul 0 este minimul luminos.
    uint8_t separator_pct;    // PWM D1/D2, 0 pentru stins.
    bool buzzer_on;
    uint8_t ota_generation;  // 0 pentru cadrele obișnuite; identifică mesajul UPd.
} output_frame_t;
