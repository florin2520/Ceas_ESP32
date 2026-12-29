# Ceas_ESP32 — hardware

Schema `Ceas_ESP32(5).kicad_sch` a fost validată de utilizator la 13 decembrie 2026. Conexiunile sunt extrase din exportul asociat `Ceas_ESP32(5).net` din 22 noiembrie 2026. Sufixul (5) face parte din numele fișierului. Pentru U11 vezi [PINOUT.md](PINOUT.md).

[Schema PDF](schematics/Ceas_ESP32%285%29.pdf) · [Sursa KiCad](schematics/Ceas_ESP32%285%29.kicad_sch) · [Netlist](schematics/Ceas_ESP32%285%29.net)

## Placa testată cu Ceas_ESP32

La [prima instalare v0.0.1](TESTS.md#prima-instalare-pe-com9), esptool v5.7.0 a identificat pe COM9 un ESP32-C3 QFN32 rev. v0.3 cu cristal de 40 MHz și Flash XMC integrată de 4 MiB. Programarea a folosit `--flash-size 4MB` la 460800 baud. Consola UART0 a transmis la 115200 baud. Bootloaderul a confirmat cei 4 MiB și pornirea din `ota_0` la `0x20000`.

În [netlist](schematics/Ceas_ESP32%285%29.net), GPIO2 ajunge la poarta lui Q2 prin R20. R13 trage poarta spre 3,3 V când pinul este în impedanță ridicată. Aceasta este o explicație posibilă pentru bipul scurt observat la proba B-02. Momentul comutării nu a fost măsurat. GPIO2 participă la configurarea pornirii. Păstrează alocarea și polarizarea din [PINOUT.md](PINOUT.md).

La 19 decembrie 2026, utilizatorul a confirmat că BZ1 este buzzer activ la 3,3 V, alimentat în curent continuu (D40). GPIO2 HIGH activează sunetul prin Q2; LOW îl oprește. Comanda la pornire rămâne LOW, iar durata sunetului va fi limitată prin termene monotone.

## Placa testată cu test2

ESP32-C3 QFN32 rev. v0.3, cristal 40 MHz, Flash integrată XMC de 4 MiB. La programare, esptool a raportat „Embedded Flash 4MB”, deși comanda folosea `--flash-size 2MB`. Ultimul port a fost COM9 la 460800 baud pentru scriere. Viteza consolei se verifică separat.

BZ1 este alimentat la 3,3 V și comandat prin Q2 (2N7002). R13 de 10 kΩ trage poarta în sus când GPIO2 este în impedanță ridicată. R20 de 330 Ω leagă GPIO2 de poartă. Rezultatele pe test2 sunt consemnate în [TESTS.md](TESTS.md).

## Componente montate, confirmate la 13 decembrie 2026

| Reper | Funcție | Montaj final | Schema KiCad inițială |
| --- | --- | --- | --- |
| U6 | Comanda anozilor comuni | **TBD62783AFG** | TD62783AF |
| R1–R7 | Segmentele a–g | **60 Ω fiecare** | 90 Ω fiecare |
| R8 | Punctul zecimal (dp) | **180 Ω** | 90 Ω |

Pentru calcule și selecția componentelor folosește coloana „Montaj final”. R8 este pe linia dp comună celor patru cifre. LED-urile D1 și D2 au rezistențe separate, R10 și R11.

## Alimentare și periferice

- J1.2 aduce +5 V, J1.1 este masa. U11 este ESP32-C3 Mini. U7, U8, U9 și alimentarea U6 sunt pe +5 V. U12, BZ1 și ramurile D1/D2 sunt pe 3,3 V.
- U12 este DS18B20 alimentat separat de linia de date. R22 este fotorezistorul din divizorul de măsură. Senzorii, SW1/SW2, LED-urile și buzzerul sunt detaliate în tabelul GPIO.
- U10 TXS0102DCU leagă liniile I²C de 3,3 V de cele de 5 V ale U7 HT16K33. R16/R17 (3,3 kΩ pe partea A) și R18/R19 (4,7 kΩ pe partea B) sunt marcate `DNP` în schemă și în netlist. Utilizatorul a confirmat la 17 decembrie 2026 că toate patru sunt nemontate. [TXS0102, secțiunea 7.3.5](https://www.ti.com/lit/ds/symlink/txs0102.pdf#page=17) are rezistențe interne de 10 kΩ pe ambele părți, dezactivate la OE jos. R30 de 10 kΩ trage OE la masă la resetare. GPIO10 trebuie să activeze U10 înainte de inițializarea I²C.
- JP2, JP1 și JP3 corespund, în această ordine, biților A2, A1 și A0. [Holtek HT16K33, p. 22](https://cdn.sparkfun.com/assets/3/f/8/6/2/HT16K33v120.pdf#page=22) indică formatul `1110 A2 A1 A0`, deci intervalul este `0x70`–`0x77`. O punte închisă leagă intrarea prin rezistor și D3 la COM0 și corespunde bitului 1. Un răspuns în acest interval nu identifică singur dispozitivul dacă J2 mai are un periferic conectat.
- La 17 decembrie 2026 utilizatorul a confirmat adresa de 7 biți `0x70` pentru U7 printr-un test pe placă cu alt firmware. Aceasta corespunde biților A2/A1/A0 = `000`. Poziția așteptată pentru toate cele trei punți este deschisă.
- J2 are alimentare prin JP6, masă, SDA prin JP4 și SCL prin JP5, în ordinea pinilor 1–4. La fiecare selector, padul 1 corespunde părții de 5 V și padul 3 celei de 3,3 V. Verifică punțile înainte de conectarea unui periferic.
- J3 expune SPI și semnale de control. Pinul 1 este masa, 3 este 3,3 V și 4 este 5 V. J3.5 este comun cu poarta lui Q1.

## Afișajul cu patru cifre LSD15365-20

U8 (74HCT04) inversează semnalele COM și aplică două inversări liniei OE. U9 (74HC08) combină fiecare COM inversat cu DISPLAY_EN. U6 (TBD62783AFG) alimentează anozii comuni. U5 (ULN2803A) comandă catozii segmentelor.

| Cifră | U7 | Ieșire U9 | Canal U6 din schemă | RAM U7, octet inferior / superior |
| --- | --- | --- | --- | --- |
| U1 | COM3 | 3 | I5 → O5 | 0x06 / 0x07 |
| U2 | COM2 | 6 | I6 → O6 | 0x04 / 0x05 |
| U3 | COM1 | 8 | I7 → O7 | 0x02 / 0x03 |
| U4 | COM0 | 11 | I8 → O8 | 0x00 / 0x01 |

| Segment | U7 | Canal U5 | Rezistor | Valoare montată | Mască pe 16 biți |
| --- | --- | --- | --- | --- | --- |
| a | ROW3 | 1 | R1 | 60 Ω | 0x0008 |
| b | ROW4 | 2 | R2 | 60 Ω | 0x0010 |
| c | ROW5 | 3 | R3 | 60 Ω | 0x0020 |
| d | ROW6 | 4 | R4 | 60 Ω | 0x0040 |
| e | ROW7 | 5 | R5 | 60 Ω | 0x0080 |
| f | ROW8 | 6 | R6 | 60 Ω | 0x0100 |
| g | ROW9 | 7 | R7 | 60 Ω | 0x0200 |
| dp | ROW10 | 8 | R8 | 180 Ω | 0x0400 |

Pentru un model cu a în bitul 0 și dp în bitul 7, deplasează modelul cu trei poziții la stânga într-un cuvânt de 16 biți. Masca segmentelor este `0x07F8`. Cifra 8 fără punct folosește `0x03F8`. Pentru U1 aceasta înseamnă 0xF8 la 0x06 și 0x03 la 0x07, cu ceilalți biți la zero.

Referință pentru organizarea RAM — [Holtek HT16K33, pagina 16](https://www.mouser.com/datasheet/2/737/ht16K33v110-932821.pdf#page=16).

## Probe de efectuat pe placă

1. Verifică răspunsul U7 cu GPIO10 la 1. Începe cu luminozitate redusă.
2. Selectează succesiv COM0–COM3 cu un singur segment aprins. Notează poziția fizică a fiecărei cifre.
3. Verifică individual a–g și dp. Identifică dacă D1 și D2 formează separatorul central, independent de punctele dp.
4. Verifică pornirea, ambele butoane, comanda buzzerului, temperatura și variația citirii ADC la umbrire.
