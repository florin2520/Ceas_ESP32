# Ceas_ESP32 — alocarea pinilor U11

Referință validată la 13 decembrie 2026 · `Ceas_ESP32(5).kicad_sch` · ESP32-C3 Mini. În firmware se folosește numărul GPIO. Coloana U11 indică pinul simbolului KiCad.

| GPIO | U11 | Semnal în schemă | Mod | Conexiune și comportament |
| ---: | ---: | --- | --- | --- |
| 0 | 9 | Net-(U11-G0) | ADC | R22 spre 3,3 V, R27 de 10 kΩ și C9 de 100 nF spre masă. Tensiunea crește când rezistența R22 scade. |
| 1 | 10 | push1 | Intrare | SW1 prin R9, activ la 0. Activează pull-up intern. |
| 2 | 4 | BUZZ prin R20 | Ieșire | 1 comandă Q2 și alimentează BZ1. R13 trage poarta în sus. |
| 3 | 5 | TEMP | 1-Wire | U12 DQ, R29 de 4,7 kΩ spre 3,3 V. Eliberează linia pentru nivelul 1. |
| 4 | 20 | push2 | Intrare | SW2 prin R12, activ la 0. Activează pull-up intern. |
| 5 | 21 | LCD_RST prin R26 | Ieșire | 1 aprinde simultan D1 și D2 prin Q1. Aceeași rețea ajunge la J3.5. |
| 6 | 22 | SDA_3V3 | I²C SDA | U10 A2 → B2 → U7.27, bidirecțional |
| 7 | 23 | SCL_3V3 | I²C SCL | U10 A1 → B1 → U7.26, drenă deschisă |
| 8 | 25 | LCD_DC | Ieșire dacă se folosește J3 | J3.2, R32 spre 3,3 V |
| 9 | 26 | DISPLAY_CS | Ieșire dacă se folosește J3 | J3.8, R41 spre 3,3 V |
| 10 | 11 | OE | Ieșire | 1 activează U10 și calea de selecție a cifrelor. R30 trage linia în jos. |
| 18 | 18 | NC | Rezervat | Fără traseu extern în schemă |
| 19 | 17 | NC | Rezervat | Fără traseu extern în schemă |
| 20 | 28 | SPI_CLK | Ieșire dacă se folosește J3 | J3.7, pin marcat și RX |
| 21 | 29 | SPI_MOSI | Ieșire dacă se folosește J3 | J3.6, pin marcat și TX |

## Inițializare și resurse comune

- GPIO2, GPIO8 și GPIO9 participă la configurarea pornirii. Păstrează nivelurile cerute la resetare. La începutul `app_main()`, preîncarcă GPIO2 la 0 înainte de activarea ieșirii. Dacă blochezi ieșirea la 0, elibereaz-o înainte de alarmă sau test. Verifică dacă acesta se activează scurt la resetare.
- Dacă J3 este utilizat, tratează GPIO5 ca resursă comună. Clipirea LED-urilor poate reseta un modul conectat. Verifică și utilizarea GPIO20/21 de către consola serială.
- SW1 și SW2 au fiecare 1 kΩ în serie și 47 nF la contact. Verifică apăsările și eliberările cu filtrare software.
- Configurează GPIO10 la 1 înainte de accesul la U7. Pentru stingerea cifrelor cu I²C disponibil, folosește comanda de afișare a U7 și păstrează OE activ.

Vezi [traseele afișajului](HARDWARE.md) și [documentația Espressif pentru GPIO](https://docs.espressif.com/projects/esp-idf/en/release-v4.4/esp32c3/api-reference/peripherals/gpio.html).
