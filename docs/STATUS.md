# Ceas_ESP32 — starea proiectului

27 decembrie 2026 · Etapa 9 încheiată · **63 de sarcini încheiate, una retrasă (D47)**.

## La reluare — T9.01

Cele patru ritmuri au fost confirmate auditiv în Hardware Test pe dev.3. P22=2 (Răsărit) s-a păstrat după realimentare, revizia 82. T9.01, dev.3. Utilizatorul a confirmat amânarea cu SW1, reluarea ritmului Răsărit după 5 minute și oprirea cu SW2. HTTP: alarmă dezactivată, P14=0, P22=2, revizia 84.

27.12.2026. OTA dev.2 → dev.3 prin client HTTP local, autorizare SW1, blocuri de 1024 octeți cu pauze de 12 ms. Trimitere 20,62 s, HTTP 200 done la 22,75 s. După repornire: dev.3, NTP 15:30:10, P01–P22 identice, revizia 81. Trei bipuri prezent în /clock și /tests. Cauza celor două expirări din browser rămâne neconfirmată. T9.01 finalizată.

OTA dev.2 → dev.3: ESP_ERR_TIMEOUT la 16%, apoi ESP_ERR_TIMEOUT la 97% la a doua încercare. Ceasul răspunde la 192.168.10.101 cu dev.2, revizia 81, P22=1. Transferul controlat ulterior a reușit.

v1.1.0-dev.3: P22=1 și testul 13 se numesc acum Trei bipuri. Ritmul rămâne cel din dev.2. Ceas_ESP32, esp32c3, ESP-IDF v6.0.3-dirty, MCP 53,7 s, jurnal 16420, 0 erori, 0 avertismente, 1 114 112 octeți. QEMU simulate_frames.py trecut, Node.js cu DOM simulat confirmă numele în /clock și /tests. Placa rulează dev.2, P22=1, revizia 81. Imagine OTA v1.1.0-dev.3 semnată și verificată, 1 118 208 octeți, SHA256 041c0aa8de4384da2755938ae48e96f3355bbb96d35cf08279d61bd8af4c99d5.

v1.1.0-dev.2. Clopoței: două grupuri de câte trei bipuri, apoi un bip scurt și unul lung, ciclu de 4 s. Hardware Test (/tests) include patru butoane pentru redarea unui ciclu din fiecare ritm, fără modificarea P22 sau a programării. Ceas_ESP32, esp32c3, ESP-IDF v6.0.3-dirty. MCP 53,5 s (20876) și 23,6 s (23752), 0 erori, 0 avertismente. Imagine 1 114 112 octeți. QEMU simulate_frames.py trecut, Node.js cu DOM simulat: 11 teste existente, 4 butoane noi, ID 12–15, blocare și reactivare corecte. Placa rulează v1.1.0-dev.1, revizia 81, P22=1, P14=0. Imagine OTA v1.1.0-dev.2 semnată și verificată, 1 118 208 octeți, SHA256 f86a1d4b1e0334a9ccffe0d5008beda5862c0769404926b702268e735d385671. Urmează probele pe placă.

v1.1.0-dev.1 instalată pe ceasul 192.168.10.101. P22 implicit Clasic, revizia 79. Clopoței a fost auzit, dar utilizatorul a cerut un ritm mai complex.

v1.1.0-dev.1: P22 selectează ritmul alarmei doar din /clock. BZ1 activ, frecvență fixă. Clasic (0, implicit), Clopoței (1), Răsărit (2), Marș (3). Ceas_ESP32, esp32c3, ESP-IDF v6.0.3-dirty, MCP 55,8 s, jurnal 22948, 0 erori, 0 avertismente, 1 114 112 octeți. QEMU simulate_frames.py și simulate_rollback.py trecute. Node.js cu DOM simulat: P22 separat de zile, mod 5 fără zile respins, duminică și P22 transmise corect. Proba pe placă este deschisă. Imagine OTA v1.1.0-dev.1 semnată și verificată, 1 118 208 octeți, SHA256 8e2d71ee32df62004c768b4611b46842ec880bcc486b74b676ecb1c8edfd2d0c. Înainte de instalare: v1.0.0, DHCP 192.168.10.101, revizia 79, P14=0.

## Diagnostic ceas.local

27.12.2026 · v1.0.0, DHCP 192.168.10.101 după repornirea routerului. Windows a rezolvat ceas.local la noua adresă în toate cele trei încercări. Etapa 8 este încheiată.

După realimentarea ceasului, ceas.local a răspuns în toate cele trei încercări la 192.168.10.106. După repornirea routerului, vechea adresă a expirat la acces, iar ceas.local a funcționat la 192.168.10.101. Diagnosticul a confirmat reconectarea în această probă. Dacă problema reapare, compară rezoluția Windows și răspunsul mDNS în timpul întreruperii.

## T8.04 — rezultat

27.12.2026. OTA rc.6 → v1.0.0. Utilizatorul a confirmat mesajul din browser: „Imagine verificată. Ceasul va reporni automat. Verifică versiunea în System Status după reconectare.” HTTP la 13 s după reset software: v1.0.0, NTP 14:07:30. P01–P21 identice, revizii ceas 79 și rețea 8. Utilizatorul a confirmat ora corectă pe afișaj.

27.12.2026. v1.0.0 pregătită pentru validare pe placă. ESP32-C3, ESP-IDF v6.0.3-dirty, MCP 67,7 s, jurnal 25652, zero erori și avertismente. QEMU simulate_frames.py trecut. Imagine semnată verificată Ceas_ESP32-v1.0.0-ota.bin, 1 118 208 octeți, SHA256 2c6fb92cdbc76540cd2ed62405a8421fd95babfb8c1a7c8c84f9fc714ddc904c. Placa rulează v1.0.0. T8.04 finalizată.

27.12.2026. Reinstalare OTA rc.6. Utilizatorul a observat donE pe afișajul ceasului. După reconectare, /api/status a raportat v1.0.0-rc.6, Reset software, uptime 18 s. Fila OTA a fost închisă. Verificarea vizuală se amână până la următoarea actualizare. Node.js, interfață simulată: HTTP 200 și done afișează mesajul de succes cu trimitere la System Status, rebooting afișează "Ceasul reporneste."

T8.02 și T8.03 încheiate. Utilizatorul a confirmat revenirea la rc.6 și proba de stabilitate. T8.04 finalizată.

Consultă [AGENTS.md](../AGENTS.md), [PROJECT.md](PROJECT.md) și etapa 8 din [TASKS.md](TASKS.md). Rădăcina verificată pe Windows este `Ceas_ESP32`.

1. Verifică modificările locale cu `git status` înainte de orice editare.
2. T5.05 și T5.06 încheiate. Fără Wi-Fi, utilizatorul a confirmat oprirea alarmei la 60 s și clipirea simultană U4 la 2 Hz și U2 la 1 Hz în timpul amânării. T5.02–T5.04 au trecut compilarea și simularea QEMU. Etapa 4 este confirmată cu v0.4.0-dev.4 și commit de0aeec. Accesul prin IPv4 este verificat (ultima adresă 192.168.10.103), rezoluția ceas.local este intermitentă în browser. T2.04 retrasă prin D47. T8.04 finalizată.
3. Verifică portul și eliberează-l înainte de programare. Există o sarcină locală VS Code pentru monitorizare serială cu pornire la deschiderea folderului. Programarea și monitorizarea de către Codex necesită acorduri explicite. Păstrează configurația și tabela existente.
4. Adresa 0x70 este verificată pe placă. Pozițiile fizice ale punților sunt deduse, fără confirmare vizuală.
5. T8.04 · [Raportul T8.01](VALIDATION.md) acoperă 35 de cerințe. v1.0.0, DHCP 192.168.10.106, ceas.local, P01–P04 15/2/2 s și -3,0 °C, revizii 79 și 8. Pachetul local v1.0.0 este verificat. Copia criptată a cheii a fost confirmată. T8.04 / V-30, 27.12.2026. QEMU, tests/simulate_frames.py, 16,5 s. Antetul ESP32-S3 a fost respins cu ESP_ERR_INVALID_ARG pe ESP32-C3, înainte de deschiderea slotului OTA. Suita a trecut. V-30, rc.6, 27.12.2026. Prima cerere (UPd) a folosit alt fișier. La selectarea V30-TEST-ESP32S3-RESPINGERE.bin, utilizatorul a confirmat mesajul „Imagine incompatibila sau fara bloc de semnatura.” Proba de respingere în browser a trecut. Limitele probelor sunt consemnate în VALIDATION.md.

## Ultima verificare

| Domeniu | Stare la data actualizării |
| --- | --- |
| Mediu local | ESP-IDF v6.0.3 cu modificările existente (`v6.0.3-dirty`). La 17 decembrie, MCP indică implicit Ceas_ESP32. Calea transmisă explicit coincide cu `project://config`, jurnalul CMake și `build/project_description.json`. |
| Port și consolă | ESP32-C3 rev. v0.3 cu Flash XMC de 4 MiB pe COM8 (USB-Serial/JTAG), verificat la instalarea OTA de bază. COM9 era anterior adaptorul CH343. Scriere la 460800 baud. Consola UART0 fusese verificată la 115200 baud. Înainte de acces serial verifică portul și eliberează monitorul. |
| Monitor de compilare | [Monitorul v1.2](TESTS.md#monitorul-v12) a clasificat corect compilarea și programarea din jurnale. A identificat toate cele patru segmente verificate. Instanța din terminal a pornit după ultima actualizare a scriptului. |
| Git local | Ramura main, commit f6229c6, etapa 7. Modificări locale pentru T8.01. |
| Firmware normal pe PC | v1.0.0-rc.6 semnată. Placa rulează v1.0.0-rc.6. |
| Compilare | MCP 55,1 s, ESP-IDF v6.0.3, esp32c3, jurnal 26204, zero erori și avertismente. 1.114.112 octeți nesemnați, 1.118.208 semnați. |
| Probă T1.09 | Imagine separată de 165.392 octeți. QEMU a verificat comenzile PWM și cadrele cu periferice simulate. [Proba fizică](TESTS.md#separator-t109) a fost confirmată global de utilizator. Reglajul independent a fost confirmat la T2.06. |
| Simulare | T1.01, T1.02, T1.05, T1.08, [T2.01](TESTS.md#ds18b20), [T2.03](TESTS.md#formatarea-temperaturii) și proba T2.04 cu periferice simulate au trecut în QEMU. [T2.05](TESTS.md#luminozitate-automată) a trecut în QEMU. Vezi [probe](TESTS.md#animație-și-formatare). |
| IntelliSense | [D19](DECISIONS.md) · Baza de compilare locală este configurată. Antetele și sintaxa au fost verificate pentru cele 6 surse C. Starea panoului Problems din VS Code rămâne de confirmat vizual. |
| Flash | [D16](DECISIONS.md) și [tabela](../partitions.csv) verificate. Prima aplicație la `0x20000`. Fiecare slot are 1.984 KiB. Tabela locală include wifi_nvs de 16 KiB; imaginea normală ocupă aproximativ 50% dintr-un slot. Tabela nouă a fost instalată pe COM9 conform D34. Transferul OTA și revenirea automată rămân de implementat. |
| OTA | 25.12.2026. T7.06 trecută. Instalare OTA și reveniri la eșecul autotestului și la realimentare înainte de validare. COM8 confirmă ota_0 secvența 7 ABORTED și ota_1 secvența 6 VALID. HTTP confirmă v0.7.0-dev.6, P01–P21 și reviziile 39 și 6 păstrate. |
| Programare initiala | v0.7.0-dev.4 semnată (ota_0 la 0x20000) și bootloader rollback la 0x0, scrise și verificate pe COM8 conform D44. HTTP pe ceas.local confirmă versiunea și revizia NVS 34. |
| Probe pe placă | [Atelier T1.06](TESTS.md#atelier-t106) confirmat global de utilizator. [B-02](TESTS.md#prima-instalare-pe-com9) · Două resetări cu B-01b, fără reporniri repetate. Utilizatorul a auzit un singur bip scurt, apoi liniște. [B-02b](TESTS.md#diagnostic-la-5-secunde) · La realimentare cu B-01c, monitorul pasiv a capturat un singur diagnostic la 5000 ms, v0.0.1 din `ota_0` la `0x20000`. COM9 a fost închis după probă. |
| Hardware | Schema ESP32-C3 Mini a fost validată de utilizator. Componentele montate sunt documentate în [HARDWARE.md](HARDWARE.md), iar GPIO în [PINOUT.md](PINOUT.md). |
| Documentație | [REQUIREMENTS.md](REQUIREMENTS.md) v0.29 cu 35 de cerințe, [ARCHITECTURE.md](ARCHITECTURE.md) v0.2 și [ROADMAP.md](ROADMAP.md) v0.2. T0.01–T0.07, T1.01–T1.09, T2.01–T2.03, T2.05–T2.06, T3.01–T3.07, T4.01–T4.09 și T5.01–T5.04 sunt încheiate. |

## Dependențe și decizii deschise

- **Observații de urmărit.** Momentul bipului și nivelul electric pe GPIO2 nu au fost măsurate. Dacă este necesară localizarea impulsului, corelează comanda GPIO2 cu resetarea. La integrarea setărilor verifică NVS, fiindcă programarea nu a șters această regiune.
- **Etapa 3.** P11 rămâne o acțiune separată. Confirmarea resetării necesită o decizie.
- **Etapele 4–7.** Implementează și verifică protecția credențialelor conform D31/D32 înainte de salvarea lor. Rămân confirmarea P11 și gestionarea cheilor OTA. Lista completă a deciziilor deschise se află la finalul REQUIREMENTS.md.

## Actualizare la încheierea sesiunii

Recalculează progresul din TASKS.md. Înlocuiește data, etapa, următorul ID și ultima verificare cu rezultate observate. Păstrează separat verdictul compilării, al simulărilor și al probelor fizice. Notează blocajele active și următoarea acțiune concretă. Nu include parole sau chei.
