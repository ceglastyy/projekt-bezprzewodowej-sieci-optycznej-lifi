# 01. Projekt systemu Li-Fi

## 1. Założenia projektowe

* **Medium transmisyjne:** światło widzialne (biała dioda LED Cree `C503B-WAN`, wąska wiązka 15°, ~34 000 mcd).
* **Modulacja:** **OOK (On-Off Keying)** — świecenie diody LED oznacza stan logiczny `1` (stan spoczynkowy UART), wygaszenie oznacza stan logiczny `0` (bit startu i zera danych).
* **Interfejs komunikacyjny:** sprzętowy **USART1** (`8-N-1`, startowo `9600 bps`, opcjonalnie `2400` i `19200 bps`) na dwóch płytkach `NUCLEO-F401RE`.
* **Komunikacja z komputerem:** wbudowany port **Virtual COM Port (USART2 przez ST-LINK USB Mini-B)** — pozostaje w pełni wolny dzięki użyciu `USART1` dla toru optycznego.
* **Docelowy zasięg badawczy:** `10–50 cm` na płytkach stykowych.

---

## 2. Korekty względem pierwotnej prezentacji technicznej

Podczas audytu prezentacji wykryto 3 istotne błędy, które zostały usunięte w niniejszym projekcie:

### Błąd #1 — Niewłaściwy pin nadajnika (`D2` zamiast `D8`)
* Na płytce `NUCLEO-F401RE` pin Arduino **`D2`** odpowiada **`PA10` (`USART1_RX`)** — nie obsługuje sprzętowego nadawania UART.
* **Korekta:** Nadajnik korzysta z pinu **`D8` (`PA9` = `USART1_TX`)**, a odbiornik z pinu **`D2` (`PA10` = `USART1_RX`)**.

### Błąd #2 — Odwrócona polaryzacja wejść komparatora `LM393P`
* W pierwotnym schemacie fotodioda `BPW34` była wpięta w wejście odwracające (`-`), a potencjometr w nieodwracające (`+`). Światło (bit `1`) powodowało spadek wyjścia do `0 V` (bit `0`), co odwracało ramki UART. Procesor `STM32F401RE` nie ma sprzętowej negacji RX (`RXINV`).
* **Korekta:** Fotodioda `BPW34` trafia na wejście nieodwracające **`IN1+` (pin 3)**, a suwak potencjometru na wejście odwracające **`IN1-` (pin 2)**.

### Błąd #3 — Zbyt niskie napięcie zasilania `LM393P` (`3,3 V` zamiast `5 V`)
* Zakres napięć współbieżnych wejść ($V_{ICR}$) dla `LM393P` wynosi od `0 V` do $V_{CC} - 1{,}5\text{ V}$ (w gorszych warunkach do $V_{CC} - 2{,}0\text{ V}$). Przy zasilaniu z `3,3 V` górny limit poprawnej pracy to tylko ok. `1,8 V`.
* **Korekta:** Sam układ `LM393P` (pin 8 `VCC`) zasilamy z **`5 V`** (zakres wejść rośnie do `0–3,5 V`), natomiast fotodiodę `BPW34`, potencjometr `10 kΩ` i rezystor pull-up `10 kΩ` zasilamy z **`3,3 V`**. Dzięki wyjściu typu *open-collector* poziom logiczny na pinie `D2` STM32 nadal wynosi dokładnie `0 V / 3,3 V`.

---

## 3. Obliczenia elektryczne

### Tor Nadajnika (TX)
* **Prąd bazy `BC547B`** ($V_{\text{GPIO}} = 3{,}3\text{ V}$, $V_{BE} \approx 0{,}7\text{ V}$, $R_B = 1{,}1\text{ k}\Omega$):
  $$I_B = \frac{3{,}3\text{ V} - 0{,}7\text{ V}}{1100\ \Omega} \approx 2{,}36\text{ mA}$$
  Prąd jest ponad 10× mniejszy niż dopuszczalny prąd pinu STM32 (`25 mA`), a jednocześnie wprowadza `BC547B` ($h_{FE} \approx 200\text{–}450$) w głębokie nasycenie.
* **Prąd diody `C503B-WAN`** ($V_{CC} = 5{,}0\text{ V}$, $V_F \approx 3{,}2\text{ V}$, $V_{CE(\text{sat})} \approx 0{,}15\text{ V}$, $R_{\text{LED}} = 100\ \Omega$):
  $$I_{\text{LED}} = \frac{5{,}0\text{ V} - 3{,}2\text{ V} - 0{,}15\text{ V}}{100\ \Omega} \approx 16{,}5\text{ mA}$$
  Dla skrajnie niskiego $V_F = 2{,}8\text{ V}$ prąd wynosi `20,5 mA` — wciąż bezpiecznie poniżej limitu ciągłego `25 mA`.
* **Moc na rezystorze `100 Ω`:** $P = I^2 R \approx (0{,}02)^2 \cdot 100 = 0{,}04\text{ W}$ (zapas > 6× względem mocy znamionowej `0,25 W`).

### Tor Odbiornika (RX)
* **Konwersja fotoprądu na napięcie (`BPW34` + `100 kΩ`):**
  $$V_{\text{photo}} = I_p \cdot 100\text{ k}\Omega$$
  Dla typowego fotoprądu `5–30 µA` napięcie mieści się w `0,5–3,0 V`.
* **Szybkość reakcji układu RC:**
  Przy pojemności złącza `BPW34` $C_D \approx 25\text{ pF}$ (polaryzacja zaporowa) i $R_L = 100\text{ k}\Omega$:
  $$\tau = R_L \cdot C_D \approx 2{,}5\ \mu\text{s}$$
  Czas trwania jednego bitu dla `9600 bps` to `104 µs`, a dla `19200 bps` to `52 µs` — układ ma kilkudziesięciokrotny zapas szybkości.
* **Prąd i bezpieczeństwo potencjometru `10 kΩ`:** $I = 3{,}3\text{ V} / 10\text{ k}\Omega = 0{,}33\text{ mA}$ (moc `1,1 mW` przy limicie `500 mW`).
* **Zabezpieczenie pinu `D2` STM32:** szeregowy rezystor `1,1 kΩ` pomiędzy węzłem `OUT1` a pinem `D2` ogranicza ewentualny prąd zwarcia (np. przy błędnej konfiguracji pinu w kodzie) do max `3 mA`, wnosząc opóźnienie jedynie ~`5,5 ns`.

---

## 4. Koncepcja transmisji danych

1. **Etap 4 (Mostek testowy):** przezroczyste przesyłanie znaków z terminala `PC #1 → USART2 → USART1 (Li-Fi) → USART2 → PC #2`. Służy do weryfikacji łącza i kalibracji potencjometru.
2. **Etap 5 (Przesył pliku i pomiar BER):**
   * Prosta ramka: `[Bajt startu] + [Długość danych] + [Bajty pliku ~1 kB] + [Suma kontrolna]`.
   * Odbiornik rejestruje czas od pierwszego do ostatniego bajtu i odsyła odebrany plik do PC.
   * Porównanie pliku wysłanego z odebranym pozwala wyznaczyć **BER (Bit Error Rate)**, liczbę błędnych bajtów oraz efektywną przepustowość łącza.
