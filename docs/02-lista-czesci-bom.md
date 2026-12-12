# 02. Lista podzespołów (BOM) — Faktura Mouser `93891310`

Poniższa tabela zawiera **dokładne ilości dostarczonych podzespołów z faktury `93891310`** oraz ich przydział dla wersji podstawowej (**1× TX + 1× RX**) i wersji rozszerzonej (**2× Transceiver — Etap 6**).

---

## 1. Zestawienie wszystkich komponentów

| Lp. | Symbol producenta | Opis | Ilość (Faktura) | Wersja podstawowa (TX + RX) | Wersja dwukierunkowa (2× Transceiver) | Zapas po Etapie 6 |
| :-: | :--- | :--- | :-: | :-: | :-: | :-: |
| 1 | `NUCLEO-F401RE` | Płytka rozwojowa STM32F401RET6 (MB1136) | **2** | 2 | 2 | 0 |
| 2 | `3021003-03` | Kabel USB A – Mini-B (Qualtek, 0,9 m) | **2** | 2 | 2 | 0 |
| 3 | `TW-E40-1020` | Płytka stykowa 830 pól (Twin Industries) | **2** | 2 | 2 | 0 |
| 4 | `MIKROE-513` | Przewody zworkowe M–M, 15 cm (opak. 10 szt.) | **2 opak. (20 szt.)** | ~12–15 szt. | ~20 szt. | — |
| 5 | `MIKROE-512` | Przewody zworkowe M–F, 15 cm (opak. 10 szt.) | **2 opak. (20 szt.)** | zapas / przedłużki | przedłużki / Morpho | — |
| 6 | `C503B-WAN-CCADB151` | Biała dioda LED 5 mm, 15°, ~34 000 mcd (Cree) | **3** | 1 | 2 | 1 |
| 7 | `BC547BTA` | Tranzystor NPN 45 V 100 mA TO-92 (onsemi) | **3** | 1 | 2 | 1 |
| 8 | `BPW34` | Fotodioda PIN 430–1100 nm (Vishay) | **3** | 1 | 2 | 1 |
| 9 | `LM393P` | Podwójny komparator analogowy DIP-8 (TI) | **3** | 1 | 2 | 1 |
| 10 | `3386F-1-103LF` | Potencjometr montażowy 10 kΩ, 0,5 W (Bourns) | **2** | 1 | 2 | 0 |
| 11 | `CFR-25JB-52-100R` | Rezystor węglowy **100 Ω**, 1/4 W, 5% | **4** | 1 | 2 | 2 |
| 12 | `CFR-25JB-52-1K1` | Rezystor węglowy **1,1 kΩ**, 1/4 W, 5% | **4** | 2 *(1× baza + 1× ochr. D2)* | 4 *(2× baza + 2× ochr. D2)* | 0 |
| 13 | `CFR-25JB-52-10K` | Rezystor węglowy **10 kΩ**, 1/4 W, 5% | **6** | 3 *(1× pull-up + 2× kan. 2)* | 6 *(2× pull-up + 4× kan. 2)* | 0 |
| 14 | `CFR-25JT-52C100K` | Rezystor węglowy **100 kΩ**, 1/4 W, 5% | **4** | 1 | 2 | 2 |
| 15 | `CFR-25JB-52-1M` | Rezystor węglowy **1 MΩ**, 1/4 W, 5% | **4** | 0–2 *(opcja: histereza/zasięg)* | 0–2 *(opcja)* | 2–4 |
| 16 | `K104K15X7RF5TL2` | Kondensator ceramiczny **0,1 µF (100 nF)** 50 V X7R | **2** | 2 *(1× TX, 1× RX)* | 2 *(po 1× przy LM393P)* | 0 |

---

## 2. Jak rozpoznać rezystory (kod 4-paskowy, tolerancja 5% = złoty pasek)

Zawsze warto dodatkowo zmierzyć każdy rezystor multimetrem (zakres `Ω`) przed włożeniem w płytkę stykową!

| Wartość | Pasek 1 | Pasek 2 | Pasek 3 (mnożnik) | Pasek 4 (tolerancja) | Zastosowanie |
| :--- | :--- | :--- | :--- | :--- | :--- |
| **100 Ω** | Brązowy | Czarny | **Brązowy** | Złoty | Ograniczenie prądu diody LED (TX) |
| **1,1 kΩ** | Brązowy | Brązowy | **Czerwony** | Złoty | Baza tranzystora `BC547B` (TX) + ochrona pinu `D2` (RX) |
| **10 kΩ** | Brązowy | Czarny | **Pomarańczowy** | Złoty | Pull-up `OUT1` + terminacja nieużywanego kanału 2 `LM393P` |
| **100 kΩ** | Brązowy | Czarny | **Żółty** | Złoty | Rezystor obciążenia fotodiody `BPW34` (RX) |
| **1 MΩ** | Brązowy | Czarny | **Zielony** | Złoty | Opcjonalna histereza lub zwiększenie zasięgu (RX) |

---

## 3. Wskazówka dotycząca przewodów (`MIKROE-513` vs `MIKROE-512`)

* Gniazda Arduino na płytkach `NUCLEO-F401RE` (`CN5`, `CN6`, `CN8`, `CN9`) są **żeńskie (Female)**.
* Płytka stykowa `TW-E40-1020` również ma otwory **żeńskie**.
* Dlatego do łączenia złączy Arduino płytki Nucleo z płytką stykową używamy przewodów **M–M (`MIKROE-513`)**.
* Przewody **M–F (`MIKROE-512`)** służą jako przedłużki (łączenie dwóch przewodów) albo do zewnętrznych goldpinów ST Morpho.
