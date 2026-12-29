# Configurarea ceasului

Revizia 0.2 · Referință pentru [cerințele v0.29](REQUIREMENTS.md). În tabel, „propus” identifică valori încă neaprobate. Numele de câmp sunt sugestii pentru cod. Limitele și valorile implicite se definesc o singură dată în componenta settings.

## Meniul și persistența (T3.05–T3.06)

Cu ora validă, ține SW1 și SW2 timp de 3 s. Codul apare o secundă, apoi vezi valoarea. SW1 scurt avansează, SW2 modifică imediat valoarea. La P11 apasă scurt SW2 pentru rSt. Confirmă cu SW1 timp de 3 s. SW2 din nou sau 30 s de inactivitate anulează. P15–P21 apar numai în modul 5.

SW1 ținut 3 s trimite copia validată către sarcina de stocare. Apar patru liniuțe până la confirmarea NVS, apoi meniul se închide. Dacă în modul 5 nu ai ales nicio zi, apare `Err` o secundă și poți continua editarea. După 30 s fără activitate meniul se închide fără aplicare. La eșec apare `Err` și configurația activă se păstrează. La conflict de revizie, copia de editare se reîncarcă din ultima configurație confirmată. La pornire se citește cheia `config_v2` din spațiul `clock_settings`. Formatul include versiunea structurii, revizia și ultima apariție locală a alarmei. În lipsa cheii noi, se încarcă formatul v1 din `config`, păstrând valorile memorate. Prima scriere folosește schema 2. Dacă datele sunt incompatibile, ceasul folosește valorile implicite și blochează scrierea în acel spațiu; recuperarea necesită diagnostic.

## Parametri comuni meniului fizic și interfeței web

În v0.6.0-dev.1 deschide `http://ceas.local/clock` sau linkul Configurare ceas și alarmă din pagina LAN. Modifică valorile și apasă Salvează setările. Confirmarea apare după scrierea în NVS. Dacă o altă interfață a salvat între timp, recitește valorile înainte de o nouă editare. P11 urmează în T6.04. Configurarea credențialelor Wi-Fi rămâne în portalul AP protejat.

| Cod | Câmp propus | Valoare inițială | Limite și efect |
| --- | --- | --- | --- |
| P01 | `time_s` | 20 s | 1–99 s |
| P02 | `date_s` | 5 s | 1–99 s |
| P03 | `temp_s` | 5 s | 1–99 s |
| P04 | `offset_tenths` | 0,0 °C | Pas 0,1 °C. Domeniu −9,9…+9,9 °C |
| P05 | `digits_min` | 0 | 0–15. Nivel minim HT16K33, cifrele rămân aprinse |
| P06 | `digits_max` | 15 | 0–15. Nivel maxim HT16K33 |
| P07 | `colon_min_pct` | 2% | 2–100%. PWM minim în faza aprinsă |
| P08 | `colon_max_pct` | 50% | 2–100%. PWM maxim în faza aprinsă |
| P09 | `ntp_minutes` | 30 min | 1–999 min |
| P10 | `key_beeps` | OFF | Numai confirmări sonore. Alarma rămâne independentă. |
| P11 | Acțiune | Inactivă | Resetare parțială. P11 rămâne zero. Marcajul temporar de recuperare se elimină după aplicarea ambelor setări. |
| P12 | `alarm_hour` | 07 | 0–23 |
| P13 | `alarm_minute` | 00 | 0–59 |
| P14 | `alarm_mode` | 0 | 0–5, implicit dezactivată |
| P15–P21 | `alarm_days` | Selecție inactivă în modul 0 | Luni–duminică în ordine, câte un ON/OFF. Numai în modul 5, cu minimum o zi selectată la salvare. |
| P22 | Ritm alarmă | 0 | Doar /clock. 0 Clasic, 1 Trei bipuri, 2 Răsărit, 3 Marș. |

[D27](DECISIONS.md) stabilește codurile, valorile implicite și limitele P01–P09 pentru ambele interfețe. Limitele sunt incluse. P05 ≤ P06 și P07 ≤ P08, inclusiv egalitatea. Validează toate câmpurile înainte de salvare. Pentru P01–P03, 0 s este invalid. Nivelul 0 la cifre reprezintă intensitatea minimă.

### Alarmă

| Mod | Selecție |
| --- | --- |
| 0 | Dezactivată |
| 1 | Următoarea apariție, o singură dată |
| 2 | Zilnic |
| 3 | Luni–vineri |
| 4 | Sâmbătă și duminică |
| 5 | Zile alese individual |

La declanșare, SW1 amână 5 minute și SW2 oprește. După 60 s fără intervenție semnalizarea încetează. Punctul U4 este aprins pentru alarmă activă și clipește la 2 Hz în timpul amânării pe pagina orei.

La schimbarea orei, alarma sună o singură dată în ora repetată și omite minutul inexistent (D38). În modul 1, omisiunea nu dezactivează programarea. Dacă alarma începe în timpul editării, meniul este suspendat și se reia cu valorile temporare păstrate (D41). P10 ON permite bipurile de 50 ms și 100 ms aprobate prin D39.

## Configurări disponibile numai din browser

| Grup | Comportament |
| --- | --- |
| Wi-Fi | SSID și parolă. Testează conexiunea înainte de a înlocui datele funcționale. Parola salvată nu se afișează. |
| IPv4 | DHCP implicit. În modul static se introduc adresa, masca, gateway-ul și DNS. |
| mDNS | Nume inițial `ceas`, acces prin `http://ceas.local` sau direct prin IP |
| Server NTP | Nume DNS sau adresă IPv4, configurabilă în browser. Implicit ro.pool.ntp.org (D37). |

SW2 ținut 5 s în afara meniului deschide configurarea Wi-Fi pe `Ceas_ESP32_XXXX` la `192.168.4.1`. În meniu, [D28](DECISIONS.md) stabilește pentru valorile numerice 5 pași/s după 0,5 s și 20 pași/s după 3 s de menținere. După maxim urmează minimul permis, respectând perechile P05/P06 și P07/P08. Eliberarea oprește repetarea fără pas suplimentar. ON/OFF comută o singură dată pe apăsare. SW1 + SW2 timp de 3 s deschid meniul, SW1 scurt avansează și SW2 scurt incrementează. SW1 ținut 3 s salvează. După 30 s de inactivitate se anulează modificările locale.

## Configurarea rețelei locale (T4.04)

În rețeaua locală pagina este disponibilă prin adresa IPv4 a ceasului sau prin `http://ceas.local`, pe dispozitive care acceptă mDNS. Pagina afișează adresa, modul, masca, gateway-ul și DNS-ul curente.

- DHCP este implicit. Selectează IP static numai dacă adresa este liberă și compatibilă cu subrețeaua. Introdu masca contiguă, gateway-ul din aceeași subrețea și DNS-ul. Sunt respinse adresele de rețea, broadcast, multicast, loopback și subrețelele statice care se suprapun peste AP-ul 192.168.4.0/24.
- Numele mDNS are 1–32 caractere, litere mici, cifre și cratimă în interior. Extensia .local este adăugată automat. Folosește nume distincte pentru mai multe ceasuri.
- După validare, pagina indică adresa viitoare și începe reconectarea. Configurația este confirmată prin NVS numai după obținerea IP-ului. La eșec se încearcă restabilirea configurației precedente. Reîncarcă pagina la adresa indicată pentru a confirma noua revizie.
- Dacă adresa statică devine inaccesibilă, ține SW2 5 s și alege Revenire la DHCP din portalul protejat. Aceasta păstrează credențialele memorate și numele mDNS.

## Persistență și resetare

Serverul NTP implicit aprobat este `ro.pool.ntp.org`. În LAN, câmpul Server NTP acceptă nume DNS cu litere mici, cifre și cratime sau adresă IPv4 unicast. Pagina indică ultima sincronizare reușită. P09 reglează intervalul între sincronizări de la 1 la 999 minute, implicit 30 min. Modificarea serverului sau a intervalului repornește SNTP când stația este conectată. Ora locală a României folosește regulile POSIX `EET-2EEST,M3.5.0/3,M10.5.0/4`.

Configurația publică existentă (schema 1, cheia config din clock_network) este citită cu valorile IPv4 și mDNS păstrate și serverul NTP implicit adăugat în memorie. La prima salvare se scrie schema 2 sub cheia config_v2. Cheia anterioară se păstrează pentru revenirea la versiunea precedentă.

Păstrează în NVS configurația validată și revizia ei. Separă credențialele conform [SECURITY.md](SECURITY.md). Pe pagina /clock, Resetare parțială cere confirmare separată. Ceasul repornește și adresa IP se poate schimba. La P11 revino la valorile implicite, inclusiv modul de alarmă 0, DHCP și ceas.local. Păstrează SSID-ul, parola și firmware-ul. Verifică după repornire din ambele interfețe.

Animația de pornire (250 ms pe poziție), clipirea separatorului (1 Hz), citirea normală DS18B20 (2 s) și reîncercarea după eroare (10 s) sunt temporizări de funcționare. Nu le expune automat în meniu.

v1.1.0-dev.2. Clopoței: două grupuri de câte trei bipuri, apoi un bip scurt și unul lung, ciclu de 4 s. Hardware Test (/tests) include patru butoane pentru redarea unui ciclu din fiecare ritm, fără modificarea P22 sau a programării.

v1.1.0-dev.3: P22=1 și testul 13 se numesc acum Trei bipuri. Ritmul rămâne cel din dev.2.
