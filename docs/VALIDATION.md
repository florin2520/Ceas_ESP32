# Validarea Ceas_ESP32 v1.0.0

27 decembrie 2026 · T8.01 și T8.04 finalizate · ESP32-C3 · ESP-IDF v6.0.3

**Verdict** — v1.0.0 instalată prin OTA, ora confirmată, setările păstrate. Rezultatele istorice și limitele probelor sunt detaliate mai jos.

## Istoricul validării

v1.0.0-rc.2, D45. MCP 54,4 s, jurnal 12704, zero erori și avertismente. Imagine semnată verificată, 1.118.208 octeți, SHA256 dd695b65e5d73778a5cf27bb2c92231fe110555f3479d5c1fe8d530ea52a1ffb. QEMU: citiri valide la 2 s, reîncercări la 10 s. Testul inițial cerea o singură citire, apoi o rulare a eșuat intermitent. Două repetări au trecut. Revenirea OTA a trecut. Citirile reale au fost verificate pe COM8. Celelalte probe rc.2 rămân deschise.
25.12.2026, 22:13:51. HTTP confirmă v1.0.0-rc.2, reset software, uptime 62 s, NTP 22:12:53, P04=-3,0 °C, revizia 54. Utilizatorul nu a observat secvența V-18/V-20. La 72–78 s, 12 citiri HTTP identice la 22,125 °C brut, 19,125 °C corectat. Intervalul a fost măsurat ulterior prin COM8.

## Rezultate pe versiunile candidate

## Versiunea verificată

Codul de la commitul `f6229c6` cu identificatorul modificat în `CMakeLists.txt`. Apelul MCP a durat 51,9 s. Jurnalul 22336 conține zero erori și zero avertismente de compilare. Imaginea nesemnată are 1.114.112 octeți. Fișierul OTA semnat ocupă 1.118.208 din 2.031.616 octeți în fiecare slot, aproximativ 55,04%.

- Fișier local `build-workshop/Ceas_ESP32-v1.0.0-rc.1-ota.bin`. Semnătura RSA verificată cu cheia publică D43.
- SHA-256 `82a099a6176142a231193abe50577348343e2846b9f765f3c12983aac546411e`.
- [Regresii QEMU](../tests/simulate_frames.py) · `python -B tests/simulate_frames.py` a trecut, inclusiv comparația lungimii semnate. Transferul folosește operații Flash simulate.
- [Revenire QEMU](../tests/simulate_rollback.py) · `python -B tests/simulate_rollback.py` a trecut cu bootloaderul real și imagini de test semnate cu o cheie temporară. Au fost verificate pornirea fără Wi-Fi/NTP, starea VALID și revenirile după INVALID și ABORTED.

## Prima probă pe placă

25.12.2026, 21:18:39. Instalare OTA confirmată prin HTTP după reset software, uptime 19 s. Ora a apărut, ultima sincronizare NTP la 21:18:25. P01–P21 identice, revizii 45 și 6, IP static 192.168.10.103. Rezultate parțiale pentru REQ-01, REQ-04, REQ-15, REQ-30 și REQ-32. Slotul activ nu a fost citit.
V-03 / REQ-03, rc.1. Trecut. D1/D2 au clipit simultan de 10 ori în 10 s la lumina becului și de 10 ori în 10 s cu R22 acoperit.
V-01 / REQ-01, rc.1. Marcată ca realizată la cererea utilizatorului. HTTP la 21:22:26, uptime 246 s, reset software, ultima sincronizare 21:18:25. La acea citire, realimentarea și secvența punctelor nu erau confirmate.
La 21:23:54, HTTP a confirmat reset Alimentare, uptime 63 s și sincronizare la 21:22:57. Ordinea punctelor și starea D1/D2 rămân neconfirmate separat.
V-02 / REQ-02. Utilizatorul a observat trecerea 23:59 la 0:00 în noaptea anterioară instalării rc.1. Pe rc.1, QEMU a trecut toate cazurile. Imaginea de test pe placă a fost refuzată. V-04, referință rc.1 la 21:22:57, P09=30 min.
V-04 / REQ-04, realizată la cerere. Verificarea anterioară T4.09 a confirmat două intervale de 30 min. Pe rc.1 la 21:26:20, HTTP confirma P09=30 min, ultima sincronizare 21:22:57. Cele două intervale pe rc.1 nu au fost măsurate separat.
V-05 / REQ-05, trecută în QEMU pe rc.6. test_time_sync.c a verificat 2:59 la 4:00 primăvara și 3:59 la 3:00 toamna.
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
V-24, rc.3. Utilizatorul a confirmat închiderea automată a meniului după editarea P01/P02, accelerarea după aproximativ 3 s, trecerea 99 → 1 și oprirea la eliberarea SW2. La 26.12.2026, HTTP confirmă 15/2/2 s, revizia 64. P10 a trecut o singură dată de la OFF la ON la menținerea SW2 timp de 4 s. După anulare, HTTP confirmă P10=OFF, revizia 64. Ritmurile exacte rămân de măsurat.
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

## Matrice pe cerințe

Criteriile sunt în [REQUIREMENTS.md](REQUIREMENTS.md). Numărul fiecărei cerințe corespunde probei V din [matricea de acceptare](TESTS.md#matrice-de-acceptare). Identificatorii T trimit la [sarcini](TASKS.md) și [jurnalul probelor](TESTS.md). Coloana QEMU indică probele reluate pe codul rc.6. Testele folosesc imagini separate și periferice simulate. Coloana istorică păstrează observațiile din etapele anterioare, inclusiv cele din imaginile de atelier. Ultima coloană indică versiunea observată și verificările rămase.

| Cerință | Funcție | QEMU pe rc.6 | Istoric pe placă | Rezultat și limite |
| --- | --- | --- | --- | --- |
| REQ-01 | Pornire | T1.08 animație | T1.09, T4.08, T7.07 puncte până la sincronizare | Realizat la cerere. Detaliile vizuale rămân neconfirmate. |
| REQ-02 | Format oră | T1.08 ore și miezul nopții | T1.09 7:05, trecere la miezul nopții observată anterior | QEMU a verificat 4:23, 7:05, 10:00, 23:59 și 0:00. Proba fizică pe rc.1 rămâne deschisă. |
| REQ-03 | Separator | T1.08 cadre | T1.09 confirmare vizuală | Trecut pe rc.1 la ambele iluminări. |
| REQ-04 | NTP | T4.06 timp valid | T4.09 două intervale de 30 min | Realizat la cerere. P09=30 confirmat, intervalele măsurate anterior. |
| REQ-05 | Fus orar | T4.06 ambele tranziții | Ora locală observată, fără tranziție sezonieră | Trecut în QEMU pe rc.6, ambele tranziții. |
| REQ-06 | Pierdere Wi-Fi | T4.06 timp monoton | T4.09 minut, U2 și separator | Realizat la cerere. Accesul LAN confirmat. |
| REQ-07 | Wi-Fi fără NTP | T4.06 timp invalid | T4.08 server indisponibil, T7.07 fără internet | Trecut pe rc.1, animație și sincronizare confirmate. |
| REQ-08 | Temperatură | T2.01, T2.03 citire și segmente | T2.04 senzor conectat | 20°C confirmat pe rc.1. Celelalte valori rămân de verificat pe placă. |
| REQ-09 | Ciclu automat | T3.02 durate | T3.07 durate memorate | Trecut pe rc.1 la 15/2/2, 20/5/5 și 20/8/5 s. |
| REQ-10 | Eroare DS18B20 | T2.01, T2.03 absență și revenire | T2.04 defect injectat pe placă, U12 conectat | T2.04 deconectare reală pe montaj adecvat. |
| REQ-11 | Luminozitate | T2.05 ADC și curbe | T2.06 bec, umbrire, lanternă | Trecut pe rc.1, inclusiv calibrarea separată P07. |
| REQ-12 | SW1 manual | T3.02, T3.04 pagini | T3.07 selecție manuală | Trecut pe rc.1. |
| REQ-13 | SW2 automat | T3.04 reluare | T3.07 revenire | Trecut pe rc.1. |
| REQ-14 | Comandă unică | T3.04 filtrare | T3.07 gesturi | Trecut pe rc.1. |
| REQ-15 | Persistență | T3.06 NVS | T3.07 și T7.06 salvare și repornire | P01–P21 identice după revenirea la rc.6. |
| REQ-16 | Buzzer | T5.04 alarmă, T6.07 semnalizare | P10 activ, bipuri audibile | P10 ON/OFF și persistența confirmate. Rămâne măsurarea 50/100 ms. |
| REQ-17 | Dată | T1.08 coduri lunare | T1.06 segmente | 25dE confirmat. Celelalte date verificate în QEMU. |
| REQ-18 | Valori negative | T2.03 semn și format | T2.04 variantă de atelier | Trecut pe placă cu valori injectate, imagine de atelier rc.1. |
| REQ-19 | Offset | T2.03 corecție | T3.07 P04 memorat | Trecut pe rc.1, P04 memorat. |
| REQ-20 | Rotunjire | T2.03 jumătăți și praguri | T2.04 afișare de atelier | Trecut pe placă cu valori injectate, imagine de atelier rc.1. |
| REQ-21 | Configurare | T3.05, T6.01 validare | T6.02 P02 în ambele sensuri | Trecut pe rc.2, P02 verificat în ambele sensuri. |
| REQ-22 | Reguli comune | T3.05, T6.01 limite | T6.02 conflict de revizie | P02=0 și P07>P08 respinse. Limite egale 20% confirmate. P02=6 s păstrat după realimentare. Limitele complete rămân deschise. |
| REQ-23 | Opțiuni | T6.01 parametri publici | T6.02, rc.6 | 16 web și 12 locale confirmate. |
| REQ-24 | Meniu | T3.04, T3.05 gesturi | T3.07 salvare și anulare | Anulare, accelerare și trecere 99 → 1 confirmate. P10 comutat o singură dată. Rămân ritmurile exacte. |
| REQ-25 | Durate minime | T3.05, T6.01 validare | T3.07 durate pozitive | Două cicluri 15/1/1 s confirmate. Trecut pe rc.3. |
| REQ-26 | Alarmă | T5.04 moduri, amânare și DST | T5.05, T7.07 sonerie și oprire | Oprire la 60 s confirmată inclusiv fără Wi-Fi. Rămân amânarea peste miezul nopții, suspendarea meniului. |
| REQ-27 | Indicator U4 | T5.04 stări | T5.06 stins, aprins și amânat | U4 confirmat. Ritmurile fără Wi-Fi confirmate. Ciclul automat confirmat. Trecut pe rc.3. |
| REQ-28 | Wi-Fi | T4.02 validare intrări | T4.03 conectare și reconfigurare | Rezultat T4.03 păstrat la cerere. |
| REQ-29 | Acces LAN | T6.01 validare formular | T6.02 configurare web | Salvare fără cont confirmată. P02 restabilit la 2 s, revizia 75. V-29 trecută. |
| REQ-30 | OTA | T7.02, T7.03 și revenire QEMU | T7.05–T7.07 transfer, reveniri și alarmă | Instalare rc.6, rezultate anterioare păstrate. Antet ESP32-S3 respins în browser și QEMU pe rc.6. |
| REQ-31 | P11 | T6.04 confirmare și recuperare | T6.05 web și meniu | Trecut pe rc.6. |
| REQ-32 | IPv4 | T4.04 adresă, mască și gateway | T4.05 DHCP, static și adresă invalidă | T4.05 păstrat. DHCP după P11 confirmat pe rc.6. |
| REQ-33 | mDNS | T4.04 validare nume | T4.05 redenumire, acces intermitent ulterior | Acces prin IP și ceas.local confirmat pe rc.3. Revenirea prin P11 confirmată. |
| REQ-34 | System Status | T6.06 valori și erori | rc.3, imagini de test rc.4 și rc.6 | Trecut. Erori DS18B20 și HT16K33 simulate. |
| REQ-35 | Hardware Test | T6.07 secvențe și oprire | T6.08 trecută | 11 probe trecute, revizia 75. Anulare confirmată. Închiderea filei confirmată. NVS păstrat după repornire. Eroare DS18B20 simulată, revenire confirmată. V-35 trecută. |

T8.04 / V-30, 27.12.2026. QEMU, tests/simulate_frames.py, 16,5 s. Antetul ESP32-S3 a fost respins cu ESP_ERR_INVALID_ARG pe ESP32-C3, înainte de deschiderea slotului OTA. Suita a trecut.

V-30, 27.12.2026. Am executat în Node.js codul JavaScript din `lan.c` cu interfața și cererea simulate. În copia din memorie a imaginii rc.6, identificatorul ESP32-S3 (9) a produs mesajul „Imagine incompatibila sau fara bloc de semnatura.” și zero cereri. Cu identificatorul ESP32-C3 (5) s-a inițiat o cerere simulată.

V-30, rc.6, 27.12.2026. Prima cerere (UPd) a folosit alt fișier. La selectarea V30-TEST-ESP32S3-RESPINGERE.bin, utilizatorul a confirmat mesajul „Imagine incompatibila sau fara bloc de semnatura.” Proba de respingere în browser a trecut.

27.12.2026. Reinstalare OTA rc.6. Utilizatorul a observat donE pe afișajul ceasului. După reconectare, /api/status a raportat v1.0.0-rc.6, Reset software, uptime 18 s. Fila OTA a fost închisă. Verificarea vizuală se amână până la următoarea actualizare. Node.js, interfață simulată: HTTP 200 și done afișează mesajul de succes cu trimitere la System Status, rebooting afișează "Ceasul reporneste."

27.12.2026. v1.0.0 pregătită pentru validare pe placă. ESP32-C3, ESP-IDF v6.0.3-dirty, MCP 67,7 s, jurnal 25652, zero erori și avertismente. QEMU simulate_frames.py trecut. Imagine semnată verificată Ceas_ESP32-v1.0.0-ota.bin, 1 118 208 octeți, SHA256 2c6fb92cdbc76540cd2ed62405a8421fd95babfb8c1a7c8c84f9fc714ddc904c. Placa rulează v1.0.0. T8.04 finalizată.

27.12.2026. OTA rc.6 → v1.0.0. Utilizatorul a confirmat mesajul din browser: „Imagine verificată. Ceasul va reporni automat. Verifică versiunea în System Status după reconectare.” HTTP la 13 s după reset software: v1.0.0, NTP 14:07:30. P01–P21 identice, revizii ceas 79 și rețea 8. Utilizatorul a confirmat ora corectă pe afișaj.

## Limitele validării


- V-01, V-04 și V-06 au fost marcate la cerere. Lipsesc confirmarea ordinii punctelor, două intervale NTP măsurate pe candidatul curent și numărătoarea U2. V-02, V-08 și V-17 au acoperire fizică parțială.
- D47 · 27.12.2026 · La cererea utilizatorului, retragem proba fizică T2.04 cu senzor detașabil. U12 este lipit pe placă. Rezultatul QEMU se păstrează. Deconectarea fizică nu a fost verificată. T5.05 și T5.06 încheiate pe baza probelor anterioare și a confirmării utilizatorului din 27.12.2026. Ritmurile soneriei și cifrelor au fost verificate în QEMU.
- V-16, V-22, V-24 și V-26 rămân parțiale. Amânarea peste miezul nopții a fost amânată la cerere. V-28, V-30, V-32 și V-33 folosesc și rezultate istorice. Mesajul de succes OTA a fost confirmat la instalarea v1.0.0.
- T8.04 finalizată. Copia criptată separată a cheii OTA a fost confirmată de utilizator. Pachetul final include sursele, imaginea semnată și SHA256SUMS.
