# Dokumentacje techniczne (Datasheets)

W tym katalogu można przechowywać lokalne kopie plików PDF z notami katalogowymi użytych podzespołów.

## Uwaga do dołączonego dokumentu `DB2196`

Dokument STMicroelectronics **`DB2196 - Rev 23` (STM32 Nucleo-64 boards — Data brief)** potwierdza przynależność zamówionej płytki `NUCLEO-F401RE` (`MB1136`, procesor `STM32F401RET6`, `ST-LINK/V2-1` ze złączem **USB Mini-B**, str. 5, Tabela 1), ale jest wyłącznie ogólną broszurą skrótową.

* **Uwaga na okładkę `DB2196`:** zdjęcia na stronie 1 pokazują inne modele (`NUCLEO-C562RE` i `NUCLEO-H533RE` ze złączem USB-C). Płytka `NUCLEO-F401RE` ma starszy układ `MB1136` ze złączem USB Mini-B.

---

## Wykaz właściwych dokumentacji producenta

| Komponent | Dokument | Co w nim sprawdzamy |
| :--- | :--- | :--- |
| **`NUCLEO-F401RE`** | ST **`UM1724`** *(User Manual — STM32 Nucleo-64 boards MB1136)* | Rozkład złączy Arduino (`CN5`, `CN6`, `CN8`, `CN9`) i ST Morpho, zasilanie, zworki SB13/SB14 |
| **`STM32F401RET6`** | ST **`DS9716`** *(STM32F401xD/xE Datasheet)* | Funkcje alternatywne pinów (`PA9` = `USART1_TX`, `PA10` = `USART1_RX`), dopuszczalne prądy I/O |
| **`C503B-WAN-CCADB151`** | Cree LED **`C503B-WAN`** Datasheet | $V_F \approx 3{,}2\text{ V}$ (2,8–4,0 V), $I_F = 20\text{ mA}$ (max `25 mA`), kąt świecenia 15° |
| **`BC547BTA`** | onsemi **`BC546/BC547/BC548`** Datasheet | Układ wyprowadzeń TO-92 (`1=C, 2=B, 3=E`), $h_{FE}$ grupy B (`200–450`), $I_{C,\max} = 100\text{ mA}$ |
| **`BPW34`** | Vishay **`BPW34`** Datasheet | Rysunek mechaniczny (identyfikacja Katody i Anody), pasmo `430–1100 nm`, $C_D \approx 25\text{ pF}$ |
| **`LM393P`** | Texas Instruments **`LM393`** Datasheet + nota **`SNOAA35`** | Pinout DIP-8, zakres wejściowy $V_{ICR} = [0\text{ V},\ V_{CC}-1{,}5\text{ V}]$, terminacja nieużywanego kanału |
| **`3386F-1-103LF`** | Bourns **`3386`** Series Datasheet | Rysunek wersji `F` (3 piny w jednej linii co `2,54 mm`, środkowy pin 2 = suwak) |
