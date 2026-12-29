# Ceas_ESP32

Dezvoltăm un ceas digital cu ESP32 și afișaj LED. Firmware-ul va fi scris în C cu ESP-IDF, în Visual Studio Code pe Windows. Codex va folosi serverul MCP `esp-idf-tools` conform regulilor din `AGENTS.md`.

## Decizia hardware

**Schema electronică a fost validată de utilizator la 13 decembrie 2026.** Aceasta este baza pentru dezvoltarea firmware-ului. Orice modificare a cablajului sau a alocării GPIO necesită acordul utilizatorului.

Referința confirmată este `Ceas_ESP32(5).kicad_sch`, cu următoarele modificări confirmate pentru montajul final — U6 = TBD62783AFG, R1–R7 = 60 Ω fiecare (a–g), R8 = 180 Ω (dp). Conexiunile de referință sunt descrise în [HARDWARE.md](HARDWARE.md) și [PINOUT.md](PINOUT.md).

## Comportament

Cerințele detaliate și probele de acceptare sunt în [REQUIREMENTS.md](REQUIREMENTS.md), pe baza fișierului `req.txt` și a precizărilor utilizatorului.

- Până la prima sincronizare NTP se afișează numai animația punctelor zecimale.
- Ceasul afișează ora României în format de 24 h, fără zero înaintea orelor sub 10, de exemplu `4:23`. Sincronizarea se repetă la 30 de minute.
- În regim automat se succed ora, data și temperatura, cu durate configurabile separat. SW1 selectează ciclic afișarea manuală permanentă. SW2 restabilește regimul automat.
- Separatorul clipește la 1 Hz. La pierderea Wi-Fi după sincronizare, ora continuă să avanseze, separatorul se stinge și punctul U2 clipește la 1 Hz.
- Luminozitatea cifrelor și a separatorului urmărește lumina ambientală. Defectarea DS18B20 nu blochează ceasul. Setările se păstrează după întreruperea alimentării.

## Verificări pe placă

Verifică adresa I²C, ordinea fizică a cifrelor și reglarea luminozității separatorului. Înregistrează separat rezultatele compilării și ale probelor fizice.
