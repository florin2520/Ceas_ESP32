# Ceas ESP32

Ceas de birou cu ESP32-C3, afișaj LED cu patru cifre și interfață web locală. Firmware-ul este scris în C cu ESP-IDF 6.0.3. Versiunea prezentată este **v1.1.0-dev.3**.

[Manual de utilizare PDF](docs/Manual_Ceas_ESP32_v1.1.0-dev.3.pdf) · [Schema electrică](docs/schematics/Ceas_ESP32%285%29.pdf) · [Configurare](docs/CONFIGURATION.md) · [Teste](docs/TESTS.md)

## Funcții

- Ora României, sincronizare NTP și trecere automată la ora de vară. După sincronizare, ora continuă să avanseze și fără Wi-Fi.
- Afișarea orei, datei și temperaturii, automat sau prin butoane. Senzor DS18B20 și luminozitate adaptivă.
- Alarmă cu zile selectabile, amânare de 5 minute și patru ritmuri. P22 se alege din browser.
- Configurare Wi-Fi, diagnostic local, teste hardware și actualizări OTA semnate.

## Utilizare

După sincronizare, apasă scurt SW1 pentru a selecta ora, data sau temperatura. SW2 reia ciclul automat. Ține ambele butoane 3 secunde pentru meniu. În aceeași rețea, deschide `http://ceas.local/` sau folosește adresa IP a ceasului.

## Interfața web

Capturi din versiunea v1.1.0-dev.3, cu adrese de rețea de exemplu. Apasă pe o imagine pentru a o vedea la dimensiunea originală.

| Configurare ceas și alarmă | Hardware Test |
| --- | --- |
| [![Setări P01–P22](docs/web/configurare.png)](docs/web/configurare.png) | [![Teste hardware și ritmuri](docs/web/teste.png)](docs/web/teste.png) |

[Configurare rețea](docs/web/retea.png) · [System Status](docs/web/stare.png) · [Actualizare OTA](docs/web/actualizare.png)

## Fotografii

<a href="foto_video/IMG20261115145333.jpg"><img src="foto_video/IMG20261115145333.jpg" alt="Ceas ESP32, fotografia 1" width="360"></a> <a href="foto_video/IMG20261115145346.jpg"><img src="foto_video/IMG20261115145346.jpg" alt="Ceas ESP32, fotografia 2" width="360"></a>

<a href="foto_video/IMG20261205155619.jpg"><img src="foto_video/IMG20261205155619.jpg" alt="Ceas ESP32, fotografia 3" width="360"></a> <a href="foto_video/IMG20261205155631.jpg"><img src="foto_video/IMG20261205155631.jpg" alt="Ceas ESP32, fotografia 4" width="360"></a>

<a href="foto_video/IMG20261205155636.jpg"><img src="foto_video/IMG20261205155636.jpg" alt="Ceas ESP32, fotografia 5" width="360"></a> <a href="foto_video/IMG20261223190907.jpg"><img src="foto_video/IMG20261223190907.jpg" alt="Ceas ESP32, fotografia 6" width="360"></a>

<a href="foto_video/IMG20261223190910.jpg"><img src="foto_video/IMG20261223190910.jpg" alt="Ceas ESP32, fotografia 7" width="360"></a> <a href="foto_video/IMG20261223190916.jpg"><img src="foto_video/IMG20261223190916.jpg" alt="Ceas ESP32, fotografia 8" width="360"></a>

<a href="foto_video/IMG20261223190920.jpg"><img src="foto_video/IMG20261223190920.jpg" alt="Ceas ESP32, fotografia 9" width="360"></a> <a href="foto_video/IMG20261223190924.jpg"><img src="foto_video/IMG20261223190924.jpg" alt="Ceas ESP32, fotografia 10" width="360"></a>

## Videoclipuri

- [Demonstrație 1](foto_video/VID20261219174248.mp4) · 112,4 MiB
- [Demonstrație 2](foto_video/VID20261223204444.mp4) · 202,9 MiB

Videoclipurile sunt stocate cu Git LFS. Pentru o clonă locală cu fișierele complete, instalează Git LFS și rulează `git lfs pull` în depozit.

## Compilare

Într-un terminal ESP-IDF 6.0.3, din rădăcina proiectului, rulează comenzile de mai jos.

```sh
idf.py set-target esp32c3
idf.py build
```

Configurația implicită este în `sdkconfig.defaults`, iar tabela de partiții în `partitions.csv`. Instalarea pe o placă nouă necesită inițializare separată și chei proprii. Consultă [documentația de securitate](docs/SECURITY.md) înainte de programare.
