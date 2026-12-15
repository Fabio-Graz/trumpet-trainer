# Trumpet Trainer

Applicazione Python per esercizi mnemonici sulle diteggiature della tromba.

## Descrizione

Trumpet Trainer è un'applicazione che aiuta a memorizzare le diteggiature della tromba attraverso esercizi interattivi. L'applicazione presenta note casuali e l'utente deve premere la combinazione corretta di valvole (1, 2, 3) per quella nota.

## Caratteristiche

- **Notazione italiana o anglosassone**: Do/Re/Mi o C/D/E
- **Range C4–C6** (due ottave)
- **Controlli valvole interattivi** (3 valvole + "aperto")
- **Diteggiature alternative** supportate (es. Mi = 1+2 o 3)
- **Esercizi casuali** con lunghezza configurabile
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

5. Premi la combinazione di valvole corretta per la nota presentata

6. Segui il feedback visivo e il punteggio

## Struttura del Progetto

```
scale-trainer/
├── src/
│   ├── main.py              # Punto di ingresso
│   ├── models/              # Modelli dati
│   │   ├── trumpet_model.py # Logica diteggiature tromba
│   │   └── exercise_model.py # Gestione esercizi
│   ├── views/               # Viste (GUI)
│   │   ├── main_window.py   # Finestra principale
│   │   └── valve_widget.py  # Widget controlli valvole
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

### Aggiungere Nuove Note / Diteggiature
Modifica `TRUMPET_FINGERINGS` in `src/models/trumpet_model.py` per aggiungere note o modificare diteggiature.

### Aggiungere Nuovi Tipi di Esercizi
Crea nuovi modelli in `src/models/` e aggiungi le relative viste e controller.

### Modificare l'Interfaccia
Le viste sono separate in `src/views/` e possono essere modificate indipendentemente dalla logica.

## Licenza

[MIT License](LICENSE)


# credits

basato sul progetto 'scale-trainer' di @graziosov :

https://github.com/graziosov/scale-trainer
