# TR-181: wspólny model C i C++ oraz pomiar pamięci

[Pomiar RSS, PSS i czasu CPU na dwóch hostach](runtime/report.md)
## Co zmienia się w urządzeniu ONT

Dla 3832 parametrów Device:2.14 obie warstwy językowe czytają teraz jedną
tablicę rekordów i jedną pulę ścieżek. W pomiarze MIPS32r2 obraz używający
obu API zajmuje 212 483 B danych modelu zamiast 304 448 B. Różnica wynosi
91 965 B. Jeżeli firmware używa wyłącznie C, właściwym punktem odniesienia
jest 227 808 B i zysk wynosi 15 325 B. Wyboru wiersza należy dokonać według
tego, które tablice rzeczywiście zostały dołączone do programu.

Model zawiera metadane. Nie liczymy wartości parametrów, buforów wiadomości,
instancji obiektów ani bazy SQLite. Jedna kopia biblioteki obsługuje wiele
sesji. Oszczędności nie mnożą się automatycznie przez liczbę ONT lub sesji.

## Dlaczego poprzednia reprezentacja była większa

W C każdy rekord przechowywał dwa adresy i enum. W C++ każdy z dwóch
`std::string_view` zawierał adres i długość. Na ABI 64-bitowym dochodziły
4 bajty wyrównania po enum. Linker już wcześniej łączył identyczne literały.
Koszt używania obu API wynikał z dwóch różnych tablic, choć ścieżki były wspólne.

| ABI | Stare C | Stare C++ | Obie tablice | Nowa tablica |
|---|---:|---:|---:|---:|
| 32 bity | 12 × 3832 = 45 984 B | 20 × 3832 = 76 640 B | 122 624 B | 30 656 B |
| 64 bity | 24 × 3832 = 91 968 B | 40 × 3832 = 153 280 B | 245 248 B | 30 656 B |

Sam rekord zajmuje teraz 8 B. Zysk dla samej tablicy C wynosi 33,33% na
32 bitach i 66,67% na 64 bitach. Dla C++ wynosi odpowiednio 60% i 80%.
Cały model zyskuje mniej, bo tekst ścieżek nadal zajmuje 181 817 B.

## Jak odczytać rekord

| Bajty | Pole | Interpretacja |
|---|---|---|
| 0–3 | path_offset | Liczba bajtów od początku trm_path_pool |
| 4–5 | path_length | Liczba bajtów tekstu bez końcowego NUL |
| 6 | access | 0 oznacza odczyt, 1 odczyt i zapis |
| 7 | type_id | 1 oznacza dotychczasową etykietę string |

Pierwszy tekst `Device.ATM.Link.{i}.AAL` ma 23 bajty. Znak NUL zajmuje
bajt 23, a `Device.ATM.Link.{i}.Alias` zaczyna się w bajcie 24.
Jeśli początek puli ma adres `0x80000000`, drugi tekst ma adres
`0x80000018`. Po przeniesieniu puli zmienia się tylko adres bazowy.
16-bitowe przesunięcie objęłoby tylko 65 536 pozycji, dlatego offset
jest 32-bitowy. Długość opisuje pojedynczą nazwę i mieści się w 16 bitach.

Generatory sortują ścieżki i dodają do bieżącego przesunięcia długość
plus jeden. Ostatni NUL dopisuje kompilator. Generowanie kończy się błędem
dla przepełnienia lub niedozwolonych znaków. Obowiązuje dotychczasowe
uproszczenie typów do string. Dodanie typów wymaga rozszerzenia mapowania
nazw i długości. Układ jest natywny dla docelowego ABI. Zapis surowej
struktury jako przenośnego pliku wymaga ustalenia kolejności bajtów,
wersji i walidacji zakresów.

## Wyniki po linkowaniu

Wszystkie liczby poza ostatnią kolumną podano w bajtach. Zysk procentowy
to 100 × (przed − po) / przed. 1 KiB = 1024 B.

| Platforma | API | Przed | Po | Odzyskane | Zysk |
|---|---|---:|---:|---:|---:|
| MIPS32r2 LE | C | 227808 | 212483 | 15325 | 6,73% |
| MIPS32r2 LE | C++ | 258464 | 212483 | 45981 | 17,79% |
| MIPS32r2 LE | C i C++ | 304448 | 212483 | 91965 | 30,21% |
| ARMv7 HF | C | 227808 | 212483 | 15325 | 6,73% |
| ARMv7 HF | C++ | 258464 | 212483 | 45981 | 17,79% |
| ARMv7 HF | C i C++ | 304448 | 212483 | 91965 | 30,21% |
| AArch64 | C | 273792 | 212483 | 61309 | 22,39% |
| AArch64 | C++ | 335104 | 212483 | 122621 | 36,59% |
| AArch64 | C i C++ | 427072 | 212483 | 214589 | 50,25% |
| x86-64 | C | 273792 | 212487 | 61305 | 22,39% |
| x86-64 | C++ | 335104 | 212487 | 122617 | 36,59% |
| x86-64 | C i C++ | 427072 | 212487 | 214585 | 50,25% |

## Metoda i granice pomiaru

Punktem odniesienia jest commit `31a59e07217eb6ab4f34db38f69f5915eb63bc09`.
Pomiary wykonano na vUbu (WSL2, x86-64), kompilując ten sam model przy użyciu
Zig 0.14.1 jako sterownika Clang, C11 i C++23, `-O2 -g0 -fPIC` oraz
LLD 23.1.8 z `-shared --no-undefined`. Każdy wariant ma małe funkcje
odwołujące się do danych. Stare C++ korzystało z tablicy w nagłówku,
nowe łączy się z obiektem C. Zmierzono 24 obrazy ELF bez uruchamiania
ich na fizycznych płytkach.

Sumujemy rozmiary sekcji `.rodata` i `.data.rel.ro` z GNU size. W starym
modelu literały zajmują 181 824 B, w tym 7 B etykiety string z NUL.
Rekordy ze wskaźnikami trafiają do sekcji danych wymagających relokacji.
W nowym obrazie obie tablice danych mieszczą się w `.rodata`. Suma
181 817 + 30 656 + 7 wynosi 212 480 B. Reszta to 3 B lub 7 B wyrównania.
W pomiarze nie wliczamy kodu, GOT, tablic relokacji, nagłówków ELF ani
wyrównania stron. Zmiana flag, linkera lub pozostałych obiektów może
zmienić wynik.

Dane tylko do odczytu mogą być współdzielone przez procesy lub pozostać
we Flash, jeśli platforma i skrypt linkera to umożliwiają. Nie każda
strona musi być rezydentna. Do oceny RAM procesu należy osobno zmierzyć
RSS, PSS i Private_Dirty przy takim samym obciążeniu. Raport nie dowodzi
przyspieszenia. Dostęp wymaga dodawania adresu bazowego, ale mniejsza
tablica może zmniejszać liczbę odczytów linii cache. Nie stosujemy
wymuszonego pakowania, aby uniknąć niewyrównanych odczytów na MIPS i ARM.

## Powtórzenie pomiaru

Wymagany jest lokalny commit bazowy, Bash, Git, tar, Zig, ld.lld,
GNU size i awk w PATH. Z katalogu głównego repozytorium wykonaj

```sh
bash scripts/measure-model.sh > /tmp/model-memory.csv
diff -u docs/model-memory.csv /tmp/model-memory.csv
```

[Surowe wyniki CSV](https://github.com/JORN-ST/libtrModern/blob/main/docs/model-memory.csv)
zawierają obie sekcje osobno. Inna wersja narzędzi może zmienić wyrównanie.

## Migracja klientów

Zmiana łamie ABI. Przebuduj bibliotekę i wszystkie zależne projekty.
Nowy symbol trm_compact_params zapobiega powiązaniu starego odwołania
do trm_params z rekordem o innym układzie. Nagłówek C zachowuje nazwę
trm_params jako alias. Zastąp odczyty pól path i type funkcjami

```c
const char *name = trm_param_path(i);
const char *type = trm_param_type(i);
if (name && type) {
    size_t bytes = trm_params[i].path_length;
    /* name[bytes] == 0 */
    (void)bytes;
}
```

Wskaźniki pozostają ważne do wyładowania biblioteki. Nie wolno ich zwalniać.
Poza zakresem obie funkcje zwracają NULL. W C++ zachowano size(), indeksowanie
i pętlę zakresową. Sprawdź indeks przed użyciem operatora []. Widok ParamDesc
powstaje przez wartość i wskazuje na te same teksty co C. Nie ma tablicy
std::array do pobrania przez data() ani stałych wyrażeń z treścią rekordów.
Klient C++ musi linkować trmodern lub trmodern_cpp. SQLite zachowuje ścieżki,
uprawnienia i nazwy typów, więc schemat kopii nie wymaga migracji.

## Kontrola poprawności

Testy sprawdzają granice, ciągłość puli, NUL, kolejność i współdzielenie
adresów C i C++. Niezależny test porównuje rekordy z XML. Generatory Python
i Rust mają dawać identyczne pliki. Na vUbu porównano też wszystkie 3832
wiersze SQLite po zmianie z poprzednimi rekordami C. Ścieżki, uprawnienia
oraz etykiety typów były identyczne.
