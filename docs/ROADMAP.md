# Ceas_ESP32 — plan de implementare și verificare

Revizia 0.2 · 16 decembrie 2026 · ESP32-C3 Mini · ESP-IDF în C

**Etapa 0 este încheiată.** Aplicația minimă Ceas_ESP32 v0.0.1 a pornit pe ESP32-C3 cu [tabela aprobată](../partitions.csv). [Două resetări](TESTS.md#prima-instalare-pe-com9) și [realimentarea](TESTS.md#diagnostic-la-5-secunde) au confirmat versiunea. Etapa 1 a început cu [schimbul de cadre](TESTS.md#coada-de-cadre) și [verificarea I²C în QEMU](TESTS.md#magistrala-de-afișaj). Urmează identificarea U7 pe placă. Prima demonstrație vizuală va fi animația celor patru puncte zecimale, înainte de integrarea Wi-Fi.

Planul urmărește [cerințele v0.29](REQUIREMENTS.md) și cele șapte etape din [arhitectura v0.2](ARCHITECTURE.md). Versiunile sunt repere propuse. Urmărește progresul în [TASKS.md](TASKS.md) și probele în [TESTS.md](TESTS.md).

## Ordinea de integrare

| Etapă | Versiune propusă | Rezultat verificabil | Depinde de |
| --- | --- | --- | --- |
| 0 | v0.0.1 | Proiect de bază compilabil și pornire verificată | Mediul ESP-IDF și placa identificată |
| 1 | v0.1.0 | Afișaj, separator, oră și dată simulate | 0 |
| 2 | v0.2.0 | Temperatură și luminozitate automată | 1 |
| 3 | v0.3.0 | Cicluri, butoane, meniu și setări persistente | 1, 2 |
| 4 | v0.4.0 | Ora reală, configurare Wi-Fi, NTP și mDNS | 3 și protecția credențialelor |
| 5 | v0.5.0 | Alarmă și semnalizări simultane | 3, 4 |
| 6 | v0.6.0 | Interfață web completă, diagnostic și teste | 2–5 |
| 7 | v0.7.0 | Actualizare OTA semnată și revenire verificată | 0, 6 și gestiunea cheilor |
| Validare | v1.0.0-rc.1 → v1.0.0 | Toate probele de acceptare documentate | 0–7 |

## Cum se încheie o etapă

1. Implementează câte un increment funcțional. Compilează proiectul activ cu `build_project` după fiecare increment conform [AGENTS.md](../AGENTS.md). Consemnează versiunea ESP-IDF, ținta, dimensiunea imaginii și avertismentele.
2. Rulează testele cu valori simulate pentru logica independentă de placă. Separă datele simulate de configurația de producție.
3. Utilizatorul programează placa și pornește monitorul serial. Codex poate porni monitorul doar la cerere explicită și poate programa placa prin `flash_project` numai la cererea explicită a utilizatorului, după verificarea țintei, portului și compilării. Când lipsește proba fizică, marchează „compilat, test fizic în așteptare”.
4. Verifică rezultatele de mai jos și criteriile detaliate din REQUIREMENTS.md. Repetă după modificări probele afectate din etapele anterioare. Păstrează ultima versiune verificată pentru comparație.
5. Înregistrează rezultatul pentru fiecare cerință, cu versiunea, condițiile, rezultatul așteptat, observația și verdictul. Dacă o dependență este blocată, continuă testele independente și păstrează explicit proba restantă.

## Etapa 0 — Proiect de bază

- [x] Verifică directorul propus `Ceas_ESP32`, păstrează documentele existente și evită crearea unui director imbricat. Nu modifica `test2`.
- [x] Identifică versiunea ESP-IDF, ținta `esp32c3`, portul, consola și capacitatea fizică Flash. Înregistrează rezultatele.
- [x] Creează proiectul minim cu CMake, `main/app_main.c` și `sdkconfig.defaults`. Compilează și calculează bugetul pentru două partiții de aplicație, datele OTA și NVS protejat.
- [x] După aprobarea tabelei, generează `partitions.csv`, recompilează și verifică adresele și capacitatea ambelor sloturi.
- [x] La prima probă autorizată pe placă, verifică în consolă identificatorul versiunii și pornirea repetabilă. Controlează starea buzzerului la alimentare, la resetare și după inițializare.
  - Observație B-02 · Un singur bip scurt, apoi liniște. Nu se poate atribui impulsul unei anumite porniri.

**Criteriu de încheiere** — proiectul corect pornește fără resetări repetate, iar configurația folosită este reproductibilă.

## Etapa 1 — Afișaj și ceas simulat

**Cerințe** — REQ-01, REQ-02, REQ-03, REQ-17.

- [ ] Inițializează `board`, `clock_io` și `clock_core` după [PINOUT.md](PINOUT.md) și [HARDWARE.md](HARDWARE.md). Activează GPIO10 înaintea scanării pe GPIO6/GPIO7. Înregistrează adresa de 7 biți a HT16K33.
- [ ] Rulează separat o probă de atelier pentru fiecare segment și fiecare cifră. Verifică ordinea U1–U4 față de COM3–COM0. Verifică vizual M, Y și J înainte de definitivarea codurilor de lună.
- [ ] În modul normal fără oră validă aprinde numai punctele, succesiv, 250 ms fiecare. Fără secvență de test vizibilă la pornirea normală.
- [ ] Injectează într-un test o oră validă și o stare de rețea conectată. Verifică `4:23`, `7:05`, `23:59` → `0:00`, separatorul la 1 Hz, `5MA` și codurile MY, IU, JL.

**Criteriu de încheiere** — ordinea fizică este documentată, două cicluri de animație durează 2 s și formatarea trece probele simulate. Repetă pornirea reală la etapa 4.

## Etapa 2 — Senzori și reglaj luminos

**Cerințe** — REQ-08, REQ-10, REQ-11, REQ-18, REQ-19, REQ-20.

- [ ] Implementează citirea DS18B20 pe GPIO3 și aplică offsetul înaintea rotunjirii. Verifică ±3,5 °C, trecerea de la −9 la −10 °C și masca simbolului °.
- [ ] Deconectează senzorul. Verifică `Err` numai pe pagina temperaturii, trei reîncercări la interval de 10 s și revenirea fără resetare.
- [x] Citește R22 pe GPIO0. Verifică separat nivelurile 0–15 ale cifrelor și PWM 2–50% implicit al D1/D2 pe GPIO5. Verifică dacă J3 folosește LCD_RST înainte de a comanda separatorul.

**Criteriu de încheiere** — obturarea și iluminarea senzorului modifică ambele intensități, iar calibrarea separatorului păstrează nivelul cifrelor. Verifică formatul `100°` conform D23.

## Etapa 3 — Comenzi și memorare

**Cerințe** — REQ-09, REQ-12, REQ-13, REQ-14, REQ-15, REQ-24, REQ-25.

- [ ] Cronometrează două cicluri de 20/5/5 s. Modifică numai durata datei la 8 s și verifică ciclul de 33 s. Respinge 0 s pentru dată și temperatură.
- [ ] Verifică SW1 manual, SW2 automat, combinația de 3 s, salvarea prin SW1 ținut 3 s și anularea după 30 s de inactivitate. Verifică repetarea și trecerea peste maxim conform D28.
- [ ] Folosește o singură validare pentru setări. Testează salvarea, anularea și repornirea cu parametri diferiți de valorile implicite. Adaugă testele de persistență pentru alarmă și rețea odată cu modulele respective.

**Criteriu de încheiere** — după repornire se încarcă exclusiv valorile salvate. Nicio apăsare lungă sau combinație nu declanșează și o comandă scurtă.

## Etapa 4 — Rețea, configurare inițială și oră reală

**Cerințe** — REQ-04, REQ-05, REQ-06, REQ-07, REQ-28, REQ-32, REQ-33.

- [ ] Înaintea salvării de credențiale reale, documentează în SECURITY.md criptarea NVS, protecția cheilor, accesul la punctul temporar și durata lui. Nu include secrete în proiect sau jurnale.
- [ ] Implementează pagina minimă de configurare la `192.168.4.1`, testarea conexiunii înainte de salvare și reconfigurarea prin SW2 apăsat 5 s. Testează o parolă greșită și păstrarea rețelei precedente.
- [ ] Verifică DHCP, IP static, DNS și `ceas.local`, inclusiv redenumirea și repornirea. Reia proba de revenire la DHCP prin P11 la etapa 6.
- [ ] Verifică separat absența Wi-Fi la pornire, Wi-Fi fără NTP și pierderea rețelei după sincronizare. În ultimul caz, ora avansează, D1/D2 se sting și U2 clipește la 1 Hz.
- [ ] Simulează ambele schimbări sezoniere pentru România. Înregistrează prima sincronizare și încă două la intervalul implicit de 30 min.

**Criteriu de încheiere** — ceasul funcționează cu ora reală fără injecția datelor de test. Animația se oprește numai după prima sincronizare validă.

## Etapa 5 — Alarmă

**Cerințe** — REQ-16, REQ-26, REQ-27.

- [ ] Verifică toate cele șase moduri ale alarmei unice folosind un calendar simulat. Documentează decizia privind ora repetată sau omisă la schimbarea sezonieră.
- [ ] Pe placă, verifică alarma cu P10 dezactivat, semnalul de 500/500 ms, clipirea orei la 2 Hz și oprirea automată după 60 s.
- [ ] Verifică SW1 pentru amânare 5 min peste miezul nopții, SW2 pentru oprire și lipsa unei noi declanșări în același minut. Testează U2 la 1 Hz și U4 la 2 Hz simultan.

**Criteriu de încheiere** — alarma funcționează cu ora validă inclusiv fără rețea, iar comenzile ei au prioritate față de meniul și afișarea obișnuită.

## Etapa 6 — Interfața web completă

**Cerințe** — REQ-21, REQ-22, REQ-23, REQ-29, REQ-31, REQ-34, REQ-35.

- [ ] Extinde pagina de la etapa 4. Verifică 16 opțiuni web și 12 locale, sincronizarea în ambele sensuri și conflictul între editările simultane.
- [ ] Verifică accesul local fără cont și absența parolei din răspunsurile browserului. Stabilește confirmarea P11. Testează resetarea parțială din ambele interfețe.
- [ ] Verifică separat cele 16 câmpuri System Status și cele 11 probe Hardware Test. Întrerupe o probă și închide browserul. Verifică oprirea comenzilor temporare și păstrarea setărilor.

**Criteriu de încheiere** — testele nu lasă buzzerul sau afișajul blocate. P11 păstrează firmware-ul și credențialele, restabilește DHCP, numele implicit și parametrii aprobați.

## Etapa 7 — Actualizare OTA și recuperare

**Cerințe** — REQ-30.

- [ ] Definitivează gestionarea cheilor și verificarea semnăturii. Măsoară imaginea completă semnată, inclusiv paginile web, și confirmă că încape în fiecare slot. Pregătește o versiune anterioară validă pentru proba de revenire.
- [ ] Verifică `UPd`, SW1 timp de 3 s, anularea prin SW2 și expirarea la 30 s. Verifică lipsa scrierilor înainte de confirmare.
- [ ] Testează o imagine validă, una incompatibilă, o semnătură invalidă și un transfer întrerupt. Verifică progresul, mesajele `donE` și `Err`, versiunea pornită și datele NVS.
- [ ] Pe o placă de test, verifică revenirea după eșecul autotestului și după repornirea înaintea validării. Verifică separat situația unei alarme în timpul actualizării.

**Criteriu de încheiere** — aplicația validă poate fi recuperată și citește setările existente. Lipsa internetului la prima pornire nu provoacă singură revenirea.

## Validarea versiunii 1.0

- [ ] Rulează din nou probele celor 35 de cerințe pe versiunea candidată. Evidențiază distinct situațiile simulate și rezultatele pe montaj.
- [ ] Măsoară memoria liberă, rezerva stivelor și dimensiunea imaginii în condiții de trafic web și OTA. Ajustează valorile provizorii din arhitectură folosind măsurătorile.
- [ ] Probă de stabilitate propusă de 24 h cu sincronizări, o alarmă, pierderea și revenirea rețelei, senzor deconectat și acces web. Notează orice repornire neașteptată, blocaj sau degradare a memoriei.
- [ ] Arhivează versiunea sursă, configurația fără secrete, tabela de partiții, imaginea de aplicație, suma de control și raportul de testare. Documentează problemele rămase înainte de clasificarea versiunii ca stabilă.

**Model de înregistrare** pentru viitorul TESTS.md

| Versiune | Cerință | Tip probă | Rezultat așteptat | Rezultat observat | Verdict |
| --- | --- | --- | --- | --- | --- |
| v0.1.0 | Animație de pornire | Placă | Două cicluri în 2 s | De măsurat | Neexecutat |
