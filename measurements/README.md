# Pomiary i wyniki do sprawozdania (`measurements`)

W tym katalogu zbieramy wyniki badań stanowiska Li-Fi do sprawozdania z przedmiotu **Media Transmisyjne 2**.

---

## 1. Plan serii pomiarowych

Dla pliku testowego [`sample_1kb.txt`](../pc_tools/test_files/sample_1kb.txt) (ok. 1 kB) warto wykonać serię prób dla kombinacji:
* **Odległość $d$:** `10 cm`, `20 cm`, `30 cm`, `40 cm`, `50 cm`.
* **Prędkość transmisji (baudrate):** `2400 bps`, `9600 bps`, `19200 bps`.
* **Warunki oświetlenia otoczenia:** pokój przyciemniony vs. włączone oświetlenie sufitowe / światło dzienne.

---

## 2. Wyznaczane wielkości

1. **Bitowa stopa błędów (BER — Bit Error Rate):**
   $$\text{BER} = \frac{N_{\text{błędnych bitów}}}{N_{\text{wszystkich przesłanych bitów}}}$$
   Dla pliku 1024 bajtów liczba bitów danych wynosi $N = 1024 \times 8 = 8192\text{ bity}$.
2. **Bajtowa stopa błędów (Byte Error Rate):**
   $$\text{PER}_{\text{bajt}} = \frac{N_{\text{błędnych bajtów}}}{N_{\text{wszystkich bajtów}}} \cdot 100\%$$
3. **Efektywna przepustowość użytkowa ($R_{\text{eff}}$):**
   $$R_{\text{eff}} = \frac{\text{Rozmiar pliku [B]}}{\text{Czas transferu [s]}}$$
   *(Uwaga: dla ramki UART `8-N-1` każdy bajt wymaga 10 bitów fizycznych — 20% narzutu protokołu, więc dla `9600 bps` teoretyczne maksimum to `960 B/s`.)*

---

## 3. Arkusz wyników

Gotowy szablon tabeli pomiarowej znajduje się w pliku [`wyniki_pomiarow.csv`](wyniki_pomiarow.csv) — można go otworzyć bezpośrednio w Excelu, LibreOffice Calc, Google Sheets lub wykorzystać do generowania wykresów (np. $BER(d)$ oraz $R_{\text{eff}}$).
