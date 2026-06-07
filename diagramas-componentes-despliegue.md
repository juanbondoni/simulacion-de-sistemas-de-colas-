# Arquitectura - Sistema de Gestión Digital de Filas (TP-4: Persistencia y Seguridad)

> Última actualización: TP-4
> Refleja la arquitectura actual: HA (TP-3) + Persistencia/Encriptación (TP-4)

---

## Diagrama de Componentes

```mermaid
graph TB
    subgraph GUI["Capa GUI (Swing)"]
        TR[TerminalRegistro]
        IO[InterfazOperador]
        MS[MonitorSala]
    end

    subgraph NETWORK["Capa Red (TCP)"]
        CC[ClientConnection]
        CH[ClientHandler]
        MSG[Message]
        SERVER[Server]
        HB[HeartbeatManager]
        FC[FailoverController]
    end

    subgraph DOMAIN["Capa Dominio (Observable)"]
        FILA[Fila]
        HIST[Historial]
        PTO[PuestoAtencion]
        CLI[Cliente]
    end

    subgraph PERSISTENCE["Capa Persistencia (TP-4)"]
        PF[PersistenceFacade<br/>Facade]
        POI[PersistenceObserverImpl<br/>Observer]
        SF[StorageFactory<br/>Abstract Factory]
        SFJ[JsonStorageFactory]
        SFX[XmlStorageFactory]
        SFT[TextStorageFactory]
        QR[QueueRepository]
        HR[HistoryRepository]
        RR[RetryRepository]
        PR[PuestoRepository]
    end

    subgraph ENCRYPTION["Capa Encriptación (TP-4)"]
        ES[EncryptionService<br/>Facade]
        EST[EncryptionStrategy<br/>Strategy]
        EAS[AesEncryptionStrategy]
        EDS[DesEncryptionStrategy]
        ECS[CaesarEncryptionStrategy]
    end

    subgraph CONFIG["Config"]
        CM[ConfigManager]
    end

    TR --> CC
    IO --> CC
    MS --> CC

    CC -- "TCP/JSON" --> CH
    CH --> SERVER
    SERVER --> MSG
    CC --> MSG
    CH --> MSG

    SERVER --> FILA
    SERVER --> HIST
    SERVER --> PTO
    SERVER --> CLI
    SERVER --> HB
    SERVER --> FC
    SERVER --> PF
    SERVER --> POI

    HB --> SERVER
    FC --> SERVER

    POI --> PF
    POI --> SERVER
    FILA -. "notifica" .-> POI
    HIST -. "notifica" .-> POI
    PTO -. "notifica" .-> POI

    PF --> CM
    PF --> ES
    PF --> SF
    SFJ -->|implements| SF
    SFX -->|implements| SF
    SFT -->|implements| SF
    SFJ --> QR
    SFJ --> HR
    SFJ --> RR
    SFJ --> PR
    SFX --> QR
    SFX --> HR
    SFX --> RR
    SFX --> PR
    SFT --> QR
    SFT --> HR
    SFT --> RR
    SFT --> PR

    ES --> EST
    EAS -->|implements| EST
    EDS -->|implements| EST
    ECS -->|implements| EST

    style PF fill:#FFE4B5
    style SF fill:#FFE4B5
    style EST fill:#E6E6FA
    style POI fill:#E6E6FA
    style ES fill:#FFE4B5
```

---

## Diagrama de Despliegue

```mermaid
graph TB
    subgraph SERVER_NODE["Application Server (JVM)"]
        subgraph PRIM["Proceso Server PRIMARY"]
            SERVER_P[Server<br/>Role: PRIMARY<br/>Puerto clientes: 5000]
        end
        subgraph SEC["Proceso Server SECONDARY"]
            SERVER_S[Server<br/>Role: SECONDARY<br/>Puerto heartbeat: 5001]
        end
    end

    subgraph STORAGE["Filesystem (server_data/)"]
        CONFIG[config.properties]
        COLA[cola.json/xml/txt]
        HIST[history.json/xml/txt]
        RETRY[retry.json/xml/txt]
        PUESTOS[puestos.json/xml/txt]
    end

    subgraph CLIENTS["Workstations"]
        TR1[Terminal Registro 1]
        TR2[Terminal Registro 2]
        OP1[Operador CAJA1]
        OP2[Operador CAJA2]
        MON[Monitor Sala]
    end

    SERVER_P -- "<<persists>>" --> CONFIG
    SERVER_P -- "<<persists>>" --> COLA
    SERVER_P -- "<<persists>>" --> HIST
    SERVER_P -- "<<persists>>" --> RETRY
    SERVER_P -- "<<persists>>" --> PUESTOS

    SERVER_S -. "<<loads on promotion>>" .-> CONFIG
    SERVER_S -. "<<loads on promotion>>" .-> COLA
    SERVER_S -. "<<loads on promotion>>" .-> HIST
    SERVER_S -. "<<loads on promotion>>" .-> RETRY
    SERVER_S -. "<<loads on promotion>>" .-> PUESTOS

    SERVER_P -- "<<heartbeat 5s>>" --> SERVER_S
    TR1 -- "<<TCP 5000>>" --> SERVER_P
    TR2 -- "<<TCP 5000>>" --> SERVER_P
    OP1 -- "<<TCP 5000>>" --> SERVER_P
    OP2 -- "<<TCP 5000>>" --> SERVER_P
    MON -- "<<TCP 5000>>" --> SERVER_P

    TR1 -. "<<reconnect on failover>>" .-> SERVER_S
    TR2 -. "<<reconnect on failover>>" .-> SERVER_S
    OP1 -. "<<reconnect on failover>>" .-> SERVER_S
    OP2 -. "<<reconnect on failover>>" .-> SERVER_S
    MON -. "<<reconnect on failover>>" .-> SERVER_S

    style SERVER_P fill:#90EE90
    style SERVER_S fill:#FFE4B5
    style STORAGE fill:#E0FFFF
```

---

## Componentes Principales

### Capa de Red (`network`)

| Componente | Responsabilidad |
|-----------|----------------|
| `Server` | Procesa mensajes, gestiona estado, coordina persistencia y HA |
| `HeartbeatManager` | Envía/recibe heartbeats entre PRIMARY/SECONDARY (5s intervalo) |
| `FailoverController` | Detecta falla del PRIMARY, ejecuta self-test, promueve a PRIMARY |
| `ServerHealth` | Self-test real: bind de puerto, serialización, persistencia |
| `Message` | Protocolo de mensajes JSON |
| `ClientConnection` | Conexión TCP con reconexión automática (10 intentos × 5s) |
| `ClientHandler` | Maneja una conexión cliente en el server |

### Capa de Dominio (`domain`)

| Componente | Responsabilidad | Persistencia |
|-----------|----------------|--------------|
| `Fila` | Cola FIFO de clientes | Observable → JSON/XML/TXT |
| `Historial` | Llamados realizados | Observable → JSON/XML/TXT |
| `PuestoAtencion` | Estado del puesto (cliente en atención) | Observable → JSON/XML/TXT |
| `Cliente` | Modelo de cliente (DNI, estado, intentos) | DTO encriptado |
| `EstadoCliente` | Enum: EN_COLA, SIENDO_LLAMADO, ATENDIENDO, RECHAZADO | - |

### Capa de Persistencia (`persistence`)

| Componente | Patrón | Responsabilidad |
|-----------|--------|----------------|
| `PersistenceFacade` | **Facade** | API unificada: `saveQueue/loadQueue/saveHistory/...` |
| `PersistenceObserverImpl` | **Observer** | Recibe notificaciones de Fila/Historial/PuestoAtencion y persiste |
| `StorageFactory` | **Abstract Factory** | Interfaz para crear familia de repos |
| `JsonStorageFactory` | Concrete | Crea los 4 repos JSON |
| `XmlStorageFactory` | Concrete | Crea los 4 repos XML |
| `TextStorageFactory` | Concrete | Crea los 4 repos TEXT |
| `ConfigManager` | - | Lee `server_data/config.properties`, genera clave AES si falta |
| `StorageFactorySelector` | Factory Method | Selecciona el factory según `storage.format` |

### Capa de Encriptación (`encryption`)

| Componente | Patrón | Responsabilidad |
|-----------|--------|----------------|
| `EncryptionService` | **Facade** | API simplificada: `encryptDni(dni)` / `decryptDni(encrypted)` |
| `EncryptionStrategy` | **Strategy** | Interfaz con `encrypt/decrypt` |
| `AesEncryptionStrategy` | Strategy concreto | AES/CBC con IV random prepended al ciphertext |
| `DesEncryptionStrategy` | Strategy concreto | DES/ECB (educativo) |
| `CaesarEncryptionStrategy` | Strategy concreto | Cifrado César (educativo) |
| `EncryptionStrategySelector` | Factory Method | Selecciona estrategia según `encryption.algorithm` |

---

## Flujo de Heartbeat (TP-3 → TP-4)

> **Cambio importante TP-4**: El heartbeat YA NO transporta estado replicado. Solo es señal de "alive". La recuperación se hace desde disco.

```mermaid
sequenceDiagram
    participant P as PRIMARY
    participant S as SECONDARY

    Note over P: Startup
    P->>P: loadPersistedState() + loadPuestosState()
    P->>P: attachPersistenceObservers()

    loop Cada 5 segundos
        P->>S: HEARTBEAT (solo alive, sin payload)
        S->>S: lastReceivedHeartbeat.set(now)
    end

    Note over P,S: Primary fails (no heartbeat 15s)
    S->>S: Timeout detected
    S->>S: runSelfTest() (bind puerto, etc.)
    alt Self-test OK
        S->>S: promoteToPrimary()
        S->>S: loadPersistedState() + loadPuestosState()
        S->>S: attachPersistenceObservers()
        S-->>P: NEW_PRIMARY (broadcast a clientes)
    else Self-test FAIL
        S->>S: Remain SECONDARY
    end
```

---

## Flujo de Auto-Reconexión de Clientes

```
Cliente conectado al PRIMARY (puerto 5000)
        ↓
PRIMARY muere → IOException en listen()
        ↓
Cliente: connected = false
        ↓
attemptReconnect() cada 5s, hasta 10 intentos
        ↓
SECONDARY promueve → abre socket en 5000
        ↓
Cliente reconecta automáticamente
        ↓
Server.registerClient() → broadcastPerPuestoStateUpdate()
```

---

## Persistencia: Flujo del Observer

```mermaid
sequenceDiagram
    participant U as Usuario
    participant GUI as TerminalRegistro
    participant SRV as Server
    participant F as Fila
    participant PO as PersistenceObserver
    participant PF as PersistenceFacade
    participant SF as StorageFactory
    participant DISK as server_data/

    U->>GUI: Ingresa DNI y registra
    GUI->>SRV: REGISTER_CLIENT
    SRV->>F: agregarCliente(cliente)
    F->>F: cola.add(cliente)
    F->>PO: notifyObservers() [onQueueChanged]
    PO->>PF: saveQueue(fila)
    PF->>PF: encryption.encryptDni(dni)
    PF->>SF: queueRepo
    SF->>DISK: write queue.json
```

---

## Encriptación: Flujo de Strategy

```mermaid
sequenceDiagram
    participant PF as PersistenceFacade
    participant ES as EncryptionService
    participant EST as EncryptionStrategy
    participant C as ConfigManager

    C->>EST: EncryptionStrategySelector.create("AES", key)
    EST->>EST: new AesEncryptionStrategy(key)
    Note over EST: IV random (16 bytes)<br/>prepended al ciphertext

    PF->>ES: encryptDni("12345678")
    ES->>EST: encrypt("12345678")
    EST-->>ES: "base64(IV + encrypted)"
    ES-->>PF: "eme2hH6/rkNMR0tA+BiTtA=="

    Note over EST: Mismo DNI + misma key<br/>= distinto ciphertext<br/>(gracias a IV random)
```

---

## Patrones GoF Identificados (TP-4)

| Patrón | Aplicación | Archivos clave |
|--------|------------|----------------|
| **Abstract Factory** | Crear familia de repos (JSON/XML/TEXT) | `StorageFactory` + 3 implementaciones |
| **Strategy** | Algoritmos de encriptación intercambiables | `EncryptionStrategy` + AES/DES/Caesar |
| **Facade** | API unificada de persistencia y encriptación | `PersistenceFacade`, `EncryptionService` |
| **Observer** | Notificación automática de cambios al persistir | `Fila/Historial/PuestoAtencion` + `PersistenceObserverImpl` |
| **Factory Method** | Creación de factories/strategies concretas | `StorageFactorySelector`, `EncryptionStrategySelector` |

---

## Protocolo de Mensajes (resumen)

### Cliente → Servidor

| Mensaje | Uso |
|---------|-----|
| `REGISTER_CLIENT` | Alta de cliente (DNI) |
| `CALL_NEXT` | Operador pide siguiente |
| `RE_NOTIFY` | Re-llamar cliente actual (después de 30s) |
| `CLIENT_PRESENT` | Cliente se presentó |
| `CONNECT` | Reconexión tras failover |

### Servidor → Cliente

| Mensaje | Uso |
|---------|-----|
| `REGISTER_SUCCESS` / `REGISTER_FAILED` | Resultado de registro |
| `CLIENT_CALLED` | Cliente llamado |
| `RE_NOTIFY_RESULT` | Resultado de re-notificación (incluye `intentoNumero`) |
| `STATE_UPDATE` | Broadcast completo |
| `CLIENT_STATE_UPDATE` | Estado específico del puesto (incluye `intentoNumero`) |
| `QUEUE_EMPTY` | Cola vacía |
| `HEARTBEAT` | Keep-alive entre servers (sin payload desde TP-4) |
| `NEW_PRIMARY` | Notificación a clientes de nuevo primario |
| `ERROR` | Error genérico |

---

## Parámetros de HA

| Parámetro | Valor | Descripción |
|-----------|-------|-------------|
| `HEARTBEAT_INTERVAL` | 5000 ms | Intervalo entre heartbeats |
| `HEARTBEAT_TIMEOUT` | 15000 ms | Timeout para detectar falla |
| `FAILOVER_DELAY` | 2000 ms | Espera antes de failover |
| `FAILOVER_RATE_LIMIT` | 30000 ms | Mínimo entre failovers |
| `RECONNECT_INTERVAL` | 5000 ms | Intervalo entre reintentos de cliente |
| `MAX_RECONNECT_ATTEMPTS` | 10 | Intentos máximos |
| `RE_NOTIFY_WAIT_MS` | 30000 ms | Espera entre re-notificaciones |

---

## Estructura de Directorios

```
src/
├── Main.java, MainServer.java, MainRegistro.java, MainOperador.java, MainMonitor.java
├── domain/         ← Clases de dominio (Observable)
├── network/        ← Servidor, HA, protocolo
├── encryption/     ← Strategy + Service (TP-4)
├── persistence/
│   ├── *.java      ← Facade, Observer, Observable
│   ├── config/     ← ConfigManager
│   ├── factory/    ← StorageFactory + 3 implementaciones
│   ├── repository/ ← Interfaces + JSON/XML/TEXT implementations
│   └── dto/        ← DTOs persistidos
└── gui/            ← Swing GUIs
```
