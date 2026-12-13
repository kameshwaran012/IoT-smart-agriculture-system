# System Flowchart

```mermaid
flowchart TD
    A[Power on ESP32] --> B[Force relay OFF]
    B --> C[Start FreeRTOS tasks]
    C --> D[SensorTask reads soil, DHT22 and LDR]
    D --> E[Update shared state with mutex]
    E --> F{Auto mode?}
    F -->|Yes| G{Soil <= 35%?}
    G -->|Yes and rest time complete| H[Turn pump ON]
    G -->|No| I{Soil >= 60% or pump run >= 30 s?}
    H --> I
    I -->|Yes| J[Turn pump OFF]
    I -->|No| K[Keep current pump state]
    F -->|No| L[Wait for manual MQTT/dashboard command]
    E --> M[DisplayTask updates OLED]
    E --> N[NetworkTask publishes MQTT JSON]
    N --> O[Dashboard shows live values and graphs]
    N --> P[OTA service listens for firmware update]
    J --> Q{Deep sleep enabled and pump off?}
    K --> Q
    L --> Q
    Q -->|Yes| R[Sleep 5 min or until button wake]
    R --> A
    Q -->|No| D
```

## Task table

| Task | Core | Priority | Period / role |
|---|---:|---:|---|
| SensorTask | 1 | 2 | Every 5 seconds |
| ControlTask | 1 | 3 | Every 500 ms, irrigation safety |
| DisplayTask | 1 | 1 | Every 1 second |
| NetworkTask | 0 | 2 | Continuous WiFi/MQTT/HTTP/OTA |
