# 05. Rozbudowa do komunikacji dwukierunkowej (Etap 6)

Po uruchomieniu i przetestowaniu podstawowego łącza jednokierunkowego (Etapy 1–5) system można **bez dokupywania jakichkolwiek części** rozbudować tak, aby **obie płytki `NUCLEO-F401RE` były jednocześnie nadajnikami i odbiornikami (2× Transceiver)**.

---

## 1. Dlaczego nie trzeba dokupywać części?

Na fakturze Mouser `93891310` znajdują się pełne dwa komplety elementów:
* **2×** `NUCLEO-F401RE` — na każdej płytce ten sam interfejs **`USART1`** udostępnia równocześnie **`D8` (`PA9` = TX)** i **`D2` (`PA10` = RX)**!
* **2×** płytka stykowa `830 pól` — z dużym zapasem mieści jednocześnie tor TX i tor RX na jednej płytce.
* **2×** `C503B-WAN` (macie 3), **2×** `BC547B` (macie 3), **2×** `BPW34` (macie 3), **2×** `LM393P` (macie 3), **2×** potencjometr `3386F` (macie 2), **2×** kondensator `0,1 µF` (macie 2).
* Rezystory: **2×** `100 Ω` (macie 4), **4×** `1,1 kΩ` (macie 4), **6×** `10 kΩ` (macie 6), **2×** `100 kΩ` (macie 4).

---

## 2. Architektura dwukierunkowa

```mermaid
flowchart LR
    subgraph W1["Węzeł A (NUCLEO #1 + Płytka #1)"]
        A_MCU["STM32 #1<br/>D8=TX, D2=RX"]
        A_TX["TX A (LED)"]
        A_RX["RX A (BPW34 + LM393P)"]
        A_MCU --> A_TX
        A_RX --> A_MCU
    end
    subgraph W2["Węzeł B (NUCLEO #2 + Płytka #2)"]
        B_MCU["STM32 #2<br/>D8=TX, D2=RX"]
        B_TX["TX B (LED)"]
        B_RX["RX B (BPW34 + LM393P)"]
        B_MCU --> B_TX
        B_RX --> B_MCU
    end
    A_TX -.->|"Kanał A → B (światło)"| B_RX
    B_TX -.->|"Kanał B → A (światło)"| A_RX
```

---

## 3. Kluczowe wyzwanie: przesłuch optyczny (*self-interference*) i jak go uniknąć

Gdy na tej samej płytce stykowej znajduje się bardzo jasna dioda LED (`34 000 mcd`) oraz czuła fotodioda `BPW34`, światło rozproszone z własnej diody LED może trafiać na własną fotodiodę.

### Dwa proste zabezpieczenia:
1. **Izolacja mechaniczna (optyczna):**
   * Umieść diodę LED na lewym końcu płytki stykowej, a fotodiodę `BPW34` na prawym końcu (w odstępie min. 8–10 cm).
   * Pomiędzy nimi postaw niewielką **nieprzezroczystą przegródkę** (np. kawałek czarnego kartonu) lub załóż na fotodiodę krótką czarną rurkę/osłonkę (np. z czarnego papieru) skierowaną na diodę przeciwnej stacji — dodatkowo znacznie poprawi to odporność na światło z lamp sufitowych!
2. **Tryb pracy *Half-Duplex* (półdupleks) w oprogramowaniu:**
   * Podczas gdy Węzeł A nadaje ramkę, programowo ignoruje odbiór na swoim `USART1_RX`.
   * Po wysłaniu ramki Węzeł A przestaje nadawać (albo przechodzi w stan nasłuchu) i czeka na krótką ramkę potwierdzenia **`ACK`** (lub żądanie retransmisji **`NACK`**) od Węzła B.
   * Pozwala to zrealizować prosty **protokół ARQ (Stop-and-Wait)** albo dwukierunkowy czat i przesył plików w obie strony!
