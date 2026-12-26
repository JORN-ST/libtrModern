# libtrModern na Embedded Linux: profile kompilacji, testy i pomiary

## Szybki start

Dla nowego obrazu ONT zacznij od Release i EmbeddedSize. Porównaj je na
docelowym sprzęcie z tym samym modelem i tymi samymi bibliotekami. Zmiana
zakresu modelu jest osobną decyzją i może usunąć parametry wymagane przez ACS.

```sh
cmake --preset EmbeddedSize -DTRM_MODEL=GPON -DTRM_LEAN_CPP=ON
cmake --build --preset EmbeddedSize --parallel 2
ctest --preset EmbeddedSize --output-on-failure
```

Presety wymagają CMake 3.20+, Ninja i kompilatorów C11 i C++23 z obsługą
std::expected. Każdy preset zapisuje własny cache w build/profiles.
Dla innego ABI, modelu lub zestawu opcji użyj osobnego katalogu -B.
Nie łącz presetu z niezależnym CMAKE_BUILD_TYPE. Profil TRM_PROFILE
ustala flagi celów projektu. Standardowe wywołanie bez presetu zachowuje
TRM_PROFILE=SDK, więc samo CMAKE_BUILD_TYPE=Release nie uruchamia polityki
Release opisanej poniżej. Presety nie definiują globalnie NDEBUG.

| Preset | Optymalizacja | IPO domyślnie | Zastosowanie |
|---|---|---|---|
| Debug | -Og -g3 | wył. | debugowanie i śledzenie wartości |
| Release | -O2 -g1 | wł. | profil odniesienia |
| EmbeddedSize | -Os -g1 | wł. | ograniczony Flash i cache instrukcji |
| EmbeddedMinimal | -Oz -g1 | wł. | ocena najmniejszego kodu |
| Performance | -O3 -g1 | wł. | pomiar kosztu i korzyści agresywniejszych optymalizacji |
| StackAnalysis | -O2 -g3 | wył. | GCC, raporty .su i budżety ramek |
| Analyzer | -O2 -g3 | wył. | GCC -fanalyzer dla własnego kodu C |
| Sanitizer | -O1 -g3 | wył. | ASan i UBSan, zatrzymanie po błędzie |
| ThreadSanitizer | -O1 -g3 | wył. | osobny TSan i test czterech wątków |

Warianty diagnostyczne pozostaw poza obrazem produkcyjnym. Oba presety
sanitizerów zachowują wskaźnik ramki i wyłączają optymalizację wywołań
ogonowych. TSan uruchamia równoległy zapis odpowiedzi, parsowanie z osobnymi
buforami i odczyty wspólnej tablicy. Test nie symuluje współbieżnej bazy
SQLite. ASan i TSan działają oddzielnie. Pełne symbole do diagnostyki
przechowuj z identyfikatorem kompilacji poza obrazem. Plik po strip
w eksperymencie jest kopią. Nie usuwamy symboli z obiektów deweloperskich.

## Co kontrolują flagi

- `-ffunction-sections -fdata-sections` oraz `-Wl,--gc-sections` pozwalają
  usunąć nieosiągalne sekcje. Nie usuwają pojedynczych parametrów wewnątrz
  wspólnej tablicy. Do tego służy TRM_MODEL.
- TRM_IPO=AUTO włącza optymalizację między jednostkami w czterech profilach
  produkcyjnych. CMake sprawdza IPO dla C i C++ i dobiera flagi kompilacji,
  narzędzia archiwizujące oraz linkowanie. Brak obsługi kończy konfigurację
  błędem. Wybierz jawnie TRM_IPO=OFF przy braku wtyczki. Archiwum LTO
  wymaga pasującego toolchaina przy końcowym linkowaniu. Rozmiar .a z kodem
  pośrednim nie przewiduje rozmiaru firmware.
- Poza SDK aktywne są `-fstack-protector-strong` i domyślne
  `-D_FORTIFY_SOURCE=2`. TRM_FORTIFY=3 wymaga zgodnych nagłówków i libc.
  Wartość 0 zachowuje ustawienie narzucone z zewnątrz. Skuteczność kontroli
  zależy od funkcji i znanych rozmiarów buforów. Nie zakładamy obsługi
  pełnego zestawu GNU przez starsze SDK producentów.
- Programy mają `-fPIE -pie`. CMake dobiera PIC dla bibliotek SHARED.
  Linkowanie używa RELRO, NOW, noexecstack, as-needed i build-id.
  NOW przesuwa rozwiązywanie symboli na start. W macierzy sprawdzamy
  readelf dla programu PIE, GNU_RELRO, NOW, GNU_STACK i Build ID.
  Przy integracji statycznej o końcowych właściwościach decyduje aplikacja.
- `-Wall -Wextra` i domyślnie `-Werror` obowiązują w projekcie. TRM_WERROR=OFF
  pozostawia ostrzeżenia dla zewnętrznych SDK. CI traktuje je jako błędy.
  Własne biblioteki w profilach kontrolują formaty, argumenty formatów,
  przesłanianie nazw, niezdefiniowane makra i VLA. W C dochodzą prototypy,
  w C++ niewirtualne destruktory i ukrywanie metod wirtualnych.
- TRM_LEAN_CPP=ON dodaje `-fno-exceptions -fno-rtti` tylko do wrappera.
  Wariant jest opcjonalny. Wektory i napisy nadal mogą alokować.
  std::expected reprezentuje błędy kodeka. Nie zapewnia odzyskania kontroli
  po każdym błędzie alokacji. Sprawdź politykę OOM aplikacji, zanim włączysz
  ten wariant. Do deterministycznej pracy bez sterty użyj kodeka w C.

## Stos i pamięć robocza

```sh
cmake --preset StackAnalysis
cmake --build --preset StackAnalysis
python3 scripts/check-stack.py build/profiles/StackAnalysis
```

GCC stosuje `-fstack-usage -Wstack-usage=2048 -Wframe-larger-than=1024`.
Kontrola .su wymaga obecności parsera, serializatora i zapisu SQLite.
Odrzuca nieograniczone ramki dynamiczne i przekroczenia limitów.
Limity są budżetem projektu, nie wymaganiem TR-069.

| Funkcja | Budżet .su | vUbu GCC 15.2, x86-64 |
|---|---:|---:|
| trm_codec_parse | 1024 B | 672 B |
| trm_codec_write_inform_response | 512 B | 80 B |
| trm_backup_save | 1024 B | 96 B |
| trm_param_path i trm_param_type | 128 B każda | wbudowane w wywołującego |
| trmodern::parse | 2048 B | 64 B |
| trmodern::parse_with_workspace | 2048 B | 176 B |
| trmodern::write_inform_response | 2048 B | 912 B |

Poprzednie ramki C++ miały odpowiednio 1280 B dla parse i 1168 B dla zapisu.
Domyślny parse tworzy teraz tymczasowy trm_message_t na stercie przez
nothrow i zwraca błąd przy braku pamięci na ten obiekt. Aby uniknąć tej
dodatkowej alokacji, przechowuj trm_message_t w kontekście sesji
i wywołuj `trmodern::parse_with_workspace(xml, session.scratch)`.
Nie współdziel bufora między równoległymi wywołaniami. Nazwy nadal wskazują
na wejściowy XML. Odpowiedź korzysta z 768 B na stosie, z testem 63 znaków
rozwijanych do sześciobajtowych encji.

Raport ramek nie sumuje zagnieżdżonych wywołań ani stosu bibliotek systemowych.
Przy doborze stosu wątku uwzględnij parser, wrapper, alokator, SQLite i obsługę
sygnałów. Zweryfikuj maksymalne zajęcie pod obciążeniem na urządzeniu.

## Profile danych Device:2.14

TRM_MODEL jest niezależny od optymalizacji. Zestaw FULL jest domyślny.
Podzbiory powstają w katalogu budowania przy konfiguracji z Pythonem 3.
Prefiksy są wspólne dla Pythona i Rusta w tools/model-profiles.txt.
Każdy podzbiór uwzględnia DeviceInfo oraz ManagementServer.

| Profil | Zakres dodatkowy | Rekordy | Tablica i pula ścieżek |
|---|---|---:|---:|
| FULL | cały model | 3832 | 212 473 B |
| GPON | Optical, Ethernet, IP, Bridging | 447 | 24 597 B |
| ROUTER | IP, Routing, NAT, DHCPv4/v6, Firewall, DNS | 503 | 26 829 B |
| WIFI | WiFi | 344 | 18 805 B |
| MINIMAL | tylko wspólna baza | 78 | 4373 B |

To suma po 8 B na rekord i puli ścieżek, bez wyrównania, kodu i wartości.
Nazwy oznaczają przykładowe filtry. GPON nie implementuje OMCI ani
rozszerzeń producenta. Zweryfikuj wymagania operatora i zależności
obiektów. Używaj nagłówków wygenerowanych dla dokładnie tego samego
profilu co biblioteka. Indeksy zmieniają się między profilami. Kopia
SQLite zapisuje wybrany zestaw i przy zapisie zastępuje poprzednie rekordy.
Użyj osobnej bazy do prób podzbiorów. TRMODERN_WITH_SQLITE=OFF usuwa
moduł, jego wrapper i dwa testy zależne od SQLite z danej konfiguracji.
Pełna ścieżka pozostaje testowana w CI.

## CPU, ABI i OpenWrt

W pakiecie OpenWrt użyj SDK, jego pliku toolchain i include/cmake.mk.
Pozostaw TARGET_CFLAGS, TARGET_CXXFLAGS, TARGET_CPPFLAGS i TARGET_LDFLAGS
dostarczone przez SDK. Przykład fragmentu receptury z Pythonem na hoście

```make
CMAKE_OPTIONS += -DTRM_PROFILE=SDK -DTRM_MODEL=GPON \
                 -DTRM_IPO=OFF -DTRMODERN_WITH_SQLITE=OFF
```

TRM_IPO=OFF wyłącza dodawanie IPO przez projekt. Nie usuwa zewnętrznego
-flto. Profil SDK nie wstrzykuje optymalizacji, ABI ani hardeningu.
Sprawdź komendy verbose i wynik ELF dla firmware. Projekt wymaga obsługi
C++23 przy budowie wrappera. Jeśli potrzebujesz tylko biblioteki C,
zbuduj cel trmodern. Konfiguracja CMake nadal wymaga kompilatora C++.

Dla niezależnego GCC dostępny jest opcjonalny cmake/LinuxCross.cmake
(CMake od 3.24). Pominięcie TRM_CPU zachowuje domyślne ustawienia kompilatora.

```sh
cmake -S . -B build/mips -G Ninja \
  -DCMAKE_TOOLCHAIN_FILE=cmake/LinuxCross.cmake -DTRM_TRIPLE=mipsel-linux-gnu \
  -DTRM_CPU=mips32r2 -DTRM_PROFILE=EmbeddedSize -DTRM_MODEL=GPON \
  '-DCMAKE_CROSSCOMPILING_EMULATOR=qemu-mipsel;-L;/usr/mipsel-linux-gnu'
cmake --build build/mips
ctest --test-dir build/mips --output-on-failure
```

| TRM_TRIPLE | TRM_CPU | Dobór instrukcji |
|---|---|---|
| mipsel-linux-gnu lub mips-linux-gnu | mips32r2 | -march=mips32r2 -mabi=32 i -EL lub -EB |
| arm-linux-gnueabihf | cortex-a7 | -mcpu=cortex-a7 -mfloat-abi=hard -mfpu=neon-vfpv4 |
| aarch64-linux-gnu | cortex-a53 lub cortex-a55 | -mcpu dla wybranego rdzenia |
| aarch64-linux-gnu | armv8-a | -march=armv8-a |
| x86_64-linux-gnu | x86-64 | -march=x86-64 -mtune=generic |

Wybieraj wyłącznie CPU zgodny z SoC i systemem. Nie wymuszamy soft-float
na sysroot hard-float. Dla soft-float użyj właściwego SDK i zgodnych
bibliotek. CI sprawdza domyślne ABI toolchainów, nie wszystkie warianty CPU.
Nie używamy -march=native ani -Ofast w obrazach do dystrybucji.

## Macierz optymalizacji

Workflow Embedded działa na push, pull request i ręcznie. Zadania profili
sprawdzają także FORTIFY=3, bibliotekę współdzieloną, tryb lean i konfigurację
bez SQLite. Zadanie models porównuje obie implementacje generatora i testuje
każdy podzbiór. Cztery niezależne zadania budują po osiem wariantów rdzenia C
FULL bez SQLite: O2, O3, Os i Oz z IPO oraz bez IPO. Dla każdego wariantu
uruchamiane są testy codec, model i policy. Dotychczasowy workflow CI nadal
testuje pełne C i C++ z SQLite pod QEMU.

```sh
python3 scripts/policy-matrix.py native results/native
python3 scripts/policy-matrix.py mipsel-linux-gnu results/mips
bash scripts/test-model-profiles.sh
```

Wymagane są GCC z obsługą -Oz, binutils, Python 3, taskset, CMake i Ninja.
Dla cross wymagane są też narzędzia i sysroot docelowy oraz qemu-user.
Archiwa optimization-* zawierają matrix.csv, samples.csv, compiler.txt
i raporty .su. StackAnalysis publikuje osobny artefakt stack-analysis.
Wyniki cross obejmują rozmiary i testy funkcjonalne. Pola czasu i RAM są
puste, ponieważ QEMU user-mode mierzyłoby też emulator.

**Znaczenie kolumn.** archive_B i shared_B opisują całe pliki biblioteki
C przed strip. stripped_B oznacza rozmiar kopii wykonywalnego bench_policy
po strip. Sekcje text, rodata, data, bss oraz relokacje dotyczą programu.
BSS zajmuje miejsce w pamięci, ale nie przechowuje zer w pliku.
max_frame_B to największy odnaleziony wpis trm_ z codec.c w raportach GCC.
Przy LTO część funkcji może zniknąć lub zostać wbudowana.

Na hoście natywnym każdy wariant uruchamia dziesięć świeżych procesów
dla pomiaru dlopen i dziesięć dla benchmarku. Odrzucamy pierwszą parę,
podajemy medianę pozostałych dziewięciu. Procesy przypisujemy do jednego CPU.
dlopen_ns obejmuje ładowanie współdzielonego obiektu przez RTLD_NOW.
Nie ma oddzielnej funkcji inicjalizującej model. first_scan_ns mierzy
pierwszy odczyt i sprawdzenie długości wszystkich ścieżek w programie
linkowanym statycznie z rdzeniem. lookup_ns to czas na parametr w 512
sekwencyjnych przebiegach (bajt ścieżki i uprawnienia). soap_ns obejmuje
parsowanie jednej stałej koperty GetParameterValues i kontrolę odpowiedzi,
10 000 powtórzeń. Czasy pochodzą z CLOCK_MONOTONIC. RSS, PSS i Private Dirty
odczytujemy po obciążeniu przez smaps_rollup w KiB.

## Przykład pomiaru na vUbu

GCC 15.2, Linux x86-64 WSL2. [Mediany](optimization/matrix.csv) i
[surowe próbki](optimization/samples.csv) dotyczą tego samego pełnego modelu.

| Optymalizacja | IPO | Program po strip, B | .text, B | SOAP, ns | RSS, KiB |
|---|---|---:|---:|---:|---:|
| Release | OFF | 231624 | 4212 | 443.15 | 2156 |
| Release | ON | 227528 | 3576 | 398.35 | 2156 |
| Performance | OFF | 231624 | 5823 | 361.88 | 2160 |
| Performance | ON | 231624 | 4014 | 375.26 | 2156 |
| EmbeddedSize | OFF | 227528 | 2939 | 577.8 | 2152 |
| EmbeddedSize | ON | 227528 | 2897 | 548.24 | 2152 |
| EmbeddedMinimal | OFF | 227528 | 2927 | 538.5 | 2152 |
| EmbeddedMinimal | ON | 227528 | 2893 | 555.71 | 2156 |

W tej serii Release z IPO zrównał się rozmiarem programu po strip
z EmbeddedSize i EmbeddedMinimal. Performance bez IPO osiągnął najkrótszy
czas parsowania. Najmniejsza sekcja .text nie gwarantuje najmniejszego
pliku ani krótszego czasu. Wyniki są orientacyjne: stała kolejność wariantów,
rozgrzany cache plików, zmienne obciążenie i taktowanie mogą wpływać na
różnice. Przed decyzją dla ONT powtórz serię na sprzęcie i z rzeczywistym
ruchem operatora.

## Porównanie architektur z GitHub Actions

[Pełna macierz 32 wariantów CSV](optimization/ci-matrix.csv) pochodzi z
[uruchomienia 51995369824](https://github.com/JORN-ST/libtrModern/actions/runs/51995369824)
dla commitu 5a398e0. Debian Bookworm, GCC 12.2, model FULL, rdzeń C bez SQLite.
Wszystkie 32 warianty przeszły po trzy testy funkcjonalne. W CSV native
oznacza runner x86-64. Porównujemy zmiany w obrębie jednej architektury.
Wyniki vUbu powyżej pochodzą z innej wersji GCC.

| Platforma | Najmniejsza .text | Flagi przy minimum | Plik po strip dla tych flag | .text dla -O2 bez IPO |
|---|---:|---|---:|---:|
| MIPS32 LE | 4160 B | -Os lub -Oz z LTO | 263 784 B | 5168 B |
| ARMv7 HF | 3360 B | -Os lub -Oz bez LTO | 222 648 B | 3700 B |
| AArch64 | 3076 B | -Os lub -Oz bez LTO | 264 160 B | 3396 B |
| x86-64 | 2942 B | -Oz z LTO | 227 456 B | 3781 B |

**MIPS.** EmbeddedSize z IPO zmniejszył .text o 1008 B (19,5%)
względem Release bez IPO, lecz cały plik po strip zmalał tylko o 16 B.
Na tej próbce -Oz nie poprawił wyniku -Os. Do walidacji na SoC zacznij
od -Os z IPO i porównaj z -O2.

**ARM.** Na obu celach najmniejszą sekcję kodu uzyskaliśmy bez LTO.
Na ARMv7 włączenie IPO przy -Os dodało 84 B, a na AArch64 20 B.
Wszystkie osiem wariantów miało w obrębie każdego celu ARM tę samą
długość pliku po strip. Przy planowaniu Flash porównaj również docelowy
obraz po pakowaniu i kompresji. Jeśli ograniczeniem jest rozmiar modelu,
najpierw oceń wymagane prefiksy parametrów. Żaden wynik z QEMU nie
rozstrzyga o czasie wykonania na sprzęcie.
