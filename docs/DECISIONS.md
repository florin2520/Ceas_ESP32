# Registrul deciziilor tehnice

Revizia 0.2 · 16 decembrie 2026. Starea „confirmat” consemnează o decizie de proiectare, fără a implica o probă fizică. Dacă o decizie este schimbată, păstrează ID-ul vechi și indică decizia care o înlocuiește.

## Decizii în vigoare

| ID | Decizie | Motiv sau consecință | Referință |
| --- | --- | --- | --- |
| D01 | ESP32-C3 Mini, C și ESP-IDF în VS Code | Mediul de test a fost configurat. Compilarea se face prin MCP pentru proiectul activ. | AGENTS |
| D02 | Schema validată cu U6 TBD62783AFG, R1–R7 de 60 Ω și R8 de 180 Ω | Pentru montaj se folosesc corecțiile comunicate de utilizator. | HARDWARE |
| D03 | Avansul animației la 250 ms pe poziție | Acordul ulterior înlocuiește propunerea inițială de 300 ms. | REQ-01 |
| D04 | Ora și ziua fără zero inițial, coduri MA, MY, IU și JL | Diferențierea lunilor pe patru poziții. Lizibilitatea literelor necesită probă. | REQ-02, REQ-17 |
| D05 | Ciclul 20/5/5 s cu trei durate independente | Data și temperatura rămân în ciclu, cu minimum 1 s fiecare. | REQ-09, REQ-25 |
| D06 | Corecția temperaturii precedă rotunjirea | Se păstrează precizia pentru diagnostic. La −10 °C se omite simbolul grad. | REQ-18–20 |
| D07 | Separatorul se calibrează separat de cifre | D1 și D2 au comandă comună pe GPIO5. La pierderea Wi-Fi semnalizarea trece pe U2. | REQ-06, REQ-11 |
| D08 | O alarmă independentă de P10 | U4 arată starea. În timpul soneriei SW1 amână și SW2 oprește. | REQ-16, REQ-26–27 |
| D09 | Meniu fizic și web cu setări comune | Aceleași reguli de validare și aceeași configurație persistentă. | REQ-21–24 |
| D10 | Web local fără cont, OTA cu confirmare fizică și imagine semnată | Clienții locali pot modifica setări. Actualizarea necesită și gestul fizic. | REQ-29–30 |
| D11 | Resetare exclusiv parțială | Se păstrează credențialele și firmware-ul. Se revine la DHCP și ceas.local. | REQ-31–33 |
| D12 | Diagnostic cu 16 câmpuri și 11 teste hardware | Separarea observațiilor live de probele care comandă perifericele. | REQ-34–35 |
| D13 | ESP-IDF v6.0.3 și compilare automată prin MCP | Verifică destinația înainte de apel. Corectează erorile și recompilează în limitele sarcinii. | [AGENTS](../AGENTS.md) |
| D14 | Programare și monitorizare serială manuale implicit | Codex poate executa fiecare operație la cerere explicită. Modificările configurației și partițiilor, fullclean și erase-flash necesită acord specific. | [AGENTS](../AGENTS.md) |
| D15 | Configurația inițială v0.0.1 confirmată la 16.12.2026 · `esp32c3`, 4 MiB Flash, UART0 la 115200 baud | Utilizatorul a confirmat placa conectată la COM9 și inițializarea firmware-ului. Valorile de rezervă `esp32` și 2 MB ar selecta altă țintă și ar limita spațiul adresabil. Pinii GPIO20 și GPIO21 sunt comuni cu J3. | [Configurație](../sdkconfig.defaults) · [T0.02](TESTS.md#verificarea-mediului-din-etapa-0) |
| D16 | Aprobată la 16.12.2026 · Tabelă personalizată de 4 MiB, două sloturi OTA de câte 1.984 KiB, NVS de 64 KiB, `nvs_keys` de 4 KiB și `otadata` de 8 KiB | Tabela standard avea o singură aplicație de 1 MiB. Cele două sloturi permit păstrarea versiunii anterioare la o actualizare viitoare. Prima aplicație începe la `0x20000`. Verifică datele vechi înainte de instalare. Acordul privește configurarea și compilarea locală. | [Tabela](../partitions.csv) · [Configurație](../sdkconfig.defaults) · [T0.05–T0.06](TESTS.md#compilare-cu-două-sloturi-ota) |
| D17 | 16.12.2026 · Prima instalare v0.0.1 pe placa de test, fără migrarea datelor | Utilizatorul a confirmat că nu există date de păstrat și a cerut programarea pe COM9 și apoi monitorizarea separată la 115200 baud pentru B-02. Au fost scrise cele patru imagini din B-01b, fără ștergere integrală. D14 se aplică în continuare. | [Prima instalare](TESTS.md#prima-instalare-pe-com9) |
| D18 | 16.12.2026 · Mesaj serial suplimentar la 5 s pentru verificarea pornirii la rece | Primul mesaj poate apărea înainte de reconectarea CH343. Păstrăm mesajul imediat și transmitem o singură dată diagnosticul cu timpul de funcționare și partiția activă, fără a întârzia comanda GPIO2. Utilizatorul a autorizat programarea acestei imagini pe COM9 și monitorizarea separată la 115200 baud pentru probă. | [Implementare](../main/app_main.c) · [Diagnostic](TESTS.md#diagnostic-la-5-secunde) |
| D19 | 16.12.2026 · IntelliSense folosește local baza de comenzi generată de ESP-IDF | Utilizatorul a aprobat configurarea `C_Cpp.default.compileCommands` în `.vscode/settings.json`. Căile provin din compilare și se actualizează odată cu componentele. Setarea rămâne în afara Git. | [VS Code](../README.md#compilare-și-testare-pe-placă) · [Verificare](TESTS.md#coada-de-cadre) |
| D20 | 17.12.2026 · R16–R19 nemontate, conform marcajului DNP și confirmării utilizatorului | Se activează OE înainte de inițializarea I²C. Folosim rezistențele de polarizare din TXS0102 fără polarizare internă suplimentară de la ESP32-C3. Calitatea semnalelor rămâne de verificat pe placă. | [Hardware](HARDWARE.md#alimentare-și-periferice) |
| D21 | 17.12.2026 · Completarea automată a `sdkconfig` la integrarea `esp_driver_i2c` a fost aprobată | Driverul și dependența `esp_ringbuf` folosesc valorile implicite ESP-IDF v6.0.3. Setările anterioare, `sdkconfig.defaults` și partițiile se păstrează. | [Verificare](TESTS.md#magistrala-de-afișaj) |
| D22 | 17.12.2026 · Utilizatorul confirmă J3 liber și aprobă driverul LEDC cu valorile implicite. | Pentru T1.09 folosim PWM hardware la 2 kHz pe GPIO5 în imaginea separată. Evităm temporizarea software. Funcțiile de control rămân în Flash. Păstrează J3 liber deoarece J3.5 este și LCD_RST. | [Probă](TESTS.md#separator-t109) |
| D23 | 18.12.2026 · Utilizatorul a ales `100°` dintre `100°` și `100C`. | De la 100 °C după rotunjire păstrăm cele trei cifre și simbolul gradului pe U4. Se omite C pentru a încăpea pe patru poziții. | [REQ-08](REQUIREMENTS.md) și [probe](TESTS.md#formatarea-temperaturii) |
| D24 | 18.12.2026 · Utilizatorul aprobă integrarea `esp_adc` și completarea implicită a `sdkconfig`. | ADC1 pe GPIO0 în mod oneshot, fără forțarea ADC2. Cele cinci opțiuni ADC noi sunt dezactivate. | [T2.05](TESTS.md#luminozitate-automată) |
| D25 | 18.12.2026 · Utilizatorul aprobă schimbarea valorilor implicite P07/P08 de la 5%/100% la 2%/50%. | Reducem intensitatea D1/D2. Cifrele păstrează P05/P06 la 0/15 și ating nivelul 15 la ADC 2048. | [T2.06](TESTS.md#reglaj-d1-d2) |
| D26 | 18.12.2026 · Utilizatorul a ales varianta A pentru SW1 scurt. | Din orice pagină automată se intră în manual la oră. Punctul de pornire este previzibil. Urmează data, temperatura și din nou ora. SW2 scurt reia automatul de la oră. | [REQ-12 și REQ-13](REQUIREMENTS.md), V-12 |
| D27 | 18.12.2026 · Aprobate codurile, valorile implicite și limitele [P01–P09](CONFIGURATION.md). | P01–P03 între 1 și 99 s, P04 între −9,9 și +9,9 °C în pași de 0,1 °C, P05–P06 între 0 și 15, P07–P08 între 2 și 100%, P09 între 1 și 999 min. Minimul poate fi egal cu maximul. | REQ-22, V-22 |
| D28 | 18.12.2026 · Aprobate gesturile SW2 în meniu. | Un pas la apăsare scurtă, 5 pași/s după 0,5 s și 20 pași/s după 3 s. După maxim urmează minimul permis. Eliberarea oprește repetarea fără pas suplimentar. ON/OFF comută o dată pe apăsare. | REQ-24, V-24 |
| D29 | 18.12.2026 · P10 implicit OFF. | Confirmările sonore sunt dezactivate la prima utilizare. Alarma rămâne independentă. | REQ-16 |
| D30 | 18.12.2026 · Aprobat meniul alarmei P12–P21. | Ora inițială 07:00, mod 0. Numai modul 5 afișează cele șapte zile și cere minimum una activă. | [Parametri](CONFIGURATION.md) |
| D31 | 18.12.2026 · Aprobată proiectarea NVS separat cu HMAC. | Partiția de 16 KiB din rezerva de aliniere, cheie unică în eFuse, cu păstrarea setărilor și sloturilor OTA. Acordul privește exclusiv proiectarea. Verificarea și programarea eFuse și schimbarea tabelei necesită acorduri separate. | [SECURITY.md](SECURITY.md#t401--arhitectură-aprobată-d31-și-d32) |
| D32 | 18.12.2026 · Aprobat WPA2 cu parolă individuală și sesiune de 10 minute. | Configurare prin AP la 192.168.4.1. Închidere după succes sau expirare, redeschidere cu SW2 ținut 5 s. Parola individuală se configurează local la inițializare. | [SECURITY.md](SECURITY.md#configurarea-wi-fi) |
| D33 | 19.12.2026 · Aprobată adăugarea wifi_nvs și completarea sdkconfig prin compilare. | Partiția 0x01C000–0x01FFFF, 16 KiB, fără deplasarea celorlalte partiții. Wi-Fi, netif, HTTP și HMAC integrate la nivel de firmware. Acordul privește tabela și compilarea locală. Cheia eFuse și programarea plăcii necesită acorduri separate. | [SECURITY.md](SECURITY.md) · [TESTS.md](TESTS.md#configurarea-wi-fi-t402) |
| D34 | 19.12.2026 · Aprobată citirea eFuse și instalarea tabelei și imaginii de inițializare pe COM9. | Tabela anterioară a fost verificată. Au fost scrise numai tabela 0x8000 și imaginea separată în ota_0. Acordul separat pentru programarea KEY5 HMAC_UP a fost acordat după citire. Parola AP este introdusă local de utilizator; după D35 inițializarea a fost confirmată. Citirea ulterioară verifică KEY5 HMAC_UP, protejat la citire și scriere. | [T4.03](TESTS.md#pregătirea-t403) |
| D35 | 19.12.2026 · Aprobată ștergerea exclusivă a wifi_nvs. | Verificarea digestului a indicat date reziduale în zona nouă. Ștergerea la 0x1C000, 0x4000 octeți, și verificarea că zona este goală au reușit. NVS obișnuit, eFuse și sloturile OTA nu au fost modificate de ștergere. | [T4.03](TESTS.md#pregătirea-t403) |
| D36 | 19.12.2026 · Aprobată adăugarea componentei oficiale mDNS, descărcarea și completarea sdkconfig. | espressif/mdns 1.9.0, fixată în manifest și dependencies.lock, compatibilă ESP-IDF 6.0.3. Numele de gazdă acceptă limita ESP-IDF de 32 caractere. | [Configurare](CONFIGURATION.md) |
| D37 | 19.12.2026 · Utilizatorul a ales ro.pool.ntp.org ca server NTP implicit. | Intervalul se preia din P09, implicit 30 min. Serverul se poate schimba din browser. Se păstrează ora validă în lipsa rețelei. | [Configurare](CONFIGURATION.md) |
| D38 | 19.12.2026 · Aprobată politica de alarmă la schimbarea orei. | Sună o singură dată în ora repetată toamna. Minutul inexistent primăvara este omis; alarma unică rămâne activă pentru următoarea apariție eligibilă. | [REQ-26](REQUIREMENTS.md#req-26--alarmă-programabilă) |
| D39 | 19.12.2026 · Aprobate confirmările sonore P10. | P10 implicit OFF. Dacă este ON, bip de 50 ms la comenzile scurte acceptate și de 100 ms la intrarea/salvarea reușită a meniului și la deschiderea configurării Wi-Fi. Repetarea numerică este silențioasă. Alarma este independentă. | [REQ-16](REQUIREMENTS.md#req-16--buzzer) |
| D40 | 19.12.2026 · Utilizatorul confirmă BZ1 activ la 3,3 V în curent continuu. | GPIO2 comandă Q2 HIGH pentru sunet și LOW pentru oprire. Nu necesită PWM de excitație. | [Hardware](HARDWARE.md) |
| D41 | 19.12.2026 · Aprobată suspendarea meniului în timpul alarmei. | Alarma preia afișajul și butoanele, păstrează copia temporară a parametrilor și revine în meniu după oprirea semnalizării. | [Arhitectură](ARCHITECTURE.md) |
| D42 | 21.12.2026 · Aprobată semnarea software RSA-3072 la OTA și activarea rollback. | Cheia privată rămâne în afara Git, firmware-ul se semnează explicit, iar Secure Boot hardware și criptarea Flash rămân dezactivate. Configurația ESP-IDF și compilarea locală sunt aprobate. Instalarea inițială USB și custodia efectivă a cheii reale se verifică separat. | [SECURITY.md](SECURITY.md#t701--propunere-pentru-semnare-și-administrarea-cheilor-21-decembrie-2026) |
| D43 | 21.12.2026 · Aprobată generarea cheii reale RSA-3072 în directorul separat `<chei-OTA>`. | Cheia a fost generată local în director cu ACL restricționat. Aplicația v0.7.0-dev.4 a fost semnată și verificată cu cheia publică. Copia criptată separată a fost confirmată de utilizator la 27.12.2026. | [SECURITY.md](SECURITY.md#cheia-ota-reală-d43) |
| D44 | 21.12.2026 · Aprobată verificarea și instalarea USB semnată pe COM8. | ESP32-C3 v0.3, USB-Serial/JTAG, Flash XMC 4 MiB; tabela verificată identică, ota_0 VALID. Programare la 0x0 și 0x20000, ambele hashuri verificate. Bootloaderul cu rollback și v0.7.0-dev.4 pornesc și pagina LAN funcționează. | [TESTS.md](TESTS.md#instalarea-ota-de-bază-pe-com8) |

| D45 | 25.12.2026 · Aprobată citirea DS18B20 la 2 s în regim normal. | Conversia de 750 ms este inclusă în interval. După eroare se așteaptă 10 s înainte de reîncercare, conform REQ-10. | [Validare](VALIDATION.md) |

| D46 | 26.12.2026 · P11 inclus în v1.0. | La P11, SW2 scurt afișează rSt, SW1 menținut 3 s confirmă. SW2 din nou sau 30 s de inactivitate anulează. În browser, Resetare parțială prezintă efectele și cere confirmare separată. | [REQ-31](REQUIREMENTS.md#req-31--resetare-parțială-p11) |
| D47 | 27.12.2026 · Retragerea probei fizice T2.04 | La cererea utilizatorului, retragem proba fizică T2.04 cu senzor detașabil. U12 este lipit pe placă. Rezultatul QEMU se păstrează. Deconectarea fizică nu a fost verificată. | [V-10](TESTS.md) |
| D48 | 27.12.2026 · P22 și BZ1 existent | v1.1.0-dev.1: P22 selectează ritmul alarmei doar din /clock. BZ1 activ, frecvență fixă. Clasic (0, implicit), Clopoței (1), Răsărit (2), Marș (3). | [Configurare](CONFIGURATION.md) |

## Decizii rămase și momentul potrivit

| Etapă | De stabilit | Dovadă sau acțiune |
| --- | --- | --- |
| 1–2 | Literele pe șapte segmente | Probă vizuală de lizibilitate |
| 5–6 | Probe ale alarmei, evenimente simultane cu testele/OTA | Verifică D38–D41 în simulare și pe placă; stabilește regulile acțiunilor viitoare. |
| 7 | Chei de semnare și recuperare | Verificarea procedurii pe placa de test |

## Format pentru o decizie nouă

Înregistrează ID, dată, stare, întrebare, opțiuni comparate, decizie, motiv, impact, documentele actualizate și proba de validare. Specifică explicit dacă o propunere a fost acceptată sau înlocuită.
