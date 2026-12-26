# TR-181 na Linuksie: pamięć procesu i czas CPU po zmianie na offsety

## Wynik dla projektanta urządzenia

W procesie używającym równocześnie C i C++ mediana RSS zmalała o 580 KiB
na obu komputerach. Z tej różnicy 240 KiB odpowiada zmianie wielkości
pamięci anonimowej. Wariant wyłącznie C oszczędził 248 KiB RSS, a wariant
C++ 308 KiB. Każdy wariant czytał te same 3832 parametry.

W mieszanym teście odczytu jednego znaku ścieżki i uprawnień w ustalonej
losowej kolejności czas CPU na parametr spadł o 48,2% na lin-szczupak
i 46,2% na vUbu. Przy pełnym skanowaniu tekstów korzyść była znacznie
mniejsza. Na lin-szczupak uzyskaliśmy spadek o 3,3%, na vUbu zmiana
wyniosła +0,1%, z wynikami po obu stronach zera.

**Regresje.** Na vUbu odczyt długości w C++ kosztował 0,616 zamiast
0,349 ns na rekord (+75,3% w porównaniach parami). Skan uprawnień w C
kosztował 0,321 zamiast 0,290 ns (+10,5%). Na lin-szczupak pełny skan
C++ zwolnił o 1,9%. We wszystkich trzech przypadkach kierunek był taki
sam w 21 parach. Warto zbadać generowany kod i wektoryzację, zanim
przypiszemy przyczynę konkretnej instrukcji. C++ już wcześniej znał
długość przez std::string_view. W C poprzedni wariant wywoływał strlen.

## Dlaczego RSS zmienił się bardziej niż rozmiar tablic

[Pomiar statyczny](../model-memory.md) objął dwie sekcje ELF. Tym razem
odczytujemy pamięć całego procesu testowego po przejściu po modelu.
Wykonywalne pliki PIE zawierały na obu hostach po 7667 relokacji RELATIVE
dla pojedynczego API i 15 331 dla obu. Po zmianie pozostały 3. Różnica
dla obu API odpowiada 3832 × 2 wskaźniki × 2 tablice. Każda relokacja
ELF64 Rela w tych plikach ma 24 B. Zniknięcie 15 328 wpisów oznacza
359,25 KiB mniej danych relokacji. Usunięcie wskaźników ogranicza też
zapisy programu ładującego do stron danych. Rozmiary sekcji, wyrównanie,
mapowanie stron i współdzielone biblioteki wpływają na wynik procesu.
Nie można przypisać każdego bajtu RSS jednej sekcji bez dalszej analizy.

RSS liczy strony rezydentne w pełnej wysokości. PSS dzieli koszt stron
współdzielonych pomiędzy procesy. Private Dirty to prywatne zmodyfikowane
strony. Anonymous to rezydentna pamięć anonimowa. Kolumny częściowo opisują
te same strony i nie należy ich sumować. Różnica RSS nie oznacza tylu samo
bajtów trwale zwolnionego RAM na urządzeniu. Nie mnożymy jej przez liczbę
zarządzanych ONT.

## Jak czytać wyniki

W tabelach pamięci podano mediany i różnicę po minus przed w KiB.
CPP oznacza C++, BOTH naprzemienne przebiegi C i C++ w jednym procesie.
Czas podano w ns na parametr jednego API. W BOTH mianownik obejmuje oba
przebiegi. Wartości poniżej 1 ns są średnim kosztem elementu w pętli,
a nie opóźnieniem pojedynczego wywołania. Kolumny przed i po to osobne
mediany. Zmiana CPU to mediana 21 zmian procentowych liczonych osobno
dla każdej pary. Z tego powodu jej znak może się różnić od wyniku
dzielenia median. Wartość ujemna oznacza krótszy czas. Q1 i Q3 to
kwartyle zmian w parach, nie przedział ufności.

- **access** sumuje prawa dostępu po kolei, 2048 przebiegów.
- **random** odczytuje bajt ścieżki o indeksie 7 oraz prawa dostępu,
  512 przebiegów tej samej permutacji Fishera-Yatesa z ziarnem 42.
  Indeks jest znany. Test nie szuka nazwy w tablicy.
- **length** sumuje długości ścieżek po kolei, 512 przebiegów.
- **scan** odczytuje prawa i każdy bajt ścieżki, oblicza sumę kontrolną,
  sprawdza typ i końcowy NUL, 16 przebiegów. Arytmetyka sumy kontrolnej
  stanowi część kosztu.

## lin-szczupak

| API | RSS KiB | PSS KiB | Private Dirty KiB | Anonymous KiB |
|---|---:|---:|---:|---:|
| C | 2080 → 1832 (-248) | 594 → 346 (-248) | 200 → 112 (-88) | 200 → 112 (-88) |
| CPP | 2140 → 1832 (-308) | 654 → 346 (-308) | 260 → 112 (-148) | 260 → 112 (-148) |
| BOTH | 2412 → 1832 (-580) | 926 → 346 (-580) | 352 → 112 (-240) | 352 → 112 (-240) |

| API | Test | CPU ns przed | CPU ns po | Zmiana CPU | Q1 … Q3 | Szybsze pary | Czas rzeczywisty ns przed → po |
|---|---|---:|---:|---:|---:|---:|---:|
| C | access | 2.374 | 0.618 | -74.0% | -74.1% … -73.9% | 21/21 | 2.374 → 0.618 |
| C | random | 3.837 | 3.016 | -21.4% | -22.2% … -20.9% | 21/21 | 3.837 → 3.017 |
| C | length | 8.859 | 0.807 | -90.9% | -90.9% … -90.9% | 21/21 | 8.860 → 0.807 |
| C | scan | 103.327 | 95.355 | -7.7% | -8.1% … -7.5% | 21/21 | 103.354 → 95.386 |
| CPP | access | 1.074 | 0.671 | -37.5% | -37.7% … -37.4% | 21/21 | 1.074 → 0.671 |
| CPP | random | 7.150 | 3.060 | -57.4% | -57.5% … -56.9% | 21/21 | 7.151 → 3.061 |
| CPP | length | 1.073 | 0.764 | -28.9% | -29.2% … -28.2% | 21/21 | 1.073 → 0.764 |
| CPP | scan | 95.333 | 97.164 | +1.9% | +1.8% … +2.5% | 0/21 | 95.356 → 97.185 |
| BOTH | access | 1.795 | 0.656 | -63.5% | -63.9% … -63.1% | 21/21 | 1.795 → 0.656 |
| BOTH | random | 5.849 | 3.036 | -48.2% | -48.4% … -47.8% | 21/21 | 5.850 → 3.044 |
| BOTH | length | 5.197 | 0.778 | -85.0% | -85.2% … -85.0% | 21/21 | 5.198 → 0.778 |
| BOTH | scan | 99.438 | 96.258 | -3.3% | -3.7% … -3.1% | 21/21 | 99.520 → 96.269 |

## vubu

| API | RSS KiB | PSS KiB | Private Dirty KiB | Anonymous KiB |
|---|---:|---:|---:|---:|
| C | 2284 → 2036 (-248) | 631 → 383 (-248) | 204 → 116 (-88) | 204 → 116 (-88) |
| CPP | 2344 → 2036 (-308) | 691 → 383 (-308) | 264 → 116 (-148) | 264 → 116 (-148) |
| BOTH | 2616 → 2036 (-580) | 963 → 383 (-580) | 356 → 116 (-240) | 356 → 116 (-240) |

| API | Test | CPU ns przed | CPU ns po | Zmiana CPU | Q1 … Q3 | Szybsze pary | Czas rzeczywisty ns przed → po |
|---|---|---:|---:|---:|---:|---:|---:|
| C | access | 0.290 | 0.321 | +10.5% | +8.1% … +14.5% | 0/21 | 0.290 → 0.321 |
| C | random | 1.441 | 1.049 | -27.9% | -28.6% … -25.7% | 21/21 | 1.442 → 1.049 |
| C | length | 4.526 | 0.589 | -86.9% | -87.1% … -86.6% | 21/21 | 4.526 → 0.589 |
| C | scan | 43.770 | 43.737 | +0.7% | -2.3% … +2.2% | 10/21 | 43.781 → 43.747 |
| CPP | access | 0.389 | 0.340 | -13.3% | -16.9% … -9.3% | 20/21 | 0.390 → 0.341 |
| CPP | random | 2.283 | 1.234 | -46.3% | -47.9% … -44.9% | 21/21 | 2.284 → 1.235 |
| CPP | length | 0.349 | 0.616 | +75.3% | +63.6% … +91.3% | 0/21 | 0.349 → 0.616 |
| CPP | scan | 43.774 | 43.724 | -0.6% | -1.9% … +1.8% | 13/21 | 43.786 → 43.737 |
| BOTH | access | 0.385 | 0.329 | -13.1% | -15.8% … -10.0% | 20/21 | 0.385 → 0.329 |
| BOTH | random | 2.019 | 1.097 | -46.2% | -47.4% … -44.2% | 21/21 | 2.020 → 1.097 |
| BOTH | length | 2.614 | 0.604 | -76.5% | -77.3% … -76.2% | 21/21 | 2.614 → 0.604 |
| BOTH | scan | 43.370 | 43.547 | +0.1% | -0.6% … +1.3% | 8/21 | 43.377 → 43.556 |

## Protokół i odtwarzanie

| Host | Procesor | Linux | GCC/G++ | Logiczny CPU |
|---|---|---|---|---:|
| lin-szczupak | Core i5 M 580 | 7.0.0-44-generic | 13.3.0 | 3 |
| vUbu | Core i7-8565U | 6.18.58.1-microsoft-standard-WSL2 | 15.2.0 | 2 |

Oba hosty pracowały natywnie w architekturze x86-64, vUbu w WSL2.
Wersje modelu pochodzą z commitów `31a59e0` i `6e5e95a`. Sterownik
pobiera pliki z lokalnej historii Git. Kompiluje C11 i C++23 w osobnych
jednostkach z `-O3 -fPIE -fno-lto`, linkuje przez g++ z `-pie -Wl,-z,now`.
Każdy z sześciu programów używa tych samych pętli testowych. Programy
powstają na ext4. Przed pomiarem wykonujemy fsync, a procesy dziedziczą
przypisanie do jednego logicznego CPU.

Pierwsza runda rozgrzewa system i jest pomijana. Następnie 21 rund po
6 świeżych procesów daje 126 obserwacji pamięci na komputer. Kolejność
starej i nowej wersji zmienia się co rundę, a kolejność API rotuje.
Każdy proces najpierw sprawdza pełny model. Każdy test ma 4 przebiegi
rozgrzewkowe na API. Zegary CLOCK_PROCESS_CPUTIME_ID i CLOCK_MONOTONIC
obejmują tylko pętle pomiarowe. Po testach proces czeka, a rodzic odczytuje
`/proc/PID/smaps_rollup`. To pojedynczy stan po rozgrzaniu, bez pomiaru
szczytu, czasu startu, sesji sieciowej ani SQLite. Cztery wiersze procesu
w CSV powtarzają ten sam odczyt pamięci. Skrypt bierze go tylko raz.
Sumy kontrolne i liczby operacji są sprawdzane między wariantami i hostami.

Wymagany jest pełny klon z oboma commitami, Linux z procfs, Python 3,
GCC, G++ z obsługą C++23 i readelf. W katalogu głównym repozytorium wykonaj

```sh
# Wskaż lokalny katalog na ext4 z możliwością uruchamiania programów.
BENCH_DIR="$HOME" python3 bench/runtime/run.py > local.csv 2> local.log
python3 bench/runtime/summary.py local.csv
# Odtworzenie tabel z opublikowanych próbek
python3 bench/runtime/summary.py docs/runtime/lin-szczupak.csv docs/runtime/vubu.csv
```

Na lin-szczupak użyto `BENCH_DIR=/tmp`, na vUbu katalogu domowego.
Nie blokowano taktowania ani aktywności innych procesów. Między hostami
różnią się też kompilatory. Porównuj warianty na tym samym komputerze.
Do oceny MIPS i ARM potrzeba osobnych pomiarów sprzętowych. Wyników
czasowych x86-64 nie należy przenosić na QEMU lub docelowy SoC.

[Próbki lin-szczupak](https://github.com/JORN-ST/libtrModern/blob/main/docs/runtime/lin-szczupak.csv)
· [Próbki vUbu](https://github.com/JORN-ST/libtrModern/blob/main/docs/runtime/vubu.csv)
· [Kod benchmarku](https://github.com/JORN-ST/libtrModern/tree/main/bench/runtime)
