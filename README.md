# Firmware del ciondolo smart-AI

Ciondolo con un tasto e un microfono, senza schermo, senza altoparlante e senza wifi. Si tiene premuto il tasto e si parla: al rilascio la voce va al telefono via Bluetooth, il telefono la porta al ponte e il ponte al PC. Il resto del tempo il ciondolo dorme (sonno profondo) e il tasto lo sveglia.

Scheda Seeed XIAO ESP32S3. ESP-IDF 5.2.1, linguaggio C.

## Come funziona

1. Tasto premuto: una vibrazione corta, parte la registrazione (massimo 60 s). Sotto mezzo secondo il tocco si ignora.
2. Rilascio: la voce si comprime (IMA ADPCM a 16 kHz, come l'orologio e il Watcher), si sigilla in buste (AES-256-GCM) e si manda al telefono a pezzi da 4 s.
3. Due vibrazioni corte: il ponte ha accettato la voce. Una vibrazione lunga: errore. Poi il ciondolo dorme.

**Senza risposta del telefono la voce va persa.** Se il telefono non è collegato, non ha internet o si perde, il ciondolo dà una vibrazione lunga d'errore e il messaggio non si recupera. Non c'è nessun piano B sulla wifi e la registrazione non si tiene per riprovare.

## Piedini

| Piedino | GPIO | Uso |
|---|---|---|
| A0 | 1 | batteria, partitore 1 Mohm + 1 Mohm con 100 nF (circa 2 µA a riposo) |
| D1 | 2 | tasto verso massa (resistenza interna), sveglia dal sonno |
| D3 | 4 | motore a vibrazione (1 kohm + BC337, 100 kohm fra base e massa: fermo all'avvio) |
| D4 | 5 | alimentazione del microfono |
| D8 | 7 | microfono INMP441, SCK |
| D9 | 8 | microfono INMP441, WS |
| D10 | 9 | microfono INMP441, SD |

L/R del microfono a massa (canale sinistro). Non si usano GPIO3 e GPIO43/44.

## Compilare

Non si compila sul PC. Il flusso `.github/workflows/firmware.yml` compila con l'immagine ufficiale di Espressif a ogni push su `main` (o a mano) e pubblica una release `fw-<commit>` con:

- `bootloader.bin`, `partition-table.bin`, `smart-ai-ciondolo.bin`;
- `smart-ai-ciondolo-unico.bin`: i tre pezzi in un'immagine sola, da scrivere a 0x0;
- un file `.sha256` per ognuno, più `flash_args.txt`, `tabella_partizioni.txt` e `sdkconfig.txt`.

## Scrivere sulla scheda

1. Scarica `smart-ai-ciondolo-unico.bin` dalla release.
2. Collega il XIAO al PC col cavo USB-C e, se serve, tieni premuto BOOT mentre lo colleghi.
3. Da Chrome apri la pagina ufficiale di Espressif: <https://espressif.github.io/esptool-js/>
4. Connect, scegli la porta, indirizzo `0x0`, il file unico, Program.

## Abbinamento

Dopo un'accensione (per esempio il cavo inserito) il ciondolo resta sveglio per due minuti: il cavo seriale accetta l'abbinamento dal PC (ponte, gettone, chiave) e il Bluetooth si offre al telefono con il nome "smart-ai ciondolo". Con il tasto, invece, registra e manda.

## Cosa manca

Questo firmware da solo non basta: il PC e l'app sul telefono vanno ancora estesi perché riconoscano il ciondolo (nome del dispositivo "ciondolo", abbinamento, voce). Finché non lo sono, il ciondolo non si abbina e la voce non arriva.
