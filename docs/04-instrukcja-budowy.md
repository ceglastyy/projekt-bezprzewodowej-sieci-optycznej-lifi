# 04. Instrukcja budowy i uruchamiania (Etapy 1–6)

Złota zasada pracy z elektroniką: **zawsze montuj i zmieniaj połączenia przy odłączonym kablu USB**, a przed pierwszym zasileniem sprawdź układ multimetrem!

---

## Checklista bezpieczeństwa z multimetrem (PRZED wpięciem USB)

Wykonaj te 4 szybkie pomiary po złożeniu każdej płytki stykowej (kable USB **odłączone**):

1. **Test zwarcia zasilania (tryb ciągłości / brzęczyk lub `Ω`):**
   * Zbadaj opór między szyną `+` (`5V` oraz `3,3V`) a szyną `-` (`GND`).
   * **Oczekiwany wynik:** brak zwarcia (miernik **nie piszczy**; dla odbiornika pokaże ok. `10 kΩ` przez potencjometr).
2. **Test izolacji szyn `5V` i `3,3V` (w Odbiorniku):**
   * Zbadaj opór między górną szyną `+` (`3,3 V`) a dolną szyną `+` (`5 V`).
   * **Oczekiwany wynik:** brak zwarcia (`OL` lub bardzo duży opór).
3. **Test polaryzacji elementów aktywnych (wzrokowo + multimetr):**
   * `LED C503B`: dłuższa nóżka (Anoda) od strony `100 Ω` / `5V`, spłaszczony brzeg (Katoda) do kolektora `BC547B`.
   * `BC547B`: płaska ścianka do Ciebie → lewa `C`, środek `B`, prawa `E` (`GND`).
   * `BPW34`: test diody (w cieniu) — przewodzi od Anody (`100 kΩ`) do Katody (`3,3 V`).
   * `LM393P`: wcięcie obudowy po stronie pinu 1 i pinu 8 (`VCC = 5V` na pinie 8, `GND` na pinie 4).
4. **Test napięć po pierwszym wpięciu USB (bez przewodów `D8` / `D2`):**
   * Multimetr na `DC V` (czarna sonda do `GND`): sprawdź, czy na szynach jest dokładnie ok. `5,0 V` i `3,3 V`.
   * Dopiero gdy napięcia są poprawne, podepnij przewody sygnałowe `D8` / `D2`.

---

## Podział prac na etapy

### Etap 1 — Start z samymi płytkami `NUCLEO-F401RE` (bez elektroniki)
* **Cel:** upewnić się, że środowisko `STM32CubeIDE`, kable USB Mini-B oraz porty szeregowe działają bez problemu na komputerze.
* **Kroki:**
  1. Zainstaluj `STM32CubeIDE` (bezpłatne, wymaga darmowego konta na `st.com`).
  2. Podłącz pierwszą, a potem drugą płytkę `NUCLEO-F401RE` kablem `Qualtek` USB A–Mini-B.
  3. Sprawdź, czy świeci dioda zasilania `LD3` (czerwona) i `LD1` (komunikacja ST-LINK), oraz czy system wykrył port Virtual COM.
  4. Wgraj prosty program testowy migający wbudowaną zieloną diodą `LD2` (`PA5`).

### Etap 2 — Budowa i test Nadajnika (TX)
* **Cel:** bezpieczne wysterowanie diody `C503B-WAN` przez tranzystor `BC547B` z pinu `D8` (`PA9`).
* **Kroki:**
  1. Zmontuj układ na płytce stykowej #1 według tabeli z [`docs/03-schematy-i-polaczenia.md`](03-schematy-i-polaczenia.md).
  2. Wykonaj checklistę z multimetrem.
  3. Podłącz USB i uruchom test powolnego migania pinu `D8` (np. 1 s ON / 1 s OFF).
  4. **Uwaga na wzrok:** nie patrz bezpośrednio w soczewkę diody `C503B-WAN` — obserwuj plamkę światła na kartce papieru!
  5. Zmierz multimetrem napięcie na rezystorze `100 Ω` podczas świecenia diody: powinno wynieść ok. `1,5–2,0 V` (co potwierdza bezpieczny prąd `15–20 mA`).

### Etap 3 — Budowa i kalibracja Odbiornika (RX)
* **Cel:** poprawne wykrywanie światła przez `BPW34` + `LM393P` i kalibracja progu potencjometrem `3386F`.
* **Kroki:**
  1. Zmontuj układ na płytce stykowej #2 według tabeli z [`docs/03-schematy-i-polaczenia.md`](03-schematy-i-polaczenia.md).
  2. Wykonaj checklistę z multimetrem (szczególnie rozdzielenie szyn `3,3 V` i `5 V` oraz orientacja `LM393P`!).
  3. Ustaw obie płytki stykowe naprzeciwko siebie w odległości ok. `15–20 cm` tak, aby wiązka diody LED trafiała w kwadratową powierzchnię `BPW34`.
  4. **Kalibracja multimetrem (`DC V`, czarna sonda na `GND`):**
     * Zmierz napięcie $V_{\text{photo}}$ na pinie **3 (`IN1+`)** przy **wyłączonej** diodzie LED (samo światło pokoju) → np. $V_{\text{ciemno}} = 0{,}15\text{ V}$.
     * Zmierz $V_{\text{photo}}$ na pinie **3 (`IN1+`)** przy **włączonej** diodzie LED → np. $V_{\text{jasno}} = 1{,}45\text{ V}$.
     * Przenieś czerwoną sondę na pin **2 (`IN1-`, suwak potencjometru)** i kręć małym śrubokrętem potencjometrem `3386F`, aż ustawisz napięcie dokładnie w połowie:
       $$V_{\text{ref}} \approx \frac{V_{\text{ciemno}} + V_{\text{jasno}}}{2}$$
       (w powyższym przykładzie ok. `0,80 V`).
  5. Sprawdź napięcie na wyjściu `OUT1` (pin 1 `LM393P`): przy świecącej LED musi wynosić ok. **`3,3 V`**, a po zasłonięciu wiązki ręką spaść do ok. **`0,05 V`**.

### Etap 4 — Pierwsza transmisja tekstu przez światło (`USART1`, 9600 bps)
* **Cel:** przesłanie tekstu z terminala na jednym komputerze na drugi przez łącze optyczne.
* **Kroki:**
  1. Wgraj firmware mostka `USART2 ↔ USART1` (`9600 bps`, `8-N-1`) na obie płytki.
  2. Otwórz terminal szeregowy (np. CoolTerm) dla obu portów.
  3. Wpisz tekst po stronie nadajnika — powinien pojawić się bez przekłamań po stronie odbiornika.
  4. Sprawdź zachowanie przy zasłonięciu wiązki ręką (transmisja ustaje) oraz przy różnych dystansach.

### Etap 5 — Transmisja pliku (~1 kB) i pomiary BER
* **Cel:** przesłanie pliku [`pc_tools/test_files/sample_1kb.txt`](../pc_tools/test_files/sample_1kb.txt), odtworzenie go po stronie odbiorcy oraz zebranie tabeli wyników w [`measurements/wyniki_pomiarow.csv`](../measurements/wyniki_pomiarow.csv).

### Etap 6 *(Rozszerzenie)* — Przebudowa na 2× Transceiver
* Szczegóły w [`docs/05-komunikacja-dwukierunkowa.md`](05-komunikacja-dwukierunkowa.md).
