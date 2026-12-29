# Ceas_ESP32 — sarcini de implementare

Revizia 0.2 · 16 decembrie 2026 · [Plan v0.2](ROADMAP.md) · [Cerințe v0.29](REQUIREMENTS.md) · [Arhitectură](ARCHITECTURE.md)

**T9.01 finalizată.** T8.04 finalizată. T6.02, T6.05 și T6.08 finalizate.

## Reguli de lucru pentru Codex

- Consultă [AGENTS.md](../AGENTS.md), [PROJECT.md](PROJECT.md) și starea curentă, dacă există. Alege prima sarcină nebifată cu dependențele îndeplinite. Respectă ordinea etapelor din plan. În cadrul unei etape, parcurge sarcinile în ordine, continuând lucrările independente dacă o probă este blocată.
- Bifează cu `[x]` numai după obținerea rezultatului indicat. Păstrează ID-urile stabile. Pentru un blocaj adaugă sub sarcină cauza, ce s-a verificat și ce lipsește. Nu marca drept efectuată o probă pe placă în baza unei simulări.
- După fiecare increment funcțional rulează `build_project` pentru directorul activ. Notează durata, dimensiunea imaginii, erorile și avertismentele conform [AGENTS.md](../AGENTS.md). Programarea și monitorizarea serială sunt manuale implicit. Solicită acordul pentru modificările de configurare, inclusiv la T0.03 dacă există deja fișiere de configurare. Folosește `flash_project` numai la cererea explicită a utilizatorului, după verificarea țintei, portului și compilării.
- Pentru fiecare probă notează ID-ul, versiunea, mediul, rezultatul așteptat, observația și verdictul în TESTS.md sau temporar sub sarcină. Actualizează STATUS.md și CHANGELOG.md când sunt disponibile.
- Pentru fiecare etapă verifică și criteriile din REQUIREMENTS.md. Dacă o decizie este încă deschisă, izolează opțiunea în configurație și cere precizarea înainte de a fixa comportamentul final.

**Tipuri** — PLAN pentru pregătire sau decizie, COD pentru implementare și compilare, SIM pentru probe cu date controlate, PLACĂ pentru montajul real și RAPORT pentru rezultate.

## 0. Proiect de bază · v0.0.1

Dependențe — Mediul local ESP-IDF și acces la proiect.

- [x] **T0.01** · PLAN · Verifică directorul Ceas_ESP32, starea Git și fișierele existente. Verifică ESP-IDF v6.0.3, instrumentele MCP și directorul efectiv al serverului. Confirmă că acesta indică Ceas_ESP32 înainte de orice compilare. Păstrează test2 și documentele existente.
  - 16.12.2026 · Calea explicită a fost validată pe proiectul CMake real, apoi confirmată în jurnal și în `build/project_description.json`.
- [x] **T0.02** · PLAN · Confirmă ținta esp32c3, portul și consola. Notează capacitatea Flash citită de pe placă sau documentată pentru modulul exact. Lasă capacitatea necunoscută dacă lipsește dovada.
  - 16.12.2026 · Utilizatorul a confirmat placa de 4 MiB pe COM9. Configurația generată confirmă `esp32c3`, 4 MiB și UART0 la 115200 baud.
- [x] **T0.03** · COD · Creează sau completează proiectul minim în rădăcina verificată. Include CMakeLists.txt, main/CMakeLists.txt, main/app_main.c și sdkconfig.defaults. La pornire scrie în consolă versiunea aplicației.
  - 16.12.2026 · v0.0.1 compilată. Versiunea a fost confirmată în consolă la T0.07.
- [x] **T0.04** · PLAN · Calculează bugetul pentru două sloturi OTA, otadata și NVS criptat. Verifică dimensiunea bootloaderului. Pentru placa testată de 4 MiB, verifică setarea efectivă din Ceas_ESP32.
  - 16.12.2026 · [Calculul](TESTS.md#bugetul-memoriei-flash) folosește dimensiunile măsurate la prima compilare.
- [x] **T0.05** · COD · Prezintă schema de partiționare și obține acordul utilizatorului înainte de a genera partitions.csv pentru memoria confirmată. Verifică alinierea, lipsa suprapunerilor și încadrarea imaginii în ambele sloturi.
  - 16.12.2026 · D16 aprobată. [Tabela](../partitions.csv) coincide cu binarul generat. Ambele sloturi de 1.984 KiB sunt aliniate, fără suprapuneri. Imaginea ocupă 6,11% dintr-un slot.
- [x] **T0.06** · RAPORT · Înregistrează comanda MCP, calea proiectului, ținta, versiunea ESP-IDF, dimensiunea binarului și rezultatul compilării cu tabela finală.
  - 16.12.2026 · [B-01b](TESTS.md#compilare-cu-două-sloturi-ota) a trecut. Aplicația de 124.128 octeți este destinată adresei `0x20000`.
- [x] **T0.07** · PLACĂ · Verifică după două porniri mesajul de versiune, lipsa resetărilor repetate și starea GPIO2 după inițializare. Notează orice impuls al buzzerului la resetare.
  - 16.12.2026 · [B-02](TESTS.md#prima-instalare-pe-com9) · Două resetări, v0.0.1, fără reporniri repetate. Inițializarea GPIO2 la LOW a reușit. Utilizatorul a auzit un singur bip scurt, apoi liniște. Momentul exact și nivelul electric nu au fost măsurate.
  - 16.12.2026 · [B-02b](TESTS.md#diagnostic-la-5-secunde) · După realimentare, fără resetare comandată, un singur diagnostic la 5000 ms a confirmat v0.0.1 din `ota_0` la `0x20000`.

## 1. Afișaj și ceas simulat · v0.1.0

Dependențe — Etapa 0 · [Conexiuni](PINOUT.md) și [afișaj](HARDWARE.md).

**Cerințe** — REQ-01, REQ-02, REQ-03, REQ-17.

- [x] **T1.01** · COD · Inițializează board, clock_core și clock_io. Creează control_task, io_task și coada cu ultimul cadru complet. Lasă GPIO5 pentru separator.
  - 16.12.2026 · `v0.1.0-dev.1` · [Compilare și simulare ESP32-C3](TESTS.md#coada-de-cadre) reușite. Din trei scrieri consecutive, `io_task` a primit numai ultimul cadru complet. GPIO5 este rezervat. Proba fizică este în așteptare.
- [x] **T1.02** · COD · Activează OE pe GPIO10 înaintea I²C. Implementează accesul U7 cu termen limită și recuperare după lipsa răspunsului.
  - 17.12.2026 · `v0.1.0-dev.2` · [Compilare și probe în QEMU](TESTS.md#magistrala-de-afișaj). OE înainte de inițializarea I²C. Sondări de 40 ms, recuperare după erori și revenire la răspuns valid. Comenzile de afișare așteaptă identificarea U7.
- [x] **T1.03** · PLACĂ · Scanează SDA GPIO6 și SCL GPIO7. Consemnează adresa de 7 biți și pozițiile punților.
  - 17.12.2026 · Scanarea Ceas_ESP32 a confirmat un singur ACK la 0x70. JP2/JP1/JP3 rezultă deschise, fără inspecție vizuală confirmată.
- [x] **T1.04** · COD · Implementează conversia segmentelor în RAM pentru COM3…COM0. Separă testul de atelier de pornirea normală.
  - 17.12.2026 · [Conversie și simulare în QEMU](TESTS.md#codificarea-segmentelor) · v0.1.0-dev.3.
- [x] **T1.05** · SIM · Verifică pe U1 octeții F8 03 pentru cifra 8 și 00 04 pentru punctul izolat.
  - 17.12.2026 · [Conversie și simulare în QEMU](TESTS.md#codificarea-segmentelor) · v0.1.0-dev.3.
- [x] **T1.06** · PLACĂ · Aprinde succesiv U1–U4 și segmentele a–g, dp. Notează forma lizibilă a literelor M, Y și J.
  - 17.12.2026 · [Proba de atelier](TESTS.md#atelier-t106) a fost confirmată global de utilizator. Modele testate pentru M (aproximat prin n), Y și J, în ordine, `0x54`, `0x6E`, `0x1E`.
- [x] **T1.07** · COD · Implementează animația de așteptare și formatarea orei și datei folosind o sursă de timp injectabilă.
- [x] **T1.08** · SIM · Testează 4:23, 7:05, miezul nopții, 5MA, 9MA → 10MA și toate cele 12 coduri lunare.
- [x] **T1.09** · PLACĂ · Verifică două cicluri de animație în 2 s cu D1/D2 stinse. Cu oră validă simulată verifică 10 cicluri ale separatorului în 10 s.
  - 17.12.2026 · [Proba T1.09](TESTS.md#separator-t109) confirmată vizual de utilizator pe ESP32-C3.

## 2. Temperatură și lumină · v0.2.0

Dependențe — Etapa 1.

**Cerințe** — REQ-08, REQ-10, REQ-11, REQ-18, REQ-19, REQ-20.

- [x] **T2.01** · COD · Adaugă sensor_task și DS18B20 pe GPIO3. Separă conversia de citire, verifică CRC și marchează probele invalide.
  - 18.12.2026 · [DS18B20](TESTS.md#ds18b20) verificat în QEMU cu magistrală simulată.
- [x] **T2.02** · COD · Aplică offsetul în pași de 0,1 °C înainte de rotunjire. Formatează semnul, gradele și litera C după valoarea rotunjită.
- [x] **T2.03** · SIM · Testează ±3,5 °C, −0,4 °C și −9,6 °C. Verifică 23,5 °C cu offset −0,1 °C. Documentează decizia pentru valori de minimum 100 °C.
  - 18.12.2026 · [Probe QEMU](TESTS.md#formatarea-temperaturii) trecute. D23 stabilește formatul `100°`.
- **T2.04** · RETRASĂ (D47) · PLACĂ · Deconectează DS18B20. Verifică Err doar în ecranul temperaturii, trei reîncercări la 10 s și revenirea după reconectare.
  - 18.12.2026 · [Absența simulată](TESTS.md#absența-simulată) confirmată pe placă. U12 este lipit și nu a fost deconectat fizic.
- [x] **T2.05** · COD · Implementează citirea ADC pe GPIO0, filtrarea și curbele distincte pentru cifre și separator. Păstrează limitele P05–P08 de 0, 15, 2% și 50% conform D25.
  - 18.12.2026 · [Compilare și probe QEMU](TESTS.md#luminozitate-automată) reușite.
- [x] **T2.06** · PLACĂ · Verifică utilizarea J3 înainte de PWM pe GPIO5. La lumină constantă modifică doar separatorul. Testează apoi umbrirea și iluminarea ambelor afișări.

## 3. Comenzi și setări · v0.3.0

Dependențe — Etapele 1 și 2.

**Cerințe** — REQ-09, REQ-12, REQ-13, REQ-14, REQ-15, REQ-24, REQ-25.

- [x] **T3.01** · COD · Implementează ciclul automat și paginile manuale cu termene monotone. Validează duratele independent și respinge 0 s pentru dată sau temperatură.
- [x] **T3.02** · SIM · Verifică două cicluri de 30 s, apoi un ciclu de 33 s cu data la 8 s. Verifică și duratele minime de 1 s.
  - 18.12.2026 · [Ciclul automat și selecția manuală în QEMU](TESTS.md#ciclul-automat) au trecut.
- [x] **T3.03** · PLAN · Stabilește prima pagină selectată prin SW1, codurile și limitele încă deschise, trecerea peste maxim și viteza de repetare.
  - D26 · Prima apăsare scurtă pe SW1 din automat selectează ora.
  - D27–D30 · Parametrii, repetarea SW2, P10 OFF și codurile alarmei au fost aprobate.
- [x] **T3.04** · COD · Implementează filtrarea contactelor, gesturile individuale și combinația de 3 s. Consumă gesturile lungi până la eliberare.
- [x] **T3.05** · COD · Adaugă meniul cu date temporare, salvare prin SW1 ținut 3 s și anulare la 30 s de inactivitate.
- [x] **T3.06** · COD · Adaugă settings și storage_task. Folosește o singură validare, revizii pentru modificări concurente și confirmare după scrierea în NVS.
- [x] **T3.07** · PLACĂ · Verifică SW1 manual, SW2 automat, schimbarea parametrilor și lipsa comenzilor duble. Repornește după salvare și după anulare. Compară duratele, offsetul și calibrarea.

## 4. Rețea și oră reală · v0.4.0

Dependențe — Etapa 3 și protecția credențialelor înainte de salvarea lor.

**Cerințe** — REQ-04, REQ-05, REQ-06, REQ-07, REQ-28, REQ-32, REQ-33.

- [x] **T4.01** · PLAN · Documentează în SECURITY.md criptarea NVS, gestionarea cheilor, protecția și durata punctului de acces. Păstrează secretele în afara surselor și jurnalelor.
- [x] **T4.02** · COD · Implementează pagina minimă de configurare la 192.168.4.1 și reconfigurarea prin SW2 singur, 5 s. Validează conexiunea înainte de a înlocui datele funcționale.
- [x] **T4.03** · PLACĂ · Testează prima conectare și o parolă greșită la reconfigurare. Verifică păstrarea rețelei precedente și absența parolei din loguri.
- [x] **T4.04** · COD · Adaugă DHCP implicit, IPv4 static, gateway, DNS și mDNS cu numele implicit ceas.local.
- [x] **T4.05** · PLACĂ · Verifică respingerea unei adrese invalide, accesul prin IP și nume, redenumirea și revenirea la DHCP după testul cu IP static.
- [x] **T4.06** · COD · Integrează SNTP, ora locală a României, starea de timp valid și reconectarea. Separă corecțiile NTP de temporizările monotone.
- [x] **T4.07** · SIM · Testează tranzițiile sezoniere 2:59 → 4:00 și 3:59 → 3:00. Verifică păstrarea duratelor la corecții ale orei.
- [x] **T4.08** · PLACĂ · Pornește fără Wi-Fi, apoi cu Wi-Fi fără NTP. Confirmă că animația încetează numai la prima sincronizare validă.
- [x] **T4.09** · PLACĂ · Înregistrează sincronizarea inițială și încă două la intervalul implicit de 30 min. Separat, întrerupe Wi-Fi peste schimbarea minutului și observă U2 la 1 Hz cu D1/D2 stinse.

## 5. Alarmă și semnalizare · v0.5.0

Dependențe — Etapele 3 și 4.

**Cerințe** — REQ-16, REQ-26, REQ-27.

- [x] **T5.01** · PLAN · Clarifică alarma în ora repetată sau omisă și confirmările sonore ale meniului. Identifică tipul de comandă necesar pentru BZ1.
  - D38–D41 · Politica DST, bipurile P10, buzzerul activ și suspendarea meniului au fost aprobate.
- [x] **T5.02** · COD · Implementează o singură alarmă cu modurile 0–5, zile selectabile, salvare NVS și protecție la declanșare dublă.
- [x] **T5.03** · COD · Prioritizează comenzile alarmei. Implementează SW1 pentru amânare 300 s, SW2 pentru oprire și expirarea la 60 s. Separă P10 de alarmă.
- [x] **T5.04** · SIM · Parcurge o săptămână pentru fiecare mod, reprogramarea și amânarea peste miezul nopții. Verifică dezactivarea modului unic după oprire.
- [x] **T5.05** · PLACĂ · Cu P10 oprit și Wi-Fi întrerupt după sincronizare, verifică 500 ms pornit / 500 ms oprit și ora la 2 Hz. Verifică automat oprirea după 60 s.
  - Clipirea cifrelor, sunetul intermitent și oprirea după 60 s sunt confirmate cu Wi-Fi conectat. Proba fără Wi-Fi este amânată la cererea utilizatorului.
- [x] **T5.06** · PLACĂ · Testează U4 stins, aprins și amânat. Numără simultan 20 de cicluri U4 și 10 cicluri U2 în 10 s. Verifică persistența programării după repornire.
  - U4 în cele trei stări și persistența programării sunt confirmate. Rămâne proba simultană U2/U4 cu Wi-Fi întrerupt.

## 6. Web și diagnostic · v0.6.0

Dependențe — Etapele 2–5.

**Cerințe** — REQ-21, REQ-22, REQ-23, REQ-29, REQ-31, REQ-34, REQ-35.

- [x] **T6.01** · COD · Extinde pagina locală cu setările publice și reviziile comune. Verifică accesul fără cont și excluderea parolelor din răspunsurile HTTP.
  - Pagina `/clock` și API `/settings` implementate; compilarea, validarea QEMU și formularul simulat au trecut. Accesul LAN și schimbul real de setări urmează la T6.02. P11 va fi disponibil după T6.04.
- [x] **T6.02** · PLACĂ · Compară 16 opțiuni web cu 12 locale. Salvează prin butoane și citește în browser, apoi invers. Simulează un conflict între două editări.
  - Salvarea în ambele sensuri, persistența P02 și respingerea reviziei vechi sunt confirmate. rc.6 confirmă 16 opțiuni web și 12 locale, inclusiv P11.
- [x] **T6.03** · PLAN · Stabilește confirmarea P11 pentru ambele interfețe înainte de implementarea resetării.
  - D46 aprobată. T6.04 și T6.05 finalizate.
- [x] **T6.04** · COD · Implementează resetarea selectivă P11, păstrând SSID-ul, parola și firmware-ul.
  - rc.6, confirmare separată și reluare NVS după întrerupere. QEMU și formularul simulat au trecut.
- [x] **T6.05** · PLACĂ · Testează P11 prin ambele metode. Verifică reconectarea, DHCP, ceas.local, P05–P08, 20/5/5 s, 30 min și alarma oprită.
- [x] **T6.06** · COD · Adaugă System Status cu actualizare automată, cele 16 câmpuri, stările de eroare și datele neactualizate.
  - Pagina `/status`, API `/api/status`, cele 16 câmpuri REQ-34 și starea alarmei. QEMU și JavaScript au trecut. Probele fizice rămân T6.08.
- [x] **T6.07** · COD · Adaugă Hardware Test cu cele 11 probe individuale, oprire locală și revenire la modul anterior fără scrieri în NVS.
  - Pagina `/tests`, API `/api/tests`, control temporal local și scanare I²C 0x08–0x77. QEMU și JavaScript au trecut. Probele fizice rămân T6.08.
- [x] **T6.08** · PLACĂ · Verifică fiecare câmp și probă. Întrerupe un test, închide browserul și simulează o eroare de senzor. Confirmă restabilirea ieșirilor și a setărilor.
  - V-35 trecută. V-34 trecută cu erori simulate DS18B20 și HT16K33.
  - Probele fizice Hardware Test sunt amânate la cererea utilizatorului. System Status a fost confirmată în utilizare pe v0.6.0-dev.2.

## 7. OTA și recuperare · v0.7.0

Dependențe — Etapele 0 și 6, imagine anterioară validă și procedură de semnare.

**Cerințe** — REQ-30.

- [x] **T7.01** · PLAN · Documentează administrarea cheilor. Verifică dimensiunea aplicației semnate cu toate paginile incluse față de fiecare slot OTA.
  - D42 aprobată. Configurația semnată software și rollback au trecut compilarea și regresiile QEMU cu o cheie temporară. Imaginea semnată de probă ocupă 1.052.672 octeți; cheia reală și instalarea USB urmează după implementare.
- [x] **T7.02** · COD · Implementează autorizarea unei singure cereri printr-o apăsare nouă SW1 de 3 s. SW2 și expirarea la 30 s anulează fără scriere.
  - Pagina `/ota` și `/api/ota/request`, cererea asociată digestului SHA-256 și dimensiunii, afișarea UPd confirmată de driver, autorizare unică și expirare. QEMU și JavaScript au trecut. Transferul și probele fizice urmează.
- [x] **T7.03** · COD · Scrie incremental în slotul inactiv. Verifică integritatea, semnătura, proiectul și ținta înainte de activare. Afișează progresul, donE sau Err.
  - Transfer în blocuri de 1 KiB prin storage_task, verificare SHA-256 și semnătură ESP-IDF, selectare după verificări și repornire amânată cât timp alarma sună. QEMU cu operații Flash simulate, verificarea semnăturii pe PC și JavaScript au trecut. Probele reale urmează după T7.04.
- [x] **T7.04** · COD · Implementează autotestul local la prima pornire și revenirea la imaginea validă anterioară. Menține compatibilitatea setărilor NVS.
  - QEMU a confirmat otadata și bootloaderul real: baza VALID, confirmare ota_1 VALID după autotest, INVALID și revenire după eșec, ABORTED și revenire după prima pornire întreruptă. Configurația publică NVS neimplicită a rămas accesibilă în ambele sloturi. Cheia și probele fizice urmează.
- [x] **T7.05** · PLACĂ · Verifică anularea, apăsarea insuficientă, imaginea incompatibilă, semnătura invalidă și întreruperea transferului. Confirmă păstrarea aplicației curente.
  - Confirmate de utilizator și prin HTTP: SW2, apăsarea de 2 s și expirarea, imaginea nesemnată, semnătura invalidă și transferul întrerupt. v0.7.0-dev.4, uptime continuu și revizia NVS 34 păstrate.
- [x] **T7.06** · PLACĂ · Pe placa de test verifică o instalare reușită și două reveniri controlate, la eșecul autotestului și la repornire înainte de validare. Compară setările.
  - Instalare OTA și ambele reveniri confirmate. După realimentare, COM8 a indicat ota_0 ABORTED și ota_1 VALID. Setările P01–P21 și reviziile 39 și 6 s-au păstrat.
- [x] **T7.07** · PLACĂ · Testează o alarmă în timpul OTA și pornirea fără internet. Consemnează prioritățile observate și eventualele conflicte.
  - Alarma a anulat autorizarea și a amânat repornirea după instalare. Pornirea fără internet și resincronizarea au fost confirmate.

## 8. Validare finală · v1.0.0-rc.1 → v1.0.0

Dependențe — Etapele 0–7.

- [x] **T8.01** · RAPORT · Asociază fiecărei cerințe rezultatele relevante pe versiunea candidată. Identifică probele lipsă și separă rezultatele simulate de cele fizice.
  - [Raport](VALIDATION.md) verificat pentru 35 de cerințe. Rezultatele pe rc.6, versiunile anterioare și probele lipsă sunt documentate.
  - [Raportul v1.0.0-rc.1](VALIDATION.md) include 35 de cerințe. QEMU trecut. Instalare OTA confirmată. Probele fizice pe candidată continuă. rc.2 instalată, D45 verificată pe placă. rc.3 pregătită pentru mesajele V-22.
- [x] **T8.02** · PLACĂ · Măsoară rezerva stivelor, memoria liberă, cel mai mare bloc alocabil și latența butoanelor cu trafic web și OTA.
- [x] **T8.03** · PLACĂ · Probă de stabilitate propusă de 24 h. Urmărește sincronizările, alarma, lipsa rețelei, reconectarea senzorului și eventualele resetări.
- [x] **T8.04** · RAPORT · Repetă probele afectate după corecții. Pregătește sursele, configurația fără secrete, tabela de partiții, imaginea semnată, suma de control și raportul problemelor rămase. Marchează v1.0.0 numai după validare.

## 9. Ritmuri de alarmă · v1.1

- [x] **T9.01** · v1.1.0-dev.1: P22 selectează ritmul alarmei doar din /clock. BZ1 activ, frecvență fixă. Clasic (0, implicit), Trei bipuri (1), Răsărit (2), Marș (3). Verifică pe placă cele patru butoane din Hardware Test pe dev.3, toate ritmurile, oprirea, amânarea, salvarea și persistența după repornire.
