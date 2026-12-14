# Scale Trainer

Applicazione Python per esercizi mnemonici sulle scale musicali.

## Descrizione

Scale Trainer è un'applicazione che aiuta a memorizzare le scale musicali attraverso esercizi interattivi. L'applicazione presenta sequenze casuali di gradi (1-7) e l'utente deve identificare la nota corrispondente nella scala selezionata, utilizzando una tastiera pianoforte virtuale.

## Caratteristiche

- **Notazione italiana**: Do, Re, Mi, Fa, Sol, La, Si
- **12 scale maggiori** disponibili
- **Tastiera pianoforte interattiva** con un'ottava completa
- **Esercizi casuali** con lunghezza configurabile (5-20 gradi)
- **Feedback visivo** immediato (colori per risposte corrette/errate)
- **Tracciamento punteggio** e progresso
- **Interfaccia moderna** con PyQt6
- **Architettura MVC** per facilitare l'espansione

## Installazione

1. Clona il repository:
   ```bash
   git clone <repository-url>
   cd scale-trainer
   ```

2. Crea e attiva un virtual environment:
   ```bash
   python3 -m venv venv
   source venv/bin/activate  # Su Windows: venv\Scripts\activate
   ```

3. Installa le dipendenze:
   ```bash
   pip install -r requirements.txt
   ```

## Utilizzo

1. Avvia l'applicazione:
   ```bash
   python src/main.py
   ```

2. Seleziona una scala dal menu a tendina

3. Imposta la lunghezza dell'esercizio (default: 10)

4. Clicca "Nuovo Esercizio" per iniziare

5. Clicca sulle note della tastiera pianoforte per rispondere ai gradi presentati

6. Segui il feedback visivo e il punteggio

## Struttura del Progetto

```
scale-trainer/
├── src/
│   ├── main.py              # Punto di ingresso
│   ├── models/              # Modelli dati
│   │   ├── music_model.py   # Logica musicale
│   │   └── exercise_model.py # Gestione esercizi
│   ├── views/               # Viste (GUI)
│   │   ├── main_window.py   # Finestra principale
│   │   └── piano_widget.py  # Widget tastiera
│   ├── controllers/         # Controller
│   │   └── main_controller.py
│   └── utils/               # Utility
│       ├── config.py        # Configurazioni
│       └── constants.py     # Costanti
├── requirements.txt
└── README.md
```

## Tecnologie Utilizzate

- **Python 3.8+**
- **PyQt6** per l'interfaccia grafica
- **Architettura MVC** per separazione delle responsabilità

## Estendere l'Applicazione

L'applicazione è progettata per essere facilmente estendibile:

### Aggiungere Nuove Scale
Modifica `src/utils/constants.py` per aggiungere nuove scale al dizionario `SCALES_ITALIAN`.

### Aggiungere Nuovi Tipi di Esercizi
Crea nuovi modelli in `src/models/` e aggiungi le relative viste e controller.

### Modificare l'Interfaccia
Le viste sono separate in `src/views/` e possono essere modificate indipendentemente dalla logica.

## Licenza

[MIT License](LICENSE)
