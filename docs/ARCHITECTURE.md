# Ceas_ESP32 — arhitectura firmware-ului

**Revizia 0.2 · 16 decembrie 2026 · Implementare în C cu ESP-IDF pe ESP32-C3 Mini**

Baza de proiectare este [REQUIREMENTS.md v0.29](REQUIREMENTS.md). [HARDWARE.md](HARDWARE.md) descrie montajul, iar [PINOUT.md](PINOUT.md) stabilește conexiunile. Pentru lucrul în Codex se aplică [AGENTS.md](../AGENTS.md). Cerințele aprobate au prioritate față de parametrii de implementare propuși aici. Tabela de partiții este aprobată. [STATUS.md](STATUS.md) indică funcțiile implementate și probele rămase.

## 1. Principiul de funcționare

Un singur task, `control_task`, decide ce apare pe ceas și interpretează butoanele. El primește evenimente de la senzori, rețea și browser. Task-ul `io_task`, aplică pe placă ultima comandă completă pentru cifre, separator și buzzer. Astfel, dacă alarma pornește în timp ce browserul cere un test de afișaj, există o singură decizie despre ce vede și aude utilizatorul.

```mermaid
flowchart TD
    B["SW1 și SW2"] --> C["Control și stări"]
    S["Temperatură și lumină"] --> C
    N["Wi-Fi și NTP"] --> C
    W["Server web"] -->|Comenzi| C
    C -->|Stare publică| W
    C -->|Cadru complet| I["Ieșiri și magistrală I²C"]
    I --> D["HT16K33, separator și buzzer"]
    C -->|Cereri validate| F["Scrieri NVS sau OTA"]
    F -->|Rezultat| C
```

**Exemplu de execuție.** Ceasul afișează ora, alarma este amânată și conexiunea Wi-Fi se pierde. Controlul păstrează ora validă, stinge D1/D2, comandă punctul U2 la 1 Hz și punctul U4 la 2 Hz. La reconectare, se schimbă doar semnalizarea rețelei. Termenul amânării rămâne același.

## 2. Organizarea proiectului

În rădăcină se află `CMakeLists.txt`, `sdkconfig.defaults`, `partitions.csv`, `AGENTS.md` și directorul `docs/`. În `main/`, fișierul `app_main.c` inițializează placa. [clock_tasks.c](../main/clock_tasks.c) pornește `io_task` și `control_task` cu o coadă de un cadru. Înregistrarea evenimentelor urmează la integrarea surselor de date. Fiecare componentă din `components/` are propriul `CMakeLists.txt`, interfața publică în `include/` și sursele private în directorul componentei.

| Componentă | Fișiere principale propuse | Responsabilitate |
| --- | --- | --- |
| `clock_types` | `clock_types.h`, `clock_events.h` | Tipuri comune fără dependențe de drivere |
| `board` | `board.h`, `board.c`, `board_pins.h` | Unica definiție numerică a GPIO în cod, inițializare și resurse comune |
| `clock_core` | `clock_core.h`, `controller.c`, `alarm.c`, `menu.c`, `format.c` | Tranziții, priorități, calendar, alarmă, formatarea cifrelor |
| `clock_io` | `clock_io.h`, `ht16k33.c`, `outputs.c`, `buttons.c` | Conversia cadrelor în comenzi fizice, citirea contactelor și I²C |
| `sensors` | `sensors.h`, `temperature.c`, `light.c` | DS18B20 și ADC, filtrare, validitatea probelor |
| `connectivity` | `connectivity.h`, `wifi.c`, `time_sync.c`, `local_name.c` | STA, punct de acces, IPv4, SNTP, mDNS |
| `settings` | `settings.h`, `validate.c`, `store.c` | Valori implicite, validare, versiunea structurii, NVS |
| `web_ui` | `web_ui.h`, `routes.c`, `status.c`, `assets/` | Pagini locale și interfață HTTP pentru comenzi și rezultate |
| `maintenance` | `maintenance.h`, `hw_test.c`, `ota.c`, `self_test.c` | Secvențe de test, instalare și validare la prima pornire |

Regulile din `clock_core` primesc timpul și intrările ca argumente. Ele se pot testa pe PC cu date simulate. `main` conectează implementările prin cozi și funcții de interfață. Serverul web nu include drivere GPIO și nu modifică direct NVS. Declară dependențele publice și private în `idf_component_register`. Verifică versiunea ESP-IDF instalată înainte de alegerea dependențelor pentru 1-Wire și mDNS.

## 3. FreeRTOS și schimbul de date

Propunerea pornește de la patru task-uri ale aplicației pe un singur nucleu. Wi-Fi, bucla de evenimente și serverul HTTP au și resurse proprii. Valorile de mai jos sunt puncte de pornire pentru măsurători, nu rezultate de test.

La T1.01 rulează primele două task-uri. `control_task` verifică la fiecare 10 ms dacă există un cadru nou. `io_task` actualizează starea logică la recepție. În repaus așteaptă cel mult 1 s. Cu buzzerul activ în model verifică termenul monoton cel târziu la următoarea trezire, după un tick. [Proba QEMU](TESTS.md#coada-de-cadre) acoperă suprascrierea și validarea cadrului.

La T1.02, după primirea primului cadru valid, `io_task` deschide magistrala o singură dată la prima inițializare reușită. Verifică periodic adresele posibile ale U7 chiar dacă nu sosesc alte cadre. Fiecare sondare are un termen de 40 ms. La o eroare a magistralei abandonează scanarea și încearcă resetarea I²C la verificarea următoare. Intervalul minim între verificări crește de la 1 s la 5 s după trei erori consecutive. O scanare completă îl readuce la 1 s, inclusiv atunci când toate adresele răspund cu NACK. `control_task` nu așteaptă un răspuns de la U7. Comenzile de afișare urmează după identificarea adresei și a traseelor.

| Task | Prioritate propusă | Stivă inițială | Activitate |
| --- | ---: | ---: | --- |
| `control_task` | 8 | 4 KiB | Citește contactele la 10 ms, procesează evenimente și termene. Publică numai stări modificate. |
| `io_task` | 7 | 4 KiB | Așteaptă cadrul următor sau termenul local de oprire a buzzerului. Execută tranzacții I²C cu timp limitat. |
| `sensor_task` | 5 | 4 KiB | Citește lumina și avansează conversia DS18B20 în etape fără a bloca ADC. |
| `storage_task` | 4 | 6 KiB | Serializează operațiile NVS și OTA. Preia transferul autorizat în blocuri limitate. |

Stivele propuse însumează 18 KiB. La testare măsoară separat rezerva fiecărei stive, minimul de heap liber și cel mai mare bloc alocabil în timpul conexiunii Wi-Fi, accesului web și actualizării. Verifică latența butoanelor și stabilitatea clipirii în timpul scrierilor flash. Ajustează prioritățile după măsurători.

### Contractele dintre module

| Canal | Conținut | Regula de livrare |
| --- | --- | --- |
| `event_q` | `clock_event_t` cu tip, moment monoton, identificator și date copiate | FIFO, inițial 16 poziții. La saturare, respinge comenzile web noi cu 503. Reține starea finală a rețelei separat pentru reconciliere. |
| `sample_q` | `sensor_sample_t` cu temperatură brută, validitate, ADC și momentul ultimei probe | O poziție suprascrisă cu cea mai recentă probă completă |
| `frame_q` | `output_frame_t` cu patru modele de segmente, nivel HT16K33, PWM separator, buzzer și termen de oprire | O poziție. Se păstrează doar cadrul cel mai recent. |
| `job_q` | Cereri de salvare, resetare sau OTA cu identificator și revizie | Un singur scriitor. Confirmarea este trimisă pe un canal rezervat rezultatului operației. |
| `public_status_t` | Copie a stării afișabile, fără parole sau chei | Copiere scurtă sub mutex. Serializarea JSON și răspunsul HTTP se fac după eliberarea mutexului. |

Butoanele sunt citite local de control, astfel încât oprirea alarmei nu depinde de traficul web. Limitează numărul de evenimente externe tratate la fiecare iterație. Callback-urile de rețea semnalează schimbări și revin imediat. Datele unei cereri HTTP nu rămân referite după expirarea duratei lor de viață.

## 4. Pornire, timp și stări

1. După resetare, pune buzzerul în repaus și stinge separatorul. Verifică separat impulsul posibil pe GPIO2 în timpul resetării. Inițializează butoanele și resursele de comunicație.
2. Activează GPIO10 înainte de accesul la U7. Inițializează HT16K33, golește memoria afișajului și pornește animația U1 → U2 → U3 → U4, la **250 ms pe poziție**. Păstrează un singur punct aprins.
3. Citește configurația și starea OTA. La prima pornire a unei imagini noi, execută autotestul local înainte de a depinde de rețea. Pornește senzorii și serviciile web.
4. Dacă lipsesc credențialele, pornește configurarea prin punctul de acces. Altfel, conectează stația. La obținerea adresei IP pornește serviciile de rețea și solicită ora. Până la prima sincronizare validă păstrează exclusiv animația pe cifre.
5. După sincronizare pornește ciclul automat de la oră. Sincronizează din nou la intervalul configurat, implicit 30 min. Păstrează ultima sincronizare reușită separat de ultima încercare.

Folosește UTC pentru timpul de sistem și `localtime_r` cu regulile de fus orar pentru România configurate prin `TZ` și `tzset`. Callback-ul SNTP publică o ancoră UTC și momentul monoton al ultimei sincronizări acceptate. Controlul citește o copie protejată și avansează ora folosind `esp_timer_get_time()`; astfel păstrează ora și după pierderea Wi-Fi. Starea online provine din evenimentele STA/GOT_IP și este independentă de validitatea orei. Pentru durate și faze folosește contorul monoton, astfel o corecție NTP nu scurtează amânarea sau prelungește un test.

### Stări independente

| Domeniu | Stări și tranziții |
| --- | --- |
| Timp | `INVALID` → `VALID` la prima sincronizare. Pierderea Wi-Fi păstrează `VALID` cât timp ceasul funcționează. |
| Rețea | `CONFIG_AP`, `CONNECTING`, `ONLINE`, `RETRY`. Punctul de acces temporar poate coexista cu încercarea unei configurații noi. |
| Afișare | `AUTO` avansează oră 20 s → dată 5 s → temperatură 5 s. `MANUAL` menține pagina aleasă, cu valori actualizate. SW2 scurt revine la `AUTO`. |
| Alarmă | `OFF` sau `ARMED` → `RINGING` la ora eligibilă. SW1 → `SNOOZED` pentru 300 s → `RINGING`. SW2 sau expirarea celor 60 s → `OFF` pentru alarma unică, altfel `ARMED`. |
| Interacțiune | `NORMAL`, `MENU`, `TEST`, `OTA_CONFIRM`, `OTA_WRITE`. Păstrează separat pagina la care se revine. |

**Arbitraj propus pentru situații simultane.** Înainte de sincronizare permite configurarea rețelei, dar amână testele vizuale și confirmarea OTA. După sincronizare, alarma are prioritate asupra meniului, testelor și confirmării OTA. Oprește testul sau anulează confirmarea în așteptare. Păstrează o scriere OTA deja începută, cu progres vizibil în browser, și amână repornirea cât timp alarma sună. Nu permite două operații de întreținere simultane. Acest arbitraj trebuie verificat în scenarii combinate înainte de implementarea finală.

Pentru a evita declanșările duble, înregistrează ultima apariție a alarmei prin data locală, ora, minutul și revizia programării. D38 aprobă o singură declanșare în ora repetată și omiterea minutelor inexistente primăvara. Amânarea folosește termenul monoton și trece peste miezul nopții. Pentru modul unic, dezactivează și salvează alarma la oprirea definitivă, inclusiv după amânare.

### Implementarea alarmei T5.02–T5.03

Controlul verifică ora locală actuală și ziua săptămânii din copia timpului validat. Pentru fiecare apariție eligibilă, păstrează o cheie formată din data și minutul local, asociată configurației alarmei. O modificare fără legătură cu P12–P21 nu permite redeclanșarea. La corecții NTP nu se scanează minutele trecute. Persistarea ultimei apariții și dezactivarea modului unic se serializează prin storage_task. Erorile NVS sunt semnalate, iar controlul orei și al buzzerului continuă în limitele temporizării locale.

Faza sonoră se calculează în intervale de 500 ms, faza clipirii cifrelor în intervale de 250 ms, iar amânarea are termen monoton de 300 s. Cadrul transmis către io_task include termenul de oprire al fazei sonore, astfel încât ieșirea să se stingă chiar dacă producătorul nu trimite un cadru nou. La inițializare GPIO2 rămâne LOW. BZ1 activ se comandă prin HIGH/LOW conform D40.

D38–D41 sunt aprobate. În timpul soneriei, controlul suspendă meniul, păstrează copia temporară și termenul de inactivitate, iar la revenire permite continuarea editării. Gesturile deja începute sunt consumate înaintea schimbării modului. Confirmările P10 au prioritate inferioară alarmei. Baza de lucru pentru confirmări este de 50 ms / 100 ms, cu repetarea numerică silențioasă. Schema marchează BZ1 generic drept buzzer polarizat, iar tipul activ a fost confirmat de utilizator.

În schema NVS 2, marcajul ultimei declanșări este stocat împreună cu programarea. Schimbarea P12–P21 îl resetează. După o repornire, o alarmă unică deja semnalată este dezactivată, iar termenul amânării este volatil. Dacă scrierea marcajului eșuează, alarma funcționează în RAM și jurnalul indică eroarea. `io_task` comandă GPIO2 pe baza termenului absolut, iar `esp_timer` asigură oprirea inclusiv în timpul tranzacțiilor I²C.

## 5. Periferice și codificarea afișajului

| Resursă | Control | Comportament la eroare |
| --- | --- | --- |
| GPIO1 și GPIO4, SW1/SW2 | `control_task` prin `buttons.c`. Intrări active la 0, pull-up și filtrare de 30 ms. | Un contact menținut nu generează apăsări scurte repetate. |
| GPIO6 SDA, GPIO7 SCL, GPIO10 OE | `io_task` deține magistrala și scanarea. Pentru stingere păstrează OE activ și comandă U7. | Limitează așteptarea pe I²C. Marchează eroarea și reîncearcă inițializarea fără a opri ora. |
| GPIO5, D1 și D2 | `io_task` comandă PWM prin LEDC, propus 2 kHz. Aplică 2–50% implicit în faza aprinsă și 0% în faza stinsă. | GPIO5 este și LCD_RST la J3. Configurația ceasului rezervă linia separatorului. Nu inițializa un LCD pe această linie. |
| GPIO2, BZ1 | `io_task` comandă Q2 prin HIGH/LOW (D40). Alarma alternează 500 ms pornit / 500 ms oprit. P10 controlează doar confirmările. | Folosește un termen local de oprire inclusiv pentru testul de 500 ms. |
| GPIO3, DS18B20 | `sensor_task` pornește conversia și citește ulterior rezultatul verificat prin CRC. | La eroare marchează proba invalidă. Afișează `Err` în pagina temperaturii și reîncearcă la 10 s. |
| GPIO0, R22 | `sensor_task` publică valoarea brută și cea filtrată. Propunere inițială de 100 ms pe probă, medie pe 10 probe și histerezis. | La eroare păstrează ultimul nivel valid. Marchează proba indisponibilă în diagnostic. |

**Cadru logic.** Formatatorul produce patru octeți în ordinea U1–U4. Biții 0–7 reprezintă a, b, c, d, e, f, g, dp. Driverul deplasează fiecare model cu trei biți într-un cuvânt de 16 biți și îl depune în ordinea octet inferior, octet superior.

| Poziție | COM | RAM HT16K33 | Rolul punctului pe pagina orei |
| --- | --- | --- | --- |
| U1 | 3 | 0x06 / 0x07 | Stins |
| U2 | 2 | 0x04 / 0x05 | 1 Hz la pierderea Wi-Fi |
| U3 | 1 | 0x02 / 0x03 | Stins |
| U4 | 0 | 0x00 / 0x01 | Stins, aprins pentru alarmă activă sau 2 Hz la amânare |

Pentru U1, cifra 8 fără punct produce `F8 03`, punctul singur `00 04`. Pentru semnul ° se aprind a, b, f și g. Folosește clipire software independentă pentru cifre și puncte. La 1 Hz schimbă faza la 500 ms, iar la 2 Hz la 250 ms. Când Wi-Fi lipsește, D1 și D2 rămân stinse. Folosește limitele 0–15 pentru cifre și propria curbă pentru separator. Nivelul 0 al cifrelor este minimul luminos.

**Formatare.** Ora și ziua folosesc U1 stins sub 10. Caută lunile într-un singur tabel conform REQ-17, inclusiv MA, MY, IU, JL. Pentru temperatură păstrează măsurătoarea brută, adaugă corecția în zecimi de grad și rotunjește o singură dată, cu jumătățile îndepărtate de zero. Exemplu pentru implementare cu valori întregi în unități de 1/80 °C, dacă driverul furnizează șaisprezecimi de grad.

```c
int32_t t80 = 5 * raw_sixteenths + 8 * offset_tenths;
int32_t degrees = (t80 >= 0) ? (t80 + 40) / 80 : (t80 - 40) / 80;
```

Alege formatul după rotunjire. La −9 °C apare `-9°C`, la −10 °C apare `-10C`. Păstrează fracțiile pentru diagnostic. Un rezultat întreg zero se afișează fără semn.

## 6. Butoane și configurare

Detectează apăsarea scurtă la eliberare. Reține contextul la începutul gestului. Dacă se schimbă contextul, de exemplu la deschiderea confirmării OTA, cere eliberarea ambelor contacte înainte de un gest nou.

| Context | Interpretare |
| --- | --- |
| Normal | Din automat, SW1 scurt selectează ora în manual. Apoi parcurge data, temperatura și ora. SW2 scurt revine la automat. SW2 singur 5 s deschide configurarea Wi-Fi. |
| Combinație | SW1 + SW2 timp de 3 s deschid meniul și consumă ambele apăsări până la eliberare. |
| Meniu | SW1 avansează, SW2 incrementează, menținerea SW2 repetă numai pentru numere conform D28. SW1 3 s salvează. La 30 s de inactivitate se abandonează copia de lucru. |
| Alarmă | SW1 amână, SW2 oprește. Evenimentul nu ajunge în meniul din fundal. |
| Confirmare OTA | Numai o apăsare nouă SW1 de 3 s confirmă. SW2 sau 30 s de inactivitate anulează. |
| Test contacte | Raportează stările fizice fără a executa comenzile obișnuite. |

**O singură configurație.** Meniul și browserul citesc o copie cu număr de revizie. Aceeași funcție validează limitele și perechile minim/maxim, inclusiv durata minimă de 1 s pentru dată și temperatură. La salvare compară revizia, scrie și confirmă în NVS, apoi publică noua configurație. La conflict, cere reîncărcarea valorilor. La eșec păstrează versiunea activă. Nu scrie în flash la fiecare pas al butonului. P11 restaurează selectiv setările, inclusiv DHCP și `ceas.local`, păstrând SSID-ul, parola și firmware-ul.

## 7. Rețea și server web

La T6.01, pagina `/clock` citește o copie a setărilor confirmate prin GET `/settings`. POST `/settings` transmite revizia și valorile P01–P22 (P11 zero). O cerere web este copiată sub protecția unui lock și preluată de storage_task. Aceeași funcție `settings_store_save` verifică revizia și limitele pentru meniu și browser. După commit, copia publică și control_task primesc noua configurație. Browserul urmărește rezultatul prin identificatorul cererii; o editare locală deja începută păstrează revizia veche pentru detectarea conflictului.

La T6.06, `control_task` publică la 100 ms copia senzorilor, corecția, ținta separatorului și starea alarmei. `io_task` publică rezultatul comunicației HT16K33. HTTP copiază aceste date sub protecția lock-ului și serializă ulterior rezultatul împreună cu datele sistemului și rețelei. Pagina `/status` citește GET `/api/status` la aproximativ o secundă după fiecare răspuns. Datele de control expiră după 2 s, temperatura după 15 s, ADC după 1 s și I²C după 7 s, ținând cont de intervalul de recuperare al magistralei. Browserul marchează datele ca vechi dacă nu primește răspuns în 2,5 s.

La T6.07, `/tests` folosește GET și POST `/api/tests`. Cererea unică și termenul sesiunii sunt păstrate în RAM. `control_task` generează cadre de test fără modificarea cadrului normal; la terminare republică starea curentă. Testele au durate locale fixe, expiră după 5 s fără confirmarea clientului și sunt oprite la alarmă, pierderea Wi-Fi sau menținerea ambelor butoane 3 s. În timpul lor butoanele raportează contactele, iar salvările web sunt respinse. `io_task` păstrează proprietatea magistralei și parcurge câte o adresă 0x08–0x77 la testul I²C, fără comenzi către alte dispozitive detectate. Separatorul folosește limita P08 în faza aprinsă. Testele nu scriu NVS.

La T7.02, `/ota` calculează SHA-256 local în browser, inclusiv prin HTTP. POST `/api/ota/request` creează un identificator aleatoriu de 128 biți, asociat dimensiunii și digestului. Identificatorul este cunoscut numai paginii care a inițiat cererea și se transmite în corpul POST pentru stare/anulare. `control_task` comandă UPd la 1 Hz prin cadrul normalizat de ieșire; `io_task` confirmă transmiterea cadrului cu generația cererii. Numai după această confirmare și după eliberarea ambelor contacte este acceptată o apăsare continuă nouă de 3 s a SW1. Cererea expiră după 30 s, iar autorizarea expiră după alte 30 s fără consumare. SW2, alarma, lipsa rețelei sau starea incompatibilă anulează cererea. `ota_session_claim` consumă atomic autorizarea pentru dimensiunea și digestul aprobate. În această etapă nu are acces la Flash. Testele hardware și modificările web sunt refuzate cât timp cererea este activă.

La T7.03, POST `/api/ota/upload` transmite fișierul binar cu identificatorul și digestul în antete. Browserul începe transferul automat după autorizare și prezintă progresul XHR. Sarcina de stocare primește blocuri de cel mult 1 KiB, verifică antetul ESP32-C3 și descriptorul Ceas_ESP32 înainte de `esp_ota_begin` cu ștergere secvențială, actualizează SHA-256 și scrie numai în slotul inactiv. La final compară digestul, apelează `esp_ota_end` pentru verificarea semnăturii și validarea imaginii, verifică lungimea exactă și selectează slotul cu `esp_ota_set_boot_partition`. La eroare sau expirare închide operația fără selectarea imaginii. Controlul afișează progresul scrierii, Err sau donE; alarma are prioritate asupra afișajului și a repornirii. Repornirea este declanșată după transmiterea răspunsului HTTP și intervalul mesajului donE, cu termen limitat și în cazul indisponibilității afișajului.

Păstrează paginile HTML, CSS și JavaScript în imaginea aplicației pentru a funcționa și fără internet. `web_ui` livrează paginile și copii ale stării. Propunerea de mai jos definește rutele pentru implementare.

| Rută | Metodă | Comportament |
| --- | --- | --- |
| `/api/status` | GET | Cele 16 câmpuri REQ-34, marcaje de validitate și vechimea datelor. Actualizare propusă la 1 s. |
| `/api/settings` | GET, PUT | Configurația publică, revizia și modificările validate. Exclude parola. |
| `/api/network` | POST | Date noi de conectare, DHCP sau IPv4 static, DNS și mDNS. Testează înainte de înlocuirea configurației funcționale. |
| `/api/tests`, `/api/tests/stop` | POST | Pornește sau anulează una dintre cele 15 probe REQ-35. Menține o singură probă activă. |
| `/api/jobs/{id}` | GET | Stare, progres și rezultat. Identificatorul este generat la acceptarea unei operații. |
| `/api/reset` | POST | Cere resetarea parțială conform REQ-31. Gestul final de confirmare rămâne deschis. |
| `/api/ota/request`, `/api/ota/upload` | POST | Cerere de autorizare, apoi transfer asociat cererii confirmate pe placă. |

- Interfața LAN și portalul AP sunt pornite alternativ. La prima configurare folosește `Ceas_ESP32_XXXX` și `192.168.4.1`. Menține accesul temporar cât timp se verifică datele noi. La eșec păstrează vechea configurație. După succes dezactivează punctul de acces și pornește sincronizarea.
- În rețeaua locală permite accesul fără cont prin IP și prin numele mDNS configurat. Orice client cu acces la serviciu poate modifica opțiunile expuse. Nu include secrete în URL, răspunsuri, jurnale sau pagina de diagnostic. Pentru operațiile de modificare verifică originea cererii și folosește protecție împotriva cererilor lansate din alte pagini web.
- La întreruperea comunicației, browserul marchează datele ca vechi. Testele au oprire locală, inclusiv la pierderea clientului. La terminare, anulare sau eroare, controlul reconstruiește pagina cu valorile actuale și restabilește reglarea luminii fără a scrie setări.
- Pentru transferul OTA folosește mecanismul de cereri asincrone al serverului HTTP compatibil cu versiunea instalată. Închide fiecare cerere asincronă inclusiv pe eroare. Nu bloca pagina de progres așteptând confirmarea fizică.

## 8. Flash, NVS și actualizare

### Tabela de partiții pentru 4 MiB

[D16](DECISIONS.md) stabilește [partitions.csv](../partitions.csv) pentru ESP32-C3 cu **4 MiB Flash**. Aplicația și bootloaderul folosesc tabela de la `0x8000`. Adresele au fost [verificate în binarul generat](TESTS.md#compilare-cu-două-sloturi-ota). Cu `otadata` inițializată la `0xFF` și fără `factory`, bootloaderul încearcă mai întâi `ota_0`. La integrarea Wi-Fi păstrează datele de inițializare PHY în aplicație. Tabela nu include o partiție `phy_init`.

| Regiune | Început | Dimensiune | Rol |
| --- | --- | ---: | --- |
| Bootloader și tabelă | 0x000000 | 36 KiB | Primele 32 KiB plus 4 KiB pentru tabelă |
| `nvs` | 0x009000 | 64 KiB | Setări viitoare. Protecția credențialelor trebuie activată înainte de stocare. |
| `nvs_keys` | 0x019000 | 4 KiB | Rezervă pentru schema cu chei NVS protejate prin criptarea Flash |
| `otadata` | 0x01A000 | 8 KiB | Selecția aplicației |
| `wifi_nvs` | 0x01C000 | 16 KiB | Credențiale, criptare NVS explicită prin HMAC (D33) |
| `ota_0` | 0x020000 | 1.984 KiB | Aplicație A, prima instalare prin USB |
| `ota_1` | 0x210000 | 1.984 KiB | Aplicație B |
| Sfârșit exclusiv | 0x400000 | — | Limita memoriei de 4 MiB |

Bugetul total este de 4.096 KiB, din care 128 KiB înaintea aplicațiilor și câte 1.984 KiB pentru fiecare aplicație. Fiecare slot are `0x1F0000` octeți. Tabela nu rezervă partiție `factory`, sistem de fișiere sau coredump. Verifică la fiecare compilare spațiul pentru bootloader și aplicație, inclusiv după adăugarea paginilor web și a semnăturii. Orice depășire necesită revizuirea bugetului înainte de programare.

**Protejarea datelor.** Separă setările obișnuite (clock_settings și clock_network) de credențiale prin spații de nume și partiții și folosește NVS criptat pentru toate copiile persistente ale parolei. Evită o a doua copie neprotejată în driverul Wi-Fi. D31 aprobă proiectarea partiției criptate `wifi_nvs` de 16 KiB în rezerva de aliniere, cu chei derivate prin HMAC, conform [SECURITY.md](SECURITY.md). Tabela locală a fost actualizată conform D33; instalarea pe placă urmează. Marcajul `encrypted` al partiției `nvs_keys` este destinat utilizării cu criptarea Flash. În v0.4.0-dev.1, criptarea Flash și criptarea NVS globală sunt dezactivate; partiția wifi_nvs se inițializează criptat individual. Nu include cheia privată de semnare în proiect sau pe dispozitiv. Documentul nu autorizează programarea eFuse.

### Succesiunea OTA

1. Browserul alege imaginea de aplicație. Ceasul afișează intermitent `UPd` și leagă confirmarea fizică de o singură cerere. Expirarea sau anularea invalidează cererea fără scriere.
2. După confirmare, verifică dimensiunea și identificarea imaginii. Scrie progresiv în slotul inactiv. Afișează procentul pe ceas și în browser. În timpul scrierii, serializează sau refuză explicit operațiile concurente de salvare și resetare.
3. Verifică integritatea, proiectul, ținta și semnătura cu cheia publică de încredere. La eșec abandonează operația, păstrează slotul curent și afișează `Err`. La succes selectează imaginea, afișează `donE` și repornește.
4. Cu `CONFIG_BOOTLOADER_APP_ROLLBACK_ENABLE` activ și o versiune anterioară validă, verifică la prima pornire starea `ESP_OTA_IMG_PENDING_VERIFY`. Autotestul propus verifică încărcarea configurației, pornirea task-urilor și răspunsul local al buclei de control. Evită dependența de NTP și de un senzor extern posibil defect.
5. După succes apelează `esp_ota_mark_app_valid_cancel_rollback()`. La eșec solicită `esp_ota_mark_app_invalid_rollback_and_reboot()`. Verifică și revenirea după întreruperea primei porniri. Menține formatele NVS compatibile cu versiunea anterioară până la validare. Rollback-ul aplicației nu anulează automat modificările datelor.

T7.04 implementează autotestul în `main/boot_check.c`, cu termen de 8 s. Verifică încărcarea setărilor, existența canalului OTA, pornirea sarcinilor storage/control/io/senzori, prima iterație I/O și cel puțin trei iterații ale controlului, inițializarea butoanelor și, pentru OTA pending, citirea configurației locale de rețea și pornirea driverului Wi-Fi. O eroare de senzor sau lipsa NTP nu constituie eșec. Blochează operațiile web de modificare în timpul verificării. La eșec confirmă disponibilitatea imaginii anterioare înainte de rollback. Bootloaderul v6.0.3 creează automat starea VALID pentru slotul de bază la otadata gol, iar transferul refuză pornirea dacă aplicația curentă nu are această stare. QEMU a verificat VALID, INVALID și ABORTED în otadata pentru prima pornire și revenire.

## 9. Recuperare și probe de integrare

| Situație | Reacție și probă |
| --- | --- |
| Wi-Fi absent după sincronizare | Reîncearcă în fundal cu întârziere progresivă plafonată. Urmărește ora și alarma în timpul reconectării. |
| Wi-Fi activ, NTP indisponibil | Păstrează animația la prima pornire sau ora deja validă. La eroare păstrează data ultimei sincronizări reușite. |
| HT16K33 fără răspuns | Limitează reîncercările, continuă serviciile web, apoi reinițializează și retransmite cadrul complet după revenire. |
| DS18B20 deconectat | Verifică `Err`, reîncercarea la 10 s și revenirea fără resetare. |
| NVS indisponibil sau date incompatibile | Raportează eroarea și izolează datele afectate. Evită ștergerea globală. Nu anunța succesul unei salvări eșuate. |
| Meniu și browser salvează simultan | Verifică refuzul reviziei vechi și păstrarea ultimei salvări confirmate. |
| Transfer sau test întrerupt | Verifică oprirea locală a comenzilor temporare, revenirea modului anterior și păstrarea configurației. |

### Trasabilitate și ordine de integrare

Fiecare cerință are mai jos un responsabil principal. Criteriile complete rămân în REQUIREMENTS.md.

| Etapă | Module principale | Cerințe | Verificare înainte de continuare |
| --- | --- | --- | --- |
| 1 | board, clock_io, clock_core | REQ-01, REQ-02, REQ-03, REQ-17 | Probe pentru pini, adresă I²C, ordinea fizică, segmente și formatare cu timp simulat |
| 2 | sensors, clock_io | REQ-08, REQ-10, REQ-11, REQ-18, REQ-19, REQ-20 | Temperatură, semn, rotunjire, erori și ambele curbe de luminozitate |
| 3 | clock_core, settings | REQ-09, REQ-12, REQ-13, REQ-14, REQ-15, REQ-24, REQ-25 | Cicluri, gesturi, anulare, persistență la repornire |
| 4 | connectivity | REQ-04, REQ-05, REQ-06, REQ-07, REQ-28, REQ-32, REQ-33 | Pornire fără rețea, sincronizare, tranziții sezoniere, IP și mDNS |
| 5 | clock_core, clock_io | REQ-16, REQ-26, REQ-27 | Șase moduri de alarmă, amânare peste miezul nopții și U2/U4 simultan |
| 6 | web_ui, settings, maintenance | REQ-21, REQ-22, REQ-23, REQ-29, REQ-31, REQ-34, REQ-35 | Interfețe coerente, resetare parțială, 16 indicatori și 15 teste |
| 7 | maintenance, storage_task | REQ-30 | Imagine semnată, eroare de transfer, prima pornire și rollback |

Înaintea etapei 1 verifică ținta, versiunea ESP-IDF și memoria fizică. Dimensionează pentru OTA de la început. Înainte de stocarea credențialelor stabilește protecția lor. Pentru etapa 4 folosește interfața minimă de configurare Wi-Fi, completată în etapa 6. Separă testele automate cu intrări simulate de probele pe placă și notează versiunea firmware testată.

## 10. Decizii deschise și referințe

Rămân deschise detaliile enumerate la finalul REQUIREMENTS.md, inclusiv inițializarea cheii HMAC, confirmarea P11, forma literelor pe șapte segmente și gestionarea cheilor OTA. Testează lizibilitatea literelor M, Y și J pe montaj. Înainte de a fixa valorile în firmware, validează propunerile de arbitraj, resursele măsurate și politica de alarmă la schimbarea orei.

Documentație tehnică Espressif pentru ESP32-C3, ramura stable consultată la redactare. Verifică API-urile în versiunea instalată local.

[Partiții](https://docs.espressif.com/projects/esp-idf/en/stable/esp32c3/api-guides/partition-tables.html) · [OTA și rollback](https://docs.espressif.com/projects/esp-idf/en/stable/esp32c3/api-reference/system/ota.html) · [Criptare NVS](https://docs.espressif.com/projects/esp-idf/en/stable/esp32c3/api-reference/storage/nvs_encryption.html) · [Priorități](https://docs.espressif.com/projects/esp-idf/en/stable/esp32c3/api-guides/performance/speed.html) · [Temporizare](https://docs.espressif.com/projects/esp-idf/en/stable/esp32c3/api-reference/system/esp_timer.html) · [Ora sistemului](https://docs.espressif.com/projects/esp-idf/en/stable/esp32c3/api-reference/system/system_time.html) · [Server HTTP](https://docs.espressif.com/projects/esp-idf/en/stable/esp32c3/api-reference/protocols/esp_http_server.html) · [Semnarea imaginilor](https://docs.espressif.com/projects/esp-idf/en/stable/esp32c3/security/secure-boot-v2.html)

### P22 · v1.1

v1.1.0-dev.1: P22 selectează ritmul alarmei doar din /clock. BZ1 activ, frecvență fixă. Clasic (0, implicit), Clopoței (1), Răsărit (2), Marș (3). Schema NVS 3 (clock_settings/config_v3) păstrează revizia și ultima declanșare. La citirea schemelor 1/2, P22 implicit este 0. Prima scriere folosește cheia nouă. La revenirea la v1.0.0, firmware-ul vechi citește ultima copie v2, deci modificările ulterioare din v3 nu sunt vizibile. P22 nu schimbă identitatea programării alarmei.

v1.1.0-dev.2. Clopoței: două grupuri de câte trei bipuri, apoi un bip scurt și unul lung, ciclu de 4 s. Hardware Test (/tests) include patru butoane pentru redarea unui ciclu din fiecare ritm, fără modificarea P22 sau a programării. Probele 12–15 folosesc același generator de impulsuri ca alarma și aceleași reguli de anulare ca celelalte teste.

v1.1.0-dev.3: P22=1 și testul 13 se numesc acum Trei bipuri. Ritmul rămâne cel din dev.2.
