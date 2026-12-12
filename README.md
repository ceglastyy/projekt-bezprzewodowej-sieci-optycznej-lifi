# Projekt bezprzewodowej sieci optycznej Li-Fi

Projekt grupowy realizowany w ramach przedmiotu **Media Transmisyjne 2**.

> **Autorzy:** Bartosz Cegielski (`@ceglastyy`), Dominik Bawół, Miłosz Łyszkiewicz  
> **Uczelnia:** Politechnika Wrocławska  
> **Przedmiot:** Media Transmisyjne 2

---

## Cel projektu

Zaprojektowanie, zbudowanie i uruchomienie stanowiska badawczego do bezprzewodowej transmisji danych w paśmie światła widzialnego (**VLC / Li-Fi**) z wykorzystaniem dwóch płytek **STM32 NUCLEO-F401RE**:

* **Etap podstawowy (Etapy 1–5):** jednokierunkowa transmisja pliku (ok. 1 kB) z wykorzystaniem kluczowania **OOK (On-Off Keying)** przez sprzętowy interfejs **USART1**, wraz z pomiarami bitowej stopy błędów (**BER**) i czasu transferu dla różnych odległości (10–50 cm) i prędkości (`2400` / `9600` / `19200 bps`).
* **Etap rozszerzony (Etap 6):** rozbudowa obu płytek do pełnych transceiverów (**nadajnik + odbiornik na każdej płytce**, tryb *half-duplex*) z wykorzystaniem już zakupionych podzespołów.

---

## Architektura systemu

```mermaid
flowchart LR
    PC1["Komputer (Nadawca)<br/>Terminal / skrypt pliku"] <-->|"USB Mini-B<br/>(USART2 VCP)"| MCU1["NUCLEO-F401RE #1<br/>Nadajnik (TX)"]
    MCU1 -->|"Pin D8 (PA9)<br/>USART1_TX (3.3V)"| TX["Moduł Nadajnika<br/>1.1kΩ + BC547B + 100Ω + LED C503B"]
    TX -.->|"Światło widzialne (OOK)<br/>10–50 cm, 9600 bps"| RX["Moduł Odbiornika<br/>BPW34 + 100kΩ + Pot 10kΩ + LM393P"]
    RX -->|"Pin D2 (PA10)<br/>USART1_RX (3.3V)"| MCU2["NUCLEO-F401RE #2<br/>Odbiornik (RX)"]
    MCU2 <-->|"USB Mini-B<br/>(USART2 VCP)"| PC2["Komputer (Odbiorca)<br/>Odbiór pliku + pomiar BER"]
```

---

## Struktura repozytorium

| Ścieżka | Zawartość |
| :--- | :--- |
| [`docs/01-projekt-systemu.md`](docs/01-projekt-systemu.md) | Szczegółowy, zweryfikowany projekt systemu, obliczenia elektryczne oraz korekty błędów z pierwotnej prezentacji |
| [`docs/02-lista-czesci-bom.md`](docs/02-lista-czesci-bom.md) | Lista podzespołów (BOM) wg faktury Mouser `93891310`, kody paskowe rezystorów i bilans części pod 2× Transceiver |
| [`docs/03-schematy-i-polaczenia.md`](docs/03-schematy-i-polaczenia.md) | Dokładne tabele połączeń pin-do-pinu oraz rozkład wyprowadzeń wszystkich elementów |
| [`docs/04-instrukcja-budowy.md`](docs/04-instrukcja-budowy.md) | Przewodnik budowy krok po kroku (Etapy 1–6) oraz checklista pomiarów multimetrem przed włączeniem zasilania |
| [`docs/05-komunikacja-dwukierunkowa.md`](docs/05-komunikacja-dwukierunkowa.md) | Plan rozbudowy systemu do komunikacji dwukierunkowej (2× TX + 2× RX) |
| [`docs/datasheets/README.md`](docs/datasheets/README.md) | Spis wymaganych not katalogowych producentów (i uwagi do `DB2196`) |
| [`firmware/`](firmware/README.md) | Miejsce na projekty `STM32CubeIDE` dla nadajnika (`tx_nucleo_f401re/`) i odbiornika (`rx_nucleo_f401re/`) |
| [`pc_tools/`](pc_tools/README.md) | Narzędzia po stronie komputera (obsługa portów COM na macOS / Windows / Linux) i plik testowy `sample_1kb.txt` |
| [`measurements/`](measurements/README.md) | Metodyka pomiarów BER i gotowy szablon wyników [`wyniki_pomiarow.csv`](measurements/wyniki_pomiarow.csv) |

---

## Harmonogram realizacji

- [x] **Etap 0:** Audyt dokumentacji, weryfikacja faktury, korekta schematów i utworzenie repozytorium projektu
- [x] **Etap 1:** Przygotowanie środowiska `STM32CubeIDE` + `STM32CubeMX`, test płytki `NUCLEO-F401RE` i wygenerowanie czystych projektów TX/RX
- [ ] **Etap 2:** Budowa i uruchomienie modułu Nadajnika (TX) na płytce stykowej #1
- [ ] **Etap 3:** Budowa i kalibracja modułu Odbiornika (RX) na płytce stykowej #2
- [ ] **Etap 4:** Pierwsza bezprzewodowa transmisja tekstu przez światło (`USART1` 9600 bps)
- [ ] **Etap 5:** Transmisja pliku (~1 kB), pomiar czasu transferu i bitowej stopy błędów (**BER**)
- [ ] **Etap 6 *(rozszerzenie)*:** Przebudowa obu płytek na pełne transceivery (komunikacja dwukierunkowa *half-duplex*)

---

## Praca zespołowa (macOS / Windows / Linux)

* Kod dla mikrokontrolerów `STM32F401RE` w `STM32CubeIDE` jest **w 100% identyczny** na wszystkich systemach.
* Różnice między systemami dotyczą wyłącznie nazw portów szeregowych USB (szczegóły w [`pc_tools/README.md`](pc_tools/README.md)).
* **Uwaga:** ścieżka do projektu w `STM32CubeIDE` nie powinna zawierać spacji ani polskich znaków — stąd nazwa katalogu repozytorium `projekt-bezprzewodowej-sieci-optycznej-lifi`.
