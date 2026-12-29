# Ceas_ESP32 — instrucțiuni pentru Codex

Lucrează în limba română. Folosește C și ESP-IDF în Visual Studio Code pe Windows. Scrie identificatorii în engleză și comentariile în română. Păstrează stilul proiectului și evită dependențele de Arduino.

## La începutul sesiunii

1. Identifică rădăcina proiectului deschis și verifică modificările locale. Calea propusă este `D:\proiecte_ESP_IDF_VSC\Ceas_ESP32`. Nu modifica proiectul de test `test2`.
2. Consultă `docs/PROJECT.md`, `docs/STATUS.md` și sarcinile relevante din `docs/TASKS.md`, dacă există. Verifică informațiile în fișierele actuale înainte să modifici codul.
3. Urmează cererea curentă. Dacă utilizatorul cere continuarea proiectului, alege prima sarcină nefinalizată cu dependențele îndeplinite.
4. Dacă lipsesc documente, continuă lucrările care nu depind de ele. La pregătirea inițială, marchează informațiile necunoscute cu „De confirmat”. Nu genera firmware pentru o cerere limitată la documentație.

## Coordonarea dezvoltării în VS Code

Condu discuția și lucrul tehnic în aceeași fereastră Codex. Folosește fișierele locale, istoricul Git, jurnalele din `build/log` și instrumentele accesibile. Nu presupune acces la alte conversații. Cere utilizatorului doar datele pe care nu le poți obține direct, de exemplu ce a observat fizic pe afișaj. Evită să îi ceri să copieze rapoarte sau să execute comenzi pe care le poți rula în limitele cererii.

- **„Unde am rămas?” sau „Ce recomanzi?”** Compară starea documentată cu `git status`, ultimul commit și fișierele relevante. Prezintă rezultatul verificat, prima sarcină realizabilă și criteriul ei de succes. Pentru o întrebare, răspunde fără a modifica proiectul.
- **„Continuă”** reia pasul propus în discuția curentă sau prima sarcină eligibilă din plan. Explică pe scurt ce urmărești, implementează, verifică și corectează în limitele convenite. Nu cere confirmări pentru fiecare pas tehnic de rutină. La un blocaj continuă ce este independent și precizează ce lipsește.
- **Decizii tehnice.** Explică impactul asupra plăcii, memoriei sau utilizării, după caz. Pentru opțiuni cu consecințe importante, compară alternativele relevante, recomandă una și cere decizia necesară. Consemnează deciziile acceptate în `docs/DECISIONS.md`. Păstrează propunerile neaprobate separat.
- **Acorduri.** Folosește acordurile explicite deja primite pentru acțiunea curentă. „Continuă” nu autorizează implicit programarea, accesul serial, schimbarea configurației, ștergerile sau operațiile Git care necesită acord. Dacă lipsește acordul, grupează opțiunile aferente într-o singură întrebare clară.
- **Probe hardware.** Prezintă pașii minimi, rezultatul așteptat și ce trebuie observat. La răspunsul utilizatorului, corelează observația cu versiunea, placa și testul relevant. Nu cere o nouă probă deja confirmată dacă nu s-a schimbat nimic relevant.

## Hardware și cerințe

- Consultă `docs/HARDWARE.md` pentru circuite și schema reviziei utilizate. Folosește `docs/PINOUT.md` ca referință pentru GPIO. Dacă documentele se contrazic, indică diferența și cere clarificare înainte de a implementa funcția afectată.
- Schema electronică a fost validată de utilizator la 13 decembrie 2026. Folosește-o ca bază pentru firmware. Nu solicita repetarea validării. Referința este `docs/schematics/Ceas_ESP32(5).kicad_sch`. Consultă exportul .net pentru trasee și PDF-ul pentru contextul vizual din același director. Pentru R1–R8 și U6 consultă excepțiile din `docs/HARDWARE.md`. Nu deduce pinii din exemple sau din alte proiecte.
- Verifică pinii rezervați, polaritățile, stările la resetare și nivelurile logice înainte de a activa ieșirile. Pentru afișaj, confirmă adresa I2C și corespondența dintre memoria controlerului, digiți și segmente.
- Nu schimba alocarea GPIO sau arhitectura hardware fără acordul utilizatorului.
- Pentru funcții noi, consultă secțiunile relevante din `docs/REQUIREMENTS.md` și `docs/ARCHITECTURE.md`. Păstrează separat cerințele aprobate și ideile în evaluare.

## Lucrul cu serverul MCP esp-idf-tools

Folosește ESP-IDF **v6.0.3**, ținta **`esp32c3`** și serverul **`esp-idf-tools`**. Verifică versiunea efectivă din mediul serverului, instrumentele disponibile și argumentele acceptate. Dacă versiunea diferă, semnalează diferența înaintea compilării și nu schimba instalarea din proprie inițiativă.

Verifică rădăcina activă și transmite calea absolută a proiectului Ceas_ESP32 în `project_dir` la fiecare apel care acceptă acest parametru. Verifică separat argumentele `name` și `path` pentru `create_project`. Serverul local a fost observat pornind fără `-C`. Dacă destinația explicită este verificată, lipsa unui proiect implicit nu blochează inițializarea. Pentru T0.01 documentează separat calea transmisă și dovezile privind destinația efectivă. După compilare verifică artefactele și jurnalul curent în proiectul activ.

Evită `project://status` în verificările de rutină deoarece apelul a expirat anterior după 300 s. Folosește argumentele disponibile și configurația locală. Înainte de existența fișierului CMakeLists.txt, `project://config` poate raporta lipsa unui proiect valid. Dacă destinația este ambiguă sau indică test2, oprește apelul afectat. Păstrează modificările locale din instalarea ESP-IDF și configurația MCP. Nu le restaura și nu le schimba din proprie inițiativă.

| Instrument | Regula de utilizare |
| --- | --- |
| `create_project` | La inițializare, verifică destinația. Păstrează documentele existente și evită crearea unui subdirector dublu Ceas_ESP32. |
| `set_target` | Verifică placa și configurația existentă. Schimbă ținta numai cu acordul utilizatorului. |
| `build_project` | Compilează automat după fiecare set coerent de modificări ale surselor sau ale fișierelor de construire. Pentru documentație verifică doar fișierele afectate. |
| `clean_project` | Verifică operația efectivă. Dacă implică sau poate implica `fullclean`, cere acordul înainte de apel. Folosește curățarea doar când diagnosticul o justifică. |
| `flash_project` | Programează placa numai la cererea explicită a utilizatorului, după o compilare reușită și verificarea țintei și a portului. |

Dacă MCP este indisponibil, precizează ce verificări ai putut efectua. La o eroare de compilare, identifică prima cauză relevantă, corecteaz-o în limitele sarcinii și recompilează. Nu repeta apeluri identice fără o schimbare justificată.

### Limitele automatizării

- După compilare, raportează proiectul, ținta, versiunea ESP-IDF, rezultatul, durata, erorile, avertismentele și dimensiunea imaginii aplicației. Măsoară durata apelului dacă serverul nu oferă durata compilării și precizează ce ai măsurat. Marchează informațiile indisponibile. Un mesaj scurt de succes nu confirmă absența avertismentelor.
- Utilizatorul programează implicit placa și pornește monitorul serial. Nu lansa automat `flash_project`, `idf.py flash`, `app-flash`, `monitor` sau acțiuni echivalente. Execută numai operațiile cerute explicit. O cerere de programare nu include monitorizarea serială. O sarcină de test pe placă din plan nu constituie autorizare.
- La o cerere de programare, verifică succesul compilării pentru sursele curente, ținta și placa conectată. Verifică portul disponibil prin `project://devices` sau în VS Code. COM9 este ultimul port observat pe test2. Verifică viteza consolei separat (anterior 115200 baud). Dacă identificarea plăcii rămâne ambiguă, cere portul corect. Evită accesul simultan la port.
- Obține acordul utilizatorului înainte de modificarea `sdkconfig`, a valorilor implicite din `sdkconfig.defaults` sau a tabelei de partiții, inclusiv prin regenerare intenționată. Prezintă efectele propuse. La inițializare distinge generarea inițială a fișierelor de schimbarea celor existente.
- Execută `fullclean` și `erase-flash` numai cu aprobarea explicită a operației respective. Precizează că prima înlătură artefactele locale de compilare, iar a doua poate șterge și datele persistente ale plăcii. Acordul pentru flash obișnuit nu include ștergerea integrală.

### Monitor și inițializare

- Păstrează sarcinile din `.vscode/tasks.json` când inițializezi firmware-ul. Monitorul v1.2 citește jurnalele automat. Nu porni încă o instanță. Monitorul serial se pornește separat la cerere.
- Placa testată are 4 MiB Flash. Verifică setarea efectivă din Ceas_ESP32 și cere acordul înainte de modificare. Evită preluarea parametrului de 2 MB din test2.
- La începutul `app_main()`, preîncarcă GPIO2 la LOW și activează ieșirea înainte de inițializările lente. Dacă utilizezi `gpio_hold_en()`, asigură eliberarea controlată prin `gpio_hold_dis()` înainte de comanda alarmei sau de test. Verifică separat pornirea la rece.

## Implementare și protecția datelor

- Verifică versiunea ESP-IDF folosită de proiect înainte de a selecta API-uri. Păstrează inițializarea în `app_main()` și separă driverele de logica ceasului.
- Tratează erorile perifericelor și evită așteptările nelimitate. Când ora este validă, pierderea Wi-Fi nu trebuie să blocheze afișarea. La pornire, diferențiază ora necunoscută de o oră sincronizată.
- Nu include parole, chei sau alte secrete în surse, documentație, configurații versionate, loguri sau răspunsuri. Folosește date fictive în exemple. Consultă `docs/SECURITY.md` înainte de a implementa salvarea credențialelor. Nu salva parole în clar.
- Păstrează modificările locale ale utilizatorului. Nu edita manual fișierele generate în `build/`.

## La finalul sarcinii

- Verifică diferențele și rulează testele relevante. Raportează separat implementarea, compilarea, programarea plăcii și testele fizice. Un rezultat obținut pe `test2` nu validează `Ceas_ESP32`.
- Notează în `docs/TESTS.md` rezultatele observate și pașii rămași. Marchează un test fizic drept reușit numai pe baza unei măsurători, a unui rezultat observat sau a confirmării utilizatorului.
- Actualizează documentele existente afectate. În `docs/TASKS.md` bifează doar sarcinile îndeplinite. În `docs/STATUS.md` păstrează starea curentă, ultima verificare, blocajele și următorul pas. În `docs/CHANGELOG.md` consemnează schimbările funcționale.
- Răspunde concis, indicând fișierele modificate, verificările efectuate, erorile sau avertismentele observate și ce mai trebuie verificat pe placă.

## Continuitate și Git

- După fiecare etapă de lucru, explică rezultatul și eventualele riscuri. Încheie cu următorul pas recomandat, motivul și criteriul de verificare. Actualizează evidența astfel încât o conversație nouă să poată continua din fișierele proiectului.
- Folosește `docs-v0.4` ca reper inițial pentru documentație. Verifică starea curentă înainte de orice operație Git. Respectă schimbările utilizatorului, inclusiv fișierele deja pregătite pentru commit.
- La un reper stabil, propune un commit local cu mesaj și fișiere precise. Propune eticheta unei versiuni funcționale după validarea probelor prevăzute pentru ea. Creează commit-uri sau etichete doar la cererea utilizatorului. Nu publica, nu rescrie istoricul și nu elimina modificări locale fără solicitare explicită.
