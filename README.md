# sysmonitord - System Resource Monitor Daemon

Ein Linux-Hintergrunddienst (Daemon), der CPU- und Arbeitsspeicher-Auslastung ueberwacht und in eine Log-Datei schreibt. Bei Ueberschreitung konfigurierbarer Schwellwerte werden Warnungen protokolliert.

## Voraussetzungen

- Ubuntu LTS 64-Bit (getestet auf Ubuntu 22.04/24.04)
- g++ (C++17-faehig)
- make
- systemd

Die benoetigten Pakete installieren:

```bash
sudo apt update
sudo apt install -y g++ make
```

## Installation

### 1. Projektordner entpacken und oeffnen

Den Projektordner entpacken (oder kopieren) und in das Verzeichnis wechseln:

```bash
cd system-resources
```

### 2. Kompilieren

```bash
make
```

### 3. Installieren

```bash
sudo make install
```

Dies kopiert:
- die ausfuehrbare Datei nach `/usr/local/bin/sysmonitord`
- die Konfiguration nach `/etc/sysmonitord/config.conf`
- die systemd-Service-Datei nach `/etc/systemd/system/sysmonitord.service`

### 4. Dienst starten

```bash
sudo systemctl enable sysmonitord
sudo systemctl start sysmonitord
```

### 5. Status pruefen

```bash
sudo systemctl status sysmonitord
```

## Konfiguration

Die Konfigurationsdatei liegt unter `/etc/sysmonitord/config.conf`:

```
# Monitoring-Intervall in Sekunden
interval = 5

# CPU-Schwellwert in Prozent
cpu_threshold = 80.0

# Arbeitsspeicher-Schwellwert in Prozent
mem_threshold = 90.0

# Pfad zur Log-Datei
log_path = /var/log/sysmonitord.log
```

Nach einer Aenderung der Konfiguration den Dienst neu starten:

```bash
sudo systemctl restart sysmonitord
```

## Log-Datei ansehen

```bash
sudo tail -f /var/log/sysmonitord.log
```

Beispielausgabe:

```
[2026-12-01 15:36:01] sysmonitord started
[2026-12-01 15:36:01] Config loaded: interval=5s, cpu_threshold=80.0%, mem_threshold=90.0%
[2026-12-01 15:36:01] CPU: 12.3% | MEM: 45.2% (1842/4096 MB)
[2026-12-01 15:36:06] CPU: 85.1% | MEM: 45.5% (1854/4096 MB)
[2026-12-01 15:36:06] [WARNING] CPU usage above threshold: 85.1% > 80.0%
```

## Dienst stoppen und deinstallieren

```bash
sudo systemctl stop sysmonitord
sudo systemctl disable sysmonitord
sudo make uninstall
```

## Projektstruktur

```
├── Makefile                 # Build- und Installationsskript
├── config/
│   └── config.conf          # Standard-Konfigurationsdatei
├── src/
│   ├── main.cpp             # Hauptprogramm mit Signal-Handling und Thread-Steuerung
│   ├── collector.h          # Liest CPU/RAM-Daten aus /proc
│   ├── config.h             # Parst die Konfigurationsdatei
│   └── logger.h             # Thread-sicheres Logging mit Zeitstempel
└── systemd/
    └── sysmonitord.service  # systemd-Service-Definition
```

## Betriebssystemkonzepte

| Konzept | Umsetzung |
|---|---|
| Prozesse/Threads | Collector-Thread fuer Datensammlung, Main-Thread fuer Steuerung |
| Hintergrunddienst | systemd-Service (`sysmonitord.service`) |
| Signalbehandlung | SIGTERM/SIGINT fuer kontrolliertes Beenden |
| Dateizugriffe | Lesen: Konfigurationsdatei + `/proc/*`. Schreiben: Log-Datei |
