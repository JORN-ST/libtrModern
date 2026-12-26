# Kontrakt generatora modelu libtrModern
- Wejscie: model/tr-181-2-14-1-common.xml
- Wyjscie: include/libtrModern/model_generated.h, src/model_generated.c, include/libtrModern/model_generated.hpp
- Determinizm: sortowanie po sciezce parametru, brak timestampow
- Hash modelu w naglowku generowanego kodu
- Python = referencja, Rust = binarka produkcyjna
- Golden test: output obu generatorow identyczny poza linia hash, rozjazd = FAIL CI
- Typ parametru v1: string dla wszystkich, typy szczegolowe w kolejnej wersji kontraktu
