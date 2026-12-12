# Firmware — STM32 NUCLEO-F401RE

Ten katalog jest przygotowany na projekty `STM32CubeIDE` dla obu mikrokontrolerów (kod zostanie dodany w Etapach 1–5):

* `tx_nucleo_f401re/` — projekt płytki **Nadajnika (TX)**
* `rx_nucleo_f401re/` — projekt płytki **Odbiornika (RX)**

---

## Wspólne założenia sprzętowe (macOS / Windows / Linux)

* **Płytka:** `NUCLEO-F401RE` (procesor `STM32F401RET6`, taktowanie do `84 MHz`).
* **Środowisko (wymagany duet w serii 2.x):**
  1. **`STM32CubeIDE` (v2.x)** — kompilacja, debugowanie i wgrywanie kodu na płytkę przez ST-LINK.
  2. **`STM32CubeMX`** — graficzny konfigurator pinów (`.ioc`) i generator bibliotek HAL *(od wersji STM32CubeIDE 2.0 jest osobną aplikacją ST)*.
* **Przepływ pracy:** konfiguracja pinów w `STM32CubeMX` (Toolchain: `STM32CubeIDE`) → *Generate Code* → import folderu w `STM32CubeIDE` (*File → Import → Existing Projects into Workspace*).
* **Zasada Git:** pliki kompilacji (`Debug/`, `Release/`, `.metadata/`) są ignorowane przez `.gitignore`, dzięki czemu cały zespół może bezpiecznie synchronizować kod przez GitHuba.

## Docelowa konfiguracja peryferiów (dla Etapów 1–5)

| Peryferium | Piny STM32 | Złącze Arduino | Przeznaczenie |
| :--- | :--- | :--- | :--- |
| **`USART2`** | `PA2` (TX), `PA3` (RX) | *(wewnętrzne do ST-LINK)* | Komunikacja z komputerem przez USB (Virtual COM Port, `115200 bps`) |
| **`USART1`** | `PA9` (TX), `PA10` (RX) | **`D8`** (TX), **`D2`** (RX) | Łącze optyczne Li-Fi (`8-N-1`, startowo `9600 bps`) |
| **`LD2`** | `PA5` | `D13` | Wbudowana zielona dioda diagnostyczna na płytce Nucleo |
| **`B1`** | `PC13` | — | Niebieski przycisk użytkownika (np. wyzwalanie testu) |
