# Progetto RTS – Simulazione di auto su pista

Simulazione real-time in C di 10 automobili su un autodromo ovale con cordoli, realizzata con la libreria grafica **Allegro 4** e task periodici POSIX (`pthread`) schedulati con **SCHED_FIFO**.
Una macchina è guidata dall'utente da tastiera, le altre 9 guidano da sole usando dei sensori "lidar" simulati.

---

## Requisiti

- Linux (testato su Ubuntu 24.04 con GNOME su Wayland)
- `gcc` e `make`
- Allegro 4 (pacchetto di sviluppo):

```bash
sudo apt install build-essential liballegro4-dev
```

- Python 3 con `matplotlib` (solo per rigenerare i grafici delle deadline miss, facoltativo)

---

## Compilazione e avvio

```bash
cd Progetto_RTS_versione_definitiva
make main
sudo ./main
```

- Nel `makefile` il target `all` è commentato, quindi va indicato esplicitamente `make main`. `make clean` rimuove file oggetto ed eseguibile.
- **Serve `sudo`**: i task vengono creati con politica `SCHED_FIFO`, che richiede i privilegi di root. Senza `sudo` la creazione dei thread fallisce.
- All'avvio il programma carica la matrice della pista (circa 21 milioni di valori): la finestra compare dopo qualche secondo.
- I task stampano molti messaggi di debug sul terminale. Per tenerlo pulito si può redirigere l'output su file:

```bash
sudo ./main > log.txt
```

  Alla chiusura, in fondo al log, vengono stampati il numero di deadline miss di ciascun task e il numero totale di cicli.

---

## Comandi

| Tasto / azione       | Effetto                                                              |
|----------------------|----------------------------------------------------------------------|
| `W`                  | accelera la macchina rossa (macchina 0)                              |
| `S`                  | frena / retromarcia                                                  |
| `A` / `D`            | sterza a sinistra / a destra                                         |
| `Invio`              | sposta la visuale sulla macchina successiva                          |
| `Backspace`          | sposta la visuale sulla macchina precedente                          |
| click sinistro       | aggiunge un ostacolo nel punto cliccato (solo sull'asfalto)          |
| `Esc`                | chiude il programma                                                  |

Prima di usare la tastiera, clicca sulla finestra del gioco per darle il focus.

---

## Regole e funzionamento

Non c'è una condizione di vittoria: è una simulazione in cui si guida liberamente sulla pista insieme alle auto autonome.

- **Macchine**: ce ne sono 10 (`MAX_CAR`), partono affiancate su due file nel rettilineo superiore, rivolte verso destra. I colori si ripetono ogni 5 auto: rossa, gialla, verde, grigia, Formula 1. La **macchina 0 (rossa)** è quella guidata dall'utente ed è inquadrata all'avvio.
- **Visuale**: la telecamera segue la macchina selezionata, che resta al centro dello schermo mentre la pista scorre.
- **Fisica**: velocità massima 70 km/h, sterzo fino a 45°, modello cinematico con centro di istantanea rotazione. Se non si preme `W`/`S` la macchina rallenta per attrito; se non si preme `A`/`D` lo sterzo torna dritto.
- **Guida autonoma**: ogni auto automatica legge 5 sensori di distanza (frontale, ±10°, ±30°). Accelera se davanti c'è strada libera, frena se un ostacolo è vicino e sterza verso il lato con più spazio.
- **Collisioni**: uscire sull'erba, urtare un ostacolo o un'altra macchina provoca un rimbalzo all'indietro. Gli ostacoli aggiunti col mouse vengono visti anche dai sensori delle auto autonome, che cercano di evitarli.

---

## Struttura dei file

### Sorgenti del gioco

| File | Contenuto |
|------|-----------|
| `main.c` | Punto di ingresso: carica la pista da file, inizializza Allegro (finestra 1600×900), posiziona le auto e crea i task periodici (uno fisico per ogni auto + uno grafico). Alla fine stampa le deadline miss. |
| `physical.c` / `physical.h` | Fisica delle auto: accelerazione, sterzo, calcolo della posizione, rilevamento collisioni, sensori lidar (`read_sensor`), guida autonoma (`autonomous`), task fisico automatico (`physical_task`) e manuale da tastiera (`physical_task_manual`). |
| `graphic.c` / `graphic.h` | Task grafico: disegna la porzione di pista attorno all'auto inquadrata, le auto ruotate e gli ostacoli; gestisce cambio visuale e inserimento ostacoli col mouse. |
| `ptask.c` / `ptask.h` | Libreria per i task periodici: creazione thread con priorità e politica di scheduling, gestione di tempi di attivazione, deadline e conteggio deadline miss. |
| `globals.c` / `globals.h` | Costanti (dimensioni pista e schermo, numero auto, periodo dei task = 30 ms, velocità massima…) e strutture dati condivise (stato delle auto, ostacoli, parametri dei task, matrice della pista). |
| `makefile` | Regole di compilazione (`make main`, `make clean`). |

### Piste

Le piste sono matrici di interi salvate in file di testo, un valore per pixel:

| Valore | Significato |
|--------|-------------|
| `0` | erba (fuori pista) |
| `1` | asfalto |
| `2` / `3` | cordolo rosso / bianco |
| `4` | puntini decorativi nell'area interna |

| File | Contenuto |
|------|-----------|
| `autodromo_cordolato.txt` | Autodromo ovale con cordoli, 5801×3701. **È la pista usata dal gioco.** |
| `ellisse.txt` | Pista ellittica, 5801×3701 (compatibile con le dimensioni attuali). |
| `autodromo.txt` | Versione precedente dell'autodromo con dimensioni 4801×2701: **non compatibile** con le dimensioni attuali di `WIDTH`/`HEIGHT` in `globals.h`. |
| `carico_pista.c` | Generatore delle piste: contiene le funzioni per pista circolare, ellittica e ad autodromo e scrive `autodromo_cordolato.txt`. Si compila a parte: `gcc carico_pista.c -o carico_pista -lm`. |
| `carico_pista` | Eseguibile già compilato del generatore. |

Per cambiare pista basta modificare il nome del file nella chiamata `Initialize_matrix("autodromo_cordolato.txt")` in `main.c` e ricompilare.

### Immagini

| File | Contenuto |
|------|-----------|
| `red_car.bmp`, `yellow_car.bmp`, `green_car.bmp`, `grey_car.bmp`, `formula1_car.bmp` | Sprite delle auto caricate dal gioco (ridotte al 10% in fase di disegno). |
| `obstacle.bmp` | Sprite dell'ostacolo. |
| `*.png`, `formula1_car.jpg` | Versioni originali delle immagini, non usate direttamente dal programma (Allegro 4 carica i `.bmp`). |

### Analisi delle prestazioni

| File | Contenuto |
|------|-----------|
| `graph_generator.py` | Script Python che disegna la percentuale di deadline miss al variare del periodo (1–30 ms). |
| `dmiss_graphic_task.png` | Risultato per il task grafico: 100% di miss fino a 7 ms, sotto l'1% da circa 25 ms. |
| `dmiss_physical_task.png` | Risultato per il task fisico: praticamente 0% già da 3 ms. |

### File generati dalla compilazione

`main` (eseguibile del gioco) e i file oggetto `*.o`. L'eseguibile `graphic` è il prodotto di una compilazione precedente e non viene usato dal `makefile`.

---

## Parametri modificabili

| Dove | Parametro | Effetto |
|------|-----------|---------|
| `main.c` | `int manual = 1` | con `0` anche la macchina 0 guida da sola |
| `globals.h` | `MAX_CAR` | numero di auto |
| `globals.h` | `PERIOD` | periodo dei task in ms (default 30) |
| `globals.h` | `TOP_SPEED` | velocità massima in km/h |
| `physical.c` | `ACCELERATION_TIME`, `DUMPA_MAX_VELOCITY` | reattività dell'accelerazione |
| `physical.c` | `SMAX`, `K`, `LIDAR_*_ANGLE` | portata dei sensori e guadagno dello sterzo delle auto autonome |


