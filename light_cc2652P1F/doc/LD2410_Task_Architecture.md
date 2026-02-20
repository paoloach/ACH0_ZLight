# Modifiche al Driver LD2410 - Architettura Basata su Task

## Panoramica delle Modifiche

Il driver LD2410 è stato modificato per utilizzare un'architettura basata su task invece di eventi. Questo approccio migliora la separazione delle responsabilità e rende il codice più modulare.

## Architettura Precedente (Basata su Eventi)

1. **Interrupt UART**: Copia i dati nella coda circolare e posta l'evento `SAMPLEAPP_LD2410_DATA_RX_EVT`
2. **Loop Principale**: Quando riceve l'evento, chiama `LD2410_parseIncomingData()`
3. **Parsing**: La funzione cerca UN messaggio e lo processa
4. **Problema**: Se arrivano più messaggi, vengono processati uno per volta ad ogni evento

## Nuova Architettura (Basata su Task)

### 1. Interrupt UART (`LD2410_uartReadCallback`)
- **Responsabilità**: SOLO copiare i dati nella coda circolare
- **Azione**: Posta il semaforo `ld2410SemHandle` per attivare il task
- **Importante**: NON chiama funzioni complesse, NON usa `uart2_printf()`

### 2. Task di Processing (`LD2410_processingTask`)
- **Attivazione**: Attende sul semaforo `ld2410SemHandle`
- **Ciclo di Processing**:
  1. Cerca il prossimo messaggio completo nella coda (`LD2410_findNextMessage`)
  2. Determina il tipo di messaggio (`LD2410_determineMessageType`)
  3. Chiama l'handler appropriato
  4. Ripete fino a quando non ci sono più messaggi completi
  5. Si rimette in attesa

### 3. Funzioni di Supporto

#### `LD2410_findNextMessage()`
- Cerca l'header del frame (data o command)
- Estrae la lunghezza del messaggio
- Verifica il footer
- Estrae il messaggio completo
- Aggiorna `rxReadIndex` per saltare il messaggio processato
- Ritorna `true` se trova un messaggio valido

#### `LD2410_determineMessageType()`
- Distingue tra frame dati e frame comandi
- Per i frame dati, controlla il byte del tipo di dati
- Ritorna il tipo di messaggio:
  - `LD2410_MSG_BASIC_DATA`: Dati di base (0x02)
  - `LD2410_MSG_ENGINEERING_DATA`: Dati engineering (0x01)
  - `LD2410_MSG_COMMAND_ACK`: ACK di comando
  - `LD2410_MSG_UNKNOWN`: Tipo sconosciuto

#### Handler dei Messaggi

##### `LD2410_handleBasicDataMessage()`
- Valida la struttura del messaggio (header, tail, checksum)
- Estrae i dati del target
- Aggiorna gli attributi Zigbee di occupancy
- **Chiama direttamente** le funzioni di aggiornamento attributi

##### `LD2410_handleEngineeringDataMessage()`
- TODO: Da implementare per i dati engineering mode

##### `LD2410_handleCommandAckMessage()`
- TODO: Da implementare per gli ACK dei comandi

## Vantaggi della Nuova Architettura

1. **Separazione delle Responsabilità**:
   - Interrupt: solo copia dati
   - Task: tutto il processing

2. **Processing Completo**:
   - Processa TUTTI i messaggi disponibili in un ciclo
   - Non perde messaggi se ne arrivano multipli

3. **Modulare ed Estendibile**:
   - Facile aggiungere nuovi tipi di messaggi
   - Ogni tipo ha il suo handler dedicato

4. **Thread-Safe**:
   - `LD2410_getTargetData()` ritorna una copia, non un puntatore
   - Nessun problema di concorrenza

## Modifiche ai File

### `zcl_app_ld2410.h`
- Rimossa `LD2410_parseIncomingData()` (non più pubblica)
- Modificata `LD2410_getTargetData()` per ritornare una copia invece di un puntatore

### `zcl_app_ld2410.c`
- Aggiunto include per `Task.h` e `BIOS.h`
- Aggiunte variabili per task e semaforo
- Aggiunto enum `LD2410_MessageType_t`
- Implementato `LD2410_processingTask()`
- Implementate funzioni di supporto per parsing modulare
- Modificata `LD2410_init()` per creare task e semaforo

### `zcl_app.c`
- Rimossa funzione `zclSampleLight_processLD2410DataEvent()`
- Rimossa gestione eventi `SAMPLEAPP_LD2410_DATA_RX_EVT` e `SAMPLEAPP_LD2410_ERROR_EVT`

## Note di Implementazione

### Priorità del Task
- Impostata a `1` (bassa priorità)
- Può essere modificata se necessario maggiore reattività

### Dimensione Stack
- `1024` bytes
- Sufficiente per il processing dei messaggi
- Può essere ridotta se necessario ottimizzare la memoria

### Gestione Errori
- Se il buffer si riempie a metà, scarta i dati più vecchi
- Previene overflow del buffer circolare

## Test e Verifica

Per verificare il corretto funzionamento:

1. Compilare il progetto
2. Verificare nei log:
   - `[LD2410] Processing task created successfully`
   - `[LD2410] UART initialized successfully at 256000 baud`
3. Osservare che i messaggi vengono processati correttamente
4. Verificare che gli attributi Zigbee vengano aggiornati

## Possibili Estensioni Future

1. Implementare `LD2410_handleEngineeringDataMessage()` per supportare engineering mode
2. Implementare `LD2410_handleCommandAckMessage()` per verificare gli ACK dei comandi
3. Aggiungere statistiche di processing (messaggi processati, errori, ecc.)
4. Implementare un meccanismo di retry per comandi falliti
