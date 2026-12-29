# Protecția accesului, datelor și actualizărilor

Revizia 0.2 · Plan de implementare pentru REQ-15, REQ-28–33 și REQ-35. Mecanismele descrise urmează să fie configurate și verificate pe placa țintă.

## Limitele accesului

- Interfața locală este accesibilă fără cont, prin IP sau mDNS. Oricine are acces de rețea la serviciu poate modifica opțiunile expuse. Folosește o rețea de încredere și evită publicarea serviciului pe internet.
- Accesul liber din LAN și securitatea punctului temporar sunt decizii separate. D32 stabilește WPA2 cu parolă individuală și durata sesiunii de 10 minute. Procedura locală de inițializare se va implementa separat.
- HTTP simplu nu asigură confidențialitatea traficului. Criptarea datelor din Flash nu protejează parola în tranzit. Documentează alegerea canalului protejat pentru configurare înainte de proba cu parole reale.
- Pentru modificări folosește cereri explicite, validează originea, tipul, lungimea și câmpurile. Testează respingerea unei cereri lansate dintr-un site străin. Aceste măsuri nu împiedică un client local cu acces direct să modifice setările.

## Ciclul credențialelor

1. Primește datele noi într-un spațiu temporar separat. Nu trimite parole în URL, răspunsuri, capturi de diagnostic, consolă sau istoricul Git.
2. Testează conectarea înainte de a înlocui configurația funcțională. Verifică dacă driverul Wi-Fi persistă automat informațiile. Evită o copie suplimentară neprotejată.
3. Aplică D31 pentru partiția NVS dedicată cu derivarea HMAC a cheilor. Verifică protecția pe placa reală înainte de stocarea credențialelor.
4. Dacă salvarea eșuează, păstrează configurația anterioară și raportează eroarea. Eliberează datele sensibile temporare după utilizare. P11 resetează selectiv setările, fără ștergerea întregii partiții.
5. Pentru validare folosește o rețea izolată și credențiale de test. Verifică la repornire conectarea, absența parolei din pagini, răspunsuri și loguri și configurația efectivă a criptării. Absența unui text dintr-un jurnal nu demonstrează criptarea NVS.

## T4.01 — arhitectură aprobată (D31 și D32)

### Stocare și chei

Verificare locală ESP-IDF v6.0.3: ESP32-C3 acceptă HMAC. În configurația actuală `CONFIG_NVS_ENCRYPTION`, criptarea Flash și Secure Boot sunt dezactivate. Partiția `nvs` de 64 KiB conține deja setările din etapa 3.

| Variantă | Efect |
| --- | --- |
| HMAC și partiție NVS dedicată | Folosește un bloc eFuse pentru o cheie aleatorie per dispozitiv. Derivă cheile XTS la pornire. Păstrează partiția actuală de setări. |
| Criptare Flash și chei NVS în `nvs_keys` | Protejează mai larg conținutul Flash, dar implică configurarea bootloaderului, procedura de recuperare și protecții permanente suplimentare. |

Utilizatorul a aprobat varianta HMAC la nivel de proiectare. Se vor utiliza cei 16 KiB liberi la 0x01C000–0x01FFFF pentru partiția `wifi_nvs` (data, nvs). Adresele celor două sloturi OTA, partiția de setări, `nvs_keys` și `otadata` rămân la pozițiile actuale. Tabela a fost modificată pe PC cu acordul D33. Instalarea noii tabele pe placă urmează separat.

Înainte de programarea cheii, identifică blocurile eFuse libere și verifică rolurile alocate, inclusiv bugetul pentru OTA și Secure Boot. Nu alege un bloc din presupunere. Pregătește o procedură separată de inițializare, cu acord explicit pentru programarea ireversibilă. Cheia de 256 biți se generează aleatoriu pe dispozitiv, se protejează împotriva citirii și rescrierii și nu se exportă. Înlocuirea plăcii necesită reconfigurarea rețelei.

Inițializarea normală folosește `nvs_sec_provider_register_hmac()`, `nvs_flash_read_security_cfg_v2()`, `nvs_flash_secure_init_partition()` și `nvs_open_from_partition()`. Verificarea codului instalat arată că `nvs_flash_generate_keys_v2()` poate programa eFuse dacă blocul este gol. Această funcție este rezervată procedurii autorizate de inițializare și nu se apelează automat în firmware-ul normal. Firmware-ul menține `CONFIG_NVS_ENCRYPTION` global dezactivat pentru partiția existentă. Identifică exact o cheie HMAC_UP existentă; dacă sunt zero sau mai multe, accesul la partiția criptată este blocat. Dacă cheia sau partiția lipsesc, avertizează și blochează persistarea credențialelor. Nu șterge date pentru recuperare automată. Criptarea NVS protejează contra citirii directe a memoriei Flash; protecția împotriva executării unui firmware modificat necesită separat Secure Boot și politica de acces la depanare.

### Configurarea Wi-Fi

Punctul de acces `Ceas_ESP32_XXXX` se configurează cu WPA2-PSK, CCMP și parolă aleatorie individuală de cel puțin 16 caractere ASCII, configurată de proprietar printr-o procedură locală securizată, fără stocare în surse, fișiere de lucru sau loguri. Păstrează parola punctului de acces în `wifi_nvs`, separat de parola rețelei stației. Nu deriva parola din MAC sau sufixul public. HTTP pe legătura WPA2 beneficiază de protecția legăturii radio; un client care cunoaște cheia comună sau accesul fizic la dispozitiv pot reduce confidențialitatea. Punctul de acces acceptă un client. Serverul verifică adresa locală AP, clientul asociat prin DHCP și leagă socketul acceptat de interfața AP. Nu publica endpointul de credențiale pe LAN.

Durata aprobată este de 10 minute de la activare, măsurate monoton. La expirare, închide AP și revino la configurația precedentă dacă există. SW2 ținut 5 s permite redeschiderea. La prima pornire precondiția este inițializarea parolei individuale. AP se activează automat dacă lipsește configurația stației. La succes, confirmă salvarea și transmite rezultatul înainte să oprești AP.

Trimiterea datelor folosește POST, limite de lungime, validare SSID/parolă, token de sesiune aleatoriu, verificarea Host și Origin pentru browser și excluderea datelor din răspunsuri și loguri. `esp_wifi_set_storage(WIFI_STORAGE_RAM)` se apelează după inițializarea driverului și înainte de orice `esp_wifi_set_config()`; persistarea se face exclusiv de sarcina de stocare în partiția criptată. Driverul Wi-Fi are și persistența NVS dezactivată prin configurația de inițializare. Pentru stație sunt acceptate SSID de 1–32 octeți și parole WPA2 sau mai puternic de 8–63 caractere ASCII imprimabile. Verifică asocierea și obținerea adresei IP în maximum 30 s. La eșec sau expirare, păstrează credențialele confirmate anterior, reface conexiunea anterioară și permite o nouă încercare cât timp sesiunea este activă. O singură cerere în curs. Dacă rezultatul scrierii este incert, sesiunea se închide și se solicită repornire pentru reîncărcarea configurației. Păstrează un blob versionat cu revizie, scris și confirmat prin NVS înainte de publicare. Șterge controlat copiile temporare din memoria aplicației după utilizare.

### Verificare înainte de date reale

- Probe cu chei și rețea de test, inclusiv acces AP fără parola corectă, expirare și redeschidere, reconfigurare greșită, repornire și întreruperea alimentării în timpul salvării.
- Verifică partiția criptată prin inițializare explicită, citire după repornire și absența unui duplicat în NVS obișnuit; inspectarea Flash se face ulterior numai cu acordul utilizatorului, fără afișarea materialului secret.
- Verifică respingerea unei cereri pe interfața LAN și a unei cereri de origine străină. Verifică lipsa secretelor din jurnale și răspunsuri.
- Confirmă păstrarea setărilor etapei 3 și resetarea selectivă. Fără cheie provisionată, persistarea reală rămâne blocată; testele locale verifică validarea cererilor și blocarea accesului la stocare înainte de inițializare. Comportamentul radio și stocarea criptată se verifică pe placă.

Referință verificată: [NVS Encryption — ESP32-C3](https://docs.espressif.com/projects/esp-idf/en/stable/esp32c3/api-reference/storage/nvs_encryption.html). API-urile și comportamentul de programare eFuse au fost verificate și în sursele locale ESP-IDF 6.0.3.

## Serviciul LAN (T4.04)

În T6.01 s-au adăugat `/clock` și `/settings`, cu aceleași verificări de acces LAN și de origine pentru POST. API-ul expune numai parametrii publici ai ceasului și revizia, starea salvării și identificatorul cererii. O singură cerere web de salvare este preluată de storage_task, iar revizia este verificată din nou înainte de scrierea NVS.

Interfața publică afișează și modifică exclusiv configurația IPv4 și numele mDNS. Serverul LAN verifică destinația socketului și leagă conexiunea de interfața STA. Cererile de modificare necesită POST, Host/Origin potrivite, tip de conținut și token de sesiune. Portalul AP și serverul LAN funcționează pe rând. Parola stației și parola AP nu sunt trimise în pagina LAN, iar endpointul de credențiale există numai în portalul AP.

Configurația publică este memorată separat, sub cheia config_v2 din spațiul de nume clock_network al NVS obișnuit, cu versiune și revizie. Formatul anterior din cheia config se poate încărca și rămâne disponibil pentru revenirea la versiunea precedentă. Scrierea este executată de storage_task după reconectarea validă sau după validarea unui server NTP schimbat pe aceeași conexiune. Revenirea la DHCP este disponibilă și în portalul WPA2 pentru recuperarea unei adrese statice inaccesibile.

## Procedura locală de inițializare (T4.03)

Citirea eFuse aprobată, la 19.12.2026 pe COM9, a arătat rolul USER pentru KEY0–KEY5, RD_DIS=0, WR_DIS=0, Secure Boot dezactivat, SPI_BOOT_CRYPT_CNT=0 și download permis. Rolul USER nu dovedește singur că blocul este gol. Imaginea de inițializare verifică suplimentar `esp_efuse_key_block_unused()`.

Alocarea propusă este KEY5 (BLOCK9), astfel încât celelalte blocuri să rămână disponibile pentru utilizări viitoare. Imaginea de inițializare acceptă exclusiv KEY5, verifică partiția wifi_nvs la adresa aprobată și, înainte de generarea cheii, confirmă că partiția este complet goală. Dacă există deja o cheie HMAC_UP protejată de citire și scriere, permite reluarea numai cu aceeași cheie. Refuză înlocuirea parolei AP deja memorate. Nu se permite generarea unei chei dacă există altă cheie HMAC_UP.

1. Rulează `python -B tests/build_provision.py` după compilarea MCP. Imaginea separată din build-workshop pornește în așteptarea comenzii explicite. Proba QEMU verifică așteptarea fără scriere eFuse.
2. După acord, verifică tabela de pe placă și instalează tabela nouă, plus imaginea de inițializare în ota_0. Nu șterge NVS obișnuit. La finalul accesului ROM, folosește resetarea pentru reluarea firmware-ului, deoarece GPIO2 poate rămâne necomandat în ROM.
3. Cu monitorul serial închis, utilizatorul pornește local `tests/provision_wifi.py --port COM9 --key 5` folosind Python-ul ESP-IDF. Terminalul cere confirmare explicită, iar parola individuală aleasă de utilizator este introdusă de două ori fără ecou. Dacă lungimea, caracterele sau potrivirea eșuează, solicită reintroducerea. După validare cere realimentarea plăcii și abia apoi deschide portul, pentru a evita expirarea sesiunii în timpul tastării. Programul nu scrie parola în fișiere și nu afișează răspunsurile brute de la dispozitiv. Imaginea așteaptă o comandă cu nonce și KEY5 cel mult 3 minute. Acordul separat pentru programarea ireversibilă rămâne necesar înainte de acest pas.
4. Numai după comandă se generează cheia pe dispozitiv, se verifică protecțiile de citire/scriere, se inițializează NVS criptat și se scrie parola AP. La eroare sau rezultat necunoscut, verifică starea eFuse și NVS înainte de a repeta. Dacă parola este deja salvată, utilitarul refuză înlocuirea ei.
5. După confirmare, instalează firmware-ul normal și verifică AP, conectarea la rețea și persistența după repornire. Repetă citirea rolurilor și protecțiilor eFuse fără afișarea cheilor.

Imaginea de inițializare și scriptul dedicat nu sunt incluse în selectorul normal de flash. Firmware-ul normal verifică dacă cheia HMAC_UP este protejată de citire și scriere și nu o generează.

## OTA și recuperare

### T7.01 — propunere pentru semnare și administrarea cheilor (21 decembrie 2026)

Utilizatorul a aprobat arhitectura și modificarea configurației ESP-IDF prin D42. Procedura de semnare și custodia cheii reale urmează să fie pregătite înainte de instalare.

Propun verificarea semnăturii RSA-3072/PSS la OTA, folosind mecanismul ESP-IDF Secure Boot v2 pentru aplicații semnate, fără activarea Secure Boot hardware. Opțiunile din instalarea v6.0.3 sunt `CONFIG_SECURE_SIGNED_APPS_NO_SECURE_BOOT`, `CONFIG_SECURE_SIGNED_APPS_RSA_SCHEME` și `CONFIG_SECURE_SIGNED_ON_UPDATE_NO_SECURE_BOOT`. Pentru revenirea la versiunea precedentă este necesară `CONFIG_BOOTLOADER_APP_ROLLBACK_ENABLE`, inclusiv în bootloader. Semnarea preventivă în procesul de compilare este opțională; pentru cheia reală propun dezactivarea `CONFIG_SECURE_BOOT_BUILD_SIGNED_BINARIES` și semnare explicită, cu verificare înainte de distribuire.

| Variantă | Impact |
| --- | --- |
| Semnare software la OTA (recomandată pentru dezvoltarea curentă) | ESP-IDF verifică semnătura folosind cheia publică din prima semnătură a aplicației curente. Prima aplicație instalată prin USB trebuie să fie semnată. Permite recuperarea prin USB. Protecția împotriva modificării fizice a memoriei Flash rămâne limitată. |
| Secure Boot hardware | Adaugă verificarea la pornire și ancora de încredere în eFuse. Implică operații permanente și o procedură distinctă pentru recuperare, protecția Flash și rotația cheilor. |

Propun custodia cheii private la utilizator, într-un director protejat în afara depozitului, cu acces limitat și o copie de siguranță criptată, păstrată separat. Cheia privată este disponibilă numai pentru semnarea locală. În documentație și Git se poate păstra doar identificatorul SHA-256 al cheii publice. Fiecare imagine de distribuție trebuie să fie semnată, verificată și însoțită de versiune, dimensiune și SHA-256. Cheia publică de verificare este în blocul de semnătură al aplicației. Dacă cheia privată trebuie schimbată, varianta software cu o singură cheie impune o nouă instalare autorizată prin USB pentru schimbarea ancorei de încredere. Păstrează fizic accesul de recuperare și o imagine anterioară validă.

Prima instalare OTA va necesita bootloaderul recompilat cu rollback și o aplicație de bază semnată. Verifică bootloaderul, tabela, slotul activ și starea otadata înainte de programare. După instalare confirmă pornirea, păstrarea NVS și disponibilitatea versiunii anterioare înainte de probele de revenire. Confirmarea OTA este o singură apăsare nouă SW1 de 3 s, legată de cererea și digestul imaginii. Transferul folosește exclusiv slotul inactiv; `esp_ota_end()` verifică semnătura înainte de `esp_ota_set_boot_partition()`. La prima pornire, `esp_ota_mark_app_valid_cancel_rollback()` confirmă numai după autotestul local. Semnarea nu impune actualizarea cheii HMAC din KEY5. Custodia efectivă a cheii și programarea inițială necesită pregătire separată. Selectorul vechi de flash refuză programarea în configurația cu semnătură obligatorie.

Proba dimensională a folosit ELF-ul v0.6.0-dev.4 din commitul efc7405 și aceleași argumente de conversie, cu `--secure-pad-v2`. Imaginea de probă a fost semnată cu o cheie RSA-3072 temporară, verificată cu cheia publică, apoi verificarea copiei cu un octet modificat a eșuat. Cheia de probă și imaginile temporare au fost eliminate la încheierea probei, fără utilizare pe placă.

| Element | Dimensiune |
| --- | ---: |
| Aplicație existentă, nesemnată | 1.031.968 octeți |
| Imagine cu aliniere pentru semnare | 1.048.576 octeți |
| Imagine semnată de probă | 1.052.672 octeți |
| Fiecare slot OTA | 2.031.616 octeți (1.984 KiB) |
| Liber după imaginea semnată | 978.944 octeți (48,19%) |

Compilarea cu opțiunile reale de securitate va modifica dimensiunea și va necesita o reverificare. Sursele ESP-IDF instalate confirmă alinierea și folosirea cheii din aplicația curentă. Referințe oficiale: [Signed App Verification Without Hardware Secure Boot](https://docs.espressif.com/projects/esp-idf/en/stable/esp32c3/security/secure-boot-v2.html#signed-app-verification-without-hardware-secure-boot) și [App Rollback](https://docs.espressif.com/projects/esp-idf/en/stable/esp32c3/api-reference/system/ota.html#app-rollback).

### Cheia OTA reală (D43)

21 decembrie 2026. Cheia RSA-3072 a fost generată în directorul aprobat `<chei-OTA>`, în afara repo-ului, înainte de semnare. ACL-ul directorului are moștenirea dezactivată, cu acces integral pentru utilizatorul proprietar, SYSTEM și Administrators. Fișierul privat moștenește aceste drepturi. Cheia publică este exportată separat. Identificatorul SHA-256 al cheii publice (SPKI DER) este `9f90495f30c2312687dd019f75e3b31cfa560cdaf29ec5b05dd5d6e8ea814545`. La 27.12.2026, utilizatorul a confirmat existența copiei criptate, păstrate separat de calculator.

Imaginea semnată și verificată cu espsecure 5.7.0 este `build-workshop/Ceas_ESP32-v0.7.0-dev.4-ota.bin`, director ignorat de Git. Dimensiune 1.118.208 octeți, SHA-256 `112178fa12212c33e5f3eed1c916de357868aaef84898664a46830ecdbbcd992`. Antetul confirmă Ceas_ESP32, ESP32-C3, Flash 4 MiB și v0.7.0-dev.4. Semnătura validă se află în primul bloc RSA. D44: instalarea USB inițială pe COM8 a fost finalizată, cu verificarea bootloaderului și a aplicației, tabela și NVS păstrate și accesul LAN verificat. Nu s-au programat eFuse pentru semnare.

| Moment | Control și probă |
| --- | --- |
| Pregătire | Păstrează cheia privată în afara proiectului. Definește custodia, copia de siguranță și procedura de înlocuire. Documentează numai identificatorul cheii publice. |
| Cerere | Leagă confirmarea SW1 de o singură cerere și de imaginea selectată. Respinge reutilizarea aprobării, schimbarea fișierului și transferurile concurente. |
| Scriere | După confirmare, limitează dimensiunea la slotul inactiv. Verifică pe dispozitiv semnătura, ținta, proiectul și integritatea înainte de selectarea noii aplicații. |
| Pornire | Păstrează o imagine validă anterioară. Rulează autotestul local, confirmă explicit succesul sau declanșează revenirea. Menține structura NVS compatibilă cu imaginea anterioară. |
| Recuperare | Probează transferul întrerupt, versiunea incompatibilă și prima pornire eșuată pe montajul de test. Păstrează o cale de recuperare documentată. |

Nu presupune că validarea semnăturii OTA activează Secure Boot. Activarea protecțiilor permanente, a criptării Flash sau programarea eFuse necesită o decizie separată, după verificarea plăcii și a procedurii de recuperare. Nu executa operații ireversibile în cadrul pregătirii documentației.

Referințe Espressif pentru ESP32-C3 — [NVS Encryption](https://docs.espressif.com/projects/esp-idf/en/stable/esp32c3/api-reference/storage/nvs_encryption.html) · [OTA](https://docs.espressif.com/projects/esp-idf/en/stable/esp32c3/api-reference/system/ota.html) · [Secure Boot v2](https://docs.espressif.com/projects/esp-idf/en/stable/esp32c3/security/secure-boot-v2.html). Verifică opțiunile în versiunea instalată.
