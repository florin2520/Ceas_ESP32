# Istoricul proiectului Ceas_ESP32

## Firmware v1.1.0-dev.3

v1.1.0-dev.3: P22=1 și testul 13 se numesc acum Trei bipuri. Ritmul rămâne cel din dev.2.

## Firmware v1.1.0-dev.2

v1.1.0-dev.2. Clopoței: două grupuri de câte trei bipuri, apoi un bip scurt și unul lung, ciclu de 4 s. Hardware Test (/tests) include patru butoane pentru redarea unui ciclu din fiecare ritm, fără modificarea P22 sau a programării.

## Firmware v1.1.0-dev.1

v1.1.0-dev.1: P22 selectează ritmul alarmei doar din /clock. BZ1 activ, frecvență fixă. Clasic (0, implicit), Clopoței (1), Răsărit (2), Marș (3).

27.12.2026. OTA rc.6 → v1.0.0. Utilizatorul a confirmat mesajul din browser: „Imagine verificată. Ceasul va reporni automat. Verifică versiunea în System Status după reconectare.” HTTP la 13 s după reset software: v1.0.0, NTP 14:07:30. P01–P21 identice, revizii ceas 79 și rețea 8. Utilizatorul a confirmat ora corectă pe afișaj.

27.12.2026. v1.0.0 pregătită pentru validare pe placă. ESP32-C3, ESP-IDF v6.0.3-dirty, MCP 67,7 s, jurnal 25652, zero erori și avertismente. QEMU simulate_frames.py trecut. Imagine semnată verificată Ceas_ESP32-v1.0.0-ota.bin, 1 118 208 octeți, SHA256 2c6fb92cdbc76540cd2ed62405a8421fd95babfb8c1a7c8c84f9fc714ddc904c. Placa rulează v1.0.0. T8.04 finalizată.

## Firmware v1.0.0-rc.6 (26.12.2026)

P11 oferă resetarea parțială prin meniu și browser, cu confirmare separată. După repornire se restabilesc setările ceasului și ale rețelei, cu păstrarea credențialelor Wi-Fi.

## Firmware v1.0.0-rc.5 (26.12.2026)

Mesajul OTA de succes indică repornirea automată și verificarea versiunii după reconectare.

## Firmware v1.0.0-rc.4 (26.12.2026)

Hardware Test afișează butonul Oprește testul numai la o probă activă sau în așteptare.

## Firmware v1.0.0-rc.3 (25.12.2026)

Formularul web indică separat limitele inversate pentru cifre (P05/P06), separator (P07/P08) și lipsa zilelor alarmei.

## Firmware v1.0.0-rc.2 (25.12.2026)

DS18B20 furnizează o probă validă la aproximativ 2 s, inclusiv cele 750 ms pentru conversie. După o eroare, următoarea încercare începe după 10 s.

## Firmware v1.0.0-rc.1 (25.12.2026)

Identificator distinct pentru validarea codului de la f6229c6. [Raport de validare](VALIDATION.md).

## Firmware v0.7.0-dev.6 (25.12.2026)

Verificare OTA prin esp_image_verify cu lungimea semnata integrala si diagnostic serial pentru verificare si selectarea slotului.

## Firmware v0.7.0-dev.5 (25.12.2026)

Versiune distincta pentru verificarea instalarii OTA T7.06. Singura schimbare fata de dev.4 este identificatorul versiunii.

## Firmware v0.7.0-dev.4 — 21 decembrie 2026

La prima pornire OTA verifică timpii locali de pornire, încărcarea NVS, sarcinile și comunicația între ele, precum și configurarea locală Wi-Fi. Confirmă aplicația după succes sau pornește rollback la eșec. NTP și conexiunea externă nu sunt criterii de succes. Transferul OTA cere o aplicație de bază confirmată în otadata.

## Firmware v0.7.0-dev.3 — 21 decembrie 2026

Transferul OTA scrie blocuri de 1 KiB exclusiv în slotul inactiv prin storage_task. Verifică antetul, SHA-256, semnătura RSA prin mecanismul ESP-IDF și dimensiunea imaginii înainte de selectarea slotului. Afișează progresul, `Err` sau `donE`, iar repornirea așteaptă terminarea alarmei.

## Firmware v0.7.0-dev.2 — 21 decembrie 2026

Pagina OTA selectează imaginea și trimite dimensiunea și digestul SHA-256. Ceasul afișează UPd intermitent, așteaptă eliberarea butoanelor și confirmarea SW1 de 3 s. SW2, expirarea, alarma sau pierderea condițiilor de funcționare anulează cererea. Autorizarea este asociată unei singure imagini și se consumă o singură dată. Transferul urmează în T7.03.

## Firmware v0.7.0-dev.1 — 21 decembrie 2026

Activează verificarea software a semnăturilor RSA-3072 la actualizare și revenirea la aplicația anterioară prin bootloader. Semnarea este separată de compilare. Selectorul de flash existent refuză programarea până la pregătirea instalării OTA semnate.

## Firmware v0.6.0-dev.4 — 20 decembrie 2026

Pagina Hardware Test oferă 11 probe individuale. Controlul local limitează durata, oprește testul la pierderea comunicației sau la alarmă și reia afișarea obișnuită. Scanarea I²C parcurge adresele utile de 7 biți. Testul butoanelor reține tranzițiile între actualizările browserului.

## Firmware v0.6.0-dev.3 — 20 decembrie 2026

Pentru problema intermitentă ceas.local, dezactivează economisirea modemului Wi-Fi și reîncearcă inițializarea mDNS la 10 s în caz de eșec. Verificarea pe placă urmează după programare.

## Firmware v0.6.0-dev.2 — 20 decembrie 2026

Pagina System Status afișează automat datele de sistem, rețea, NTP, senzori, luminozitate, starea comunicației I²C și alarma. Valorile necunoscute, erorile perifericelor și datele expirate sunt semnalizate separat.

## Firmware v0.6.0-dev.1 — 20 decembrie 2026

Pagina LAN include configurarea ceasului și a alarmei. Browserul poate citi și salva parametrii P01–P10 și P12–P21 cu aceeași validare, revizie și stocare NVS ca meniul local. Cererile de salvare sunt procesate de storage_task, iar conflictele de revizie solicită recitirea valorilor.

## Firmware v0.5.0-dev.1 — 20 decembrie 2026

Alarmă locală cu modurile P14 0–5, zile selectabile, semnalizare la 2 Hz, amânare SW1 de 300 s și oprire SW2 sau după 60 s. P10 controlează confirmările sonore. Meniul este suspendat în timpul soneriei. Schema NVS 2 păstrează setările anterioare și ultima apariție a alarmei pentru evitarea declanșării duble. Buzzerul are un temporizator local de oprire.

## Firmware v0.4.0-dev.4 — 19 decembrie 2026

SNTP furnizează ora reală a României după prima sincronizare validă. Ciclul automat folosește timpul monoton și continuă după întreruperea Wi-Fi. Serverul NTP implicit este ro.pool.ntp.org, configurabil din pagina LAN, iar intervalul este preluat din P09. Formatul public v1 al configurației IPv4 se încarcă fără pierderea setărilor, cu valoarea NTP implicită.

## Firmware v0.4.0-dev.3 — 19 decembrie 2026

Pagina LAN respinge local valori IPv4 cu octeți invalizi și prezintă un mesaj clar de păstrare a configurației. Răspunsul serverului la date invalide este HTTP 400 text, iar mesajul la întreruperea cererii recomandă verificarea configurației după reîncărcare.

## Firmware v0.4.0-dev.2 — 19 decembrie 2026

Adaugă pagina LAN pentru DHCP, IPv4 static, gateway, DNS și nume mDNS implicit ceas.local. Configurația publică este validată și memorată după reconectarea reușită. Portalul AP oferă revenire la DHCP pentru recuperarea accesului.

## Firmware v0.4.0-dev.1 — 19 decembrie 2026

Componenta connectivity implementează cererea SW2, portal WPA2 la 192.168.4.1, scanarea rețelelor, verificarea asocierii și IP înainte de commit și stocarea în partiția wifi_nvs. Configurarea este disponibilă după inițializarea cheii HMAC și a parolei AP. Actualizarea tabelei pe placă și probele radio urmează în T4.03.

## Firmware v0.3.0-dev.4 — 18 decembrie 2026

Componenta settings centralizează validarea și valorile implicite. Sarcina storage_task salvează în NVS configurația publică versionată, verifică revizia și confirmă înainte de aplicare. La pornire încarcă ultima configurație validă.

## Firmware v0.3.0-dev.3 — 18 decembrie 2026

Meniul cu SW1 și SW2 editează o copie a parametrilor după prima sincronizare. SW1 ținut 3 s aplică valorile valide în RAM. Inactivitatea de 30 s anulează editarea. P11 rămâne rezervat.

## Firmware v0.3.0-dev.2 — 18 decembrie 2026

- Filtrare pe GPIO1 și GPIO4, selectarea paginilor, combinația de 3 s și gesturi lungi fără comenzi suplimentare la eliberare.

## Firmware v0.3.0-dev.1 — 18 decembrie 2026

- Ciclul automat pornește la prima oră validă. Paginile manuale rămân active cu date actualizate. Duratele se validează înainte de aplicare.

## Firmware v0.2.0-dev.7 — 18 decembrie 2026

- La ADC 363–364, cifrele trec de la nivelul 12 la 14. Curba separatorului rămâne identică.

## Firmware v0.2.0-dev.6 — 18 decembrie 2026

- La ADC 363–364 cifrele trec de la nivelul 9 la 12. Curba D1/D2 rămâne identică.

## Firmware v0.2.0-dev.5 — 18 decembrie 2026

- D1/D2 folosesc implicit 2–50% în faza aprinsă. Cifrele ating nivelul maxim mai devreme, cu același nivel la iluminatul măsurat în cameră.

## Firmware v0.2.0-dev.4 — 18 decembrie 2026

- Calibrare pentru iluminarea din cameră și corecția comenzii LEDC fără serviciul fade.

## Firmware v0.2.0-dev.3 — 18 decembrie 2026

- [Imagine T2.06](TESTS.md#proba-t206) în meniul VS Code pentru verificarea calibrării separatorului și a fotorezistorului.

- Reglaj automat prin R22, medie mobilă și histerezis. Curbe independente pentru cifre și separator. PWM este acum în `clock_io`.

## Firmware v0.2.0-dev.2 — 18 decembrie 2026

- Varianta de test `--fault` simulează patru erori 1-Wire la pornire și reia citirea senzorului lipit pe placă.

- Sarcină VS Code pentru selectarea aplicației normale sau a unei imagini de test înainte de programare.

- Imagine separată [T2.04](TESTS.md#proba-t204) pentru temperatură reală cu oră și dată simulate.

- Corecție înainte de rotunjire și formatare pe patru poziții, inclusiv `−10C`, `100°` și `Err`.

## Firmware v0.2.0-dev.1 — 18 decembrie 2026

- Citire DS18B20 în două etape, verificare CRC și reîncercare la 10 s după eroare.

## Firmware v0.1.0-dev.4 — 17 decembrie 2026

- [Proba separată T1.09](TESTS.md#separator-t109) include ora simulată și PWM la 2 kHz pe GPIO5.

- Animație de așteptare, transfer HT16K33 cu recuperare și formatarea orei și datei cu timp injectat.

## Firmware v0.1.0-dev.3 — 17 decembrie 2026

- 17 decembrie · Am pregătit separat [proba T1.06](TESTS.md#atelier-t106) pentru verificarea celor 32 de segmente și a literelor M, Y, J.

- T1.04–T1.05 · Conversia U1–U4 în imaginea RAM HT16K33 a trecut [testele simulate](TESTS.md#codificarea-segmentelor). Pornirea normală nu aprinde segmente.

## Firmware v0.1.0-dev.2 — 17 decembrie 2026

- T1.02 · `io_task` activează OE înainte de I²C, verifică adresele `0x70`–`0x77` și diferențiază lipsa răspunsurilor de o eroare a magistralei. La eroare reîncearcă fără să oprească `control_task`.
- Raportarea în consolă urmărește schimbările și repetă rezultatul la prima verificare după 5 s pentru reconectarea USB. [Simularea](TESTS.md#magistrala-de-afișaj) acoperă inclusiv o resetare I²C eșuată și revenirea comunicației. Adresa pe placă rămâne de verificat la T1.03.

## Firmware v0.1.0-dev.1 — 16 decembrie 2026

- T1.01 · `clock_core` și `clock_io` schimbă cadre complete printr-o coadă FreeRTOS de o poziție. Cele două task-uri pornesc după `board_init()`. GPIO5 este rezervat pentru D1/D2. Ieșirile noi rămân logice.
- Am adăugat [simularea în QEMU](TESTS.md#coada-de-cadre) pentru suprascriere, limitele de intensitate și termenul buzzerului. Versiunea de pe placa fizică rămâne v0.0.1.

## Monitor v1.2 — 16 decembrie 2026

- Monitorul recunoaște liniile de progres Ninja pentru obiecte C, C++ și ASM. Compilarea fișierului `error.c.obj` din mbedTLS apare ca `[BUILD]`. Un avertisment din `error.c` se numără corect.
- La generarea locală a imaginilor, versiunea `esptool` păstrează eticheta `[BUILD]`. Am verificat separat comenzile simulate de programare și [ambele compilări](TESTS.md#monitorul-v12).
- Demonstrația include cazul raportat în terminal. Am adăugat [teste automate](../tests/test_monitor_idf.py) și am [verificat jurnalele primei compilări](TESTS.md#monitorul-v12).

## Firmware v0.0.1 — 16 decembrie 2026

- T0.01–T0.03 · Prima compilare prin MCP în Ceas_ESP32 a reușit cu ESP-IDF v6.0.3 pentru `esp32c3`, Flash de 4 MiB și UART0 la 115200 baud. [Raportul compilării](TESTS.md#prima-compilare-v001) include verificarea imaginii.
- T0.03 · La începutul aplicației, `board_init()` preîncarcă GPIO2 la LOW și activează ieșirea pentru BZ1. Aplicația raportează versiunea din imagine sau eroarea de inițializare.
- T0.04 · Am calculat bugetul pentru două sloturi OTA pornind de la prima compilare cu tabela standard.
- T0.05–T0.06 · Am selectat [tabela de 4 MiB](../partitions.csv) în configurația implicită și în cea locală. [Recompilarea](TESTS.md#compilare-cu-două-sloturi-ota) a confirmat adresa `0x20000` pentru prima aplicație. Firmware-ul rezervă spațiu pentru OTA și NVS, fără să activeze transferul OTA sau criptarea.
- T0.07 · [Prima programare pe COM9](TESTS.md#prima-instalare-pe-com9) a trecut toate cele patru verificări de integritate. Două resetări au confirmat v0.0.1 din `ota_0`, fără reporniri repetate. Utilizatorul a semnalat un bip scurt, apoi liniște.
- T0.07 · Aplicația transmite o singură dată [diagnosticul de la 5 s](TESTS.md#diagnostic-la-5-secunde), pe lângă mesajul imediat. După actualizare, proba la rece a confirmat versiunea v0.0.1 și partiția `ota_0` la `0x20000` după reconectarea USB. Etapa 0 este încheiată.

## Pregătirea mediului — 16 decembrie 2026

- T0.01 · Am documentat selectarea explicită a proiectului cu ESP-IDF v6.0.3 și testul local al căii în [TESTS.md](TESTS.md#verificarea-mediului-din-etapa-0).
- T0.02 · Am identificat adaptorul USB–serial pe COM9 și am verificat valorile implicite pentru consolă și Flash.

## Pachet 0.4 — 16 decembrie 2026

- Am inițializat depozitul Git local pe ramura `main`. [Regulile Git](../.gitignore) păstrează sarcinile comune VS Code și exclud fișierele generate, configurările locale și fișierele uzuale de credențiale și chei private.
- Monitorul v1.1 pornește la deschiderea folderului în VS Code după autorizarea sarcinilor automate. Demonstrația rămâne manuală.
- Am consemnat capacitatea fizică de 4 MiB, ultimul port COM9 și comportamentul buzzerului cu test2. Probele firmware-ului Ceas_ESP32 rămân deschise.

## Documentație 0.3 — 16 decembrie 2026

- Am stabilit ESP-IDF v6.0.3 și verificarea destinației MCP înainte de compilarea și programarea proiectului Ceas_ESP32.
- Codex compilează automat modificările de cod și raportează rezultatele. Utilizatorul controlează programarea și monitorizarea serială.
- Am precizat aprobările pentru configurație, partiții, curățarea completă și ștergerea Flash. Starea firmware-ului și schema validată rămân neschimbate.

## Documentație 0.2 — 14 decembrie 2026

Am inclus în `docs/schematics/` schema PDF, sursa KiCad și lista conexiunilor, în forma originală. README și AGENTS indică valorile actualizate din HARDWARE.

## Documentație 0.1 — 14 decembrie 2026

Prima distribuție a celor 16 documente Markdown. Versiunea descrie pachetul de documentație. Nu s-a publicat firmware.

### Adăugat

- Ghid de deschidere în VS Code și reguli Codex pentru ESP-IDF și MCP.
- Documentația schemei validate, corecțiile montajului și maparea GPIO.
- REQUIREMENTS v0.29 cu 35 de cerințe, ARCHITECTURE v0.1, ROADMAP și 63 de sarcini de implementare.
- Inventarul modulelor, parametrii de configurare, planul de securitate, probele de acceptare și registrul deciziilor.

### Clarificări integrate

- Punctele zecimale avansează la 250 ms. Ciclul automat implicit este de 30 s.
- GPIO5 comandă separatorul. GPIO10 activează calea de afișare și convertorul I²C.
- P11 păstrează credențialele Wi-Fi. Alarma rămâne independentă de confirmările sonore P10.

## Actualizarea istoricului

Înregistrează numai modificări efectuate, cu ID-ul sarcinii, versiunea ESP-IDF, efectul asupra utilizatorului, probele și eventualele schimbări ale formatului NVS. Pentru o versiune OTA adaugă rezultatul revenirii la versiunea precedentă.
