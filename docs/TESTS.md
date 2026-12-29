# Plan de testare și registru de rezultate

Revizia 0.2 · Ceas_ESP32 · Bază de acceptare [REQUIREMENTS.md v0.29](REQUIREMENTS.md)

## Sincronizarea NTP și calendarul T4.06–T4.07

19 decembrie 2026 · v0.4.0-dev.4 · ESP-IDF 6.0.3 · esp32c3. Apel MCP 54,910 s, imagine 1.002.704 octeți și 51% liber în fiecare slot. Jurnal 5028 fără erori sau avertismente de compilare. Sintaxa JavaScript și verificarea imaginii au trecut.

Suita QEMU a trecut integral. Cu UTC de test, `test_time_sync.c` a verificat starea invalidă înainte de sincronizare, respingerea unei date neplauzibile, avansul monoton după ultima sincronizare, trecerea 29.03.2026 de la 02:59 la 04:00 și 25.10.2026 de la 03:59 la 03:00. O corecție a orei nu modifică termenul monoton al ciclului de afișare. Verificarea configurației a inclus numele serverului NTP, IPv4 și importul configurației v1 cu revizia, adresa și numele păstrate.

Pe placă rămân T4.08 și T4.09, cu server NTP real, pornire fără Wi-Fi, pornire cu Wi-Fi dar NTP indisponibil, sincronizări repetate și întreruperea rețelei după obținerea orei valide. Serverul implicit aprobat este ro.pool.ntp.org. P09 setează intervalul la execuție, fără regenerarea sdkconfig.

Utilizatorul a confirmat apariția orei reale după programarea v0.4.0-dev.4. A raportat ulterior diferență de luminozitate greu observabilă. Citirea pasivă autorizată pe COM9 la 115200 baud timp de 35 s a confirmat ADC mediu 4–5 în întuneric, 2523–4095 la lanternă și 276–345 în cameră. Comanda cifrelor a fost 3 în întuneric, 6 la lanternă și 5–6 în cameră; ținta separatorului 2–50%. Rezultatul indică limite memorate P05/P06 de 3/6, deduse din valorile la capetele curbei, cu ADC și curba funcționale. După recomandarea de a regla P05=0 și P06=15 și de a salva în meniu, utilizatorul a confirmat că luminozitatea este din nou corespunzătoare vizual. Nu s-au modificat sursele sau calibrarea; valorile finale nu au fost recitite serial.

Referință API: [ESP-IDF System Time](https://docs.espressif.com/projects/esp-idf/en/stable/esp32c3/api-reference/system/system_time.html), verificată și în sursele locale v6.0.3.

### Proba T4.08 pe placă

Utilizatorul a configurat temporar serverul ntp.invalid și a repornit placa. A confirmat că apar numai punctele zecimale în animație, conform REQ-01 și REQ-07. A raportat ulterior că pagina ceas.local nu se încarcă. Cererea LAN directă a confirmat DHCP, IP 192.168.10.118, revizia 4, serverul ntp.invalid și starea Nesincronizat. Serverul aprobat ro.pool.ntp.org a fost restabilit prin interfața HTTP locală, păstrând toate celelalte câmpuri. Prima cerere a expirat și verificarea ulterioară a arătat revizia neschimbată; a doua a primit HTTP 202. Citirea LAN ulterioară a confirmat revizia 5 și sincronizarea la 19.12.2026 17:18:23, fără repornire. Utilizatorul a confirmat reapariția orei.

La raportarea ulterioară a paginii inaccesibile, cererile HTTP prin rezoluția sistemului au primit 200 atât la 192.168.10.118, cât și la ceas.local. Chrome headless cu profil temporar a raportat ERR_NAME_NOT_RESOLVED pentru ceas.local, iar prin IPv4 a încărcat pagina și formularul corect. Utilizatorul a confirmat și accesul prin IP. Problema de rezoluție din browser rămâne distinctă de sincronizarea NTP. După repornirea routerului utilizatorul a raportat global funcționarea corespunzătoare și a confirmat explicit că a repornit placa în lipsa Wi-Fi, cu animația punctelor până la revenirea rețelei. T4.08 a trecut.

### Monitorizarea T4.09

19.12.2026 · Monitorizare pasivă autorizată pe COM9 la 115200 baud, maximum 65 min, prin `tests/monitor_ntp.py`. Utilizatorul a realimentat placa o dată după deschiderea monitorului. Adresa DHCP 192.168.10.103 a fost atribuită la 4513 ms, SNTP a pornit la 4513 ms cu P09=30 min, diagnosticul v0.4.0-dev.4 la 5373 ms. Prima sincronizare 17:38:10, uptime 8483 ms. La cererea utilizatorului monitorizarea serială a fost oprită și COM9 eliberat.

Utilizatorul a confirmat prin pagina LAN următoarele două sincronizări la reperele 18:08:10 și 18:38:10 recomandate. Intervalul de 30 min este confirmat prin observația utilizatorului; timpii monotoni ai ultimelor două sincronizări nu au fost capturați serial. La proba separată cu routerul oprit, utilizatorul a confirmat explicit avansul peste un minut, separatorul stins și punctul U2 clipind aproximativ la 1 Hz. T4.09 a trecut.

## Configurarea IPv4 și mDNS T4.04

19 decembrie 2026 · v0.4.0-dev.2 · esp32c3 · ESP-IDF 6.0.3. Compilarea inițială cu noua dependență a fost întreruptă; apelul MCP reluat a reușit în 69,696 s. Jurnal 3600 fără erori sau avertismente. Imagine 973.792 octeți, 52% liber în fiecare slot.

- Componenta espressif/mdns 1.9.0 a fost descărcată cu acordul utilizatorului. Manifestul și dependencies.lock fixează versiunea și hash-ul.
- JavaScript-ul paginii LAN și al portalului AP a trecut verificarea de sintaxă. Suita QEMU a trecut integral, inclusiv validarea IPv4, a măștii, gateway-ului, DNS-ului, numelui (maximum 32 caractere) și reviziei. Configurația invalidă nu schimbă copia activă.
- Verificările efective HTTP în LAN, rezoluția mDNS, salvarea și restabilirea după repornire pentru IP static și DHCP rămân pentru T4.05. QEMU nu modelează radioul Wi-Fi.

T4.05: utilizatorul a confirmat funcționarea paginii LAN după programare. Adresa folosită nu a fost precizată. Verificarea ambelor adrese și a parametrilor rămâne în curs.

La proba IPv4 invalidă, utilizatorul a observat mesajul de conexiune întreruptă după deschiderea paginii prin ceas.local. Cererea HTTP directă autorizată la IP-ul ceasului, cu octet 256, a primit HTTP 400 și mesajul de respingere. Înainte și după cerere, configurația era DHCP cu aceeași adresă și revizia 0. Un Chrome headless cu profil temporar a afișat același mesaj corect. Rezoluția ceas.local din Chrome pe PC și două interogări multicast nu au primit răspuns; interogarea mDNS unicast către dispozitiv a primit răspuns A corect. Cauza lipsei răspunsului multicast rămâne de verificat.

Corecție v0.4.0-dev.3: formularul validează octeții înainte de trimitere, iar răspunsul HTTP 400 este transmis explicit ca text. Mesajul în cazul unei conexiuni întrerupte indică reîncărcarea paginii. Verificarea JavaScript și testele QEMU au trecut. Apel MCP 61,606 s, imagine 974.256 octeți, jurnal 14488 fără erori sau avertismente de compilare (note de depreciere Kconfig din ESP-IDF), 52% liber în slot. Proba vizuală a corecției pe placă urmează.

Utilizatorul a confirmat după programare mesajul „Adresa IPv4 sau masca invalida. Setarile se pastreaza.” în formular. Respingerea adresei cu octet 256 este confirmată.

Proba statică a folosit temporar adresa DHCP deja alocată ceasului, 192.168.10.118, masca 255.255.255.0, gateway și DNS 192.168.10.1. Utilizatorul a confirmat afișarea „Adresa actuala: 192.168.10.118 | Mod: static | ceas.local”.

Utilizatorul a confirmat păstrarea modului static după realimentare.

După schimbarea numelui la ceas-birou, utilizatorul a confirmat accesul atât prin IPv4, cât și prin ceas-birou.local.

Utilizatorul a confirmat accesul prin ceas-birou.local și după repornire.

Utilizatorul a confirmat revenirea la DHCP și numele ceas.local, inclusiv după repornire. T4.05 încheiată. Proba statică a folosit temporar IP-ul alocat anterior de DHCP; nu s-a schimbat adresa numerică. Persistența modului static, redenumirea și revenirea la DHCP au fost verificate pe placă. Rezoluția mDNS a funcționat la probele ulterioare, după problema inițială.

Pentru probă se programează doar aplicația normală la 0x20000. Tabela cu wifi_nvs și cheia KEY5 sunt deja instalate. Prima pornire trebuie să folosească DHCP și credențialele memorate. Verifică pagina prin IPv4 și ceas.local, respingerea octetului 256, configurează o adresă statică liberă din subrețeaua reală, repornește și verifică adresa și numele modificat. Revino la DHCP și ceas.local; portalul WPA2 oferă revenire la DHCP dacă adresa statică devine inaccesibilă.

## Pregătirea T4.03

19 decembrie 2026 · COM9 · citirea rolurilor și protecțiilor eFuse autorizată și reușită. Toate rolurile KEY0–KEY5 sunt USER, RD_DIS și WR_DIS sunt 0, criptarea Flash și Secure Boot sunt dezactivate. Nu s-au afișat datele blocurilor de chei. După citire utilizatorul a întrebat despre buzzer; a fost semnalată posibilitatea ca placa să fi rămas în ROM și necesitatea realimentării.

Imaginea normală a fost recompilată după verificarea suplimentară a protecțiilor cheii HMAC. Apel MCP 23,609 s, 924.928 octeți, jurnal 8288 fără erori sau avertismente. Imaginea separată `Ceas_ESP32-v0.4.0-dev.1-wifi-init.bin` (186.816 octeți, SHA-256 `3e852b4ce3d8a2c8fd0e2b5bf2bdde1958f860d358e3c6cf57a9ef17994dc054`) a trecut proba QEMU de pornire și așteptare fără comandă de programare. KEY5 verificat ca disponibil în emulator. Nicio scriere eFuse pe placă în această probă. Suita QEMU a firmware-ului normal a trecut din nou după verificarea protecțiilor cheii.

Cu acordul D34, s-a citit tabela reală la 0x8000, confirmând pozițiile anterioare ale partițiilor. ESPTool v5.7.0 a confirmat ESP32-C3 rev. v0.3 cu 4 MiB Flash XMC. Scrierea la 0x8000 (3072 octeți) și 0x20000 (186.816 octeți) a reușit cu verificarea hash-urilor și resetare RTS. Nicio altă zonă Flash nu a fost scrisă în această operație. Utilizatorul a aprobat separat programarea KEY5 HMAC_UP și terminalul local a fost pornit pentru introducerea parolei AP. Confirmarea inițială a fost corectată de utilizator: terminalul a raportat ValueError la introducerea parolei, înainte de transmiterea comenzii. Utilitarul a fost corectat pentru reintroducere cu diagnostice separate și realimentare înainte de conectare. Testul local cu date fictive a verificat reintroducerea după lungime invalidă și nepotrivire. La următoarea încercare, imaginea a semnalat disponibilitatea KEY5, însă utilitarul a raportat RuntimeError. Citirea ulterioară eFuse cu hard-reset a confirmat KEY5=USER, RD_DIS=0, WR_DIS=0. Verificarea prin digest a intervalului 0x1C000–0x1FFFF contra unui fișier integral 0xFF a eșuat, indicând conținut rezidual în partiția nouă. Nu s-au afișat datele existente și nu s-a efectuat ștergerea. Utilizatorul a aprobat ștergerea exclusivă a partiției wifi_nvs. ESPTool erase-region 0x1C000 0x4000 a reușit în 0,2 s, iar verificarea digestului contra unui bloc 0xFF de 16 KiB a trecut. Terminalul local de inițializare a fost redeschis. Utilizatorul a raportat mesajul de succes `Initializare confirmata. Instaleaza firmware-ul normal.` Citirea eFuse ulterioară cu hard-reset a confirmat KEY5=HMAC_UP R/-, RD_DIS=0x20 și WR_DIS=0x10002000. KEY0–KEY4 au rămas USER; criptarea Flash, Secure Boot și dezactivarea modului download au rămas inactive. Nu s-au afișat chei sau parole. Utilitarul local a fost completat cu afișarea codului de eroare controlat al dispozitivului.

Cu acord explicit, aplicația normală de 924.928 octeți a fost scrisă la 0x20000 pe COM9, hash verificat, resetare RTS. SHA-256 `55dc4bf40d47f430105343b6c9667e8d583ad98e2c415fa12dcfc9a072069f5e`. Monitorizarea separată, pasivă, 15,286 s la 115200 baud a recepționat opt linii ADC/DS18B20 între 14,681 și 26,881 s de la pornire. Activitatea aplicației este confirmată; mesajul de pornire AP nu a fost capturat deoarece citirea a început după pornire. COM9 a fost închis după probă. Utilizatorul a confirmat deschiderea paginii de configurare la 192.168.4.1 după conectarea la AP. Utilizatorul a confirmat reușita primei conectări și salvări după folosirea paginii de configurare. Utilizatorul a confirmat și repornirea cu reconectare, fără reapariția AP. Reconfigurarea cu o parolă greșită a returnat mesajul așteptat de eroare `Conexiune sau salvare esuata. Incearca din nou.`. Citirea pasivă autorizată pe COM9 (115200 baud, 45 s, 30 de linii recepționate) în timpul realimentării a confirmat obținerea adresei IPv4 prin `esp_netif_handlers` la 4361 ms și diagnosticul v0.4.0-dev.1 la 5361 ms. Parola funcțională s-a păstrat după încercarea greșită. Portul a fost eliberat. În raport au fost păstrate doar liniile de stare, fără parole; parola reală nu este cunoscută de Codex pentru comparație directă.

## Configurarea Wi-Fi T4.02

19 decembrie 2026 · v0.4.0-dev.1 · ESP-IDF v6.0.3 · esp32c3. Apel MCP inițial 233,537 s și apel incremental final 26,791 s. Jurnale 11396 și 8116 fără erori sau avertismente. Imagine finală 924.912 octeți, 54% liber în fiecare slot.

- Tabela binară generată a fost decodificată și verificată cu `gen_esp32part.py`. Partiția wifi_nvs se află la 0x1C000, 16 KiB, fără deplasarea celorlalte partiții. NVS global, criptarea Flash și Secure Boot sunt dezactivate.
- `python -B tests/simulate_frames.py` a trecut integral, inclusiv validarea limitelor SSID/parolă, respingerea corpului incomplet, SSID cu NUL, caracterele invalide și lungimea minimă a parolei. Emulatorul confirmă lipsa cheii HMAC și blocarea inițializării Wi-Fi; setările obișnuite și afișarea continuă.
- JavaScript-ul portalului a trecut verificarea de sintaxă `node --check`.

Probele radio, accesul HTTP efectiv, asocierea, respingerea parolei greșite, expirarea sesiunii și persistența criptată necesită placa inițializată. Înainte de T4.03 pregătește procedura locală de inițializare a cheii și parolei AP și obține acordul pentru citirea stării eFuse, alegerea și programarea unui bloc liber și instalarea noii tabele. Programarea exclusiv a aplicației la 0x20000 nu instalează partiția wifi_nvs. Nu utiliza credențiale reale până la verificarea inițializării criptate.

## Proba fizică T3.07

Imagine pregătită la 18 decembrie 2026 cu `python -B tests/build_workshop.py --menu`. Fișierul `build-workshop/Ceas_ESP32-v0.3.0-dev.4-meniu.bin` are 205.504 octeți și SHA-256 `4b6ab760b7909ad3ad2aba84473343edcb8ab2deee6b85fb804ef387416eb452`. Compilarea de bază este cea MCP din T3.06. Suita QEMU a trecut. Pornirea imaginii a fost verificată cu ADC, senzori, afișaj și contacte simulate după ce accesul la perifericele nemodelate a declanșat watchdog-ul în QEMU. Imaginea pentru placă conține numai înlocuirea sursei de timp. Verificarea `flash_image.py --check` a trecut pentru ambele imagini.

Pași (de efectuat pe placă, J3 liber):

1. Alege T3.07 în sarcina VS Code Ceas ESP32 - Flash normal sau test. Verifică portul și eliberează monitorul înainte de programare. Ora simulată începe la 12:34, data la 18 decembrie.
2. Apasă scurt SW1 de patru ori, separat. Așteaptă pe fiecare pagină și verifică secvența oră, dată, temperatură, oră. SW2 scurt reia ciclul automat.
3. Ține ambele butoane 3 s, apoi eliberează. Verifică P01 urmat de valoare, fără comenzi suplimentare. Notează valorile inițiale (implicit P01=20, P02=5, P03=5, P04=0,0, P05=0, P06=15, P07=2, P08=50).
4. Modifică P01 și P02 cu câte un pas, P04 cu un pas și P07 cu un pas. SW1 scurt avansează, SW2 scurt incrementează. Ține SW1 3 s pentru salvare. Verifică ieșirea din meniu, apoi realimentează și verifică toate valorile schimbate. Verifică duratele în ciclul automat.
5. Modifică din nou P01 fără salvare, așteaptă 30 s, realimentează și verifică păstrarea valorii salvate la pasul 4. Verifică repetarea numerică la menținerea SW2 și oprirea la eliberare într-o editare anulată.
6. După probă, restabilește valorile inițiale prin meniu și salvează.

Rezultate pe placa utilizatorului, imagine v0.3.0-dev.4-meniu: SW1 manual și SW2 automat confirmate, intrarea în meniu și incrementarea P01 20 → 21 confirmate. După salvare și realimentare P01 a rămas 21. După editarea la 22, anulare la inactivitate și realimentare P01 a rămas 21. P02=6 s, P03=6 s, P04=+0,1 °C și P07=3% au fost salvate împreună și păstrate după repornire, conform confirmării utilizatorului. Repetarea numerică la menținerea SW2, oprirea la eliberare și anularea au fost confirmate ulterior. Valorile de probă salvate rămân P01=21 s, P02/P03=6 s, P04=+0,1 °C și P07=3%; restabilirea valorilor implicite nu a fost confirmată. Duratele și calibrarea au fost comparate ca valori memorate; nu există măsurători fizice cronometrate ale acestui ciclu.

## Persistența setărilor

18 decembrie 2026 · T3.06 · v0.3.0-dev.4 · ESP-IDF v6.0.3 · esp32c3. Apel MCP 76,535 s. Imagine 205.184 octeți, 90% liber în slot. Jurnal 22168 cu 0 erori și 0 avertismente. Au fost adăugate opțiunile implicite NVS în sdkconfig cu acordul utilizatorului.

Suita QEMU a trecut integral. Testul T3.06 folosește un spațiu de nume separat, verifică valorile implicite, respingerea unei durate zero, scrierea și commit-ul NVS, respingerea reviziei vechi, redeschiderea și citirea configurației, apoi aplicarea în meniu. Proba după întreruperea alimentării și gesturile fizice rămân pentru T3.07.

## Meniul temporar

18 decembrie 2026 · T3.05 · v0.3.0-dev.3 · ESP32-C3 · ESP-IDF v6.0.3. Apel MCP 39,758 s, 180.112 octeți, jurnal 19280 fără erori sau avertismente.

`python.exe -B tests/simulate_frames.py` a trecut în QEMU după corectarea mesajului incompatibil cu CP1252. Am verificat blocarea înainte de sincronizare, codul și valoarea P01, anularea la 30 s, limitele perechilor, corecția negativă, zilele condiționate, refuzul salvării fără zile în modul 5 și aplicarea în RAM. Pe placă rămân de verificat gesturile, lizibilitatea și, după T3.06, păstrarea după repornire.

**Probe de referință pe test2 · 16 decembrie 2026**

- Monitorul v1.1 lansat manual a afișat compilarea și programarea prin MCP pe COM9, inclusiv procentele și verificările de integritate. Verifică separat lansarea automată în Ceas_ESP32 prin Open Folder.
- BZ1 suna continuu după prima programare. După preîncărcarea GPIO2 la LOW, activarea ieșirii și folosirea `gpio_hold_en()`, utilizatorul a confirmat liniște continuă în intervalul observat. În firmware-ul ceasului verifică separat pornirea la rece, resetarea, activarea alarmei și oprirea ei.

**Starea probelor** — Matricea acoperă 35 de cerințe. Ceas_ESP32 v0.0.1 s-a compilat și a fost instalat pe placa de test. [B-02](#prima-instalare-pe-com9) urmărește pornirea. Versiunea `v0.1.0-dev.2` a trecut [T1.01](#coada-de-cadre) și [T1.02](#magistrala-de-afișaj) în QEMU. Probele funcționale V-01–V-35 rămân neexecutate. Compilarea test2 aparține verificării mediului.

## Pregătire și verdict

1. Notează revizia plăcii, identificatorul firmware, versiunea ESP-IDF, data și setările inițiale. Folosește date de test și elimină secretele din dovezi.
2. Pentru fiecare probă notează separat simularea (SIM) și montajul (PLACĂ). Dacă ai executat numai o parte, păstrează restul în așteptare. Folosește valorile admisibile din cerințe și notează rezoluția măsurării.
3. Pentru semnale periodice măsoară ciclurile complete pe intervalul indicat. Separă PWM-ul de reglare a intensității de frecvența clipirii. Pentru tranziții calendaristice folosește un ceas simulat.
4. Folosește verdictul trecut, eșuat, blocat sau neexecutat. O cerință trece după verificarea tuturor criteriilor sale. Repetă probele afectate după o corecție și păstrează istoricul.

## Verificări preliminare

- B-01 · Compilare. Consemnează directorul efectiv MCP, versiunea ESP-IDF, ținta, durata, rezultatul, dimensiunea binarului, erorile și avertismentele. Marchează datele indisponibile. Înregistrează separat programarea, portul și rezultatul observat în consola serială, numai dacă operațiile au avut loc.
- B-02 · Pornire autorizată. Verifică versiunea la două porniri consecutive și observă starea buzzerului.
- B-03 · Montaj. Verifică legătura GPIO5/J3, adresa U7, ordinea U1–U4 și segmentele după [HARDWARE.md](HARDWARE.md).

## Matrice de acceptare

Numerotarea probelor urmează cerințele. Pentru cerințele cu mai multe scenarii, adaugă sufixe la ID în jurnal. Coloana Etapa corespunde [ROADMAP.md](ROADMAP.md).

| Probă | Cerință | Etapa | Procedură și rezultat așteptat | Stare inițială |
| --- | --- | ---: | --- | --- |
| V-01 | REQ-01 | 1 | Fără rețea, verifică cel puțin două cicluri U1 → U2 → U3 → U4 → U1. Segmentele a–g și D1/D2 rămân stinse. Nu apar versiunea, liniuțe sau alte ecrane. | Realizat la cerere |
| V-02 | REQ-02 | 1 | Verifică `4:23`, `7:05`, `10:00` și trecerea de la `23:59` la `0:00`. | QEMU trecut, observație fizică anterioară |
| V-03 | REQ-03 | 1 | Numără 10 cicluri complete în 10 s. Repetă la lumină redusă. | Trecut pe rc.1 |
| V-04 | REQ-04 | 4 | Cu setarea implicită și serverul disponibil, verifică în jurnal prima sincronizare și următoarele două la intervale de 1.800 s. | Realizat la cerere |
| V-05 | REQ-05 | 4 | Simulează ambele tranziții. Verifică trecerea de la 2:59 la 4:00 primăvara și de la 3:59 la 3:00 toamna. | Trecut QEMU rc.1 |
| V-06 | REQ-06 | 4 | În modul oră, întrerupe Wi-Fi peste o schimbare de minut. Verifică avansul orei și 10 cicluri ale punctului U2 în 10 s. La revenirea Wi-Fi verifică restabilirea separatorului. | Realizat la cerere |
| V-07 | REQ-07 | 4 | Cu Wi-Fi conectat, blochează NTP. Animația continuă. Permite sincronizarea și verifică trecerea la afișarea normală. | Trecut pe rc.1 |
| V-08 | REQ-08 | 2 | Verifică pozițiile și segmentele după tabelul de mai jos. | Parțial pe rc.1, 20°C |
| V-09 | REQ-09 | 3 | Fără setări salvate, cronometrează două cicluri de la prima afișare a orei. Data apare la 20 și 50 s, temperatura la 25 și 55 s, iar ora revine la 30 și 60 s. Modifică apoi doar durata datei la 8 s și verifică secvența 20 + 8 + 5 = 33 s. | Trecut pe rc.1, valori introduse manual |
| V-10 | REQ-10 | 2 | Deconectează senzorul. Verifică mesajul `Err` în intervalul temperaturii, avansul orei, afișarea datei și răspunsul butoanelor. Verifică în jurnal trei reîncercări consecutive la intervale de 10 s. Selectează temperatura cu SW1 și reconectează senzorul. Verifică revenirea valorii la prima citire validă, fără resetare. | QEMU trecut, probă fizică retrasă prin D47 |
| V-11 | REQ-11 | 2 | În modul oră cu Wi-Fi activ, acoperă și apoi iluminează fotorezistorul. Verifică separat intensitatea cifrelor și a separatorului în faza aprinsă. La lumină ambientală constantă, modifică doar calibrarea separatorului. Verifică dacă intensitatea ambelor LED-uri se schimbă împreună, cifrele își păstrează luminozitatea și separatorul clipește în continuare la 1 Hz. La pierderea Wi-Fi, ambele LED-uri rămân stinse conform REQ-06. | Trecut pe rc.1 |
| V-12 | REQ-12 | 3 | Din fiecare pagină automată, verifică dacă primul SW1 scurt selectează ora. Parcurge apoi data, temperatura și ora. Așteaptă mai mult decât un ciclu automat pe fiecare. La afișarea orei, minutele continuă să avanseze. | Trecut pe rc.1 |
| V-13 | REQ-13 | 3 | Din fiecare ecran manual, apasă SW2 și verifică reluarea ciclului cu duratele configurate. | Trecut pe rc.1 |
| V-14 | REQ-14 | 3 | Verifică trei apăsări distincte pe SW1. Se parcurge un ciclu fără salturi sau comenzi duble. | Trecut pe rc.1 |
| V-15 | REQ-15 | 3 | Schimbă duratele și calibrarea separatorului, întrerupe alimentarea și repornește. După sincronizare verifică toate cele trei durate și calibrarea salvată. | Trecut pe rc.1 |
| V-16 | REQ-16 | 5 | Comută P10 prin ambele interfețe și repornește. Confirmările respectă setarea salvată. Alarma rămâne funcțională cu P10 oprit. | Parțial pe rc.1 |
| V-17 | REQ-17 | 1 | Verifică 5 martie → `5MA` (U1 stins, U2 = 5, U3 = M, U4 = A) și trecerea de la `9MA` la `10MA`. Verifică 14 ianuarie → `14IA`, 28 februarie → `28FE`, 15 martie → `15MA`, 30 aprilie → `30AP`, 15 mai → `15MY`, 15 iunie → `15IU`, 15 iulie → `15JL`. | Parțial pe rc.1, 25dE |
| V-18 | REQ-18 | 2 | Verifică trecerea de la `−9°C` la `−10C` și înapoi. Testează și −15, −1, 0, 9 și 10 °C. | Trecut pe placă, atelier rc.1 |
| V-19 | REQ-19 | 2 | Simulează 23,5 °C cu offset −0,1 °C. Rezultatul corectat este 23,4 °C și se afișează `23°C`. Întrerupe alimentarea și repetă proba după repornire, fără reconfigurare. | Trecut pe rc.1, valoare reală și caz simulat |
| V-20 | REQ-20 | 2 | Pentru valori corectate în °C, verifică 23,4 → `23°C`, 23,5 → `24°C`, −3,4 → `−3°C`, −3,5 → `−4°C`, −9,6 → `−10C` și −0,4 → `0°C` fără semn minus. | Trecut pe placă, atelier rc.1 |
| V-21 | REQ-21 | 6 | Modifică durata datei prin fiecare metodă. La ieșirea din meniu verifică selectarea manuală cu SW1 și reluarea modului automat cu SW2. | Trecut pe rc.2 |
| V-22 | REQ-22 | 6 | Verifică limitele incluse din [D27](CONFIGURATION.md) și respingerea valorilor din afara lor. Acceptă minim egal cu maxim și respinge perechile inversate. Setează durata datei la 8 s prin butoane și verifică valoarea după redeschiderea paginii web. Salvează 6 s din browser, redeschide meniul fizic și verifică valoarea. După repornire verifică 6 s prin ambele metode și cronometrează afișarea datei. | Parțial pe rc.2 |
| V-23 | REQ-23 | 6 | Numără 16 opțiuni web și 12 locale. Verifică fiecare pereche din REQ-23 și absența parolei salvate din răspunsurile HTTP. | Trecut pe rc.6 |
| V-24 | REQ-24 | 3 | Verifică intrarea cu SW1 + SW2 timp de 3 s, avansul și incrementarea. Verifică SW2 la 0,5 s și 3 s, trecerea maxim–minim, ON/OFF fără repetare și eliberarea fără pas în plus. Salvează prin SW1 timp de 3 s. Într-o a doua sesiune, după 30 s de inactivitate, modificările se anulează. | Parțial pe rc.3 |
| V-25 | REQ-25 | 3 | Verifică dacă meniul fizic exclude 0 s pentru ambele durate și interfața web respinge 0 s fără a modifica valorile salvate. Setează apoi fiecare durată la 1 s și verifică prezența ambelor ecrane în fiecare ciclu. | Trecut pe rc.3 |
| V-26 | REQ-26 | 5 | Simulează o săptămână pentru fiecare mod 0–5. Pe placă verifică 60 s de sonerie, amânare 5 minute peste miezul nopții și oprire fără redeclanșare în același minut. | Parțial pe rc.3 |
| V-27 | REQ-27 | 5 | Verifică U4 stins, aprins și amânat. Cu alarma amânată și Wi-Fi întrerupt, numără în 10 s câte 20 de cicluri U4 și 10 cicluri U2. | Trecut pe rc.3 |
| V-28 | REQ-28 | 4 | Pornește fără credențiale, apoi reconfigurează prin SW2 ținut 5 s. Parola greșită păstrează rețeaua precedentă. Datele valide se păstrează la repornire. | T4.03 anterior, nerepetat pe rc.3 |
| V-29 | REQ-29 | 6 | Dintr-o fereastră privată în LAN, salvează o durată fără cont. Verifică schimbarea în meniul local și absența parolei din răspuns. Restabilește valoarea. | Trecut pe rc.3 |
| V-30 | REQ-30 | 7 | Execută separat OTA-01…OTA-05 de mai jos. Verifică la fiecare pas versiunea activă și păstrarea datelor NVS. | Parțial, rezultate anterioare |
| V-31 | REQ-31 | 6 | Testează P11 prin ambele interfețe. Verifică reconectarea fără reintroducerea parolei, aceeași versiune, DHCP, ceas.local, P05–P08, 20/5/5 s, NTP 30 min și alarma oprită. | Trecut pe rc.6 |
| V-32 | REQ-32 | 4 | Verifică DHCP, respingerea unei adrese cu octet 256, un IP static liber după repornire și revenirea la DHCP. Testează DNS prin NTP cu nume de server. | Parțial pe rc.3 |
| V-33 | REQ-33 | 4 | Accesează pagina prin IP și ceas.local. Schimbă numele, repornește, verifică numele nou, apoi verifică revenirea la ceas.local după P11. | Parțial pe rc.3 |
| V-34 | REQ-34 | 6 | Verifică cele 16 câmpuri individual după REQ-34. Umbrește R22, modifică offsetul și simulează erori de senzori și de comunicație. Datele vechi trebuie marcate. | Trecut, rc.3 și imagini de test rc.4/rc.6 |
| V-35 | REQ-35 | 6 | Rulează separat cele 11 probe din REQ-35. Anulează o probă, închide browserul și simulează o eroare. Verifică oprirea ieșirilor temporare, reluarea modului anterior și setările după repornire. | Trecut pe rc.3 și atelier rc.4 |

## Scenarii OTA pe o placă de test

Pregătește o versiune validă anterioară și posibilitatea de recuperare. Execută numai operațiile autorizate, conform [SECURITY.md](SECURITY.md).

| Probă | Acțiune | Rezultat așteptat |
| --- | --- | --- |
| OTA-01 | Menține SW1 2 s, apoi anulează prin SW2. Repetă fără intervenție timp de 30 s. | Nicio scriere și nicio repornire |
| OTA-02 | Confirmă cu SW1 timp de 3 s o imagine validă. | Progres, donE, versiune nouă validată după autotest |
| OTA-03 | Testează separat țintă greșită, semnătură invalidă și transfer întrerupt. | Err și păstrarea versiunii curente |
| OTA-04 | Simulează eșecul autotestului și, separat, o repornire înainte de validare. | Versiunea validă anterioară revine și citește setările |
| OTA-05 | Pornește noua versiune fără NTP, cu autotest local reușit. | Absența internetului nu declanșează revenirea |

## Integrare și stabilitate

- I-01 · Editează aceeași setare simultan în meniu și browser. Verifică detectarea reviziei vechi.
- I-02 · Provoacă o alarmă în timpul unei probe Hardware Test și în timpul unei cereri OTA. Confirmă că apăsările pentru alarmă nu autorizează o actualizare.
- I-03 · În proba propusă de 24 h urmărește resetări, consum de memorie, răspuns la butoane, sincronizări, întreruperi Wi-Fi și revenirea senzorului. Înregistrează momentele și minimele măsurate.

## Verificarea mediului din etapa 0

### T0.01 · Director și MCP · 16.12.2026

- Rădăcina VS Code, directorul curent și `git rev-parse --show-toplevel` coincid cu `Ceas_ESP32`. La începutul verificării, `main` era curată la `dcca178`, cu 23 de fișiere versionate. Față de `docs-v0.4` diferă doar `AGENTS.md`.
- Procesul activ rulează `C:\Espressif\v6.0.3\esp-idf\tools\idf.py mcp-server` fără `-C`. Fișierul `tools/cmake/version.cmake` confirmă 6.0.3. Instalarea păstrează adaptările locale din `idf.py` și `mcp_ext.py`.
- Serverul oferă `build_project` și `clean_project` cu `project_dir`, `set_target` cu `target` și `project_dir`, `flash_project` cu `port` opțional și `project_dir`. Pentru `create_project`, `path` este directorul părinte, iar `name` este numele subdirectorului nou. Rădăcina existentă se păstrează.
- **Calea verificată local.** Am transmis `Ceas_ESP32` funcției `resolve_tool_project_dir` din sursa instalată. Înainte de inițializare, lipsește `CMakeLists.txt`, iar funcția respinge calea fără a încerca un alt director. `project://config` raportează că nu există proiect implicit valid.
- **Simulare locală.** Am repetat validarea cu linia `include($ENV{IDF_PATH}/tools/cmake/project.cmake)` furnizată în memorie în locul fișierului absent. Funcția a returnat exact rădăcina verificată. Simularea nu a creat fișiere și nu a lansat compilarea.
- **Înainte de prima compilare.** Resursele MCP de configurare și dispozitive nu primesc `project_dir`. În `tools/idf_py_actions/mcp_ext.py`, o cale explicită validată ajunge în argumentul `-C` al procesului copil. După crearea proiectului, am repetat verificarea pe fișierul CMake real, fără simulare. Funcția a returnat exact rădăcina Ceas_ESP32.

### T0.02 · Placă, port și consolă · 16.12.2026

- U11 din [schema KiCad](schematics/Ceas_ESP32%285%29.kicad_sch) este ESP32-C3 Mini. Ținta proiectului este `esp32c3`. [Proba anterioară](HARDWARE.md#placa-testată-cu-test2) a identificat 4 MiB Flash pe placa testată. În lipsa unei ținte specificate, `tools/cmake/targets.cmake` revine la `esp32`. În ESP-IDF v6.0.3, `components/esptool_py/Kconfig.projbuild` selectează implicit 2 MB. Verifică ținta și capacitatea efectivă în primul `sdkconfig`.
- `project://devices` și Windows enumeră COM3, COM4, COM5, COM6 și COM9. Windows identifică COM9 ca USB-Enhanced-SERIAL CH343 (`VID_1A86&PID_55D3`), în stare OK. Celelalte patru porturi sunt Bluetooth. Enumerarea identifică adaptorul USB fără a deschide portul.
- `components/esp_stdio/Kconfig` din instalarea locală selectează implicit UART0 la 115200 baud pentru ESP32-C3. Viteza de 460800 baud din proba anterioară privește scrierea în Flash. În `components/soc/esp32c3/include/soc/uart_pins.h`, RX este GPIO20 și TX este GPIO21. [Netlistul](schematics/Ceas_ESP32%285%29.net) confirmă că aceleași semnale ajung la J3.7 și J3.6. Evită utilizarea lor simultană pentru SPI și consolă.

### Prima compilare v0.0.1

**B-01 · 16.12.2026 · T0.01–T0.03.** Utilizatorul a confirmat placa de 4 MiB de pe COM9 și a aprobat inițializarea și compilarea. Înainte de inițializare nu existau `sdkconfig`, `sdkconfig.defaults`, `partitions.csv` sau `build/`. Am creat [sdkconfig.defaults](../sdkconfig.defaults), iar ESP-IDF a generat primul `sdkconfig`.

| Verificare | Rezultat |
| --- | --- |
| Argument transmis | Serverul `esp-idf-tools`, instrumentul `build_project`, parametrul `project_dir` cu valoarea `Ceas_ESP32` |
| Destinație observată | `project_path` din `build/project_description.json` este `Ceas_ESP32`. CMake a scris în `build/` sub aceeași rădăcină. Jurnalele noi din `build/log/` au sufixele `4820` pentru CMake și `14732` pentru Ninja. |
| Rezultat și durată | MCP a confirmat succesul. Ninja a terminat 525/525 pași. Apelul MCP a durat 168,484 s, inclusiv timpul de răspuns al serverului. |
| Aplicație și mediu | `Ceas_ESP32 v0.0.1`, ESP-IDF `v6.0.3-dirty` din instalarea locală v6.0.3 cu modificările existente. |
| Configurație efectivă | `sdkconfig` confirmă `esp32c3`, `4MB`, UART0 la 115200 baud. `flasher_args.json` confirmă ținta și capacitatea. Portul nu a fost deschis. |
| Diagnostic | 0 erori și 0 avertismente de compilare observate în cele patru jurnale. Kconfig a emis 11 note de depreciere pentru 4 locații din ESP-IDF, despre literalul hexazecimal `0` fără prefix `0x`. |
| Aplicație | `build/Ceas_ESP32.bin` are 124.128 octeți (`0x1E4E0`, 121,22 KiB). Ocupă 11,84% din partiția standard `factory` de 1 MiB. Rămân 924.448 octeți. |
| Bootloader | `build/bootloader/bootloader.bin` are 21.280 octeți (`0x5320`). Rămân 11.488 octeți până la tabela de la `0x8000`. |

Am verificat antetele ESP32-C3 și 4 MiB, digestul SHA-256 inclus în fiecare imagine, corespondența dintre descriptorul aplicației și fișierul ELF și suma MD5 din tabela de partiții. SHA-256 al întregului fișier `Ceas_ESP32.bin` la această compilare este `53ec16ee50eee5e81fae93e3a052dedc8c0639603ccb3a067fb510fc7665c375`.

În dezasamblarea ELF, primul apel din `app_main()` este `board_init()`. Acesta execută `gpio_set_level(2, 0)` înainte de `gpio_config()`. După succes, aplicația citește descriptorul și scrie versiunea în jurnal. Verificarea statică nu poate măsura starea GPIO2 în timpul resetării.

### Bugetul memoriei Flash

**T0.04 · Calcul pe baza primei compilări.** Tabela standard de la B-01 conținea `nvs` la `0x9000` (24 KiB), `phy_init` la `0xF000` (4 KiB) și `factory` la `0x10000` (1 MiB). La acea dată, `partitions.csv` încă nu exista.

Am verificat aritmetic [bugetul din arhitectură](ARCHITECTURE.md#tabela-de-partiții-pentru-4-mib). Din cei 4.096 KiB, primii 128 KiB acoperă bootloaderul și tabela (36 KiB), NVS (64 KiB), `nvs_keys` (4 KiB), `otadata` (8 KiB) și alinierea (16 KiB). Cele două sloturi de 1.984 KiB încep la `0x020000` și `0x210000`. Sunt aliniate la 64 KiB, fără suprapuneri, iar al doilea se termină la limita exclusivă `0x400000`.

Estimarea pentru imaginea B-01 a fost de 6,11% din fiecare slot, cu 1.907.488 octeți liberi. Recalculează spațiul după activarea semnării.

### Compilare cu două sloturi OTA

**B-01b · 16.12.2026 · T0.05–T0.06 · Trecut.** După aprobarea D16 am creat [partitions.csv](../partitions.csv) și am selectat tabela în [sdkconfig.defaults](../sdkconfig.defaults) și în `sdkconfig`. La compararea valorilor active s-au schimbat doar selecția `SINGLE_APP` → `CUSTOM` și numele efectiv al tabelei.

| Verificare | Rezultat |
| --- | --- |
| Apel MCP | `esp-idf-tools` · `build_project` · `project_dir` = `Ceas_ESP32` |
| Destinație | CMake a scris în `Ceas_ESP32/build`. Calea corespunde cu `project_path` din `project_description.json`. |
| Proiect și mediu | `Ceas_ESP32 v0.0.1`, ESP-IDF `v6.0.3-dirty` cu adaptările existente, `esp32c3`, Flash 4 MiB, UART0 la 115200 baud. |
| Durată și rezultat | Apelul MCP a durat 98,606 s și a confirmat succesul. Jurnalele `build/log/idf_py_stdout_output_11908` și `idf_py_stderr_output_11908` aparțin comenzii `ninja all`. |
| Diagnostic | 0 erori și 0 avertismente de compilare observate. 11 note de depreciere Kconfig în 4 locații din ESP-IDF pentru valoarea hexazecimală `0` fără prefix. |
| Tabelă | Ambele configurații generate selectează `partitions.csv` la `0x8000`. Binarul de 3.072 octeți este identic cu rezultatul generatorului ESP-IDF pentru CSV. Am verificat MD5, cele cinci intrări, alinierea, lipsa suprapunerilor și limita `0x400000`. |
| Bootloader | 21.280 octeți la `0x0`, cu 11.488 octeți disponibili până la tabelă. |
| Aplicație | 124.128 octeți (121,22 KiB). Imaginea încape în ambele sloturi de 2.031.616 octeți. Ocupă 6,11% dintr-un slot și lasă 1.907.488 octeți liberi. |
| Prima instalare | `flash_args` și `flasher_args.json` indică bootloaderul la `0x0`, tabela la `0x8000`, `ota_data_initial.bin` la `0x1A000` (8.192 octeți cu valoarea `0xFF`) și `Ceas_ESP32.bin` la `0x20000`. Slotul `ota_1` rămâne disponibil. |

Ultima linie Ninja a fost `[513/514] Completed 'bootloader'`. Am verificat cu `ninja -n` țintele `gen_project_binary` din ambele directoare de compilare și fișierele pentru tabelă și date OTA. Toate erau la zi. Am verificat marcajele de generare, antetele, digesturile imaginilor și corespondența aplicației cu ELF. În ELF, `board_init()` preîncarcă GPIO2 la LOW înainte de activarea ieșirii.

SHA-256 al noii imagini `Ceas_ESP32.bin` este `4a452d2a219844c18111ec7dfb40c4d1542ea547b08aca11a514e04f3d175761`. Versiunea și dimensiunea sunt aceleași ca la B-01. Pentru identificare folosește digestul sau adresa aplicației din manifest. Rezervarea `nvs_keys` cu marcajul `encrypted` lasă criptarea Flash și NVS dezactivate. Nu s-au testat actualizări OTA.

### Prima instalare pe COM9

**T0.07 · 16.12.2026 · Programare reușită.** Utilizatorul a confirmat că nu există date de păstrat și a autorizat programarea și monitorizarea serială pentru probă. Am verificat sursele, configurația, amprentele imaginilor B-01b și adaptorul CH343 pe COM9. ESP-IDF v6.0.3 a folosit imaginile existente.

Apelul MCP `flash_project` cu `project_dir` = `Ceas_ESP32` și `port` = `COM9` a durat 10,697 s. În `build/log`, jurnalele cu sufixul `10300` consemnează verificările Ninja și cele cu sufixul `16004` consemnează programarea. Esptool v5.7.0 a detectat ESP32-C3 QFN32 rev. v0.3, cristal 40 MHz, Flash XMC de 4 MiB. Scriere la 460800 baud, DIO, 80 MHz, 4 MB. Zero erori și zero avertismente observate.

| Imagine | Adresă | Octeți scriși | Verificare esptool |
| --- | --- | ---: | --- |
| `bootloader.bin` | `0x000000` | 21.280 | Hash confirmat |
| `partition-table.bin` | `0x008000` | 3.072 | Hash confirmat |
| `ota_data_initial.bin` | `0x01A000` | 8.192 | Hash confirmat |
| `Ceas_ESP32.bin` | `0x020000` | 124.128 | Hash confirmat |

Esptool a actualizat digestul bootloaderului la scriere și a resetat placa prin RTS la final. Intervalele de ștergere raportate pentru cele patru imagini nu includ `nvs` sau `nvs_keys`. Nu s-a executat `erase-flash`. Conținutul vechi al acestor regiuni rămâne necunoscut. Verifică inițializarea NVS la integrarea setărilor.

**B-02 · Pornirea aplicației.** Monitorizare separată pe COM9, UART0 la 115200 baud, 8N1. La resetarea comandată de monitor la 21:39:36, bootloaderul a încărcat aplicația de la `0x20000`. Au apărut `Ceas_ESP32 v0.0.1` și `Returned from app_main()`. Prefixul SHA-256 `30047ab27` din consolă coincide cu ELF din B-01b. În 16,12 s am numărat o singură pornire, fără erori, avertismente sau resetări repetate. Mesajul ROM `POWERON` a urmat resetării prin RTS. Proba la rece se consemnează separat.

- **Reconectare USB.** La 21:41:16,957, adaptorul a dispărut. Monitorul a redeschis COM9 la 21:41:20,649 fără resetare comandată. În cele 111,72 s următoare nu a primit niciun octet. La resetările capturate, mesajul versiunii a apărut după aproximativ 0,3 s. Este posibil ca la realimentare mesajul să fi precedat redeschiderea portului. Lipsa capturii nu stabilește rezultatul pornirii la rece.
- **A doua resetare.** La 21:43:32, după reconectare, am resetat placa prin RTS cu portul deja deschis. În 18,05 s am observat o singură pornire, tot din `0x20000`, aceeași versiune și același prefix ELF, fără erori, avertismente sau resetări repetate. Am închis COM9.
- **GPIO2 și BZ1.** În cele două capturi, `app_main()` a raportat versiunea după ce `board_init()` a configurat cu succes GPIO2 ca ieșire LOW. Utilizatorul a confirmat un singur bip scurt, apoi liniște. Nu a putut preciza momentul, deci nu atribuim bipul resetării sau realimentării. Nivelul pinului și durata impulsului nu au fost măsurate electric. [Schema](HARDWARE.md#placa-testată-cu-ceas_esp32) explică posibilitatea activării lui Q2 înainte de inițializare.

**B-02 · Prima încercare.** Versiunea, adresa și stabilitatea au fost confirmate la două resetări. Pierderea mesajului după întreruperea USB a motivat diagnosticul suplimentar din D18.

### Diagnostic la 5 secunde

**B-01c · 16.12.2026 · Compilare reușită.** [Aplicația](../main/app_main.c) păstrează mesajul imediat și programează un singur diagnostic la 5 s pe ceasul monoton. Am verificat în ELF ordinea apelurilor, inclusiv `board_init()` înainte de temporizator și `gpio_set_level(2, 0)` înainte de `gpio_config()`.

- MCP `build_project` cu `project_dir` = `Ceas_ESP32`, confirmat în jurnalul CMake. Apel de 35,824 s. Proiect `Ceas_ESP32 v0.0.1`, ESP-IDF `v6.0.3-dirty`, țintă `esp32c3`, Flash 4 MiB. Jurnalele cu sufixul `10016` conțin 0 erori, 0 avertismente și 8 note de depreciere Kconfig în 4 locații ESP-IDF.
- Imagine de 128.464 octeți, cu 4.336 mai mult decât B-01b. Ocupă 6,32% dintr-un slot și lasă liberi 1.903.152 octeți. Bootloaderul de 21.280 octeți, tabela de partiții, datele OTA inițiale și configurația au rămas neschimbate. Am verificat integritatea imaginilor și corespondența cu ELF. SHA-256 al aplicației este `caac76d51734d19ce2260045b02e719f9e75fec8573b430b5aa0d169dd5e30d9`. Prefixul ELF este `22f7eb7b6`.
- MCP `flash_project` cu același `project_dir` și `port` = `COM9` a reușit în 10,492 s. Jurnalele `8412` și `20556` confirmă verificarea dimensiunilor și programarea celor patru imagini la adresele D16, cu 4 verificări de integritate, 0 erori și 0 avertismente. Scriere la 460800 baud, fără ștergere integrală.

**B-02b · Pornire la rece · Trecut.** După programarea B-01c, monitorul separat a ascultat pasiv COM9 la 115200 baud, 8N1. La proba de realimentare, Windows a pierdut conexiunea la 21:54:45,510 și a redeschis portul la 21:54:47,771. Monitorul nu a comandat o resetare. La 21:54:52,615 a recepționat o singură dată linia următoare.

```text
I (5237) ceas: Diagnostic Ceas_ESP32 v0.0.1 | 5000 ms | ota_0 @ 0x20000
```

Valoarea `5000 ms` provine din `esp_timer_get_time()`. Prefixul `I (5237)` este marcajul jurnalului ESP-IDF. În 19,98 s de la redeschiderea portului nu am observat alte mesaje de pornire, erori sau avertismente. Am închis COM9 la 21:55:07. Prima verificare la rece, blocată de reconectarea USB, este păstrată în istoric. Rezultatul completează cele două probe prin resetare. Observația acustică de la B-02 rămâne separată de captura UART.

**Consola în VS Code · 16.12.2026.** La detectarea automată, extensia ESP-IDF a raportat acces refuzat pe COM9 și a încercat apoi patru porturi Bluetooth. După închiderea capturii de probă și indicarea pașilor pentru [selectarea manuală a COM9](../README.md#compilare-și-testare-pe-placă) din paleta de comenzi, utilizatorul a confirmat că monitorul serial funcționează.

### Monitorul v1.2

**M-01 · 16.12.2026 · Windows, Python 3.12.0.** Utilizatorul a observat o linie cu eroare și zero avertismente în terminal la B-01. Am reprodus rezultatul în v1.1. La linia 407 din `idf_py_stdout_output_14732`, pasul Ninja `[393/525]` conține numele `error.c.obj` din mbedTLS.

- Am recitit cele 824 de linii cu text din cele patru jurnale B-01. Monitorul v1.2 a afișat pasul 393 ca `[BUILD]`. Ambele procese au avut zero erori și zero avertismente, atât în modul normal, cât și cu `--verbose`.
- Am rulat `python -B -m unittest discover -s tests -p test_monitor_idf.py -v`. [Testele](../tests/test_monitor_idf.py) verifică 15 exemple în ambele moduri, inclusiv un avertisment din `error.c` și o eroare pe aceeași linie cu numele unui obiect.
- Am rulat `.\Monitor.cmd --demo` cu și fără `--verbose`. Compilarea și programarea simulate au avut fiecare zero erori și zero avertismente. Ultimul exemplu a produs exact o eroare și un avertisment, ambele simulate.

**M-02 · 16.12.2026 · Clasificarea esptool.** La recitirea jurnalului B-01b, `esptool v5.7.0` activa eronat eticheta `[FLASH]` în timpul generării imaginilor. Am reprodus cazul printr-un test automat, apoi am corectat regula în monitorul v1.2. Toate cele trei teste au trecut. Am recitit cele 1.600 de linii cu text din B-01 și B-01b în ambele moduri, cu zero erori, zero avertismente și fără etichete `[FLASH]`. Demonstrația a recunoscut programarea simulată în ambele moduri.

**M-03 · 16.12.2026 · Programarea reală.** Utilizatorul a observat antetul v1.2. Procesul monitorului a pornit la 21:34:01, după ultima modificare a scriptului. La recitirea jurnalelor, v1.2 a clasificat corect `ninja all` și `ninja flash` și a numărat patru segmente verificate, zero erori și zero avertismente.

## Coada de cadre

**B-01d · 16.12.2026 · T1.01 · Compilare reușită.** Din versiunea de bază `8dac721` (`v0.0.1`), am construit `v0.1.0-dev.1` cu `esp-idf-tools.build_project` și `project_dir` egal cu `Ceas_ESP32`. Directorul din `build/project_description.json` coincide. Ținta este `esp32c3`, ESP-IDF v6.0.3 cu modificările locale existente, Flash 4 MiB, UART0 la 115200 baud. Apelul MCP a durat 38,165 s.

- Jurnalele `idf_py_stdout_output_10348` și `idf_py_stderr_output_10348` au indicat 0 erori și 0 avertismente de compilare. Cele 8 note Kconfig de depreciere provin din 4 locații din ESP-IDF.
- Aplicația are 130.000 octeți, cu 1.536 peste B-01c. Ocupă 6,40% din fiecare slot, cu 1.901.616 octeți disponibili. Bootloaderul are 21.280 octeți. Tabela și configurațiile au rămas neschimbate.
- SHA-256 al aplicației este `174eb944c37936bdeb3eb21f0121aff8693a3c600ef9673e881e20d9a989561a`. Prefixul SHA-256 al ELF este `9b4f36c23`.

**T1.01 · SIM · Trecut.** În QEMU pentru ESP32-C3, imaginea normală a pornit din `ota_0` la `0x20000`. În 8 s am observat o primire a cadrului de 16 octeți și un singur diagnostic la 5001 ms, fără erori sau resetări repetate.

[Proba separată](../tests/test_frame_queue.c) folosește aceleași task-uri și aceeași coadă FreeRTOS. La legare, codul de test interceptează trimiterea inițială din `control_task` și adaugă două scrieri înainte să fie planificat `io_task`. Coada are o singură poziție. Receptorul a văzut exclusiv ultimul cadru, inclusiv cele patru modele, intensitatea 15, separatorul la 73%, buzzerul și termenul de 5.000.000.000 µs. O copie a stării a păstrat cadrul valid la intensitatea 16 sau PWM 101%. Buzzerul logic s-a oprit la termen și a rămas oprit la un cadru întârziat.

Pentru repetare, după o compilare MCP actualizată cu Ninja pe Windows, rulează `python -B tests/simulate_frames.py` din rădăcina proiectului. [Scriptul](../tests/simulate_frames.py) folosește instrumentele ESP-IDF și QEMU RISC-V. Creează în directorul temporar o imagine separată de test și o memorie Flash virtuală de 4 MiB. Verifică jurnalul timp de 8 s. Ieșirile fizice, timpii electrici și rezervele de stivă rămân de măsurat pe placă. Nu s-a programat placa și nu s-a accesat portul serial.

**IntelliSense · D19.** Extensia C/C++ semnala cinci probleme de includere. Antetele `esp_err.h`, `esp_app_desc.h` și `esp_log.h` erau prezente în căile compilatorului. După configurarea locală și regenerarea bazei `build/compile_commands.json`, toate cele cinci surse C ale proiectului au trecut verificarea GCC cu `-fsyntax-only -Werror` folosind argumentele lor. Afișarea în panoul Problems rămâne de confirmat în VS Code. Cele trei teste Python ale monitorului v1.2 au trecut.

## Magistrala de afișaj

**B-01e · 17.12.2026 · T1.02 · Compilare reușită.** `esp-idf-tools.build_project` a primit explicit `project_dir` egal cu `Ceas_ESP32`. Acesta este și proiectul implicit raportat acum de MCP. `project://config`, CMake și `build/project_description.json` indică proiectul corect. ESP-IDF v6.0.3 cu modificările existente, țintă `esp32c3`, Flash 4 MiB, UART0 la 115200 baud. Duratele sunt ale apelurilor MCP.

| Variantă v0.1.0-dev.2 | Jurnale idf_py, sufix | Durată | Aplicație | Erori / avertismente de compilare | Note de depreciere Kconfig |
| --- | --- | ---: | ---: | --- | --- |
| Integrare driver I²C | 9696 | 117,506 s | 149.232 octeți | 0 / 0 | 11 apariții în 4 locații |
| Limitarea reîncercărilor | 21492 | 14,966 s | 149.264 octeți | 0 / 0 | 4 apariții în 4 locații |

- Imaginea finală ocupă 7,35% dintr-un slot și lasă 1.882.352 octeți disponibili. SHA-256 al aplicației este `f0fe59f36b358373e4367f4e7e48867bc3b2a412fafaaacc79519e99197e4c4d`. Prefixul SHA-256 al ELF este `02e48bd54`. Bootloaderul de 21.280 octeți și tabela generată au rămas identice cu cele de la T1.01.
- [D21](DECISIONS.md) · ESP-IDF a adăugat în `sdkconfig` opțiunea activă `CONFIG_I2C_MASTER_ISR_HANDLER_IN_IRAM` și patru opțiuni dezactivate, `CONFIG_I2C_ISR_IRAM_SAFE`, `CONFIG_I2C_ENABLE_DEBUG_LOG`, `CONFIG_RINGBUF_IN_IRAM` și `CONFIG_RINGBUF_PLACE_ISR_FUNCTIONS_INTO_FLASH`. Ultimele două provin din dependența `esp_ringbuf`. Comparația configurației a confirmat păstrarea tuturor valorilor anterioare. `sdkconfig.defaults` și `partitions.csv` sunt neschimbate.
- Toate cele șase surse C au trecut verificarea de sintaxă cu `-Werror` și comenzile generate de compilare. Toate cele trei teste ale monitorului v1.2 au trecut.

**T1.02 · SIM · Trecut.** După compilare, execută `python -B tests/simulate_frames.py` din proiect. [Testul de magistrală](../tests/test_display_bus.c) rulează în QEMU cu task-urile FreeRTOS ale aplicației. Interceptează apelurile driverului I²C și injectează timpul verificărilor. Testul de cadre T1.01 rulează în aceeași imagine temporară.

1. Preîncărcarea OE la 1 și configurarea ieșirii preced deschiderea magistralei. Se verifică SDA, SCL și dezactivarea polarizării interne suplimentare a ESP32-C3. Lipsa unui controler disponibil la inițializare este separată de opt NACK pe o magistrală funcțională.
2. După ACK la `0x70` am simulat timeout la adresa următoare. Rezultatul parțial a fost ignorat. În timpul așteptării de 40 ms, `control_task` a continuat să ruleze. S-a simulat apoi o resetare I²C eșuată și una reușită.
3. Un răspuns stabil a fost raportat din nou la 5 s. Două răspunsuri simultane la `0x71` și `0x77` au fost enumerate fără alegerea automată a unuia. După trei timeout-uri consecutive, nu a existat nicio sondare în următoarele 5 s. Revenirea la `0x73` a fost detectată. Toate aceste adrese sunt simulate.

**Imagine normală în QEMU, fără U7 emulat.** La prima rulare, driverul a raportat 9 timeout-uri în 9 s. După limitarea încercărilor, în 9 s s-au observat 4 erori de timeout la nivelul driverului și 2 avertismente ale aplicației. Primul cadru a ajuns la `io_task`, iar diagnosticul de pornire a indicat 5001 ms și `ota_0` la `0x20000`. Nicio repornire repetată. Această probă verifică funcționarea în prezența erorilor. Nu stabilește starea electrică a montajului.

**T1.03 · PLACĂ · Trecut.** La 17.12.2026 utilizatorul a confirmat printr-un test cu alt firmware că HT16K33 răspunde la `0x70`. Rezultă A2/A1/A0 = `000`, cu JP2/JP1/JP3 deschise conform [schemei](HARDWARE.md#alimentare-și-periferice). Pozițiile sunt deduse, fără inspecție vizuală raportată. Scanarea de atelier a confirmat 0x70 pe aceeași placă.

## Codificarea segmentelor

**B-01f · 17.12.2026 · T1.04 · Trecut.** Apelul MCP `build_project` pentru `Ceas_ESP32`, ESP-IDF v6.0.3 cu modificările locale existente, esp32c3, v0.1.0-dev.3 a durat 36,541 s. Jurnalele 18496 indică 0 erori, 0 avertismente și 8 note de depreciere Kconfig în 4 locații. Aplicație 149.376 octeți, 112 în plus față de B-01e. Bootloader 21.280 octeți.

**T1.05 · SIM · Trecut.** `python -B tests/simulate_frames.py` a verificat în QEMU cele 256 de modele pentru fiecare poziție, folosind măștile individuale ROW3–ROW10 drept referință. Pe U1 la 0x06/0x07, cifra 8 a produs `F8 03`, iar punctul singur `00 04`. S-au verificat inclusiv octeții neutilizați, cadrul mixt și păstrarea imaginii la un cadru invalid. T1.01, T1.02 și cele trei teste ale monitorului au trecut. Modelele de atelier se află doar în imaginea temporară. Fără scriere fizică în U7 sau programare. T1.03 și T1.06 rămân deschise.

## Atelier T1.06

17.12.2026 · Ceas_ESP32 v0.1.0-dev.3 · ESP32-C3 · ESP-IDF v6.0.3. Verificarea incrementală cu MCP în `Ceas_ESP32` a durat 3,895 s, jurnal 13524, 0 erori, 0 avertismente. Aplicația normală are 149.376 octeți și păstrează suma B-01f.

După compilarea MCP, `python -B tests/build_workshop.py` leagă [proba](../tests/workshop.c) în locul pornirii task-urilor normale, păstrând inițializarea GPIO2. [Scriptul](../tests/build_workshop.py) generează separat `build-workshop/Ceas_ESP32-v0.1.0-dev.3-atelier.bin` și ELF. Imaginea are 152.672 octeți, SHA-256 `a6439019947764636d799ac9142685584d36cb4d161d1c0ef8ff21e850c15af6`. Comanda obișnuită de programare a proiectului selectează imaginea normală.

**SIM · Trecut.** [Testul QEMU](../tests/test_workshop.c) verifică lipsa răspunsului, două adrese active, timeout în scanare, timeout la scriere și secvența completă cu temporizări accelerate. Imaginea de atelier fără simularea driverului s-a oprit în QEMU la timeout fără U7. Cele trei linii de eroare corespund aceleiași erori propagate. Probele T1.01, T1.02, T1.05 și cele trei teste Python ale monitorului au trecut.

**PLACĂ · 17.12.2026 · Trecut.** ESP32-C3 rev. v0.3, 4 MiB, COM9. Tabela coincide. Selectorul OTA diferă de imaginea inițială goală, cu secvența 1 validă pentru ota_0. Am păstrat selectorul și am scris cu esptool doar aplicația de atelier la 0x20000, 152.672 octeți în 2,6 s la 460800 baud. Hash verificat. Captura separată la 115200 baud a confirmat ota_0, ACK unic 0x70, cele 32 de comenzi la 1 s, literele la 37269 ms și stingerea la 42269 ms. Fără erori seriale, COM9 închis.

Utilizatorul a confirmat global proba vizuală prin „a fost bine”. Modelele testate au fost M aproximat prin n (`0x54`), Y (`0x6E`) și J (`0x1E`). Nu s-au raportat defecte sau observații separate pentru fiecare literă.

După 5 s, se cere un singur ACK la 0x70 în intervalul 0x70–0x77. Urmărește la intensitate minimă U1 până la U4, fiecare cu a, b, c, d, e, f, g, dp câte o secundă. Apoi timp de 5 s apar M aproximat prin n, Y, J și U4 stins. Verifică lizibilitatea, pozițiile și stingerea finală. Secvența se repetă la fiecare resetare cât timp rămâne instalată imaginea de atelier.

## Animație și formatare

17 decembrie 2026 · v0.1.0-dev.4 · ESP32-C3 · ESP-IDF v6.0.3. Compilarea MCP a durat 45,393 s. Imagine de 154.128 octeți, fără erori sau avertismente la compilare.

- `python -B tests/simulate_frames.py` a trecut în QEMU. T1.08 verifică două rotații, 4:23, 7:05, 10:00, 23:59 → 0:00, 5MA, 9MA → 10MA, toate lunile, 10 cicluri logice ale separatorului și punctul U2 offline. T1.02 verifică și reinițializarea la 0x70 după un timeout de scriere.
- Pornirea normală în QEMU fără U7 a produs 4 erori de timeout și 2 avertismente în 11,39 s. Diagnostic la 5002 ms, fără repornire. Cele 3 teste ale monitorului au trecut.
- T1.09 rămâne de verificat pe placă. GPIO5 nu este comandat în această versiune.

## Separator T1.09

17 decembrie 2026 · J3 liber confirmat de utilizator. MCP a recompilat Ceas_ESP32 v0.1.0-dev.4 pentru ESP32-C3 cu ESP-IDF v6.0.3 în 44,726 s. Zero erori și avertismente. Singura secțiune adăugată în sdkconfig este LEDC cu CONFIG_LEDC_CTRL_FUNC_IN_IRAM dezactivat. Imaginea normală de 154.128 octeți a rămas identică.

1. După compilare, `python -B tests/build_workshop.py --separator` verifică secvența în QEMU și generează separat `build-workshop/Ceas_ESP32-v0.1.0-dev.4-separator.bin` (165.392 octeți, SHA-256 `5e3d32626d2cd7d6824d9d839c0e94ff74b05c663270eea5b4dff891c67822d6`).
2. QEMU a verificat task-urile, cele opt cadre cu puncte, ora 7:05 și 20 de tranziții PWM până la revenirea la U1. Toleranța simulării este de 100 ms. LEDC și afișajul sunt simulate. ELF pentru placă include driverele reale.
3. 17 decembrie 2026 · Programare reușită prin esptool v5.7.0 pe COM9 la 460800 baud, ESP32-C3 v0.3 cu 4 MiB. Doar aplicația la 0x20000, hash verificat, reset prin RTS. Fără monitorizare serială.
4. Procedura vizuală. Păstrează J3 liber. Urmărește două rotații U1–U4 în 2 s, câte un punct, cu segmentele a–g și D1/D2 stinse. Apoi timp de 10 s apare 7:05 cu U1 gol și D1/D2 clipind simultan de 10 ori (500 ms aprins la aproximativ 5%, 500 ms stins). Secvența se repetă.

**T1.09 · Trecut.** La 17 decembrie 2026 utilizatorul a confirmat global proba vizuală pe placa cu imaginea separată v0.1.0-dev.4. Nu s-au raportat măsurători ale temporizării sau o verificare distinctă la lumină redusă. Aceasta din urmă rămâne pentru T2.06.

## DS18B20

18 decembrie 2026 · T2.01 · v0.2.0-dev.1 · ESP32-C3, ESP-IDF v6.0.3. Apel MCP 54,592 s, 155.520 octeți, fără erori sau avertismente de compilare. Jurnalul 6108 conține note Kconfig.

`python -B tests/simulate_frames.py` a trecut în QEMU. [Probele](../tests/test_temperature.c) înlocuiesc magistrala 1-Wire și verifică 401/16 °C, CRC corupt, conversie neterminată, trei eșecuri consecutive la 10 s și revenirea la −162/16 °C. Timpul este injectat pentru aceste cazuri. Task-urile reale transmit prima probă negativă prin coadă până în jurnal. Regresiile T1.01, T1.02, T1.05 și T1.08 au trecut.

Pe placă rămâne imaginea T1.09. Verifică ulterior GPIO3, prezența U12 și valoarea măsurată. La T2.04 verifică deconectarea și revenirea. Driverul așteaptă minimum 750 ms de la lansarea etapei de conversie și programează următoarea conversie la 10 s după rezultat.

## Formatarea temperaturii

18 decembrie 2026 · T2.02 și T2.03 · v0.2.0-dev.2 · ESP32-C3, ESP-IDF v6.0.3. Apel MCP 43,117 s, aplicație 155.904 octeți. Jurnal 4568 fără erori sau avertismente de compilare.

`python -B tests/simulate_frames.py` a trecut. QEMU a verificat cei patru octeți pentru ±3,5 → ±4, −0,4 → 0, −9,6 → −10C, −9,4 → −9°C, 23,5 cu offset −0,1 → 23°C și fără offset → 24°C, 9,4375 + 0,1 → 10°C, 99,4 → 99°C, 99,5 → 100° și 125 → 125°. O probă invalidă înlocuiește pagina cu Err. Pregătirea paginii nu publică un cadru activ.

Corecția normală este zero până la integrarea setărilor. Persistența NVS, afișarea fizică și T2.04 rămân de verificat. Placa a rămas pe T1.09.

## Proba T2.04

18 decembrie 2026 · v0.2.0-dev.2 · ESP32-C3 · ESP-IDF v6.0.3. După compilarea MCP, `python -B tests/build_workshop.py --temperature` generează `build-workshop/Ceas_ESP32-v0.2.0-dev.2-temperatura.bin`. Imaginea are 167.552 octeți, SHA-256 `fe5deb87846732f9deb0370a03e16c0a46b5adeb5e5a59aedb41560d4e9b1b70`. Verificarea esptool a trecut. ELF conține driverele reale 1-Wire, I²C și LEDC.

**QEMU trecut.** În șase cicluri s-au verificat 25°C, patru pagini Err și revenirea la −10C. După prima absență simulată, trei reîncercări au avut intervale între 10 și 10,2 s. Ora a trecut de la 7:05 la 7:06 și data 5MA a rămas disponibilă. Regresia T1.09 a trecut separat.

**Programare reușită la 18 decembrie 2026.** După eliberarea COM9, esptool a scris doar aplicația T2.04 la 0x20000 pe ESP32-C3 v0.3, a verificat hash-ul și a resetat placa. Fără monitorizare serială. Utilizatorul a confirmat funcționarea cu senzorul conectat. J3 trebuie să rămână liber. Ciclul de test este oră 2 s, dată 2 s, temperatură 6 s. Înainte de proba de absență verifică dacă montajul permite izolarea senzorului în siguranță. Urmărește Err numai la temperatură, trei reîncercări la 10 s în jurnal și revenirea după reconectare fără resetare. Accesul serial necesită acord separat. Selecția SW1 rămâne pentru etapa 3.

## Absența simulată

18 decembrie 2026 · U12 este lipit direct pe placă, conform utilizatorului. Lasă senzorul conectat. Pentru proba separată rulează după compilare `python -B tests/build_workshop.py --fault`. În meniul de programare alege varianta cu absență simulată. Imaginea `Ceas_ESP32-v0.2.0-dev.2-absenta.bin` are SHA-256 `15a0c76c466e156711763e0d64289f7351fd2cb2526f6ab898265d68bebedf87`.

QEMU a trecut. După prima citire, patru operații de reset 1-Wire raportează absența senzorului. Cele trei intervale de reîncercare au fost între 10 și 10,2 s. Ora și data au continuat să apară. Pagina temperaturii a afișat Err în patru cicluri, apoi din nou o valoare validă. Verificarea locală a validat toate trei imaginile. ELF pentru placă păstrează driverul 1-Wire real.

**Proba pe placă cu absență simulată a trecut.** La 18 decembrie 2026 utilizatorul a confirmat programarea și funcționarea variantei cu patru erori simulate și revenire la temperatura reală. Secvența se execută o singură dată la fiecare pornire. Intervalele au fost verificate în QEMU. Nu avem măsurători separate pe placă. U12 a rămas conectat, deci deconectarea electrică rămâne neverificată.

## Alegerea imaginii în VS Code

18 decembrie 2026 · JSON valid. `python -B tests/flash_image.py --check` a validat imaginile normală și T2.04. Cu subprocess simulat s-au verificat anularea, alegerea ambelor imagini, portul implicit și cel alternativ și adresa 0x20000. Lansarea din interfața VS Code și programarea prin noua sarcină rămân neverificate.

## Luminozitate automată

18 decembrie 2026 · T2.05 · Ceas_ESP32 v0.2.0-dev.3, ESP32-C3, ESP-IDF v6.0.3. Prima compilare MCP a eșuat după 46,548 s din cauza antetului privat board_pins.h. După expunerea pinului prin board_separator_pin(), apelul a durat 19,092 s. Jurnal 1856, 0 erori, 0 avertismente, 177.696 octeți. Numai secțiunea ADC a fost adăugată în sdkconfig.

- ADC1 canal 0, 12 biți, atenuare 12 dB. Perioadă nominală 100 ms. Media folosește până la zece citiri. La eroare se păstrează nivelurile și se reia filtrarea cu prima probă validă.
- Parametri inițiali de verificat pe placă. Interval brut 64–4031, histerezis de 32 de unități. Cifrele folosesc o curbă liniară 0–15 și separatorul o curbă pătratică 5–100% în faza aprinsă.
- QEMU a trecut după izolarea probei simulate de temperatură de coada comună. `tests/simulate_frames.py` a verificat media, eroarea ADC, revenirea, monotonia pe toate cele 4096 de intrări, limitele, schimbarea calibrării separatorului și stingerea lui. Regresia T1.09 a trecut cu ADC simulat la zero. `tests/flash_image.py --check` a validat ambele imagini curente.
- Fără programare sau acces serial. T2.06 rămâne deschisă. Imaginea de regresie T1.09 permite observarea reacției la lumină, dar nu schimbă independent calibrarea.

## Proba T2.06

18 decembrie 2026 · Ceas_ESP32 v0.2.0-dev.3 · ESP32-C3 · ESP-IDF v6.0.3. După compilarea MCP, `python -B tests/build_workshop.py --light` generează `build-workshop/Ceas_ESP32-v0.2.0-dev.3-lumina.bin` (178.224 octeți, SHA-256 `c3ec4615cc9b1ef9c4e4cef47737997114993b0f121e08e0859153b0c818d833`). Verificarea locală a imaginilor a trecut.

QEMU a trecut după corectarea rotunjirii timpului în test. La ADC 2048 cifrele au rămas la nivelul 8 când separatorul a trecut de la 5% la 100%. În modul automat s-au verificat nivelurile 8/29%, 0/5%, 15/100% și revenirea la 8/29%. Avertismentul DS18B20 din simularea fără U12 nu validează senzorul fizic.

Proba fizică este în așteptare. Păstrează J3 liber. În sarcina de programare alege **T2.06 - luminozitate automata**. Ciclul de 30 s se repetă.

1. La 12:34 menține lumina constantă. D1 și D2 trebuie să clipească simultan o dată pe secundă, 5 s la 5% și 5 s la 100%, fără schimbarea vizibilă a intensității cifrelor.
2. La 12:35 ai 20 s pentru a acoperi R22, a-l ilumina și a reveni la lumina inițială. Așteaptă câteva secunde după fiecare schimbare. Verifică separat cifrele și separatorul în faza aprinsă.

## Calibrare interior

18 decembrie 2026 · T2.06 dev.3. Utilizatorul a observat cifre slabe sub bec, puternice la lanternă și D1/D2 stinse inclusiv în etapa de 100%. Citirea pasivă autorizată timp de 35 s pe COM9 la 115200 baud a arătat frecvent medii ADC 363–364, nivel 1 și țintă automată 5%. Comanda de 100% a apărut în jurnal. Aceste mesaje indicau ținta, fără măsurarea ieșirii. Port închis.

ESP-IDF v6.0.3 cere serviciul fade pentru ledc_set_duty_and_update. Aplicația nu îl instala și dezactiva ieșirea la prima eroare. Simularea veche accepta necondiționat apelul. Versiunea dev.4 folosește ledc_set_duty și ledc_update_duty din io_task. Testul verifică ordinea apelurilor. ADC 364 corespunde la 60% din scara de calcul, cu histerezis de 12 în zona inferioară și 32 în zona superioară. Capetele rămân 64 și 4031.

MCP ESP32-C3, 39,622 s, 176.768 octeți, fără erori sau avertismente de compilare. Regresiile și QEMU T2.06 au trecut. La ADC 363, cifrele au nivelul 9 și separatorul în faza aprinsă are ținta automată 39%. Imaginea Ceas_ESP32-v0.2.0-dev.4-lumina.bin are 177.296 octeți. SHA-256 `11bc83d534c027adc8fc43248cf328a99f0516fe4a3e0f7f9aa0672c05ec68ab`.

Pe placă rămâne de confirmat clipirea la 12:34 cu 5% apoi 100% și confortul la 12:35 sub același bec, la umbrire și la iluminare. Păstrează J3 liber.

## Reglaj D1-D2

18 decembrie 2026 · T2.06 v0.2.0-dev.5 · ESP32-C3, ESP-IDF v6.0.3. Utilizatorul a cerut D1/D2 mai slabe la ambele extreme și cifre mai luminoase în lumină puternică. D25 schimbă valorile implicite. P05/P06 rămân 0 și 15.

MCP 37,345 s, 176.848 octeți. După actualizarea unei aserțiuni care presupunea minimul de 5%, regresiile și QEMU T2.06 au trecut. La ADC 363 se obțin nivelul 9 și PWM 19%, la 2048 nivelul 15 și PWM 32%, iar la 4095 nivelul 15 și PWM 50%. Imaginea de test verificată are 177.376 octeți.

Pe placă, selectează T2.06 v0.2.0-dev.5. Păstrează J3 liber. La 12:34 urmărește câte 5 s separatorul la 2% și la 50% cu lumină constantă. La 12:35 acoperă R22 și apoi iluminează-l progresiv în intervalul de 20 s. Confirmă lizibilitatea ambelor LED-uri și a cifrelor. Proba este în așteptare.

## Cifre la bec

18 decembrie 2026 · T2.06 v0.2.0-dev.6 · ESP32-C3, ESP-IDF v6.0.3. Compilare MCP în 38,036 s, 176.896 octeți, fără erori sau avertismente. Regresiile și QEMU T2.06 au trecut. La ADC 363, nivelul cifrelor este 12 din 15, iar ținta automată D1/D2 este 19%. Compararea curbelor pe 4096 de intrări arată că separatorul rămâne identic. Nivelurile cifrelor nu se schimbă până la ADC 164 inclusiv și de la ADC 2048 în sus.

Imaginea de probă verificată local este `Ceas_ESP32-v0.2.0-dev.6-lumina.bin` (177.424 octeți). La 18 decembrie 2026 utilizatorul a confirmat că luminozitatea cifrelor sub bec este potrivită. Păstrăm reglajul. Confirmarea privește aspectul vizual. Valorile ADC și PWM nu au fost recitite la această probă.

**T2.06 · Trecut.** La 12:34 utilizatorul a confirmat că după 5 s separatorul își schimbă intensitatea, iar cifrele păstrează aceeași luminozitate. J3 a fost confirmat liber. Probele anterioare de umbrire și iluminare au stat la baza calibrării.

## Nivelul 14

18 decembrie 2026 · T2.06 v0.2.0-dev.7. La cererea utilizatorului am crescut luminozitatea cifrelor sub bec. ESP32-C3, ESP-IDF v6.0.3, apel MCP 37,119 s, fără erori sau avertismente. Aplicație normală 176.896 octeți, probă 177.424 octeți. Regresiile și QEMU T2.06 au trecut. La ADC 363, cifrele au nivelul 14, iar separatorul rămâne la 19% în faza aprinsă automată. Utilizatorul a confirmat vizual că luminozitatea cifrelor sub bec este potrivită. Păstrăm acest reglaj.

## Ciclul automat

18 decembrie 2026 · T3.01–T3.02 · v0.3.0-dev.1, ESP32-C3, ESP-IDF v6.0.3. MCP 37,242 s, 177.152 octeți. Fără erori sau avertismente în jurnalul 2424.

[Proba cu timp injectat](../tests/test_pages.c) a trecut în QEMU prin `python -B tests/simulate_frames.py`. Verifică ultima microsecundă și prima microsecundă de la fiecare schimbare în două cicluri de 20/5/5 s, unul de 20/8/5 s și cicluri de 1/1/1 s. Duratele nule sunt respinse fără schimbarea configurației. O întârziere de 1.000 de cicluri nu mută faza.

Fiecare pagină manuală a rămas selectată timp de 61 s simulate. Au fost verificate schimbarea minutului și a datei, Err și revenirea temperaturii, revenirea la oră în automat și animația când timpul devine necunoscut. Regresiile T1.01, T1.02, T1.05, T1.08, T2.01, T2.03 și T2.05 au trecut. Variantele de atelier pentru separator, lumină și temperatură au fost verificate la legare. Fără programare sau acces serial. Butoanele fizice și NTP rămân de integrat.

## Gesturi SW1 și SW2

18 decembrie 2026 · T3.04, v0.3.0-dev.2, ESP32-C3, ESP-IDF v6.0.3. Apel MCP 52,243 s, 178.320 octeți, fără erori sau avertismente. [Testele cu contacte simulate](../tests/test_buttons.c) au trecut prin `python -B tests/simulate_frames.py`, împreună cu regresiile.

S-au verificat filtrarea de 30 ms, apăsările scurte, prima pagină manuală din fiecare pagină automată, revenirea la automat, SW2 singur 5 s, combinația 3 s, salvarea ca eveniment, repetarea la 5 și 20 pași/s și comutarea unică ON/OFF. Eliberarea după gesturile lungi nu a generat comenzi scurte.

Pe placă nu s-au testat contactele. Înainte de sincronizare se păstrează animația. Gesturile de meniu și Wi-Fi produc numai mesaje în jurnal. La T3.05 verifică revenirea la minim după maxim și omiterea P15–P21 în afara modului 5. Verifică respingerea unei selecții fără zile în modul 5 și P10 implicit OFF.

## Alarmă T5.02–T5.04

20 decembrie 2026 · Firmware v0.5.0-dev.1 · Ceas_ESP32, ESP32-C3, ESP-IDF v6.0.3-dirty.

- MCP a compilat cu succes în 96,589 s (durata apelului). Imaginea are 1.006.912 octeți. Jurnalele 21076 conțin 0 erori și 0 avertismente de compilare, plus patru notificări de depreciere Kconfig din ESP-IDF.
- `python -B tests/simulate_frames.py` a trecut toate probele existente și `SIM T5.04 OK`. Sunt verificate modurile 0–5 pentru o săptămână, minutul omis, repetarea unei apariții, corecția înapoi, reprogramarea, amânarea peste miezul nopții și expirarea la 60 s. Sunt verificate migrarea NVS v1, marcajul persistent, dezactivarea modului unic și comenzile SW1/SW2, U4, U2 și alternanța cifrelor în model.
- `python -B tests/flash_image.py --check` a trecut pentru imaginea normală.
- T5.05–T5.06, probă fizică parțială confirmată de utilizator: alarma a sunat la ora programată, SW1 a oprit soneria și a amânat-o cu 5 minute, apoi alarma a sunat din nou, iar SW2 a oprit-o. Verdict: declanșare, amânare și oprire manuală reușite.
- T5.05, a doua probă fizică, cu Wi-Fi conectat: utilizatorul confirmă clipirea cifrelor, sunetul intermitent și oprirea automată după 60 s. Proba cu P10 OFF și Wi-Fi întrerupt după sincronizare este amânată la cererea utilizatorului. Frecvențele exacte au fost verificate în modelul QEMU.
- T5.06, probă fizică: utilizatorul confirmă U4 stins pentru alarma dezactivată, aprins continuu pentru alarma activată, intermitent pentru alarma amânată și păstrarea programării după repornire. Verificarea simultană U2/U4 cu Wi-Fi întrerupt rămâne deschisă.
- P10 ON: utilizatorul confirmă că se aud bipurile de confirmare la apăsarea butoanelor. Durata exactă a impulsurilor, confirmările la intrare/salvare și repetarea silențioasă nu au fost măsurate pe placă.
- Proba fizică a suspendării meniului în timpul alarmei și a revenirii cu editările păstrate este amânată la cererea utilizatorului.

## Configurare web T6.01

20 decembrie 2026 · Firmware v0.6.0-dev.1 · Ceas_ESP32, ESP32-C3, ESP-IDF v6.0.3-dirty.

- MCP a compilat în 58,360 s (durata apelului), imagine de 1.014.288 octeți, jurnal 22084 cu 0 erori și 0 avertismente de compilare, patru notificări Kconfig de depreciere.
- QEMU a trecut regresiile anterioare și `SIM T6.01 INPUT OK`. Decodarea respinge revizii prea mari, valori în afara limitelor, perechi minim/maxim inverse, P11 nenul, lipsa zilelor în modul 5 și câmpuri lipsă sau suplimentare.
- Node a verificat sintaxa ambelor pagini LAN. Formularul ceasului, cu DOM și răspunsuri simulate, a validat limitele, codificarea valorilor (inclusiv corecția în zecimi), tokenul, revizia și confirmarea salvării. `tests/flash_image.py --check` a trecut.
- Inspecția codului confirmă că `/clock` și GET `/settings` folosesc accesul LAN fără cont. POST `/settings` verifică Host, Origin, token, tipul și lungimea conținutului. Valorile publice sunt singurele date de configurare incluse în răspuns. Credențialele sunt gestionate în portalul AP existent.
- T6.02, probă fizică: utilizatorul confirmă că P02 modificat din browser este actualizat în meniul fizic, P02 salvat prin butoane este actualizat în browser și valoarea se păstrează după repornire. Salvarea în a doua filă cu revizie veche a fost respinsă cu mesajul „Setarile s-au schimbat sau salvarea este in curs. Reciteste.” Disponibilitatea tuturor opțiunilor, inclusiv P11, se va verifica după implementarea T6.04.

## System Status T6.06

20 decembrie 2026 · Firmware v0.6.0-dev.2 · Ceas_ESP32, ESP32-C3, ESP-IDF v6.0.3-dirty.

- MCP a compilat în 56,830 s (durata apelului), imagine de 1.022.112 octeți, jurnal 16056 cu 0 erori, 0 avertismente de compilare și patru notificări Kconfig de depreciere.
- QEMU a trecut regresiile și `SIM T6.06 STATUS OK`. Verifică temperatura 24,375 °C și corecția −0,5 °C (23,875 °C), ADC, luminozitate, starea alarmei, CRC invalid, timeout I²C, adrese nepotrivite și valori expirate. Proba magistralei verifică și starea efectivă a driverului înainte și după timeout și recuperare.
- Node a verificat sintaxa JavaScript a celor trei pagini LAN. Testul cu DOM și răspuns API simulate verifică cele 17 câmpuri, formatul temperaturii și al timpului de funcționare, marcarea datelor ca neactualizate după întreruperea comunicației și revenirea automată. Verificarea imaginii cu `tests/flash_image.py --check` a trecut.
- Proba fizică T6.08 va verifica accesul la `/status`, câmpurile, actualizarea ADC la variația luminii și erorile reale ale perifericelor. Rezultatul I²C confirmă comunicația, fără certificarea segmentelor fizice.
- Utilizatorul a confirmat accesul și funcționarea paginii `/status` la 192.168.10.103. Accesul prin ceas.local a eșuat, conform observației sale.

## Diagnostic mDNS — 20 decembrie 2026

- Pe v0.6.0-dev.2, cererile HTTP directe din sistem au primit 200 atât la 192.168.10.103, cât și prin ceas.local. Windows a rezolvat ceas.local la 192.168.10.103. Interogările mDNS cu răspuns unicast, una trimisă multicast și una directă, au confirmat înregistrarea A cu TTL 120 s.
- Chrome cu profil temporar a reprodus `ERR_NAME_NOT_RESOLVED` la ceas.local, inclusiv cu `AsyncDns` dezactivat prin argument de lansare. Prin IP a încărcat pagina de diagnostic și actualizarea. Din trei interogări multicast standard, prima nu a primit răspuns, celelalte două au primit răspuns de la ceas.
- Cauza exactă a pierderii răspunsurilor multicast rămâne neconfirmată. Pentru v0.6.0-dev.3, firmware-ul dezactivează economisirea modemului Wi-Fi după pornirea driverului și reîncearcă inițializarea mDNS după 10 s dacă eșuează. Efectul asupra rezoluției se va verifica după instalarea noii versiuni; consumul radio poate crește.
- MCP a compilat v0.6.0-dev.3 în 53,927 s (durata apelului), imagine de 1.022.880 octeți, jurnal 24400, 0 erori și 0 avertismente de compilare. Toate regresiile QEMU și verificarea imaginii au trecut. QEMU nu poate valida recepția multicast pe placa reală.
- După propunerea programării v0.6.0-dev.3, utilizatorul confirmă că accesul prin ceas.local funcționează momentan. Stabilitatea pe termen mai lung și după reconectare rămâne de verificat.

## Hardware Test T6.07

20 decembrie 2026 · Firmware v0.6.0-dev.4 · Ceas_ESP32, ESP32-C3, ESP-IDF v6.0.3-dirty.

- Compilarea inițială MCP a durat 64,047 s. Compilarea incrementală finală a durat 24,215 s (durata apelurilor), imagine de 1.031.968 octeți, jurnal 1864, 0 erori și 0 avertismente de compilare.
- QEMU a trecut regresiile și `SIM T6.07 HARDWARE OK`: secvențe de segmente, digiți, cifre, separator și luminozitate, termenul absolut de 500 ms pentru buzzer, cerere unică, expirarea sesiunii, oprirea când condițiile nu mai permit testul, memorarea contactelor, eroarea temperaturii și serializarea rezultatului scanării. Proba magistralei a verificat scanarea a 112 adrese între 0x08 și 0x77, inclusiv răspunsuri multiple simulate.
- Sintaxa JavaScript și testul simulat al celor 11 butoane, pornirii, menținerii, afișării contactelor și opririi au trecut. Verificarea imaginii a trecut.
- T6.08 rămâne proba fizică a fiecărei componente, a întreruperii comenzii, revenirii la regimul anterior și păstrării setărilor. La 21 decembrie, utilizatorul a cerut amânarea probelor hardware.

## Proiectare OTA T7.01

21 decembrie 2026 · Commit efc7405 · ESP32-C3, ESP-IDF v6.0.3, espsecure 5.7.0. Conversie locală din ELF existent cu `--secure-pad-v2`, semnare RSA-3072 cu o cheie temporară și verificare cu cheia publică. Imagine semnată de 1.052.672 octeți, 51,81% din fiecare slot OTA. Verificarea imaginii modificate cu un octet a fost respinsă. Cheia și artefactele de probă au fost temporare. Rămân decizia de custodie, activarea opțiunilor aprobate și validarea imaginii rezultate pe placă.

După D42, compilarea MCP a v0.7.0-dev.1 a durat 285,350 s (durata apelului), fără erori și avertismente de compilare, jurnal 1704. Bootloader 21.504 octeți, sub adresa tabelei 0x8000. Aplicația nesemnată a rezultat cu 1.048.576 octeți; semnarea temporară, verificarea și respingerea imaginii alterate au trecut, cu 1.052.672 octeți semnați. Configurația efectivă a confirmat rollback, RSA-3072 și verificare software la OTA, Secure Boot hardware și criptare Flash dezactivate. Toate regresiile QEMU au trecut folosind o aplicație de probă semnată cu o cheie temporară. Scripturile au fost adaptate pentru valoarea `keep` din flasher_args.json și au verificat explicit memoria de 4 MiB din antet; vechiul selector de flash refuză programarea în configurația semnată. Artefactul normal nesemnat a trecut verificarea locală. Nu există încă o imagine de distribuție semnată cu cheia reală.

## Autorizare OTA T7.02

21 decembrie 2026 · v0.7.0-dev.2 · ESP32-C3, ESP-IDF v6.0.3-dirty. MCP a compilat în 71,628 s (durata apelului), imagine nesemnată de 1.048.576 octeți, jurnal 15008: 0 erori și 0 avertismente de compilare, patru notificări Kconfig de depreciere.

- QEMU cu semnătură temporară a trecut toate regresiile și `SIM T7.02 AUTH OK`. Testul verifică generația cadrului UPd, confirmarea comunicației I²C, respingerea apăsării începute anterior, eliberarea ambelor contacte, apăsarea insuficientă și întreruperea contactului, confirmarea după 3 s, anularea SW2 și din browser, expirarea după 30 s, arbitrajul în caz de alarmă sau condiții indisponibile, respingerea identificatorului greșit, asocierea digestului și consumarea aprobării o singură dată.
- Node a verificat sintaxa JavaScript, SHA-256 pentru vectorul abc și dimensiuni până la slotul complet, respectiv selectarea, digestul, cererea, stările de așteptare și autorizare și anularea în formularul simulat. Verificarea imaginii nesemnate a trecut.
- Nu există încă endpoint de transfer. Probele fizice de autorizare și instalarea semnată sunt planificate la T7.05 după T7.03–T7.04.

## Transfer OTA T7.03

21 decembrie 2026 · v0.7.0-dev.3 · ESP32-C3, ESP-IDF v6.0.3-dirty. MCP a compilat în 53,377 s (durata apelului), imagine nesemnată 1.114.112 octeți, jurnal 15032 cu 0 erori și 0 avertismente de compilare, patru notificări Kconfig de depreciere.

- QEMU a trecut regresiile și `SIM T7.03 TRANSFER OK`. Canalul HTTP–storage și SHA-256 PSA sunt reale în simulare; funcțiile ESP-IDF pentru Flash și metadate sunt înlocuite prin simulări. Verifică respingerea transferului neautorizat, antetul greșit înainte de scriere, alegerea slotului inactiv, blocurile de 1 KiB, întreruperea, digestul diferit, eroarea de semnătură simulată, lungimea incompatibilă și selectarea doar după toate verificările. Verifică și amânarea repornirii până după oprirea alarmei.
- Node a verificat JavaScript, digestul și trimiterea imaginii prin XHR numai după autorizare, antetele, progresul și mesajul final, cu răspunsuri simulate.
- Cu espsecure, semnarea temporară a imaginii reale a rezultat în 1.118.208 octeți (55,04% din slot); verificarea cu cheia publică a trecut, iar copia alterată a fost respinsă. Cheia și artefactele temporare au fost eliminate. Verificarea artefactului nesemnat a trecut.
- Probele de instalare, validare a semnăturii pe placa reală și recuperare rămân T7.05–T7.07, după integrarea autotestului T7.04.

## Autotest și rollback T7.04

21 decembrie 2026 · v0.7.0-dev.4 · ESP32-C3, ESP-IDF v6.0.3-dirty. MCP a compilat în 57,257 s, imagine nesemnată 1.114.112 octeți, jurnal 5524: 0 erori și 0 avertismente de compilare, patru notificări Kconfig de depreciere.

- Regresiile `simulate_frames.py` cu configurația OTA au trecut. Verificarea imaginii nesemnate a trecut.
- `python -B tests/simulate_rollback.py` a pornit bootloaderul real v6.0.3 în QEMU, cu două imagini semnate cu aceeași cheie temporară și Flash simulată de 4 MiB. Configurația publică NVS de probă avea revizia 17 și valori neimplicite (P02=8, P04=-0,5 °C, P10 ON, P13=25, P14=2). A fost citită și verificată după pornirea în fiecare slot și după revenire. Radio, senzori externi și afișaj au fost simulate; Wi-Fi și NTP au rămas indisponibile.

| Probă QEMU | Rezultat observat |
| --- | --- |
| Bază cu otadata gol | Bootloaderul a creat înregistrarea ota_0 VALID, secvența 1. |
| Prima pornire ota_1 | NEW → PENDING_VERIFY → VALID după autotest, fără Wi-Fi/NTP. |
| Eșec local injectat la board_init | ota_1 INVALID și următoarea pornire din ota_0. |
| Întrerupere înainte de confirmare | ota_1 PENDING_VERIFY, apoi ABORTED la repornire și revenire în ota_0. |

Probele au verificat stările persistate în otadata din fișierul Flash simulat, pe lângă mesajele din consolă. Cheia reală și verificarea credențialelor criptate pe placă rămân pentru T7.05–T7.07.

### Pregătirea T7.05 — semnare reală

21 decembrie 2026 · D43. Cheia RSA-3072 a fost creată în directorul separat aprobat, cu ACL verificat. `espsecure 5.7.0` a semnat aplicația v0.7.0-dev.4, iar verificarea cu cheia publică a confirmat blocul RSA 0. `esptool image-info` a confirmat proiectul Ceas_ESP32, ținta ESP32-C3, versiunea, 4 MiB Flash și checksum valid. Imaginea semnată are 1.118.208 octeți și SHA-256 documentat în SECURITY.md. Fișierul este ignorat de Git. Proba de semnare a trecut; instalarea USB și testele pe placă sunt în așteptare.

### Instalarea OTA de bază pe COM8

21 decembrie 2026 · D44. Utilizatorul a aprobat verificarea și instalarea prin USB pe COM8. Port USB-Serial/JTAG (VID 303A, PID 1001), ESP32-C3 revizia v0.3, Flash integrat XMC de 4 MiB. Citirea zonei 0x8000 a confirmat tabela identică cu cea locală. Selectorul OTA avea secvența 1, starea VALID pentru ota_0, al doilea sector gol. Antetul aplicației active a confirmat Ceas_ESP32 v0.6.0-dev.3.

Semnătura imaginii noi a fost reverificată înaintea programării. `esptool` la 460800 baud a scris bootloaderul de 21.504 octeți la 0x0 (0,3 s) și aplicația semnată de 1.118.208 octeți la 0x20000 (8,8 s). Ambele verificări de hash au trecut. Zonele erase efective au fost 0x0–0x5FFF și 0x20000–0x130FFF. Tabela, otadata și partițiile NVS au rămas în afara acestor intervale. COM8 a fost eliberat după resetare.

La 19 s de la pornire, GET `http://ceas.local/api/status` a confirmat v0.7.0-dev.4 pe aceeași placă, IPv4 192.168.10.103, ultima sincronizare NTP 21.12.2026 21:31:09, HT16K33 OK, DS18B20 OK și alarma dezactivată. GET `/settings` a confirmat revizia 34, stocare disponibilă și P02=2. Conexiunea la rețeaua memorată a revenit. Verdict: instalarea de bază și pornirea reușite. Probele de actualizare OTA, anulare, eroare și revenirile fizice urmează.

T7.05 · Prima probă pe placă: utilizatorul a selectat imaginea semnată, a cerut autorizarea și a confirmat mesajul „Cerere anulata” după apăsarea SW2. Anularea fizică a cererii a trecut.

T7.05 · A doua probă: după menținerea SW1 timp de 2 s și eliberare, utilizatorul confirmă „Cerere expirata”. Apăsarea insuficientă și expirarea au trecut.

T7.05 · A treia probă: imaginea nesemnată `build/Ceas_ESP32.bin` a fost respinsă în browser cu mesajul „Imagine incompatibila sau fara bloc de semnatura.” Pentru proba de semnătură invalidă a fost creată copia temporară `build-workshop/Ceas_ESP32-TEST-semnatura-invalida.bin`, cu un octet alterat în blocul RSA; verificarea locală cu cheia publică a eșuat conform așteptării.

T7.05 · Utilizatorul confirmă respingerea pe placă a imaginii alterate, cu `Eroare OTA: ESP_ERR_OTA_VALIDATE_FAILED`. Citirea HTTP ulterioară confirmă v0.7.0-dev.4 în execuție, uptime 611 s, aceeași sincronizare NTP 21:31:09, revizia NVS 34 și P02=2. Aplicația curentă și setările s-au păstrat; semnătura invalidă a fost respinsă.

T7.05 · Utilizatorul confirmă întreruperea transferului și revenirea normală. HTTP a confirmat v0.7.0-dev.4, uptime 731 s, aceeași sincronizare, revizia NVS 34 și P02=2. Verdict: T7.05 trecută.

## Instalare OTA T7.06

25.12.2026. MCP ESP-IDF v6.0.3, esp32c3, 108,4 s, zero erori si avertismente in jurnalul 6960. Imaginea Ceas_ESP32-v0.7.0-dev.5-ota.bin (1.118.208 octeti) are semnatura RSA verificata cu cheia publica D43. SHA256 19f6758e7eaf854c18739754a6573fbadb458a4cbee6dd6978efde16975209c2. Proba pe placa este in asteptare. Referinta inainte de transfer: v0.7.0-dev.4, NVS 34, P02=2.

25.12.2026. T7.06. Utilizatorul a raportat done. HTTP pe aceeasi placa la 31 s dupa pornire confirma v0.7.0-dev.5. P02=2. Revizia 39 fata de 34 la T7.05. Instalare reusita. Comparatia integrala a setarilor si cele doua reveniri raman deschise.
Referinta pentru reveniri, dev.5, revizia 39, P01-P21 in ordine (P04 in zecimi): 15, 2, 2, -30, 0, 15, 2, 50, 30, 0, 0, 7, 0, 0, 0, 0, 0, 0, 0, 0, 0. Utilizatorul nu a salvat manual. Revizia stabila la 31 si 123 s. Cauza diferentei fata de T7.05 ramane necunoscuta.
Utilizatorul a trecut de la DHCP la IP static. HTTP /network confirma 192.168.10.103, revizia 6. Contor separat de /settings (39).
T7.06. QEMU, imagine separata rollback_failure.c, cheie temporara. Eroare ESP_FAIL dupa board_init, ota_1 INVALID, revenire la ota_0. Aplicatia normala a pornit dev.5, apoi watchdog de intrerupere in QEMU. Repetare cu periferice simulate si NVS fictiv: SIM OTA NVS OK, diagnostic la 5 s. Semnarea reala si proba fizica asteapta acordul.
T7.06. Semnatura D43 verificata pentru T7.06-TEST-rollback-ota.bin, 1.118.208 octeti, SHA256 9f9645b0cc9970c53ecc320a6220a34ae019b6d30d761dcce9c4c8b25056f2b3. Inainte de transfer: dev.5, uptime 408 s, P01-P21 identice cu referinta, revizii 39 si 6.
T7.06. Utilizatorul a observat o repornire si revenirea orei. HTTP la 47 s confirma dev.5, P01-P21 identice, revizia 39, IP static 192.168.10.103, revizia 6. Revenire functionala confirmata. Starea otadata nu a fost citita pe placa.
T7.06. QEMU: watchdog inainte de boot_check_finish. Pauza mutata dupa boot_check_begin, numai in PENDING_VERIFY. Repornire in pauza: ABORTED, ota_0, SIM OTA NVS OK. Imagine semnata si verificata T7.06-TEST-repornire-30s-ota.bin, 1.118.208 octeti, SHA256 e413f1f73cb95aaa0eaa113e993724e2de2d085618af1245b52d223cab48022f. Referinta fizica dev.5, P01-P21 identice, revizii 39 si 6.
T7.06. Alimentare mentinuta dupa donE, afisajul a ramas aprins. HTTP la 82 s, reset software, dev.5, P01-P21 identice, revizii 39 si 6. Proba de intrerupere ramane deschisa. Identificator comun pentru test si versiunea normala.
T7.06. Doua incercari OTA de reinstalare a imaginii normale dev.5, SHA256 local verificat. ESP_FAIL la aproximativ 64% si dupa 100% in browser. HTTP la 404 s confirma functionare continua, P01-P21 pastrate, revizii 39 si 6. Slotul activ si stadiul scrierii necesita verificare USB.
COM8, citire USB: otadata la 0x1A000 seq 3 VALID, CRC corect, 0x1B000 gol. ota_0 identic cu T7.06-TEST-repornire-30s-ota.bin, ota_1 identic cu Ceas_ESP32-v0.7.0-dev.5-ota.bin (1.118.208 octeti fiecare). Scriere completa, activare nereusita. HTTP dupa reset USB functional.
COM8, activare aprobata. Blocul implicit de 16 KiB a fost refuzat inainte de scriere. Scris si verificat numai 0x1B000 (4 KiB, seq 4 NEW). Dupa pornire, citire USB: seq 3 VALID si seq 4 VALID, CRC corect. HTTP dupa reset: dev.5, P01-P21 identice, revizii 39 si 6.
T7.06. Dev.6, MCP ESP-IDF v6.0.3 esp32c3, 69,9 s, jurnal 268 fara erori sau avertismente. QEMU simulate_frames.py OK, lungime RSA reala verificata, lungime incorecta respinsa in testul de transfer. Semnatura D43 verificata, 1.118.208 octeti, SHA256 c1148cf2939ac98bc489b3030f6019e929b378452ac05dc4edf5200e80f192c1. Proba fizica ramane deschisa.
COM8, instalare aprobata dev.6 in ota_0. Tabela si imaginile initiale verificate. Citire integrala dupa scriere, secventa 5 NEW, apoi VALID cu CRC corect. ota_1 dev.5 seq 4 VALID. HTTP dupa ambele resetari USB confirma dev.6, P01-P21 identice si revizii 39 si 6.
T7.06. Transfer OTA dev.6 confirmat de utilizator. HTTP reset software la 18 s, P01-P21 identice. COM8: ota_0 seq 5 VALID, ota_1 seq 6 VALID, CRC corect pentru ambele. HTTP dupa reset USB dev.6, revizii 39 si 6. Remedierea a trecut proba. Ramane intreruperea in PENDING_VERIFY.
T7.06. Imagine distincta T7.06-pending-30s, baza dev.6. QEMU: PENDING_VERIFY, repornire in pauza, ABORTED, revenire cu NVS pastrat. Semnatura D43 verificata pentru T7.06-TEST-pending-30s-dev6-ota.bin, 1.118.208 octeti, SHA256 9d4dd1d5fdab6337117de0a693283ca7af1ce07f6640b1efdc81a596d47ff6bc. Pe placa se asteapta revenirea la ota_1 seq 6 VALID.
T7.06. După realimentare, utilizatorul a confirmat revenirea orei. HTTP la 18 s, reset Alimentare, v0.7.0-dev.6. COM8: ota_0 secvența 7 ABORTED, ota_1 secvența 6 VALID, ambele CRC corecte. După reset USB, v0.7.0-dev.6, P01–P21 identice, reviziile 39 și 6. T7.06 trecută.

## Alarmă și OTA T7.07

25.12.2026, dev.6. La 20:55, alarma unică a preluat afișajul și buzzerul în timpul autorizării OTA. Utilizatorul a confirmat clipirea cifrelor, sunetul și mesajul ?Cerere anulata.? HTTP la 20:55:50: uptime 406 s, P14=0, revizia 41. Urmează proba în timpul transferului și pornirea fără internet.
La 21:02, utilizatorul a raportat mesajul ?Instalare selectata?, donE și repornirea după terminarea alarmei. HTTP la 33 s: reset software, dev.6, ultima sincronizare 21:02:30, P14=0, revizia 45, rețea 6. Momentul exact al declanșării față de ultima scriere nu este stabilit.
La 21:09, utilizatorul a confirmat proba de pornire fără internet și reconectare. HTTP la 21:09:26, dev.6, reset Alimentare, uptime 189 s, sincronizare NTP la 21:08:26, revizii 45 și 6. T7.07 trecută.

## Validare T8.01

25.12.2026. [Matricea v1.0.0-rc.1](VALIDATION.md). MCP 51,9 s, jurnal 22336, zero erori și avertismente. simulate_frames.py și simulate_rollback.py au trecut în QEMU. Imaginea semnată a fost verificată local. Probele pe placă sunt în așteptare.
Instalare OTA rc.1. Utilizatorul confirmă apariția orei. HTTP la 21:18:39, uptime 19 s, reset software, sincronizare la 21:18:25. P01–P21 identice cu referința de la 21:02, revizii 45 și 6, IP static 192.168.10.103. REQ-01, 04, 15, 30, 32 parțial verificate.
V-03 / REQ-03, rc.1. Trecut. D1/D2 au clipit simultan de 10 ori în 10 s la lumina becului și de 10 ori în 10 s cu R22 acoperit.
V-01 / REQ-01, rc.1. Marcată ca realizată la cererea utilizatorului. HTTP la 21:22:26, uptime 246 s, reset software, ultima sincronizare 21:18:25. La acea citire, realimentarea și secvența punctelor nu erau confirmate.
La 21:23:54, HTTP a confirmat reset Alimentare, uptime 63 s și sincronizare la 21:22:57. Ordinea punctelor și starea D1/D2 rămân neconfirmate separat.
V-02 / REQ-02. Utilizatorul a observat trecerea 23:59 la 0:00 în noaptea anterioară instalării rc.1. Pe rc.1, QEMU a trecut toate cazurile. Imaginea de test pe placă a fost refuzată. V-04, referință rc.1 la 21:22:57, P09=30 min.
V-04 / REQ-04, realizată la cerere. Verificarea anterioară T4.09 a confirmat două intervale de 30 min. Pe rc.1 la 21:26:20, HTTP confirma P09=30 min, ultima sincronizare 21:22:57. Cele două intervale pe rc.1 nu au fost măsurate separat.
V-05 / REQ-05, trecută în QEMU pe rc.1. test_time_sync.c a verificat 2:59 la 4:00 primăvara și 3:59 la 3:00 toamna.
V-06 / REQ-06, realizată la cerere. Utilizatorul a confirmat verificarea anterioară. Pe rc.1, HTTP confirmă accesul la 192.168.10.103, uptime 324 s. Nu s-a raportat o numărătoare separată a clipirilor U2.
V-07 / REQ-07, rc.1. Utilizatorul a confirmat funcționarea după proba fără internet. HTTP la 21:29:48, reset Alimentare, uptime 27 s, sincronizare la 21:29:28. Utilizatorul a confirmat animația punctelor și mesajul Nesincronizat înainte de reconectare. V-07 trecută.
V-08 / REQ-08, rc.1. DS18B20 OK, 23,0625 °C brut, P04=-3,0 °C, 20,0625 °C corectat. Utilizatorul a confirmat 20°C pe U1–U4. Cazul pozitiv trecut. Alte valori verificate în QEMU.
V-09 / REQ-09, rc.1. Utilizatorul a confirmat două cicluri 15/2/2 s, data la 15 și 34 s, temperatura la 17 și 36 s, ora la 19 și 38 s. QEMU a trecut 20/5/5 s și 20/8/5 s. Utilizatorul a confirmat ciclurile de 30 și 33 s pe placă. HTTP confirmă revenirea la 15/2/2 s, revizia 48. V-09 trecută. Valorile implicite au fost introduse manual.
V-11 / REQ-11, rc.1. Utilizatorul a confirmat variația intensității cifrelor și a ambelor LED-uri la umbrire și iluminare. HTTP ADC 57, cifre 0, separator 2%, P05–P08 = 0/15/2/50. Cu R22 acoperit, P07 de la 2% la 20% a crescut intensitatea ambelor LED-uri, cu cifrele neschimbate. HTTP confirmă restabilirea 0/15/2/50 la revizia 50. V-11 trecută.
V-12–V-14, rc.1. Utilizatorul a confirmat funcționarea comenzilor SW1/SW2, selecția manuală, succesiunea paginilor, menținerea și revenirea la automat. V-15, referință HTTP P01–P21, revizia 50, rețea 6. Valori în ordine 15, 2, 2, -30, 0, 15, 2, 50, 30, 0, 0, 21, 2, 0, 0, 0, 0, 0, 0, 0, 0.
V-15 / REQ-15, rc.1. După realimentare, HTTP la 26 s confirmă reset Alimentare, sincronizare la 21:46:40, toate valorile P01–P21 identice și reviziile 50 și 6 păstrate. V-15 trecută.
V-16 / REQ-16, rc.1. P10 activat prin browser. Utilizatorul a confirmat bipul la SW1 după realimentare. HTTP la 26 s, reset Alimentare, P10=1, revizia 51. Dezactivare din meniu confirmată, SW1 silențios. După realimentare, HTTP la 74 s, P10=0, revizia 52. Durata bipurilor nu a fost măsurată.
V-17 / REQ-17, rc.1. Utilizatorul a observat 25dE pe 25 decembrie. Codul DE folosește 0x5E pentru d și 0x79 pentru E. QEMU a trecut cele 12 coduri și schimbarea 9MA la 10MA. V-18 și V-20 au rezultate simulate, fără probe fizice la praguri.
V-19 / REQ-19, rc.1. După realimentare, P04=-0,1 °C, revizia 53. Temperatura brută 23,0625 °C, corectată 22,9625 °C. Afișajul 23 confirmat. Cazul 23,5 la 23,4 °C a trecut în QEMU.
P04 restabilit la -3,0 °C, revizia 54. V-18/V-20: imagine de test V18-V20-TEST-rc1-ota.bin, 331.776 octeți, semnătură D43 verificată, SHA256 f656305042183333b75787f49398d2fbcd62a4a55386e0bf9a64c323d6ad597a. QEMU cu afișaj simulat a confirmat 26 cadre, revenire INVALID și NVS păstrat. Proba fizică este în așteptare.
V-18/V-20, imagine de atelier bazată pe rc.1. Utilizatorul a confirmat apariția secvenței. HTTP indisponibil temporar, apoi rc.2 la 11 s după reset software, sincronizare la 22:17:00, P01–P21 identice, revizii 54 și 6. Utilizatorul a confirmat ordinea valorilor, tranziția -9°C / -10C / -9°C și 0°C fără minus. V-18 și V-20 trecute cu valori injectate.
D45, rc.2, COM8 la 115200 baud, monitorizare pasivă 25 s. 12 citiri valide DS18B20 la 22,375 °C, 11 intervale din marcajele firmware, 7 de 2050 ms și 4 de 2100 ms. Media 2068 ms, fără erori. Variația este compatibilă cu pasul sarcinii de 50 ms.
V-21, rc.2. Utilizatorul a setat intenționat P02=9 s din meniul fizic. HTTP confirmă 15/9/2 s, revizia 55. P02=6 s salvat din browser și confirmat în meniu, revizia 56. V-21 trecută. P02 restabilit la 2 s, HTTP revizia 58, P01–P03 15/2/2 s.
V-22, rc.2. P07=60% cu P08=50% a produs mesajul „Verifica limitele si zilele alarmei.” Formularul oprește trimiterea. HTTP confirmă P02=2, P07=2%, P08=50%. Revizia a avansat de la 58 la 59 între citiri. P02=0 a fost respins de browser cu mesajul „Value must be greater than or equal to 1”. Citirea ulterioară confirmă revizia 59. Cauza creșterii anterioare rămâne necunoscută.
V-22, rc.3. Formularul afișează „Separator: minimul P07 (60%) depășește maximul P08 (50%).” Node cu DOM simulat a confirmat cele trei mesaje, blocarea trimiterilor invalide și acceptarea limitelor egale. MCP 60,3 s, jurnal 12016, zero erori și avertismente. QEMU trecut. Semnătură verificată, 1.118.208 octeți, SHA256 a68554fd02f1894354ccd42debca38c6f77e16c1aa313324a46350195dd888d8. Verificarea fizică rămâne deschisă.
La 40 s după reset software, HTTP confirmă rc.3, NTP 22:32:44. Utilizatorul a confirmat mesajul corectat pentru separator. P07=2%, P08=50%, revizia 59. Respingerea nu a modificat setările.
V-22, rc.3. P07=P08=20% acceptat, revizia 60. HTTP raportează separator 20%, ADC 57. HTTP confirmă restaurarea limitelor 2/50%, P02=2 s, revizia 61.
V-22, rc.3. Utilizatorul a confirmat P02=8 s din meniu, 6 s din browser, recitirea în meniu și durata de afișare. HTTP după realimentare, uptime 103 s, P02=6 s, revizia 63. Limitele tuturor parametrilor rămân de verificat pe placă.
HTTP confirmă P02 restabilit la 2 s, durata 15/2/2 s, revizia 64. V-23, rc.3. Inventar din cod: 15 din 16 opțiuni web incluzând portalul Wi-Fi separat, 11 din 12 locale; P11 lipsește din ambele. Răspunsurile LAN /network, /settings și /api/status nu conțin un câmp de parolă. Proba rămâne parțială.
V-24, rc.3. Utilizatorul a confirmat închiderea automată a meniului după editarea P01/P02. HTTP confirmă 15/2/2 s, revizia 64, fără salvare. La P02 a confirmat accelerarea după aproximativ 3 s, trecerea 99 → 1 și oprirea la eliberarea SW2. La 26.12.2026, HTTP confirmă din nou 15/2/2 s și revizia 64. P10 a trecut o singură dată de la OFF la ON la menținerea SW2 timp de 4 s. După anulare, HTTP confirmă P10=OFF, revizia 64. Ritmurile exacte rămân de măsurat.
V-25, rc.3. HTTP confirmă 15/1/1 s, revizia 65. Utilizatorul a confirmat data și temperatura în două cicluri consecutive. P02=0 respins anterior pe web. P03=0 respins pe web, trecere 99 → 1 confirmată în meniu pentru P02 și P03. HTTP confirmă restaurarea 15/2/2 s, revizia 66. V-25 trecută.
V-26, rc.3. La 20:33, utilizatorul a confirmat clipirea cifrelor, sunetul intermitent și oprirea automată după aproximativ 60 s. HTTP confirmă P10=OFF, P14=0, revizia 68. Proba de la miezul nopții a fost amânată la cererea utilizatorului.
V-27, rc.3. Utilizatorul a confirmat U4 stins, aprins continuu la programare și intermitent după amânare. HTTP confirmă starea Amanata. Fără Wi-Fi, utilizatorul a confirmat 20 de cicluri U4 și 10 U2 în 10 s, D1/D2 stinse. U4 a continuat să clipească după reconectare. HTTP ulterior confirmă alarma dezactivată. U4 vizibil numai la oră în ciclul automat. P14=0, revizia 73. V-27 trecută.
V-28. La cererea utilizatorului se păstrează rezultatul T4.03 pe v0.4.0-dev.1. Conectare, respingerea parolei greșite și reconectare după repornire confirmate atunci. Proba nu a fost repetată pe rc.3.
V-29, rc.3. Salvare P02=3 s din fereastră privată fără cont, confirmată în meniu. HTTP /settings, revizia 74, fără câmp de parolă. P02 restabilit la 2 s, revizia 75. V-29 trecută.
V-30. Instalarea rc.3 confirmată. La cerere se păstrează probele T7.05–T7.07 pe versiunile anterioare. Imaginea pentru alt cip rămâne neverificată. V-31 amânată, P11 neimplementat.
V-32. Rezultatele T4.05 păstrate la cerere. V-32/V-33, rc.3. HTTP /network prin 192.168.10.103 și ceas.local confirmă IP static, nume ceas, ro.pool.ntp.org, ultima sincronizare 26.12.2026 20:42:49.
V-33. Redenumirea ceas-birou.local din T4.05 păstrată la cerere. V-34, rc.3. API /api/status conține toate cele 16 câmpuri, plus adc_state și alarm. Temperatura 24,25 °C, corectată 21,25 °C, ADC 44, uptime 1683 s. Utilizatorul a confirmat actualizarea automată a timpului și ADC la iluminare și umbrire. HTTP ulterior: uptime 1782 s, ADC 42. Utilizatorul a confirmat marcarea datelor ca neactualizate la deconectarea PC-ului și revenirea automată după reconectare.
V-35, rc.3. Reluare aprobată. Referință HTTP, revizia 75, P01–P21: 15, 2, 2, -30, 0, 15, 2, 50, 30, 0, 0, 20, 54, 0, 0, 0, 0, 0, 0, 0, 0. Alarma dezactivată, HT16K33 OK, teste idle. Test 1: 8.8.8.8. și revenire la automat confirmate vizual. API id 1, done, ESP_OK. Test 2: a, b, c, d, e, f, g, dp individual pe toate cifrele, confirmate vizual. API id 2, done, ESP_OK. Test 3: 8. individual U1–U4 de la stânga la dreapta, restul stinse, confirmat vizual. API id 3, done, ESP_OK. Test 4: 0000–9999, forme identice pe toate pozițiile. API id 4, done, ESP_OK. Test 5: D1/D2 simultan aprinse și stinse, confirmat vizual. API id 5, done, ESP_OK. Test 6: creștere vizibilă și revenire la automat. API id 6, pas 15, done, ESP_OK. P05–P08 0/15/2/50, revizia 75. Test 7: un singur bip de aproximativ 500 ms, apoi liniște. API id 7, done, ESP_OK. Test 8: SW1 și SW2 apăsate și eliberate fără schimbare de pagină. API id 8, pressed=3, released=3, keys=0, done, ESP_OK. Test 9: 24,3125 °C confirmat în browser și API (389/16), System Status 24,3125 °C brut, 21,3125 °C corectat. ESP_OK. Test 10: ADC 7 la umbrire, 2700 la iluminare, raportate de utilizator. API id 10, ultima valoare 39, done, ESP_OK. Test 11: I2C, numai 0x70 confirmat de utilizator și API, done, ESP_OK. După toate cele 11 probe, P01–P21 identice, revizia 75. Anulare luminozitate la pasul 4, API stopped, ESP_OK. Temperatura manuală a revenit și a rămas afișată cel puțin 20 s. După închiderea filei, proba de luminozitate s-a oprit la pasul 6 (API stopped, ESP_OK), iar temperatura a reapărut. După realimentare, HTTP la 18 s confirmă rc.3, NTP 21:08:28, P01–P21 identice, revizia 75. DS18B20 24,375 °C brut, 21,375 °C corectat.
26.12.2026. rc.4: butonul Oprește testul ascuns când este dezactivat. Node, DOM simulat, 6 stări verificate. MCP 72,0 s, ESP-IDF v6.0.3, esp32c3, jurnal 13912, zero erori și avertismente. QEMU: interval simulat 2110 ms, toleranța de integrare ajustată la 2250 ms, testul determinist de 2 s păstrat. Regresii trecute. Semnături verificate, 1.118.208 octeți fiecare. SHA256 rc.4 f0357c067102668b45d058c79b1fab484a92612e57cbab0a397a618a629ac179. V34-V35-TEST-sensor-ota.bin SHA256 14638e40bbddf872a4a697a4024d9a2c02ba569592243e9139b19b7c0ccc2650. QEMU cu butoane simulate eliberate: patru erori, test 9 ESP_ERR_NOT_FOUND, citiri reluate, revenire OTA și NVS păstrat. Placa rulează rc.3.
26.12.2026. Utilizatorul a confirmat corecția butonului și proba DS18B20. HTTP după revenire: rc.4, reset software, NTP 21:24:36, P01–P21 identice, revizia 75. V-35 trecută. V-34 parțială, eroarea HT16K33 rămâne de verificat.
rc.5. Mesaj OTA corectat, verificat în Node pentru HTTP 200 și done. MCP 54,6 s, jurnal 232, zero erori și avertismente, QEMU trecut. Semnătură verificată, 1.118.208 octeți, SHA256 7cf7b3effd7cf0acb1dc1c9547bea12860721beb6f686fb19aa32b7396c445db.
26.12.2026. T6.04, rc.6. D46, P11. MCP 55,1 s, jurnal 26204, zero erori și avertismente. QEMU a trecut confirmarea, anularea, expirarea și reluarea după scrierea primei revizii. Node a verificat anularea fără POST, salvarea obișnuită și confirmarea separată. Semnătura verificată, 1.118.208 octeți, SHA256 22fcc89a33ed34867ed77d6dacc4dbae154529a8f5f381af9eee6cbc7e009fe0. T6.05 rămâne de probat pe placă.
T6.05, rc.6. Dialogul P11 a apărut, utilizatorul a anulat. HTTP la 77 s de la reset software, NTP 21:40:15. P01–P21 identice, revizia 75, rețea statică 192.168.10.103, revizia 6. Anulare web trecută. P11 fizic: SW2, rSt, SW2, P11. HTTP la 178 s confirmă aceleași valori, reviziile 75 și 6, IP static și uptime continuu.
P11 web, 26.12.2026. Chrome a primit HTTP 202 și confirmarea resetării. Verificarea imediată a fost blocată de limita revizuirii automate. La 27.12, după realimentare, același MAC, rc.6, DHCP 192.168.10.106, ceas.local, NTP 13:05:15, revizii 77 și 7. P01–P03 20/5/5, P05–P08 0/15/2/50, P09 30, P14 0. P04 modificat manual de utilizator la -3,0 °C, brut 25,5, corectat 22,5. Valoarea imediat după resetare nu a fost observată.
P11 fizic, 27.12.2026. La 22 s după reset software, HTTP pe ceas.local confirmă rc.6, DHCP 192.168.10.106, NTP 13:08:47, revizii 78 și 8. P01–P21 implicite, P04=0, temperaturi brută și corectată 25,25 °C, alarmă oprită. T6.05 trecută. La cerere, P01–P04 restabilite la 15/2/2 s și -3,0 °C. HTTP confirmă revizia 79, brut 25,125 °C, corectat 22,125 °C.
T6.02, rc.6. Inventar web: 12 opțiuni pe /clock (P01-P11 plus alarma), 3 pe / (IPv4, mDNS, NTP), una în portalul AP (SSID și parolă). HTTP LAN fără câmp de parolă. Revizia 79, P14=0. Utilizatorul a confirmat P01–P14, inclusiv P11, apoi P01. P12–P14 formează o singură opțiune de alarmă. T6.02 și V-23 trecute, cu probele anterioare de sincronizare P02 și conflict de revizie.
T6.08 / V-34. Imagine temporară V34-HT16K33-TEST-ota.bin, 1.118.208 octeți, semnătură verificată, SHA256 5ae780e519693b166ac9d7b33a8d166c2e0aa826604b5be5315770425ad7bb17. QEMU: ESP_ERR_TIMEOUT la 0x70, apoi OK în starea JSON, revenire OTA și NVS păstrat. 27.12.2026. Utilizatorul a confirmat ESP_ERR_TIMEOUT apoi OK. HTTP la 54 s: V34-HT16K33, OK. După revenire, rc.6, OK, NTP 13:22:34, P01–P21 identice, revizii 79 și 8. V-34 și T6.08 trecute cu erori simulate.
Analiză DS18B20. La citire validă, 10 s pauză plus 750 ms conversie. REQ-10 impune 10 s la eroare. Propunere de evaluat: 2 s între probe valide, cu reîncercări la 10 s după eroare.

v1.0.0-rc.2, D45. MCP 54,4 s, jurnal 12704, zero erori și avertismente. Imagine semnată verificată, 1.118.208 octeți, SHA256 dd695b65e5d73778a5cf27bb2c92231fe110555f3479d5c1fe8d530ea52a1ffb. QEMU: citiri valide la 2 s, reîncercări la 10 s. Testul inițial cerea o singură citire, apoi o rulare a eșuat intermitent. Două repetări au trecut. Revenirea OTA a trecut. Citirile reale au fost verificate pe COM8. Celelalte probe rc.2 rămân deschise.
25.12.2026, 22:13:51. HTTP confirmă v1.0.0-rc.2, reset software, uptime 62 s, NTP 22:12:53, P04=-3,0 °C, revizia 54. Utilizatorul nu a observat secvența V-18/V-20. La 72–78 s, 12 citiri HTTP identice la 22,125 °C brut, 19,125 °C corectat. Intervalul a fost măsurat ulterior prin COM8.

27.12.2026. T8.01, rc.6. simulate_frames.py și simulate_rollback.py au trecut. Prima citire DS18B20 putea fi jurnalizată cu întârziere în timpul suspendării control_task la proba OTA. Verificarea intervalelor folosește acum citirile de după reluare. [Raport](VALIDATION.md) cu 35 de cerințe.

### T8.02 — 27.12.2026

Imagine temporară T8.02-rc.6 în `build-workshop/T8.02-rc6-TEST-ota.bin`, 1 118 208 octeți, semnătură verificată, SHA256 `9ae8c8e897271c9d62dfc5df6c79604d1c8e2fef8c5995fc35db28a5b0e37f94`. QEMU a confirmat raportarea memoriei, a stivelor după pornirea sarcinilor și a timpului dintre prima citire și confirmarea SW1/SW2 (aproximativ 30–40 ms simulat). Zero indică o stivă încă neeșantionată la pornire sau lipsa traficului HTTP în simulare.

Pe placă rămân de măsurat memoria liberă, minimul, blocul maxim, rezervele stivelor și latența în repaus, la trafic web și la transferul OTA de revenire la rc.6. Revenirea necesită instalare separată.

Pe ESP32-C3, T8.02-rc.6, COM8 la 115200 baud, 120 s, 120 eșantioane și 9 răspunsuri de stare. Memorie liberă 171 488 → 167 516 octeți, minim istoric 159 256, bloc maxim alocabil 114 688 la fiecare citire. Rezerve minime de stivă în octeți cu / io / sensor / storage / HTTP 2 540 / 3 232 / 3 524 / 4 020 / 3 056. Fără evenimente de buton sau blocuri OTA în interval. Proba parțială.

A doua captură COM8, 120 s, 80 eșantioane de resurse (24 în OTA), 6 tranziții de buton. Contor web 86 → 105, OTA 1 092 blocuri. Memorie liberă în OTA minimum 162 492 octeți, minim istoric 157 496, bloc maxim 114 688. Rezerve minime control / IO / senzor / stocare / HTTP în octeți 2 540 / 3 216 / 3 524 / 2 372 / 3 040. Confirmarea SW1 și SW2 în afara OTA 30 000–30 005 µs, eliberarea SW1 în OTA 74 261 µs. O singură tranziție în OTA. Utilizatorul a confirmat ora și versiunea v1.0.0-rc.6 după OTA.

### T8.03

Utilizatorul a confirmat efectuarea probei de 24 h. Rezultatele individuale și numărul de resetări nu au fost comunicate. Deconectarea U12 a fost retrasă prin D47.

### T5.05 / T5.06 — confirmare retrospectivă, 27.12.2026

Utilizatorul a confirmat oprirea automată după 60 s fără Wi-Fi și, la amânare, U4 la 2 Hz simultan cu U2 la 1 Hz. Versiunea probei de alarmă nu a fost precizată. Ritmurile soneriei și cifrelor provin din simulare. Persistența programării a fost confirmată anterior.

D47 · 27.12.2026 · La cererea utilizatorului, retragem proba fizică T2.04 cu senzor detașabil. U12 este lipit pe placă. Rezultatul QEMU se păstrează. Deconectarea fizică nu a fost verificată.

T8.04 / V-30, 27.12.2026. QEMU, tests/simulate_frames.py, 16,5 s. Antetul ESP32-S3 a fost respins cu ESP_ERR_INVALID_ARG pe ESP32-C3, înainte de deschiderea slotului OTA. Suita a trecut. V-30, rc.6, 27.12.2026. Prima cerere (UPd) a folosit alt fișier. La selectarea V30-TEST-ESP32S3-RESPINGERE.bin, utilizatorul a confirmat mesajul „Imagine incompatibila sau fara bloc de semnatura.” Proba de respingere în browser a trecut.

V-30, 27.12.2026. JavaScript OTA din lan.c, Node.js cu interfața simulată. Copia în memorie a imaginii rc.6 cu identificator ESP32-S3 a fost respinsă înainte de cerere. Cu identificatorul original ESP32-C3, o cerere simulată. Fără acces la placă.

27.12.2026. Reinstalare OTA rc.6. Utilizatorul a observat donE pe afișajul ceasului. După reconectare, /api/status a raportat v1.0.0-rc.6, Reset software, uptime 18 s. Fila OTA a fost închisă. Verificarea vizuală se amână până la următoarea actualizare. Node.js, interfață simulată: HTTP 200 și done afișează mesajul de succes cu trimitere la System Status, rebooting afișează "Ceasul reporneste."

27.12.2026. v1.0.0 pregătită pentru validare pe placă. ESP32-C3, ESP-IDF v6.0.3-dirty, MCP 67,7 s, jurnal 25652, zero erori și avertismente. QEMU simulate_frames.py trecut. Imagine semnată verificată Ceas_ESP32-v1.0.0-ota.bin, 1 118 208 octeți, SHA256 2c6fb92cdbc76540cd2ed62405a8421fd95babfb8c1a7c8c84f9fc714ddc904c. Placa rulează v1.0.0. T8.04 finalizată.

27.12.2026. OTA rc.6 → v1.0.0. Utilizatorul a confirmat mesajul din browser: „Imagine verificată. Ceasul va reporni automat. Verifică versiunea în System Status după reconectare.” HTTP la 13 s după reset software: v1.0.0, NTP 14:07:30. P01–P21 identice, revizii ceas 79 și rețea 8. Utilizatorul a confirmat ora corectă pe afișaj.

### Acces prin ceas.local — 27.12.2026

Windows, v1.0.0, DHCP 192.168.10.106. HTTP 200 pentru /status prin IP (0,09 s) și prin nume (2,19, 2,19 și 2,24 s). Interogările mDNS directe A, AAAA și A au primit răspuns de la ceas în 63, 109 și 94 ms. Rezoluția Windows doar IPv4 a durat 204 ms, doar IPv6 a întors 11001 după 1 s, iar rezoluția combinată a returnat IPv4 în 1,062 s. Cauza întreruperilor istorice rămâne de stabilit.

După realimentare, v1.0.0, uptime 18 s, NTP 14:12:26. DHCP a păstrat 192.168.10.106. HTTP 200 prin IP în 0,06 s și prin ceas.local în 2,19, 2,17 și 2,20 s.

După repornirea routerului, accesul la 192.168.10.106 a expirat după 4 s. Windows a rezolvat ceas.local la 192.168.10.101, identică cu adresa raportată de /api/status. HTTP 200 pentru /status în 3,16, 1,12 și 1,09 s, inclusiv rezoluția numelui. v1.0.0, uptime 2 691 s la prima citire, NTP 14:54:15. Criteriul de acces după schimbarea adresei DHCP a fost îndeplinit.

### T9.01 — P22

Ceas_ESP32, esp32c3, ESP-IDF v6.0.3-dirty, MCP 55,8 s, jurnal 22948, 0 erori, 0 avertismente, 1 114 112 octeți. QEMU simulate_frames.py și simulate_rollback.py trecute. Node.js cu DOM simulat: P22 separat de zile, mod 5 fără zile respins, duminică și P22 transmise corect. Proba pe placă este deschisă.

Imagine OTA v1.1.0-dev.1 semnată și verificată, 1 118 208 octeți, SHA256 8e2d71ee32df62004c768b4611b46842ec880bcc486b74b676ecb1c8edfd2d0c. Înainte de instalare: v1.0.0, DHCP 192.168.10.101, revizia 79, P14=0.

27.12.2026. După OTA, v1.1.0-dev.1, uptime 28 s, NTP 15:09:37. HTTP confirmă P01–P21 identice, revizia 79 și P22=0 (Clasic). Utilizatorul a confirmat selectorul web.

Clopoței pe dev.1: utilizatorul a auzit ritmul. HTTP: P22=1, P14=0, revizia 81. v1.1.0-dev.2. Clopoței: două grupuri de câte trei bipuri, apoi un bip scurt și unul lung, ciclu de 4 s. Hardware Test (/tests) include patru butoane pentru redarea unui ciclu din fiecare ritm, fără modificarea P22 sau a programării. Ceas_ESP32, esp32c3, ESP-IDF v6.0.3-dirty. MCP 53,5 s (20876) și 23,6 s (23752), 0 erori, 0 avertismente. Imagine 1 114 112 octeți. QEMU simulate_frames.py trecut, Node.js cu DOM simulat: 11 teste existente, 4 butoane noi, ID 12–15, blocare și reactivare corecte.

Imagine OTA v1.1.0-dev.2 semnată și verificată, 1 118 208 octeți, SHA256 f86a1d4b1e0334a9ccffe0d5008beda5862c0769404926b702268e735d385671.

Pe dev.2, utilizatorul a confirmat că se aude Clopoței, dar ritmul nu seamănă cu melodia dorită. HTTP: testul 15 încheiat cu ESP_OK. v1.1.0-dev.3: P22=1 și testul 13 se numesc acum Trei bipuri. Ritmul rămâne cel din dev.2. Ceas_ESP32, esp32c3, ESP-IDF v6.0.3-dirty, MCP 53,7 s, jurnal 16420, 0 erori, 0 avertismente, 1 114 112 octeți. QEMU simulate_frames.py trecut, Node.js cu DOM simulat confirmă numele în /clock și /tests.

Imagine OTA v1.1.0-dev.3 semnată și verificată, 1 118 208 octeți, SHA256 041c0aa8de4384da2755938ae48e96f3355bbb96d35cf08279d61bd8af4c99d5.

OTA dev.2 → dev.3: utilizatorul a raportat Err și Eroare OTA: ESP_ERR_TIMEOUT. HTTP confirmă dev.2, DS18B20 și HT16K33 OK, revizia 81, P22=1. Suma SHA-256 a imaginii locale corespunde celei verificate la semnare. Expirare la 16% din transfer. După eroare, 5 răspunsuri HTTP în 78–109 ms, RSSI între -61 și -62 dBm.

A doua încercare OTA dev.2 → dev.3: Err pe afișaj la 97%. HTTP după probă: dev.2, uptime 538 s, RSSI -62 dBm, revizia 81, P22=1. Utilizatorul a confirmat Eroare OTA: ESP_ERR_TIMEOUT și la 97%. Termenul de recepție HTTP este 2 s, termenul dintre blocuri 10 s. Sursa expirării nu a fost identificată.

27.12.2026. OTA dev.2 → dev.3 prin client HTTP local, autorizare SW1, blocuri de 1024 octeți cu pauze de 12 ms. Trimitere 20,62 s, HTTP 200 done la 22,75 s. După repornire: dev.3, NTP 15:30:10, P01–P22 identice, revizia 81. Trei bipuri prezent în /clock și /tests. Cauza celor două expirări din browser rămâne neconfirmată.

T9.01, dev.3. Utilizatorul a confirmat că aude distinct toate cele patru ritmuri din Hardware Test. Ultimul test (Marș, ID 15) a încheiat cu ESP_OK. Revizia 81 și P22=1 s-au păstrat.

T9.01, dev.3. După salvarea Răsărit și realimentare, HTTP la 11 s confirmă P22=2, revizia 82, P01–P21 identice și NTP 15:32:18.

T9.01, dev.3. Utilizatorul a confirmat amânarea cu SW1, reluarea ritmului Răsărit după 5 minute și oprirea cu SW2. HTTP: alarmă dezactivată, P14=0, P22=2, revizia 84.

## Jurnal de execuție

Copiază rândul model pentru fiecare execuție și adaugă o referință la dovada măsurării.

| Data | Versiune / placă | Probă și sarcină | Mediu | Așteptat | Observat | Verdict | Dovadă / acțiune |
| --- | --- | --- | --- | --- | --- | --- | --- |
| 16.12.2026 | Documentație v0.4 | T0.01 · reguli Git | Windows, Git 2.41.0.windows.3 | Excluderi locale și păstrarea fișierelor comune | `git check-ignore --no-index` a exclus 95 de căi și a păstrat 46, inclusiv `sdkconfig.defaults`, sursele și fișierele CMake | Trecut | [Reguli](../.gitignore) |
| 16.12.2026 | `dcca178` | T0.01 · inventar | Windows, ESP-IDF v6.0.3 | Director corect, instrumente și argumente cunoscute | Rădăcina coincide cu Git și VS Code. Cinci instrumente MCP. Directorul fără CMake este respins. | Trecut | [Dovezi](#verificarea-mediului-din-etapa-0) · Validare repetată la B-01. |
| 16.12.2026 | ESP-IDF v6.0.3 | T0.01 · SIM | Python local | Păstrarea căii explicite valide | Cu includerea CMake simulată în memorie, funcția returnează exact calea transmisă. | Trecut | Confirmat ulterior prin B-01. |
| 16.12.2026 | ESP32-C3 Mini | T0.02 · enumerare | Windows și MCP | Identificarea portului USB | COM9, CH343. Celelalte porturi sunt Bluetooth. | Trecut | Enumerare fără deschiderea portului. |
| 16.12.2026 | v0.0.1 | B-01 · T0.01–T0.03 | MCP, ESP-IDF v6.0.3 | Compilare în Ceas_ESP32, ESP32-C3, 4 MiB | Imagine de 124.128 octeți, tabela standard, versiune și ordine GPIO verificate în binar | Trecut | [Raport](#prima-compilare-v001) |
| 16.12.2026 | v0.0.1 | T0.04 · calcul | 4 MiB | Bootloader sub 32 KiB și două sloturi aliniate | Bootloader de 21.280 octeți. Două sloturi posibile de 1.984 KiB. | Trecut | [Buget](#bugetul-memoriei-flash) · Aprobat ulterior prin D16. |
| 16.12.2026 | Monitor v1.2 | M-01 · SIM și jurnale B-01 | Windows, Python 3.12.0 | Progres Ninja fără alarme false, diagnostice păstrate | B-01 cu 0 erori și 0 avertismente. Testele automate și demonstrația au trecut. | Trecut | [Detalii](#monitorul-v12) |
| 16.12.2026 | v0.0.1 | B-01b · T0.05–T0.06 | MCP, ESP-IDF v6.0.3 | Tabela D16 și imagine validă în ambele sloturi | Tabelă verificată, 6,11% dintr-un slot, 0 erori și 0 avertismente | Trecut | [Raport](#compilare-cu-două-sloturi-ota) |
| 16.12.2026 | Monitor v1.2 | M-02 · SIM și jurnale | Windows, Python 3.12.0 | Generarea imaginilor apare ca BUILD | Nicio etichetă FLASH la cele două compilări. Programarea simulată recunoscută. | Trecut | [Detalii](#monitorul-v12) |
| 16.12.2026 | v0.0.1 · ESP32-C3 rev. v0.3 | T0.07 · programare | MCP, COM9, 460800 baud | Cele patru imagini din B-01b | Patru verificări de integritate reușite | Trecut | [Programare](#prima-instalare-pe-com9) |
| 16.12.2026 | v0.0.1 · ESP32-C3 rev. v0.3 | B-02 · resetare RTS | UART0, 115200 baud | Versiune, adresă, fără reporniri repetate | `0x20000`, v0.0.1, o pornire în 16,12 s | Trecut | [Consolă](#prima-instalare-pe-com9) |
| 16.12.2026 | v0.0.1 · ESP32-C3 rev. v0.3 | B-02 · reconectare USB | UART0, 115200 baud | Captură la realimentare | Niciun octet după redeschiderea portului | Blocat | [Reconectare](#prima-instalare-pe-com9) |
| 16.12.2026 | v0.0.1 · ESP32-C3 rev. v0.3 | B-02 · a doua resetare RTS | UART0, 115200 baud | Repetarea pornirii | `0x20000`, v0.0.1, o pornire în 18,05 s | Trecut | [Consolă](#prima-instalare-pe-com9) |
| 16.12.2026 | v0.0.1 · ESP32-C3 rev. v0.3 | B-02 · BZ1 | Observație utilizator | Buzzer oprit după inițializare | Un singur bip scurt, apoi liniște. Momentul exact rămâne necunoscut. | Trecut | [Observație acustică](#prima-instalare-pe-com9) |
| 16.12.2026 | v0.0.1 · B-01c | T0.07 · compilare și programare | MCP, COM9 | Diagnostic suplimentar, patru imagini valide | 128.464 octeți, 4 verificări reușite | Trecut | [B-01c](#diagnostic-la-5-secunde) |
| 16.12.2026 | v0.0.1 · ESP32-C3 rev. v0.3 | B-02b · realimentare USB | UART0, 115200 baud, fără resetare comandată | Versiunea și partiția după reconectare | Un mesaj la 5000 ms, v0.0.1 din ota_0 la 0x20000, fără reporniri observate | Trecut | [Captură](#diagnostic-la-5-secunde) |
| 16.12.2026 | v0.1.0-dev.1 | B-01d · T1.01 | MCP, ESP-IDF v6.0.3 | Compilare fără erori | 130.000 octeți, 0 erori, 0 avertismente de compilare | Trecut | [Detalii](#coada-de-cadre) |
| 16.12.2026 | v0.1.0-dev.1 | T1.01 · SIM | QEMU ESP32-C3 | Ultimul cadru complet | 3 scrieri, 1 citire. Limite și termen verificate | Trecut | [Simulare](#coada-de-cadre) |
| 17.12.2026 | v0.1.0-dev.2 | B-01e · T1.02 | MCP, ESP-IDF v6.0.3 | Compilare pentru ESP32-C3 | 149.264 octeți, 0 erori, 0 avertismente | Trecut | [Detalii](#magistrala-de-afișaj) |
| 17.12.2026 | v0.1.0-dev.2 | T1.02 · SIM | QEMU ESP32-C3 | Control activ și recuperare I²C | Timeout, pauză, reset și revenire simulate | Trecut | [Simulare](#magistrala-de-afișaj) |
| 17.12.2026 | v0.1.0-dev.3 | T1.04–T1.05 | MCP și QEMU | RAM corectă | 1.024 modele și cadru mixt | Trecut | [Detalii](#codificarea-segmentelor) |
| 17.12.2026 | v0.1.0-dev.3 atelier | T1.03 și T1.06 | ESP32-C3, COM9 | Identificare U7 și probă vizuală | ACK 0x70, 32 de comenzi și confirmare globală | Trecut | [Atelier](#atelier-t106) |
| 17.12.2026 | v0.1.0-dev.4 separator | T1.09 | ESP32-C3, COM9 | Animație și 7:05 cu separator | Confirmare vizuală globală | Trecut | [Separator](#separator-t109) |
| — | — | — | — | — | — | Neexecutat | — |
