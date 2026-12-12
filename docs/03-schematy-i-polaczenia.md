# 03. Schematy połączeń i wyprowadzenia komponentów

Wszystkie połączenia poniżej zostały zweryfikowane względem not katalogowych `UM1724`, `STM32F401xE`, `LM393P`, `BC547B`, `BPW34`, `C503B-WAN` i `3386F`.

---

## 1. Rozkład wyprowadzeń (Pinout) elementów

### A. Płytka `NUCLEO-F401RE` (złącza Arduino — tylko używane piny)

| Oznaczenie na płytce | Złącze | Pin STM32 | Funkcja w projekcie Li-Fi |
| :--- | :--- | :--- | :--- |
| **`3V3`** | `CN6` (POWER) | — | Zasilanie `3,3 V` (RX: fotodioda, potencjometr, pull-up) |
| **`5V`** | `CN6` (POWER) | — | Zasilanie `5 V` (TX: dioda LED; RX: wyłącznie pin 8 `LM393P`) |
| **`GND`** | `CN6` (POWER) | — | Wspólna masa układu |
| **`D8`** | `CN5` (DIGITAL) | **`PA9`** | **`USART1_TX`** — wyjście sygnału z Nadajnika |
| **`D2`** | `CN9` (DIGITAL) | **`PA10`** | **`USART1_RX`** — wejście sygnału do Odbiornika |

> **Uwaga:** Piny `D0` (`PA3`) i `D1` (`PA2`) domyślnie obsługują `USART2` (ST-LINK Virtual COM Port przez USB) i nie są podłączone do złącza Arduino — nie podpinamy do nich żadnych przewodów.

### B. Dioda LED `C503B-WAN` (5 mm)
* **Anoda (`+`):** dłuższa nóżka (wewnątrz mniejszy element metalowy).
* **Katoda (`−`):** krótsza nóżka oraz **spłaszczona krawędź** plastikowego kołnierza.

### C. Tranzystor NPN `BC547BTA` (TO-92)
Trzymając tranzystor **płaską stroną z napisem do siebie**, nóżkami w dół — od lewej do prawej:
```text
  [ Płaska ścianka ]
     |    |    |
     1    2    3
     C    B    E
  (Kol.) (Baza) (Em.)
```

### D. Fotodioda PIN `BPW34` (Vishay)
* Rozstaw nóżek: `5,08 mm` (w płytce stykowej zostawiasz **1 pustą dziurkę** między nóżkami).
* **Katoda (`K`):** połączona bezpośrednio z dużą metalową płytką (podłożem) pod kwadratowym kryształem krzemu; zwykle krótsza nóżka / strona ze znacznikiem.
* **Anoda (`A`):** połączona cienkim drucikiem z narożnikiem górnej powierzchni kryształu; zwykle dłuższa nóżka.
* **Pewny test multimetrem (w cieniu / tryb testu diody):** gdy czerwona sonda dotyka **Anody**, a czarna **Katody**, miernik pokaże spadek napięcia ok. `0,50–0,70 V`. W odwrotnym podłączeniu pokaże `OL` (przerwa).

### E. Komparator `LM393P` (DIP-8, widok z góry, wcięcie/kropka u góry)
```text
        +---u---+
 OUT1 1 |       | 8 VCC  <-- 5V (z Nucleo)
 IN1- 2 | LM393 | 7 OUT2 <-- WOLNY (niepodłączony)
 IN1+ 3 |       | 6 IN2- <-- przez 10 kΩ do GND
  GND 4 |       | 5 IN2+ <-- przez 10 kΩ do 3.3V
        +-------+
```
> Wkładaj układ `LM393P` **okrakiem przez środkowy rowek** płytki stykowej (piny 1–4 po jednej stronie rowka, piny 5–8 po drugiej).

### F. Potencjometr `3386F-1-103LF` (`10 kΩ`, Bourns)
* Wszystkie 3 nóżki leżą **w jednej linii** w rastrze `2,54 mm` (wchodzą w 3 kolejne sąsiednie rzędy płytki stykowej):
  * **Pin 1 (skrajny):** `3,3 V`
  * **Pin 2 (środkowy — suwak):** wyjście $V_{\text{ref}}$ do `IN1-` (pin 2 `LM393P`)
  * **Pin 3 (drugi skrajny):** `GND`

---

## 2. Tabela połączeń — Moduł Nadajnika (TX, płytka stykowa #1)

| Nr | Skąd (element / pin) | Przez element | Dokąd (element / pin) | Cel |
| :-: | :--- | :--- | :--- | :--- |
| T1 | `Nucleo #1 — 5V` | przewód (czerwony) | Szyna `+` (górna) | Zasilanie toru LED |
| T2 | `Nucleo #1 — GND` | przewód (czarny) | Szyna `-` (górna) | Wspólna masa |
| T3 | Szyna `+` (`5V`) | kondensator **`0,1 µF`** | Szyna `-` (`GND`) | Odsprzęganie zasilania (blisko LED) |
| T4 | Szyna `+` (`5V`) | rezystor **`100 Ω`** | `LED C503B` — **Anoda (+)** | Ograniczenie prądu LED (~16,5 mA) |
| T5 | `LED C503B` — **Katoda (−)** | bezpośrednio w tym samym rzędzie | `BC547B` — **Kolektor (`C`, pin 1)** | Kluczowanie LED od strony masy |
| T6 | `BC547B` — **Emiter (`E`, pin 3)** | przewód | Szyna `-` (`GND`) | Zamknięcie obwodu do masy |
| T7 | `Nucleo #1 — D8 (PA9)` | rezystor **`1,1 kΩ`** | `BC547B` — **Baza (`B`, pin 2)** | Sterowanie z `USART1_TX` (prąd ~2,4 mA) |

---

## 3. Tabela połączeń — Moduł Odbiornika (RX, płytka stykowa #2)

> **UWAGA NA DWIE SZYNY ZASILANIA!** Górna szyna `+` ma **`3,3 V`**, dolna szyna `+` ma **`5 V`** (wyłącznie dla pinu 8 `LM393P`). Nie wolno ich ze sobą zewrzeć! Natomiast obie szyny `-` (`GND`) łączymy ze sobą wspólnym przewodem.

| Nr | Skąd (element / pin) | Przez element | Dokąd (element / pin) | Cel |
| :-: | :--- | :--- | :--- | :--- |
| R1 | `Nucleo #2 — 3V3` | przewód (pomarańczowy/żółty) | **Górna** szyna `+` (`3,3 V`) | Zasilanie czujnika, potencjometru i logiki |
| R2 | `Nucleo #2 — GND` | przewód (czarny) | **Górna** szyna `-` (`GND`) | Masa główna |
| R3 | **Górna** szyna `-` (`GND`) | przewód (czarny) | **Dolna** szyna `-` (`GND`) | Połączenie obu szyn masy |
| R4 | `Nucleo #2 — 5V` | przewód (czerwony) | **Dolna** szyna `+` (`5 V`) | Zasilanie wyłącznie `VCC` układu `LM393P` |
| R5 | `LM393P` — pin 8 (`VCC`) | przewód | **Dolna** szyna `+` (`5 V`) | Pełny zakres wejściowy `0–3,5 V` |
| R6 | `LM393P` — pin 4 (`GND`) | przewód | **Dolna** szyna `-` (`GND`) | Masa komparatora |
| R7 | `LM393P` — pin 8 (`VCC`) | kondensator **`0,1 µF`** | `LM393P` — pin 4 (`GND`) | Odsprzęganie komparatora (jak najbliżej IC) |
| R8 | **Górna** szyna `+` (`3,3 V`) | bezpośrednio / przewód | `BPW34` — **Katoda (`K`)** | Polaryzacja zaporowa fotodiody |
| R9 | `BPW34` — **Anoda (`A`)** | rezystor **`100 kΩ`** | **Górna** szyna `-` (`GND`) | Konwersja fotoprądu na napięcie $V_{\text{photo}}$ |
| R10 | `BPW34` — **Anoda (`A`)** | przewód | `LM393P` — pin 3 (**`IN1+`**) | Sygnał świetlny na wejście nieodwracające |
| R11 | Potencjometr `3386F` — pin 1 | przewód | **Górna** szyna `+` (`3,3 V`) | Górny koniec dzielnika progu |
| R12 | Potencjometr `3386F` — pin 3 | przewód | **Górna** szyna `-` (`GND`) | Dolny koniec dzielnika progu |
| R13 | Potencjometr `3386F` — pin 2 (środek) | przewód | `LM393P` — pin 2 (**`IN1-`**) | Napięcie progowe $V_{\text{ref}}$ |
| R14 | `LM393P` — pin 1 (**`OUT1`**) | rezystor **`10 kΩ`** | **Górna** szyna `+` (`3,3 V`) | Pull-up wyjścia *open-collector* do `3,3 V` |
| R15 | `LM393P` — pin 1 (**`OUT1`**) | rezystor **`1,1 kΩ`** *(ochrona)* | `Nucleo #2 — D2 (PA10)` | Bezpieczne wyjście `0 / 3,3 V` na `USART1_RX` |
| R16 | `LM393P` — pin 5 (`IN2+`) | rezystor **`10 kΩ`** | **Górna** szyna `+` (`3,3 V`) | Terminacja nieużywanego kanału 2 (wg TI) |
| R17 | `LM393P` — pin 6 (`IN2-`) | rezystor **`10 kΩ`** | **Górna** szyna `-` (`GND`) | Terminacja nieużywanego kanału 2 (wg TI) |
| R18 | `LM393P` — pin 7 (`OUT2`) | *(brak)* | **NIEPODŁĄCZONY** | Otwarty kolektor kanału 2 pozostaje wolny |

---

## 4. Opcjonalne strojenie rezystorami `1 MΩ` (na Etap 4/5)

* **Histereza przeciw drganiom zboczy (szum z lamp w sali):** wpiąć rezystor `1 MΩ` (lub dwa `1 MΩ` szeregowo = `2 MΩ`) pomiędzy `LM393P` pin 1 (`OUT1`) a pin 3 (`IN1+`).
* **Większy zasięg (40–50 cm) przy niższej prędkości (`2400–9600 bps`):** podmienić rezystor `100 kΩ` w punkcie `R9` na `1 MΩ`.
