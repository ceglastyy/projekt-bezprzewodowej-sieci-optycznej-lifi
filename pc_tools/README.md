# Narzędzia po stronie komputera (`pc_tools`)

Ten katalog przeznaczony jest na narzędzia po stronie PC do wysyłania i odbierania plików oraz obliczania bitowej stopy błędów (**BER**) w Etapie 5 (na razie bez kodu — w podkatalogu `test_files/` znajduje się gotowy plik testowy `sample_1kb.txt`).

---

## Jak znaleźć port szeregowy płytki `NUCLEO-F401RE`?

Po podłączeniu płytki kablem USB Mini-B w systemie pojawia się wirtualny port szeregowy (**ST-LINK Virtual COM Port**):

| System operacyjny | Przykładowa nazwa portu | Jak sprawdzić nazwę portu |
| :--- | :--- | :--- |
| **macOS** | `/dev/cu.usbmodem14103` | W Terminalu sprawdź listę urządzeń `/dev/cu.usbmodem*` (nie wymaga sterowników; dla Maców z samym USB-C potrzebna przejściówka USB-C → USB-A). |
| **Windows** | `COM3`, `COM4`, `COM5` | Otwórz **Menedżer urządzeń → Porty (COM i LPT)** i szukaj pozycji *STMicroelectronics STLink Virtual COM Port*. |
| **Linux** | `/dev/ttyACM0`, `/dev/ttyACM1` | Sprawdź listę urządzeń `/dev/ttyACM*` (użytkownik musi należeć do grupy `dialout`). |

---

## Polecane programy do szybkich testów tekstowych (Etap 4)

* **CoolTerm** — darmowy, identyczny na macOS, Windows i Linux (łatwy wybór portu COM i prędkości transmisji).
* Alternatywnie na Windows: **PuTTY** lub **Tera Term**; na macOS/Linux: wbudowany `screen`.

## Pliki testowe (`test_files/`)

* [`test_files/sample_1kb.txt`](test_files/sample_1kb.txt) — ustandaryzowany plik tekstowy ASCII o rozmiarze ~1 kB (1024 bajty), zawierający zróżnicowane sekwencje znaków (testujące zarówno częste przełączenia `0/1`, jak i dłuższe ciągi tych samych bitów).
