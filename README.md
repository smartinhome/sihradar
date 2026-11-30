# SIH Radar

Czujnik obecności mmWave na ESP32-C6 z panelem w przeglądarce. Firmware jest
napisany w ESP-IDF, na wzór SIHOS17.

Wersja 0.1 udostępnia przez przeglądarkę:
- podgląd osób wykrytych przez radar HLK-LD2450 (do 3 jednocześnie, pozycja,
  odległość, kąt, prędkość) z widokiem pola radaru na żywo,
- plan pokoju ze strefami obecności i strefami pomijanymi oraz obecność liczoną w module
  (z pamięcią osoby, która siedzi bez ruchu),
- odczyty z BME688: temperaturę, wilgotność, ciśnienie, rezystancję gazu i indeks
  jakości powietrza 0–500,
- konfigurację Wi-Fi: wyszukiwanie sieci, sprawdzenie hasła i nowy adres modułu,
- informacje o module i restart.

## Sprzęt

| Element | Połączenie |
|---|---|
| Waveshare ESP32-C6-Zero | – |
| HLK-LD2450 | 5V, GND, RX radaru ← **GP18**, TX radaru → **GP19** |
| BME688 | 3V3, GND, SDA **GP20**, SCL **GP21** |

Radar pracuje fabrycznie z prędkością 256000 bd. Firmware radaru 2.14 potrafi ją
zmienić po aktualizacji przez HLKRadarTool. Gdy radar milczy, SIH Radar sam sprawdza
wszystkie obsługiwane prędkości, a po znalezieniu właściwej ustawia radarowi z powrotem
256000. Podgląd łącza (prędkość, odebrane bajty, surowe dane) jest w zakładce Radar.

Radar montuj **pionowo** na ścianie (anteny w poziomym rzędzie), na wysokości ok.
1,5–2 m. LD2450 mierzy kąt tylko w płaszczyźnie anten – położony płasko nie rozróżnia
ruchu w bok.

Szczegóły i uzasadnienie wyboru pinów są w [PINOUT.md](PINOUT.md), a rozpoznanie
projektu w [RESEARCH.md](RESEARCH.md).

## Pierwsze uruchomienie

1. Wgraj `sih-radar-full.bin` z [wydań](https://github.com/smartinhome/sihradar/releases)
   pod adres **0x0**, np. przez
   https://espressif.github.io/esptool-js/ (Chrome lub Edge, kabel USB-C).
2. Moduł bez zapisanej sieci tworzy punkt dostępowy **SIH-Radar-XXXX**
   (hasło `smartinhome`).
3. Połącz z nim telefon. Panel otworzy się sam jako okno logowania do sieci, a jeśli
   nie, wejdź na http://192.168.4.1.
4. Wybierz domową sieć (tylko 2,4 GHz) i wpisz hasło. Moduł sprawdza połączenie od
   razu i pokazuje nowy adres, np. `http://192.168.1.57` albo
   `http://sih-radar-xxxx.local`.
5. Po ok. 20 s moduł wyłącza punkt dostępowy i pracuje w sieci domowej.

Jeśli sieć domowa jest niedostępna przy starcie, moduł przechodzi w tryb punktu
dostępowego i co minutę sprawdza, czy sieć wróciła. Przytrzymanie przycisku
**BOOT przez 5 s** kasuje zapisaną sieć.

### Dioda RGB

| Kolor | Stan |
|---|---|
| zielony | połączono z siecią domową |
| niebieski | punkt dostępowy, ktoś jest podłączony |
| czerwony | punkt dostępowy bez klientów albo brak sieci |
| żółty, miga | trwa łączenie z siecią wybraną w panelu |
| biały | przycisk BOOT trzymany (po 5 s kasowanie sieci) |

## Plan pomieszczenia

Zakładka **Pomieszczenie**:
1. Wpisz wymiary dwóch ścian pokoju w metrach, np. 4,20 × 3,60.
2. Przeciągnij radar w miejsce montażu. Przy ścianie przyciąga się sam i patrzy w głąb
   pokoju, a w narożniku – na środek.
3. Kierunek zmieniasz niebieskim uchwytem, przyciskami ±15° albo wpisując kąt.

**Kalibracja rogami** (karta „Kalibracja położenia radaru”, pomysł z Everything Presence):
zamiast przeciągać radar możesz stanąć kolejno w rogach pokoju (ok. 25 cm od obu ścian,
przodem do radaru) i nacisnąć **Tu stoję** – moduł przez 5 s zbiera Twoją pozycję.
Rogów przy ścianie z radarem radar zwykle nie widzi, więc je pomijasz; jest też punkt
„środek pokoju”. Z 2 punktów panel wylicza położenie i kierunek radaru, z 3 i więcej
także odwrócenie lewo/prawo (dopasowanie metodą najmniejszych kwadratów), i podaje
średni błąd. Wynik trafia do planu – sprawdź go i zapisz w module. W pokoju musi być
wtedy tylko jedna osoba.

Zasięg (6 m) i kąt (±60°) radaru są rysowane w obrysie pokoju. Osoby widać na planie
na żywo, a te poza pokojem są przygaszone, bo to zwykle odbicia albo sąsiednie
pomieszczenie. Plan zapisuje się w module, więc każde urządzenie widzi ten sam.
Jeśli osoba idąca w prawo pojawia się po lewej, zaznacz **Odwróć lewo/prawo**.

## Strefy i obecność

Pomysł zaczerpnięty z [esphome-radar-suite](https://github.com/bb12ett/esphome-radar-suite),
napisany od nowa w firmware SIH Radar. Obecność liczy moduł 10 razy na sekundę, także
bez otwartego panelu. Pulpit pokazuje ją razem z planem pokoju na żywo.

Strefy (do 8) rysuje się w zakładce **Pomieszczenie**:
- przeciągnij po podłodze na planie, żeby narysować strefę,
- przeciągnij strefę, żeby ją przesunąć, a narożnik, żeby zmienić rozmiar,
- albo wpisz wymiary w metrach,
- albo wyznacz strefę sobą: stań w rogu i naciśnij **Róg 1**, przejdź do przeciwległego
  rogu i naciśnij **Róg 2**.

Rodzaje stref:
- **obecność** – moduł podaje, czy ktoś w niej jest i ile osób,
- **drzwi** – zniknięcie w drzwiach to wyjście (pokój gaśnie po 3 s). Gdy drzwi są
  zaznaczone, zniknięcie gdzie indziej (np. pod ścianą) oznacza osobę, która siedzi bez
  ruchu. Wejście drzwiami liczy się od razu, bez potwierdzania,
- **zakłócenia** – np. monitory, metal, wentylator. Nowy „ktoś”, kto pojawi się w tej
  strefie, nie liczy się. Liczy się osoba, która przyszła tam z czystego miejsca, albo
  pojawia się znowu tam, gdzie przed chwilą zniknęła (siedzi przy biurku),
- **pomijaj** – cele w tej strefie nie istnieją (wentylator, firanka, odbicie w oknie).

**Nauka pustego pokoju** (karta w zakładce Pomieszczenie, pomysł z Meross MS600 i Aqara
FP2). Naciskasz przycisk i wychodzisz z pokoju (20 s). Przez minutę moduł zapisuje na
siatce co 25 cm, gdzie radar „widzi kogoś” w pustym pokoju. Pola, w których zdarzyło się
to w co najmniej 1% ramek, razem z sąsiednimi, działają potem jak strefa zakłóceń
i są na planie zaznaczone na pomarańczowo. Siatka jest w układzie radaru, więc po
przestawieniu radaru trzeba naukę powtórzyć.

**Zawieszone cele.** LD2450 potrafi „zamrozić” ducha – podaje te same współrzędne co do
milimetra. Żywa osoba zawsze choć trochę drga, więc cel bez zmiany przez 3 minuty jest
pomijany (w tabeli: „zawieszony”), aż radar poda go w innym miejscu.

Moduł pomija też cele dalsze niż ustawiona odległość i (gdy plan jest zapisany) cele
poza obrysem pokoju. W tabeli celów kolumna **Gdzie** mówi, w której strefie jest
osoba albo dlaczego została pominięta.

**Filtry celów.** Zanim moduł policzy obecność, poprawia to, co podaje radar:
- **stałe numery osób** – radar potrafi zamienić numery (sloty) między osobami; moduł
  przypisuje cele do śledzonych osób po odległości, więc numer, kolor i ślad zostają
  przy osobie,
- **wygładzanie pozycji** – osoba, która się nie rusza: mediana z 5 ramek (odrzuca skoki
  z odbić od metalu, np. monitorów) i uśrednianie ok. 1 s; idąca: prawie bez opóźnienia
  (ok. 70 ms). Ruch to prędkość z radaru albo przesunięcie o ponad 25 cm w ciągu
  sekundy, w 2 z 3 ostatnich ramek,
- **przytrzymanie zgubionego celu** – radar czasem gubi osobę na 1–2 ramki; cel zostaje
  w miejscu do 0,3 s, więc obecność i znacznik na planie nie mrugają,
- **potwierdzanie nowych celów** – nowy cel liczy się dopiero po 0,4 s ciągłego widzenia;
  pojedyncze ramki z odbić nie włączają obecności (w tabeli: „sprawdzanie”),
- **histereza stref** – wejście do strefy na jej krawędzi, wyjście dopiero 15 cm dalej;
  osoba stojąca na granicy nie przełącza strefy co chwilę.

Panel pokazuje pozycje już po filtrach. W zakładce Radar opcja **Surowe odczyty** rysuje
dodatkowo chmurę punktów z ostatnich 2 s prosto z radaru – widać, jak bardzo radar
rozrzuca pozycję w danym miejscu.

**Pamięć osoby nieruchomej.** Radar przestaje widzieć kogoś, kto siedzi lub leży bez
ruchu. Jeśli osoba zniknęła w środku pokoju, moduł uznaje, że nadal tam jest. Pamięć
kończy się, gdy osoba się ruszy albo minie ustawiony limit (domyślnie 30 min). Za
wyjście uznaje się zniknięcie w ruchu przy ścianie, przy granicy zasięgu lub na boku
pola widzenia (margines wyjścia, domyślnie 0,4 m), albo pojawienie się tuż obok
strefy. Na Pulpicie pamięć widać na żółto.

Ustawienia w karcie **Wykrywanie obecności**:

| Ustawienie | Domyślnie | Opis |
|---|---|---|
| Maks. odległość | 6 m | dalsze cele są pomijane |
| Podtrzymanie w pokoju | 30 s | tyle trwa obecność po zniknięciu ostatniej osoby |
| Opóźnienie stref | 5 s | to samo dla stref |
| Margines wyjścia | 0,4 m | patrz wyżej |
| Pamięć osoby nieruchomej | wł., 30 min | patrz wyżej |
| Tylko w obrysie pokoju | wł. | cele poza planem nie włączają obecności |

W zakładce Radar są przyciski **Restart radaru** i **Ustawienia fabryczne radaru**.
Ustawienia fabryczne kasują to, co zapisano w samym radarze (np. aplikacją HLKRadarTool).
Plan pokoju i strefy SIH Radar zostają.

## Jakość powietrza

Pulpit pokazuje **indeks jakości powietrza 0–500** w tej samej skali co Bosch BSEC:
0–50 bardzo dobra, 51–100 dobra, 101–150 lekko zanieczyszczone, 151–200 średnio,
201–250 mocno, 251–350 bardzo mocno, ponad 350 ekstremalnie. Powyżej 150 panel radzi
przewietrzyć pokój.

To własny algorytm, bez biblioteki Bosch BSEC2: jej licencja nie pozwala rozpowszechniać
skompilowanego firmware (a SIH Radar aktualizuje się z wydań na GitHubie), nie ma też
wersji dla ESP32-C6. Jak działa indeks:
- rezystancja warstwy gazowej spada, gdy w powietrzu są lotne związki (oddech,
  gotowanie, farby, środki czystości); liczy się jej stosunek do nauczonego
  „czystego powietrza” w Twoim pokoju (na Pulpicie: „% czystego powietrza”),
- baza szybko rośnie, gdy powietrze jest czystsze niż dotąd, i powoli (ok. 2 dni) opada,
  nadążając za starzeniem się czujnika,
- 75% wagi ma gaz, 25% wilgotność (najlepiej 40%),
- etapy: nagrzewanie (5 min po starcie), nauka (pierwsza godzina – wynik niepewny),
  kalibracja (pierwsza doba), skalibrowany. Baza zapisuje się w module co 6 h, więc po
  restarcie indeks jest od razu skalibrowany.

**CO2 i bVOC to szacunki, nie pomiar** (na Pulpicie ze znakiem „≈”). BME688 nie mierzy
CO2 – tak samo „CO2 equivalent” w BSEC jest tylko przeliczeniem z lotnych związków:
- **bVOC** – czujniki gazu mają rezystancję potęgowo zależną od stężenia
  (R/R0 ≈ (C/C0)^-0,6); czyste powietrze to 0,5 ppm. Wilgotność obniża rezystancję, więc
  pomiar jest kompensowany względem średniej wilgotności bezwzględnej z ostatniej doby
  (prysznic za ścianą nie podbija bVOC),
- **CO2** – przeliczenie z bVOC przy założeniu, że źródłem są ludzie (oddech): 400 ppm
  w czystym powietrzu, +600 ppm na każde podwojenie bVOC. Nie widzi CO2 bez lotnych
  związków (np. ze spalania), za to perfumy czy gotowanie go podbiją,
- trend jest wiarygodny („robi się duszno”), same liczby mogą się mylić nawet 2 razy.
  Prawdziwy pomiar CO2 daje np. czujnik Sensirion SCD41.

W zakładce **System**, karta **Czujnik powietrza**:
- **korekta temperatury** – czujnik w obudowie grzeje się od płytki i radaru; jeśli
  pokazuje o 2 °C za dużo, wpisz -2 (wilgotność przeliczy się sama, wzorem Magnusa),
- **Ucz jakość powietrza od nowa** – np. po przeniesieniu czujnika do innego pokoju.

## Aktualizacje

Zakładka **Aktualizacje** w panelu działa jak w SIHOS17:
- **Wersja oficjalna** to najnowsze wydanie bez bety (`vX.Y.Z`). Moduł sprawdza ją
  sam co 12 h, a nowa wersja pokazuje plakietkę „nowa” w menu. Sam niczego nie instaluje.
- **Wersja beta** to najnowsze wydanie `vX.Y.Z-betaN`. Listę wydań i zmian pobiera
  przeglądarka z API GitHuba.
- Można też podać **link do pliku .bin** (tylko https:// z github.com lub
  www.smartinhome.pl).
- Można też **wgrać plik `sih-radar.bin`** z komputera lub telefonu. To jedyna droga
  w trybie punktu dostępowego, bo moduł nie ma wtedy internetu.

Moduł przyjmuje tylko firmware SIH Radar dla ESP32-C6. Plik np. z SIHOS17 zostanie
odrzucony. Pobieranie z GitHuba wznawia się po zerwaniu połączenia. Nowa wersja
startuje „na próbę”: jeśli padnie przed pełnym uruchomieniem, bootloader wraca do
poprzedniej.

## Budowanie

Firmware buduje GitHub Actions (`.github/workflows/build.yml`, ESP-IDF v5.2.1,
target esp32c6):
- każdy push na `main` buduje firmware (artefakty są w zakładce Actions),
- tag `vX.Y.Z` lub `vX.Y.Z-betaN` dodatkowo tworzy wydanie z plikami `.bin`.

Panel `webui/index.html` jest pakowany gzipem automatycznie przy kompilacji, więc
pliku `.gz` nie trzeba odświeżać ręcznie.

## Podgląd panelu bez modułu

```bash
python tools/mock_server.py 8718
```

Otwórz http://localhost:8718. Opcja `--ap` udaje pierwsze uruchomienie. Hasło
`haslo1234` udaje poprawne połączenie z siecią, każde inne – błędne hasło.

## Testy

`tools/test_host.c` sprawdza parser ramek LD2450 (przykład z dokumentacji radaru,
urwane ramki, odczyt wersji), obliczenia BME688 oraz logikę obecności: przeliczanie na
plan, strefy pomijane, pamięć osoby nieruchomej, rozpoznawanie wyjścia oraz filtry
(wygładzanie, przytrzymanie zgubionego celu, odsiew duchów, histereza stref),
stałe numery osób, strefy zakłóceń i drzwi, naukę pustego pokoju, zawieszone cele
oraz indeks jakości powietrza (nagrzewanie, nauka bazy, wilgotność, korekta temperatury). Uruchamia się je w GitHub Actions
przed kompilacją firmware.

## API

| Metoda | Adres | Opis |
|---|---|---|
| GET | `/api/status` | firmware, pamięć, Wi-Fi |
| GET | `/api/sensors` | radar, BME688 i obecność `pres` (ten sam JSON co WebSocket) |
| WS | `/ws` | dane czujników na żywo, ok. 10 razy na sekundę |
| GET | `/api/wifi/scan` | lista sieci |
| POST | `/api/wifi/connect` | `{"ssid":"…","password":"…"}` |
| GET | `/api/wifi/test` | wynik próby połączenia (tryb AP) |
| POST | `/api/reboot` | restart |
| GET | `/api/room` | plan pokoju i położenie radaru (mm, stopnie) |
| POST | `/api/room` | `{"w":4200,"l":3600,"x":2100,"y":0,"rot":0,"flip":false}` |
| GET | `/api/zones` | ustawienia obecności i strefy |
| POST | `/api/zones` | `{"cfg":{"dist":6000,"hold":30,"zoff":5,"latch":30,"exit":400,"mem":true,"room":true},"zones":[{"name":"Kanapa","t":1,"x1":2600,"y1":1200,"x2":3800,"y2":2400}]}` (`t`: 1 obecność, 2 pomijaj, 3 zakłócenia, 4 drzwi; mm na planie) |
| POST | `/api/radar` | `{"action":"restart"}` albo `{"action":"factory"}` |
| POST | `/api/bme` | `{"toff":-1.5}` (korekta temperatury) albo `{"action":"aq_reset"}` |
| GET | `/api/learn` | nauka pustego pokoju: stan, pozostały czas, siatka pól z odbiciami |
| POST | `/api/learn` | `{"action":"start"}`, `{"action":"cancel"}` albo `{"action":"clear"}` |
| POST | `/api/ota/github` | aktualizacja z GitHuba (`?channel=beta&tag=…`, bez parametrów = oficjalna) |
| POST | `/api/ota/url` | `{"url":"https://…/sih-radar.bin"}` |
| POST | `/api/ota/upload` | plik `sih-radar.bin` w treści zapytania |
| GET | `/api/ota/status` | postęp aktualizacji |
| POST | `/api/update` | `{"auto":true}` albo `{"action":"check"}` |
