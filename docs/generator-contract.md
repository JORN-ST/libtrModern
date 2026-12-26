# Kontrakt generatora modelu libtrModern
- Wejscie: model/tr-181-2-14-1-common.xml
- Wyjscie: include/libtrModern/model_generated.h, src/model_generated.c, include/libtrModern/model_generated.hpp
- Determinizm: sortowanie po sciezce parametru, brak timestampow
- Hash modelu w naglowku generowanego kodu
- Python = referencja, Rust = binarka produkcyjna
- Golden test: output obu generatorow identyczny wraz z SHA-256, rozjazd = FAIL CI
- Typ parametru v1: string dla wszystkich, typy szczegolowe w kolejnej wersji kontraktu

## Rekord kompaktowy

Szablony `tools/templates` definiują wspólny format. Python i Rust niezależnie
liczą przesunięcia, długości i prawa dostępu. Rust wymaga programu sha256sum.
Dozwolone są litery ASCII, cyfry, kropki, podkreślenia, myślniki, spacje
i nawiasy klamrowe. Zachowujemy także końcową spację występującą w 2.13.
Każdy napis ma najwyżej 65535 bajtów bez NUL. Pula ma najwyżej 4294967295
bajtów. Pusty model jest błędem.

```sh
python3 tools/gen_model.py model/tr-181-2-14-1-common.xml \
  include/libtrModern/model_generated.h src/model_generated.c \
  include/libtrModern/model_generated.hpp
bash scripts/ci.sh --generators-only
```

[Układ bajtów, pomiary i migracja](model-memory.md)
