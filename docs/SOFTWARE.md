# Module software și interfețe

Revizia 0.13 · T5.02–T5.04 · Firmware v0.5.0-dev.1. Componenta connectivity include portalul AP, pagina LAN, IPv4, mDNS și SNTP. Inițializarea cheii, probele Wi-Fi și configurarea IPv4 au trecut pe placă. Timpul valid și calendarul au trecut în QEMU. Probele NTP reale sunt confirmate. Rezultatele verificărilor se află în [TESTS.md](TESTS.md).

`control_task` gestionează meniul din `clock_core/menu.c`. După confirmarea scrierii NVS aplică duratele, corecția temperaturii și limitele de luminozitate. P09 reglează NTP, P10 activează confirmările sonore, iar P12–P21 configurează alarma din `clock_core/alarm.c`. `storage_task` salvează ultima apariție locală împreună cu programarea, iar `io_task` comandă buzzerul cu termen de oprire.

[ARCHITECTURE.md](ARCHITECTURE.md) descrie task-urile și ordinea de inițializare. Aici se urmăresc intrările, ieșirile și responsabilitățile componentelor.

| Componentă | Interfață | Date și efect | Prima verificare |
| --- | --- | --- | --- |
| [main](../main/app_main.c) | `app_main` | Apelează întâi `board_init()`. La eroare raportează cauza și revine. La succes scrie imediat numele și versiunea din `esp_app_get_description()` în consolă și programează [diagnosticul de pornire](TESTS.md#diagnostic-la-5-secunde). Pornește [task-urile](../main/clock_tasks.c) și eliberează resursele deja create dacă o alocare eșuează. | T0.03, T0.07, T1.01 |
| [clock_types](../components/clock_types/include/clock_types.h) | `output_frame_t` | Cadru de 16 octeți pe ESP32-C3, copiat integral în coada de o poziție. `clock_event_t` urmează la integrarea evenimentelor. | T1.01 |
| [board](../components/board/board.c) | [`board_init()`](../components/board/include/board.h) | Preîncarcă LOW pe [BOARD_BUZZER_GPIO](../components/board/board_pins.h), apoi activează ieșirea. Propagă erorile driverului. Nu folosește `gpio_hold_en()`. [board_display_bus_open](../components/board/include/board_i2c.h) activează OE, apoi creează magistrala pe SDA GPIO6 și SCL GPIO7. | T0.03, T0.07, T1.02 |
| [clock_core](../components/clock_core/controller.c) | [buttons_poll](../components/clock_core/buttons.c), `buttons_apply_page`, `clock_core_init`, `clock_core_set_temperature`, `clock_core_set_durations`, `clock_core_select`, `clock_core_auto`, `clock_core_step`, `clock_core_take_frame` | Cu oră validă, parcurge oră, dată și temperatură la 20/5/5 s sau menține pagina manuală. Duratele pozitive sunt validate împreună înainte de aplicare. Pagina temperaturii se calculează separat în unități de 1/80 °C. Separatorul este calculat logic. | T1.01, T1.08, T3.02 |
| [clock_io](../components/clock_io/outputs.c) | `clock_io_init`, `clock_io_apply`, `clock_io_expire_buzzer` | [clock_io_separator](../components/clock_io/separator.c) comandă PWM la 2 kHz pe GPIO5. Verifică intensitatea și PWM, păstrează ultimul cadru valid și oprește logic buzzerul la termen. [clock_io_poll_display](../components/clock_io/ht16k33.c) verifică răspunsurile I²C și transmite cadrul la 0x70 după identificare unică. `display_encode` actualizează cei 16 octeți din `display_ram` la fiecare cadru valid. | T1.01–T1.02, T1.04–T1.05 |
| [sensors](../components/sensors/temperature.c) | `sensors_poll`, `light_poll` | `sensor_task` verifică starea la 50 ms. `sample_q` păstrează o probă cu valoare în șaisprezecimi de grad, moment monoton, validitate și eroare. Coada include și ADC brut, media și eroarea proprie. `control_task` citește fără așteptare. | T2.01, T2.05 |
| settings | `settings_valid`, `settings_store_save` | Verifică limite și revizie. Publică numai după salvare reușită. | Implementat T3.06 |
| connectivity | `connectivity_start`, `connectivity_request_setup`, `connectivity_storage_poll`, `connectivity_time_snapshot`, `connectivity_set_ntp_interval` | AP WPA2, LAN DHCP/static, mDNS, SNTP, timp UTC acceptat, NVS prin storage_task | Implementat T4.06, probe NTP în așteptare |
| web_ui | `web_start` | Primește comenzi, livrează starea publică și progresul lucrărilor | T4.02, T6.01 |
| maintenance | `test_start`, `ota_request` | Rulează o singură operație de întreținere, cu oprire controlată | T6.07, T7.02 |

## Contracte de implementare

Pentru proba la rece, `schedule_boot_diagnostic()` obține partiția activă prin `esp_ota_get_running_partition()`. Programează o singură execuție a funcției `log_boot_diagnostic()` la 5 secunde pe ceasul monoton `esp_timer`. Inițializarea continuă fără așteptare. Mesajul include versiunea, timpul efectiv în milisecunde, eticheta și adresa partiției. Dacă partiția este necunoscută, mesajul o indică explicit. Temporizatorul se eliberează după apel sau la eșecul pornirii sale.

- Păstrează constantele GPIO într-un singur fișier din board. Nu folosi numărul pinului fizic al U11 în locul GPIO. Consultă [PINOUT.md](PINOUT.md).
- În control folosește timpul local pentru calendar și alarmă, timpul monoton pentru apăsări, clipire și amânare. Un eveniment de rețea nu invalidează automat ora sincronizată.
- Separă pagina selectată de motivul temporar al afișării. O probă de atelier încheiată trebuie să redea pagina cu ora actuală. Codul pentru browser nu comandă direct GPIO.
- Un cadru conține patru modele U1–U4, intensitatea, separatorul, buzzerul și termenul său de oprire. Actualizează central punctele U2 și U4 pentru a evita suprascrierea reciprocă.
- Verifică separat valorile brute, corectate și rotunjite. Un eșec de citire invalidează temperatura fără a bloca ora sau ADC.
- Pentru operații care pot eșua, întoarce o stare explicită. Pentru scrieri și teste asincrone, returnează identificatorul operației și ulterior verdictul. Nu prezenta acceptarea cererii drept salvare reușită.

## Exemple pentru testele unitare

| Intrare | Ieșire așteptată |
| --- | --- |
| U1, cifra 8, punct stins | Octeții F8 și 03 la 0x06 și 0x07 |
| U4, numai punctul aprins | Octeții 00 și 04 la 0x00 și 0x01 |
| Ora validă, Wi-Fi pierdut, alarmă amânată | D1/D2 stinse, U2 la 1 Hz, U4 la 2 Hz |
| 23,5 °C și offset −0,1 °C | 23,4 °C în diagnostic și 23 °C pe afișaj |
| Două salvări pornind de la aceeași revizie | Prima modificare confirmată se păstrează. A doua cere reîmprospătarea datelor. |

## Actualizare după implementare

Pentru fiecare componentă adaugă fișierele reale, interfața publică, erorile tratate, dependențele CMake, versiunea și ID-urile probelor. Măsoară stivele și memoria pe placa reală înainte de a transforma estimările din arhitectură în valori definitive.
