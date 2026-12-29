# Ceas_ESP32 — cerințe și criterii de acceptare

Versiunea 0.29 · 14 decembrie 2026 · Sursa funcțională este fișierul utilizatorului `req.txt`, împreună cu precizările din conversație.

Pentru componente și cablaj consultă [HARDWARE.md](HARDWARE.md) și [PINOUT.md](PINOUT.md). U1–U4 desemnează cele patru poziții de la stânga la dreapta. D1 și D2 formează separatorul central. Punctul zecimal al fiecărei cifre este comandat separat de separator. Probele de mai jos nu au fost executate pe placă.

## Pornire, oră și rețea

| ID | Cerință | Probă de acceptare |
| --- | --- | --- |
| REQ-01 | De la alimentare până la prima sincronizare NTP se afișează exclusiv animația punctelor zecimale. Un singur punct este aprins la fiecare pas. | Fără rețea, verifică cel puțin două cicluri U1 → U2 → U3 → U4 → U1. Segmentele a–g și D1/D2 rămân stinse. Nu apar versiunea, liniuțe sau alte ecrane. |
| REQ-02 | Ora locală se afișează în format de 24 h. U1 rămâne stins pentru orele 0–9. Minutele au mereu două cifre. | Verifică `4:23`, `7:05`, `10:00` și trecerea de la `23:59` la `0:00`. |
| REQ-03 | La afișarea orei cu Wi-Fi conectat, D1 și D2 clipesc împreună la 1 Hz. | Numără 10 cicluri complete în 10 s. Repetă la lumină redusă. |
| REQ-04 | Sincronizarea NTP se efectuează la pornire și apoi la intervalul configurat, implicit 30 de minute. | Cu setarea implicită și serverul disponibil, verifică în jurnal prima sincronizare și următoarele două la intervale de 1.800 s. |
| REQ-05 | Folosește fusul orar al României, cu trecere automată între ora standard și ora de vară. | Simulează ambele tranziții. Verifică trecerea de la 2:59 la 4:00 primăvara și de la 3:59 la 3:00 toamna. |
| REQ-06 | După prima sincronizare, pierderea Wi-Fi lasă ceasul în funcțiune. D1 și D2 se sting, iar punctul zecimal al U2 clipește la 1 Hz. | În modul oră, întrerupe Wi-Fi peste o schimbare de minut. Verifică avansul orei și 10 cicluri ale punctului U2 în 10 s. La revenirea Wi-Fi verifică restabilirea separatorului. |
| REQ-07 | La pornire, simpla conectare Wi-Fi este insuficientă pentru oprirea animației. | Cu Wi-Fi conectat, blochează NTP. Animația continuă. Permite sincronizarea și verifică trecerea la afișarea normală. |

**Temporizarea REQ-01.** Fișierul `req.txt` precizează 300 ms pe pas (1,2 s pe ciclu). În conversație s-au acceptat 250 ms pe pas. Valoarea de lucru pentru implementare și test este **250 ms pe pas**, adică 1 s între două aprinderi succesive ale punctului U1.

## Moduri de afișare și comenzi

| ID | Cerință | Probă de acceptare |
| --- | --- | --- |
| REQ-09 | În modul automat, duratele implicite sunt **oră 20 s → dată 5 s → temperatură 5 s**. Ciclul de 30 s se repetă. Fiecare durată se reglează independent, în secunde. | Fără setări salvate, cronometrează două cicluri de la prima afișare a orei. Data apare la 20 și 50 s, temperatura la 25 și 55 s, iar ora revine la 30 și 60 s. Modifică apoi doar durata datei la 8 s și verifică secvența 20 + 8 + 5 = 33 s. |
| REQ-25 | În ciclul automat, data și temperatura au fiecare o durată minimă de 1 s. Niciuna nu poate fi dezactivată prin setarea duratei la 0 s. | Verifică dacă meniul fizic exclude 0 s pentru ambele durate și interfața web respinge 0 s fără a modifica valorile salvate. Setează apoi fiecare durată la 1 s și verifică prezența ambelor ecrane în fiecare ciclu. |
| REQ-12 | În modul automat, prima apăsare scurtă pe SW1 selectează ora în modul manual, indiferent de pagina afișată. Următoarele apăsări scurte parcurg ciclic data, temperatura și ora. Informația selectată rămâne vizibilă și se actualizează până la o nouă comandă. | Din fiecare pagină automată, verifică dacă primul SW1 scurt selectează ora. Parcurge apoi data, temperatura și ora. Așteaptă mai mult decât un ciclu automat pe fiecare. La afișarea orei, minutele continuă să avanseze. |
| REQ-13 | O apăsare scurtă a SW2 repornește alternanța automată. | Din fiecare ecran manual, apasă SW2 și verifică reluarea ciclului cu duratele configurate. |
| REQ-14 | O apăsare scurtă produce o singură comandă. | Verifică trei apăsări distincte pe SW1. Se parcurge un ciclu fără salturi sau comenzi duble. |
| REQ-15 | Setările utilizatorului, inclusiv duratele personalizate, corecția temperaturii și calibrarea separatorului, se păstrează în NVS la întreruperea alimentării. | Schimbă duratele și calibrarea separatorului, întrerupe alimentarea și repornește. După sincronizare verifică toate cele trei durate și calibrarea salvată. |

## Dată, temperatură și luminozitate

| ID | Cerință | Probă de acceptare |
| --- | --- | --- |
| REQ-17 | Ziua se afișează fără zero inițial. Pentru zilele 1–9, cifra de pe U1 rămâne stinsă și U2 afișează ziua. Pentru zilele 10–31, U1 afișează zecile și U2 unitățile. U3 și U4 afișează codul lunii din tabelul REQ-17. | Verifică 5 martie → `5MA` (U1 stins, U2 = 5, U3 = M, U4 = A) și trecerea de la `9MA` la `10MA`. Verifică 14 ianuarie → `14IA`, 28 februarie → `28FE`, 15 martie → `15MA`, 30 aprilie → `30AP`, 15 mai → `15MY`, 15 iunie → `15IU`, 15 iulie → `15JL`. |
| REQ-08 | DS18B20 măsoară temperatura. Pentru valori întregi afișate între −9 și 99 °C, U1 și U2 afișează valoarea numerică, U3 simbolul ° prin segmentele a, b, f, g, iar U4 litera C. De la 100 °C după rotunjire, U1–U3 afișează cifrele și U4 simbolul °, fără C (D23). Pentru temperaturi negative cu două cifre se aplică REQ-18. | Verifică pozițiile și segmentele după tabelul de mai jos. |
| REQ-18 | Pentru temperaturi negative, U1 afișează semnul minus (numai segmentul g). Pentru valori întregi afișate sub −9 °C, U2 afișează zecile, U3 unitățile și U4 litera C. Se omite simbolul °. Pentru 0…9 °C, U1 este stins. | Verifică trecerea de la `−9°C` la `−10C` și înapoi. Testează și −15, −1, 0, 9 și 10 °C. |
| REQ-19 | Corecția temperaturii (offset) se reglează în pași de 0,1 °C și se păstrează în NVS. Adună corecția cu semn la valoarea validă măsurată de DS18B20 înainte de rotunjire. | Simulează 23,5 °C cu offset −0,1 °C. Rezultatul corectat este 23,4 °C și se afișează `23°C`. Întrerupe alimentarea și repetă proba după repornire, fără reconfigurare. |
| REQ-20 | Rotunjește temperatura corectată la cel mai apropiat întreg. La exact jumătate de grad, rotunjește în sensul îndepărtării de zero. Aplică formatul REQ-08 și REQ-18 după rotunjire. | Pentru valori corectate în °C, verifică 23,4 → `23°C`, 23,5 → `24°C`, −3,4 → `−3°C`, −3,5 → `−4°C`, −9,6 → `−10C` și −0,4 → `0°C` fără semn minus. |
| REQ-10 | La defectarea DS18B20, afișează `Err` numai în locul temperaturii, inclusiv în modul manual. Ora și calendarul continuă să funcționeze normal. Reîncearcă citirea la fiecare 10 secunde, indiferent de ecranul activ. După prima citire validă, înlocuiește automat `Err` cu temperatura când ecranul de temperatură este activ, fără resetare. | Deconectează senzorul. Verifică mesajul `Err` în intervalul temperaturii, avansul orei, afișarea datei și răspunsul butoanelor. Verifică în jurnal trei reîncercări consecutive la intervale de 10 s. Selectează temperatura cu SW1 și reconectează senzorul. Verifică revenirea valorii la prima citire validă, fără resetare. |
| REQ-11 | Luminozitatea celor patru cifre și a ambelor LED-uri separatoare se adaptează luminii ambientale. D1 și D2 se calibrează împreună prin GPIO5, independent de luminozitatea cifrelor. Calibrarea modifică numai intensitatea separatorului în faza aprinsă. | În modul oră cu Wi-Fi activ, acoperă și apoi iluminează fotorezistorul. Verifică separat intensitatea cifrelor și a separatorului în faza aprinsă. La lumină ambientală constantă, modifică doar calibrarea separatorului. Verifică dacă intensitatea ambelor LED-uri se schimbă împreună, cifrele își păstrează luminozitatea și separatorul clipește în continuare la 1 Hz. La pierderea Wi-Fi, ambele LED-uri rămân stinse conform REQ-06. |

| Temperatură | U1 | U2 | U3 | U4 |
| --- | --- | --- | --- | --- |
| −15 °C | − | 1 | 5 | C |
| −10 °C | − | 1 | 0 | C |
| −9 °C | − | 9 | ° | C |
| −1 °C | − | 1 | ° | C |
| 0 °C | stins | 0 | ° | C |
| 9 °C | stins | 9 | ° | C |
| 10 °C | 1 | 0 | ° | C |
| 100 °C | 1 | 0 | 0 | ° |
| 125 °C | 1 | 2 | 5 | ° |

### Codurile lunilor (REQ-17)

| Luna | Cod | U3 | U4 |
| --- | --- | --- | --- |
| Ianuarie | IA | I | A |
| Februarie | FE | F | E |
| Martie | MA | M | A |
| Aprilie | AP | A | P |
| Mai | MY | M | Y |
| Iunie | IU | I | U |
| Iulie | JL | J | L |
| August | AU | A | U |
| Septembrie | SE | S | E |
| Octombrie | OC | O | C |
| Noiembrie | NO | N | O |
| Decembrie | DE | D | E |

## Configurare prin interfața web locală și prin SW1/SW2

| ID | Cerință | Probă de acceptare |
| --- | --- | --- |
| REQ-21 | Ceasul permite configurarea din browser, de pe telefon sau calculator, și din meniul local cu SW1 și SW2. În afara meniului, dacă alarma nu sună, rămân valabile comenzile scurte din REQ-12 și REQ-13. | Modifică durata datei prin fiecare metodă. La ieșirea din meniu verifică selectarea manuală cu SW1 și reluarea modului automat cu SW2. |
| REQ-22 | Ambele metode folosesc aceleași valori și reguli de validare pentru parametrii comuni. Pentru P01–P09 se aplică [tabelul aprobat prin D27](CONFIGURATION.md). Setările salvate se păstrează în NVS conform REQ-15. | Setează durata datei la 8 s prin butoane și verifică valoarea după redeschiderea paginii web. Salvează 6 s din browser, redeschide meniul fizic și verifică valoarea. După repornire verifică 6 s prin ambele metode și cronometrează afișarea datei. |

### REQ-23 — Acces la configurare

| Parametru sau acțiune | Web local | SW1/SW2 |
| --- | --- | --- |
| SSID și parolă Wi-Fi | Da | Nu |
| Configurare IPv4 — DHCP sau IP static | Da | Nu |
| Numele local al ceasului (mDNS) | Da | Nu |
| Durata afișării orei | Da | Da |
| Durata afișării datei | Da | Da |
| Durata afișării temperaturii | Da | Da |
| Corecția temperaturii | Da | Da |
| P05 — Luminozitatea minimă a cifrelor | Da | Da |
| P06 — Luminozitatea maximă a cifrelor | Da | Da |
| P07 — Luminozitatea minimă a separatorului | Da | Da |
| P08 — Luminozitatea maximă a separatorului | Da | Da |
| Intervalul sincronizării NTP | Da | Da |
| Adresa serverului NTP | Da | Nu |
| P10 — Confirmări sonore | Da | Da |
| Alarmă — oră, mod și zile selectate | Da | Da |
| P11 — Resetare parțială cu păstrarea credențialelor Wi-Fi | Da | Da |

Verifică disponibilitatea celor 16 opțiuni în browser și a celor 12 opțiuni locale. Protejează credențialele Wi-Fi. Nu afișa parola salvată. Resetarea este o acțiune distinctă de navigarea printre parametri.

### Limitele implicite ale reglajului automat (REQ-11)

La prima pornire și după resetarea parțială P11, luminozitatea se adaptează automat la lumina ambientală între limitele de mai jos.

| Parametru | Funcție | Valoare implicită |
| --- | --- | --- |
| P05 | Nivel minim HT16K33 pentru cifre | 0 |
| P06 | Nivel maxim HT16K33 pentru cifre | 15 |
| P07 | Factor de umplere PWM minim pentru D1 și D2 | 2% |
| P08 | Factor de umplere PWM maxim pentru D1 și D2 | 50% |

Nivelul 0 corespunde intensității minime a cifrelor aprinse. Limitele PWM se aplică numai în faza aprinsă a separatorului. În faza stinsă și la pierderea Wi-Fi, D1 și D2 rămân stinse.

### REQ-24 — Comenzile meniului fizic

Afișează pe cele patru cifre mai întâi codul parametrului selectat, apoi valoarea acestuia.

| Acțiune | Efect | Probă de acceptare |
| --- | --- | --- |
| SW1 și SW2 apăsate simultan timp de 3 s | Intrare în meniu | Verifică deschiderea după 3 s și absența comenzilor scurte la eliberare. |
| SW1 scurt în meniu | Trecere la parametrul următor | Verifică avansul cu o singură poziție și păstrarea modificărilor temporare. |
| SW2 scurt în meniu | Incrementare cu un pas | Pentru corecția temperaturii, verifică trecerea de la 0,0 la +0,1 °C. |
| SW2 menținut apăsat în meniu | Pentru valori numerice, 5 pași/s după 0,5 s și 20 pași/s după 3 s. După maxim urmează minimul permis. ON/OFF comută o dată pe apăsare. | Verifică ritmul, revenirea la minim și oprirea la eliberare fără un pas în plus. |
| SW1 menținut apăsat timp de 3 s în meniu | Salvare în NVS și ieșire | Modifică două valori, salvează și verifică ambele valori după repornire. |
| 30 s de inactivitate în meniu | Ieșire fără salvare | Modifică două valori și așteaptă 30 s. Verifică în browser și după repornire că valorile salvate anterior s-au păstrat. |

### REQ-16 — Buzzer

P10 este implicit OFF și activează sau dezactivează numai confirmările sonore pentru butoane și meniu. Alarma sună inclusiv cu P10 pe OFF. Verifică memorarea selecției conform REQ-22. Alarma sonoră este descrisă în REQ-26. Conform D39, cu P10 ON se emite un bip de 50 ms la comenzile scurte acceptate și de 100 ms la intrarea în meniu, salvarea reușită și deschiderea configurării Wi-Fi. Incrementarea accelerată rămâne silențioasă.

### REQ-26 — Alarmă programabilă

Ceasul dispune de **o singură alarmă programabilă**. Salvarea unei noi ore de trezire înlocuiește ora anterioară. Ora de trezire se reglează între 00:00 și 23:59 din interfața web sau prin SW1/SW2. Ceasul păstrează în NVS ora, modul și zilele selectate. La prima utilizare alarma este dezactivată și ora inițială este 07:00. P12–P14 reglează ora, minutele și modul. P15–P21 apar numai în modul 5 și selectează luni–duminică în ordine. Salvarea în acest mod cere cel puțin o zi activă. v1.1.0-dev.3: P22 selectează ritmul alarmei doar din /clock. BZ1 activ, frecvență fixă. Clasic (0, implicit), Trei bipuri (1), Răsărit (2), Marș (3).

| Cod | Mod | Când sună |
| --- | --- | --- |
| 0 | Dezactivată | Niciodată |
| 1 | O singură dată | La următoarea apariție a orei programate. După oprirea definitivă sau expirare, alarma se dezactivează. |
| 2 | Zilnic | În fiecare zi |
| 3 | Luni–vineri | În fiecare zi de luni până vineri inclusiv |
| 4 | Weekend | Sâmbăta și duminica |
| 5 | Zile selectate individual | Numai în zilele săptămânii alese de utilizator |

#### Declanșare și comenzi

- Alarma folosește ora locală validă, inclusiv după pierderea Wi-Fi. Se declanșează și atunci când este afișată data sau temperatura.
- Conform D38, ora repetată toamna produce o singură declanșare pentru aceeași apariție locală. Minutul inexistent primăvara este omis. Alarma unică rămâne armată pentru următoarea apariție eligibilă.
- Timp de cel mult 60 s, buzzerul urmează ritmul P22 (implicit 500 ms pornit și 500 ms oprit), iar cifrele orei clipesc la 2 Hz. Fără intervenție, semnalizarea încetează după 60 s.
- Cât timp sună alarma, apăsările scurte au prioritate față de comenzile de afișare și meniu. O apăsare execută numai acțiunea alarmei.
- Conform D41, dacă meniul este deschis, alarma suspendă editarea și afișează ora. După oprirea semnalizării, revine în meniu cu modificările temporare păstrate.
- **SW1 scurt** oprește semnalizarea curentă și o reia după 5 minute de la apăsare. Amânarea funcționează și în modul 1, inclusiv peste miezul nopții.
- **SW2 scurt** oprește alarma curentă fără amânare. În modurile 2–5, programarea rămâne activă pentru următoarea zi eligibilă. Nu redeclanșa alarma în același minut după oprire.

#### Probe de acceptare pe placă

1. Programează alarma pentru 07:05 și activeaz-o. Cu temperatura afișată, verifică declanșarea la trecerea de la 07:04 la 07:05.
2. Repetă proba cu alarma dezactivată și verifică absența semnalului sonor.
3. Repornește placa și verifică păstrarea orei programate și a stării de activare. Înainte de obținerea unei ore valide, alarma trebuie să rămână silențioasă.
4. Cu alarma activată, schimbă ora de la 07:05 la 07:10 înainte de 07:05. Verifică absența semnalului la 07:05 și declanșarea la 07:10.
5. Cu P10 pe OFF și Wi-Fi deconectat după sincronizare, lasă alarma să sune fără intervenție. Verifică alternanța sonoră de 500/500 ms, două cicluri vizuale pe secundă și oprirea la 60 s.
6. În modul 1, apasă SW1 la 23:58:10 în timpul alarmei. Verifică reluarea la 00:03:10, apoi apasă SW2. Verifică dezactivarea modului 1.
7. Pentru modurile 2–5, simulează o săptămână. În modul 5 selectează marți și joi. Verifică zilele de declanșare, inclusiv după repornire. Oprirea prin SW2 trebuie să păstreze programarea și să prevină o a doua declanșare în același minut.

### REQ-27 — Starea alarmei pe punctul zecimal U4

În timpul afișării orei, atât în modul automat, cât și în cel manual, punctul zecimal al cifrei U4 indică starea alarmei. În timpul amânării, semnalizarea de amânare are prioritate.

| Starea alarmei | Punctul zecimal U4 |
| --- | --- |
| Dezactivată | Stins |
| Activată | Aprins continuu |
| Amânată prin SW1 | Clipește la 2 Hz |

Indicatorul de alarmă se afișează numai pe ecranul orei. Înainte de prima sincronizare NTP, U4 participă exclusiv la animația din REQ-01. Punctul U2 indică independent pierderea Wi-Fi conform REQ-06.

#### Probe de acceptare pe placă

1. Afișează ora și activează, apoi dezactivează alarma. Verifică aprinderea continuă, apoi stingerea punctului U4.
2. Amână alarma cu SW1. Afișează ora și întrerupe conexiunea Wi-Fi. În 10 s verifică 20 de cicluri pe U4 și 10 cicluri pe U2, cu D1 și D2 stinse. Restabilește Wi-Fi în timpul amânării și verifică dacă U4 continuă să clipească la 2 Hz.
3. Cu alarma activată, urmărește ciclul automat. Verifică dispariția indicatorului de alarmă pe ecranele de dată și temperatură și reapariția lui odată cu ora.

### REQ-28 — Configurarea și reconfigurarea Wi-Fi

La pornire fără credențiale memorate sau la cererea utilizatorului prin SW2, ceasul activează punctul de acces local `Ceas_ESP32_XXXX`. Sufixul `XXXX` identifică dispozitivul. Conform D32, punctul de acces este protejat WPA2 cu parolă individuală stabilită local la inițializare și se închide după 10 minute sau la configurarea reușită. D31 stabilește stocarea într-o partiție NVS dedicată cu chei derivate prin HMAC.

1. Utilizatorul se conectează la punctul de acces și deschide `192.168.4.1` în browser.
2. Selectează rețeaua și introduce parola în interfața web. Butonul SW2 doar pornește configurarea.
3. Ceasul verifică noua conexiune înainte de a salva credențialele în NVS criptat. Dacă încercarea eșuează, păstrează credențialele anterioare și permite corectarea datelor.
4. După conectarea reușită și salvare, ceasul dezactivează punctul de acces și solicită sincronizarea NTP. Până la prima sincronizare afișează numai animația din REQ-01. Dacă ora era deja validă, rămâne aplicabilă REQ-06.

**Comanda de reconfigurare.** În afara meniului, când alarma nu sună, ține apăsat numai SW2 timp de 5 s. La atingerea pragului, ceasul pornește reconfigurarea o singură dată. Eliberarea butonului nu execută și comanda scurtă din REQ-13. În meniu, SW2 păstrează funcția de incrementare rapidă. Combinația SW1 + SW2 rămâne rezervată meniului conform REQ-24.

#### Probe de acceptare pe placă

- Pornește fără credențiale. Verifică disponibilitatea paginii locale, animația de pornire și oprirea punctului de acces după configurarea reușită.
- Din modul manual, ține apăsat SW2. Verifică lipsa activării înainte de 5 s, o singură activare la prag și absența revenirii în modul automat la eliberare.
- Verifică separat apăsarea scurtă a SW2, menținerea lui în meniu peste 5 s și combinația SW1 + SW2. Niciuna nu trebuie să pornească reconfigurarea Wi-Fi.
- Încearcă o parolă greșită și verifică păstrarea configurației anterioare. Repetă cu date valide și verifică reconectarea la noua rețea după repornire.

### REQ-29 — Acces liber la interfața web din rețeaua locală

După conectarea ceasului la rețeaua locală, orice dispozitiv din acea rețea care poate comunica cu ceasul poate consulta și modifica setările web din REQ-23 fără cont sau parolă de autentificare. Interfața păstrează ascunsă parola Wi-Fi salvată. Această decizie privește exclusiv accesul web local. Protecția punctului de acces temporar din REQ-28 este stabilită prin D32.

**Probă de acceptare.** De pe un al doilea dispozitiv din rețeaua locală, deschide interfața într-o fereastră privată. Verifică dacă poți modifica și salva durata afișării datei fără autentificare. Verifică din meniul fizic valoarea salvată, apoi restabilește valoarea inițială. Confirmă că interfața nu transmite browserului parola Wi-Fi memorată.

### REQ-30 — Actualizarea firmware-ului prin OTA

Actualizarea aplicației se face din interfața web locală, fără cablu USB. Accesul liber din REQ-29 permite inițierea cererii. Fiecare actualizare necesită și confirmare fizică pe ceas.

1. Utilizatorul selectează fișierul de aplicație `.bin` generat de ESP-IDF pentru Ceas_ESP32 și ESP32-C3.
2. Ceasul afișează intermitent `UPd`. Pentru confirmare, utilizatorul apasă SW1 după apariția mesajului și îl menține apăsat 3 secunde. În așteptarea confirmării, SW2 sau 30 de secunde de inactivitate anulează cererea. La anulare, ceasul revine la afișarea anterioară fără scriere în flash sau repornire. Confirmarea este valabilă o singură dată, exclusiv pentru cererea curentă. Apăsările obișnuite de navigare sau de oprire a alarmei nu trebuie să autorizeze actualizarea.
3. După confirmare, ceasul și browserul afișează progresul transferului în procente. Browserul prezintă și rezultatul verificărilor. Ceasul scrie în partiția inactivă. Înainte de activare verifică integritatea, compatibilitatea cu proiectul și dispozitivul, precum și autenticitatea prin semnătură digitală verificată pe dispozitiv. Respinge imaginile nesemnate, modificate sau incompatibile.
4. Dacă transferul se întrerupe sau verificarea eșuează, versiunea curentă rămâne selectată. La eroare, ceasul afișează `Err`, iar browserul explică motivul. După verificarea reușită și selectarea noii aplicații, ceasul afișează `donE` și repornește automat. Mesajul indică finalizarea instalării. Autotestul urmează după repornire.
5. La prima pornire, noua aplicație execută un autotest local. Confirmă versiunea numai după succes. La eșec solicită revenirea la versiunea validă anterioară și repornirea. Dacă prima pornire se întrerupe înaintea confirmării, revenirea se face la următoarea pornire. Lipsa internetului sau a sincronizării NTP nu constituie singură un eșec al autotestului.
6. Păstrează setările NVS, inclusiv credențialele protejate, duratele, corecția temperaturii, calibrarea separatorului și alarma, atât după actualizare, cât și după revenire.

**Condiții de implementare.** Verifică memoria flash disponibilă pentru două partiții de aplicație OTA, partiția `otadata` și datele persistente. Activează `CONFIG_BOOTLOADER_APP_ROLLBACK_ENABLE` și păstrează o imagine anterioară validă. Vezi [documentația ESP-IDF pentru OTA pe ESP32-C3](https://docs.espressif.com/projects/esp-idf/en/stable/esp32c3/api-reference/system/ota.html).

#### Probe de acceptare pe placă

- Verifică afișarea intermitentă a mesajului `UPd`. Testează separat anularea prin SW2 și expirarea după 30 s de inactivitate. În ambele cazuri verifică revenirea la afișarea anterioară fără scriere în flash sau repornire.
- Verifică dacă o apăsare de 2 s pe SW1 lasă cererea în așteptare și dacă o apăsare continuă de 3 s confirmă o singură actualizare.
- Încearcă separat o imagine incompatibilă, una cu semnătură invalidă și un transfer întrerupt. Verifică mesajul `Err`, explicația din browser și păstrarea aplicației curente.
- Instalează o versiune validă. Verifică progresul procentual pe ambele afișaje, mesajul `donE` înainte de repornirea automată, confirmarea versiunii noi și păstrarea setărilor.
- Într-un test controlat, simulează eșecul autotestului și, separat, o repornire înainte de confirmare. Verifică în ambele cazuri revenirea la versiunea anterioară și păstrarea setărilor.

### REQ-31 — Resetare parțială (P11)

Singura opțiune de resetare a setărilor, disponibilă atât în meniul fizic, cât și în interfața web, este resetarea parțială. Aceasta păstrează SSID-ul, parola Wi-Fi și firmware-ul instalat. Restabilește valorile implicite ale celorlalte setări ale ceasului, inclusiv duratele de afișare, corecția temperaturii, luminozitatea, configurarea NTP, confirmările sonore și alarma. Alarma revine în starea dezactivată. Configurarea IPv4 revine la DHCP conform REQ-32. Numele mDNS revine la `ceas.local` conform REQ-33.

Resetează selectiv setările aplicației. Nu șterge integral partiția NVS. Schimbarea rețelei Wi-Fi rămâne disponibilă separat prin REQ-28.

#### Probe de acceptare pe placă

1. Configurează o rețea disponibilă, modifică duratele de afișare, limitele P05–P08 și intervalul NTP, activează alarma și notează versiunea firmware.
2. Efectuează resetarea parțială. După repornire verifică reconectarea la aceeași rețea fără reintroducerea parolei și păstrarea versiunii firmware.
3. Verifică duratele implicite de 20/5/5 s, intervalul NTP de 30 de minute și dezactivarea alarmei. Verifică revenirea la reglaj automat cu P05 = 0, P06 = 15, P07 = 2% și P08 = 50%. Repetă proba pentru ambele interfețe.

### REQ-32 — Configurarea IPv4 din interfața web

Pentru conectarea ceasului la rețeaua Wi-Fi locală, utilizatorul alege din browser unul dintre cele două moduri. Selecția și parametrii salvați se păstrează în NVS la repornire.

| Mod | Comportament |
| --- | --- |
| DHCP (implicit) | Ceasul obține automat configurația IPv4 la prima configurare și după resetarea parțială P11. |
| IP static | Utilizatorul introduce adresa IPv4 a ceasului, masca de subrețea, adresa gateway-ului și adresa serverului DNS. |

Interfața afișează modul și adresa curentă. Înainte de aplicarea unei adrese statice, validează câmpurile și indică adresa la care va putea fi redeschisă pagina. Dacă datele sunt invalide, indică eroarea și păstrează configurația activă. Modificarea se aplică numai conexiunii la rețeaua locală. Punctul de acces temporar din REQ-28 păstrează adresa `192.168.4.1`.

#### Probe de acceptare pe placă

1. La prima configurare, conectează ceasul la o rețea cu server DHCP și verifică adresa atribuită automat.
2. Introdu o adresă IPv4 cu un octet mai mare decât 255. Verifică respingerea valorii și păstrarea conexiunii curente.
3. Configurează o adresă statică liberă din subrețeaua de test. Redeschide pagina la noua adresă. Repornește ceasul și verifică păstrarea adresei și sincronizarea cu serverul NTP configurat prin nume.
4. Selectează din nou DHCP. Verifică obținerea automată a configurației, inclusiv după repornire. Repetă trecerea de la IP static la DHCP prin P11 și verifică păstrarea credențialelor Wi-Fi.

### REQ-33 — Acces local prin mDNS

În rețeaua locală, interfața web a ceasului este accesibilă implicit la `http://ceas.local` de pe dispozitive care acceptă mDNS. Accesul direct prin adresa IPv4 curentă rămâne disponibil atât în modul DHCP, cât și cu IP static.

Utilizatorul poate modifica numele din interfața web. De exemplu, pentru numele `ceas-birou`, interfața afișează adresa completă `http://ceas-birou.local`. Ceasul păstrează numele în NVS la repornire. Resetarea parțială P11 restabilește numele implicit. Fiecare ceas din aceeași rețea poate primi un nume distinct.

#### Probe de acceptare pe placă

1. De pe un dispozitiv cu mDNS, deschide aceeași interfață prin `http://ceas.local` și prin IP. Repetă testul cu DHCP și cu IP static.
2. Schimbă numele în `ceas-birou`, repornește ceasul și verifică accesul prin `http://ceas-birou.local` și prin IP.
3. Execută P11 și verifică accesul prin `http://ceas.local` după reconectarea la Wi-Fi.

### REQ-34 — Pagina de diagnostic „System Status”

Interfața web locală include o pagină de diagnostic accesibilă conform REQ-29. Valorile se actualizează automat, fără reîncărcarea manuală a paginii. Afișează datele reale ale dispozitivului și marchează explicit valorile indisponibile. Pagina nu expune parole sau chei.

| Nr. | Informație | Conținut afișat |
| ---: | --- | --- |
| 1 | Versiune firmware | Versiunea aplicației aflate în execuție |
| 2 | Versiune ESP-IDF | Versiunea folosită la compilarea aplicației |
| 3 | Timp de funcționare | Zile, ore, minute și secunde de la ultima pornire |
| 4 | Adresă IP | Adresa IPv4 curentă în rețeaua locală |
| 5 | Adresă MAC | Adresa interfeței Wi-Fi în mod stație |
| 6 | Intensitate semnal Wi-Fi | RSSI în dBm |
| 7 | Ultima sincronizare NTP | Data și ora locală ale ultimei sincronizări reușite sau „Nesincronizat” dacă nu există o sincronizare cunoscută |
| 8 | Temperatura măsurată | Valoarea citită de la DS18B20 în °C, înaintea corecției |
| 9 | Temperatura corectată | Aceeași măsurătoare plus offsetul configurat, în °C, înainte de rotunjirea pentru afișajul LED |
| 10 | Fotorezistor | Valoarea ADC brută de pe GPIO0 |
| 11 | Luminozitatea cifrelor | Nivelul curent HT16K33, între 0 și 15 |
| 12 | Luminozitatea separatorului | Factorul de umplere PWM în procente pentru faza aprinsă a D1 și D2 |
| 13 | Starea DS18B20 | Rezultatul ultimei citiri, inclusiv eventualele erori |
| 14 | Starea HT16K33 | Rezultatul ultimei comunicări I²C. Acesta nu certifică aprinderea fizică a segmentelor. |
| 15 | Memorie RAM liberă | Memoria heap disponibilă, cu unitatea de măsură |
| 16 | Cauza ultimei resetări | Motivul raportat de sistem la pornire |

#### Probe de acceptare pe placă

1. Deschide pagina și verifică prezența celor 16 câmpuri. Urmărește avansul timpului de funcționare și schimbarea valorii ADC la umbrirea fotorezistorului, fără reîncărcare manuală.
2. Pentru o citire de test de 24,375 °C și o corecție de −0,5 °C, verifică afișarea simultană a valorilor 24,375 °C și 23,875 °C. Afișajul LED trebuie să indice 24 °C.
3. Simulează o eroare DS18B20. Verifică semnalarea erorii și marcarea ambelor temperaturi ca indisponibile până la prima citire validă. Verifică separat raportarea unei erori de comunicație cu HT16K33.
4. Verifică actualizarea datei și orei ultimei sincronizări numai după un răspuns NTP valid. Dacă browserul pierde legătura cu ceasul, marchează datele ca neactualizate până la reluarea comunicării.

### REQ-35 — Pagina web „Hardware Test”

Pagina permite pornirea individuală a celor 15 teste de mai jos. Afișează testul activ și rezultatul disponibil. Pentru probele vizuale și sonore, indică ce trebuie să observe utilizatorul. Executarea comenzii software nu confirmă singură funcționarea fizică.

| Nr. | Test | Comportament și verificare |
| ---: | --- | --- |
| 1 | Afișaj complet | Aprinde toate segmentele a–g și punctele zecimale pe U1–U4. Verifică vizual modelul `8.8.8.8.`. |
| 2 | Segmente | Aprinde succesiv a, b, c, d, e, f, g și dp pe cele patru cifre. La fiecare pas verifică aprinderea exclusivă a segmentului selectat. |
| 3 | Digiți | Activează individual U1, U2, U3 și U4 în ordine fizică. Verifică dacă celelalte poziții rămân stinse. |
| 4 | Cifre | Afișează succesiv cifrele 0–9 pe toate pozițiile. Verifică forma fiecărei cifre. |
| 5 | Separator | Aprinde și stinge simultan D1 și D2 prin GPIO5. Respectă conexiunea comună cu LCD_RST de pe J3 descrisă în [PINOUT.md](PINOUT.md). |
| 6 | Luminozitate | Parcurge toate cele 16 niveluri HT16K33, de la 0 la 15. Afișează în browser nivelul comandat. Limitele personalizate din NVS rămân intacte. |
| 7 | Buzzer | Comandă un singur impuls de 500 ms. Oprirea impulsului este controlată de ceas, independent de conexiunea cu browserul. |
| 8 | Butoane | Afișează separat în browser apăsarea și eliberarea SW1 și SW2. În timpul probei, apăsările nu modifică setările și nu inițiază alte comenzi. |
| 9 | DS18B20 | Afișează în °C temperatura citită înainte de aplicarea corecției și de rotunjire. Raportează o citire invalidă fără a afișa o valoare veche ca actuală. |
| 10 | Fotorezistor | Afișează valoarea ADC brută de pe GPIO0. Verifică variația la umbrire și iluminare. |
| 11 | I²C | Cu OE activ pe GPIO10, detectează dispozitivele care răspund și enumeră adresele de 7 biți în hexazecimal. Distinge lipsa răspunsurilor de o eroare de magistrală. |
| 12–15 | Ritmuri de alarmă | Clasic 1 s, Trei bipuri 4 s, Răsărit 3 s, Marș 2 s. Un ciclu, fără salvare. |

#### Revenirea la funcționarea normală

La terminarea, anularea sau eșecul unei probe, ceasul oprește comenzile de test și revine automat la regimul anterior, manual sau automat. Restabilește reglarea luminozității și semnalizările corespunzătoare stării curente. Ora continuă să avanseze pe durata testului. Testele nu modifică setările memorate în NVS.

#### Probe de acceptare pe placă

1. Rulează fiecare test și compară comportamentul cu tabelul. Consemnează separat observațiile vizuale și sonore.
2. Pornește o probă din modul automat și alta din modul manual. Verifică la final reluarea modului anterior și afișarea valorilor actualizate.
3. Anulează o secvență de afișare și simulează o eroare de senzor. Verifică revenirea automată în ambele situații.
4. Compară setările înainte de teste, imediat după ele și după repornire. Verifică inclusiv limitele de luminozitate, corecția temperaturii și programarea alarmei.

## Detalii încă nespecificate

- Administrarea cheilor de semnare OTA.

- Procedura de inițializare a cheii HMAC și a parolei individuale a punctului de acces.


- Confirmarea resetării parțiale în meniul fizic și în interfața web.

- Reprezentarea literelor pe șapte segmente.


Respectă [AGENTS.md](../AGENTS.md) pentru protecția credențialelor și raportarea probelor. Exemplele de test nu stabilesc valori implicite.
