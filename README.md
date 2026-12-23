# STM32F407 (Black F407VE) + LAN8720A — Ethernet, web server y ejemplos

Proyecto listo para usar con la placa **MCUDev Black F407VE** (STM32F407VET6,
Cortex-M4F a 168 MHz, 512 KB flash, 128 KB SRAM + 64 KB CCM) y un módulo
Ethernet **LAN8720A** conectado por **RMII**.

Incluye un **dashboard web en tiempo real** (HTML/CSS/JS embebido en flash, sin
dependencias externas) con telemetría del chip y control PWM de un LED desde el
navegador, más una **API JSON** (`/api/status`, `/api/led`).

Incluye:

- **`ethernet_test/`** — sketch Arduino/STM32duino con LwIP: cliente DHCP (con
  fallback a IP fija `192.168.1.177`), servidor HTTP con dashboard en tiempo
  real y API JSON.
- **`scripts/patch_stm32_core.py`** — parches idempotentes del core STM32duino
  necesarios para esta placa + LAN8720A (y para subir desde Arduino IDE 1.8.19).
- **`openocd.cfg`** — configuración de OpenOCD por SWD.
- **`docs/images/`** — fotos del montaje y captura del dashboard.

Probado con: STM32duino core 3.1.0, STM32duino LwIP 2.2.1, STM32duino
STM32Ethernet 1.6.1, Arduino IDE 1.8.19 / arduino-cli 1.5.1, pyOCD 0.47.0,
OpenOCD 0.12.0 (sistema) y xpack-openocd 0.12.0+dev (incluido en el core),
sonda CMSIS-DAP "Keil ULINK2 CMSIS-DAP" (clon, FW 1.0).

---

## 1. Hardware necesario

- Placa **Black F407VE** (también conocida como *STM32_F4VE V2.0*,
  STM32F407VET6).
- Módulo **LAN8720A** con cristal de 25 MHz, transformadores/RJ45 y salida de
  reloj de 50 MHz en el pin `nINT/REFCLK` (los módulos habituales de 2×6 pines
  ya lo traen; es el mismo módulo que se usa con ESP32).
- Sonda de depuración **CMSIS-DAP** (probado con el clon "Keil ULINK2
  CMSIS-DAP") u otra compatible con OpenOCD/pyOCD.
- Cable USB de **datos** para el puerto de la placa (para alimentar y ver el
  Monitor Serie USB CDC).
- Cables dupont y, si se quiere, un polímetro.

### Galería

| | |
|---|---|
| <img src="docs/images/board-f407ve-connected.jpg" width="320" alt="Black F407VE con LAN8720A cableado"> | <img src="docs/images/lan8720a-module.jpg" width="320" alt="Módulo LAN8720A con cable Ethernet"> |
| *Black F407VE con el LAN8720A cableado y LEDs encendidos* | *Módulo LAN8720A con el cable de red conectado* |
| <img src="docs/images/setup-overview.jpg" width="320" alt="Vista general del montaje"> | <img src="docs/images/setup-overview-2.jpg" width="320" alt="Vista general del montaje con sonda CMSIS-DAP"> |
| *Montaje completo: placa, módulo y sonda CMSIS-DAP* | *Otra vista del montaje* |
| <img src="docs/images/cmsis-dap-probe.jpg" width="320" alt="Sonda CMSIS-DAP (clon Keil ULINK2)"> | <img src="docs/images/board-f407ve-jtag.jpg" width="320" alt="Black F407VE con cable plano conectado"> |
| *Sonda CMSIS-DAP "Keil ULINK2 CMSIS-DAP"* | *Black F407VE con el cable plano SWD/JTAG conectado* |

![Dashboard web servido por la placa](docs/images/dashboard.png)

*Dashboard servido por el STM32F407 (captura real): red, temperatura interna, VDDA, LED D2 por PWM y datos del MCU.*

## 2. Cableado LAN8720A ↔ STM32F407

Etiquetas tal como aparecen en el módulo LAN8720A (header 2×6):

| Módulo LAN8720A | Pin STM32F407 | Función RMII |
|---|---|---|
| `TX-EN` | **PB11** | `ETH_RMII_TX_EN` |
| `TX0` | **PB12** | `ETH_RMII_TXD0` |
| `TX1` | **PB13** | `ETH_RMII_TXD1` |
| `RX0` | **PC4** | `ETH_RMII_RXD0` |
| `RX1` | **PC5** | `ETH_RMII_RXD1` |
| `CRS` | **PA7** | `ETH_RMII_CRS_DV` |
| `nINT/REFCLK` | **PA1** | `ETH_RMII_REF_CLK` (50 MHz desde el PHY) |
| `MDIO` | **PA2** | gestión MDIO |
| `MDC` | **PC1** | reloj MDC |
| `VCC` | **3V3** | alimentación 3,3 V |
| `GND` | **GND** | masa común |
| `NC` | — | sin conectar |

Notas importantes:

- **PA7 es también el LED D3** de la placa (R14 de 510 Ω + LED a 3V3). Para una
  señal `CRS_DV` limpia conviene desoldar **R14**; si no, el LED parpadeará con
  la actividad y puede cargar la línea.
- **PB12, PB13 y PC5** también van al conector TFT de la placa: no uses el TFT
  a la vez que Ethernet.
- El módulo debe alimentarse a **3,3 V** con GND común. Si el módulo no
  responde, mide VCC–GND y revisa la polaridad: en la serigrafía del módulo
  `GND` y `VCC` aparecen juntos en la parte inferior.
- El pin `nINT/REFCLK` debe entregar **50 MHz** al F407. La mayoría de módulos
  con cristal de 25 MHz vienen configurados en modo *REF_CLK Out*.
- **Dirección PHY = 1**: el módulo de referencia responde en la dirección MDIO
  `1` (`PHYID1 = 0x0007`, `PHYID2 = 0xC0F1`). El parche del core ajusta
  `LAN8742A_PHY_ADDRESS` a `0x01`. Si tu módulo tuviera `PHYAD0` a GND y
  respondiera en la dirección `0`, cambia ese valor a `0x00U`.

## 3. Instalación

### 3.1 Requisitos

- Arduino IDE 1.8.19 (o más nuevo) o `arduino-cli`.
- Core **STMicroelectronics:stm32** 3.1.0. Añade la URL en el gestor de placas:

  ```
  https://github.com/stm32duino/BoardManagerFiles/raw/main/package_stmicroelectronics_index.json
  ```

- Librerías (Library Manager o `arduino-cli lib install`):
  - **STM32duino LwIP** 2.2.1
  - **STM32duino STM32Ethernet** 1.6.1

Con `arduino-cli`:

```bash
arduino-cli config add board_manager.additional_urls \
  https://github.com/stm32duino/BoardManagerFiles/raw/main/package_stmicroelectronics_index.json
arduino-cli core update-index
arduino-cli core install STMicroelectronics:stm32
arduino-cli lib install "STM32duino LwIP" "STM32duino STM32Ethernet"
```

### 3.2 Parches del core STM32duino

El core 3.1.0 no trae el soporte Ethernet de esta variante listo. El script
`scripts/patch_stm32_core.py` aplica los cambios necesarios de forma
idempotente (se puede volver a ejecutar tras actualizar el core):

```bash
python3 scripts/patch_stm32_core.py
# o indicando una versión concreta:
python3 scripts/patch_stm32_core.py --core-dir ~/.arduino15/packages/STMicroelectronics/hardware/stm32/3.1.0
```

Qué cambia y por qué:

| Archivo del core | Cambio | Motivo |
|---|---|---|
| `variants/.../variant_BLACK_F407VX.h` | `#define HAL_ETH_LEGACY_MODULE_ENABLED` | La librería STM32Ethernet usa la API HAL ETH legacy; sin esto no compila (`ETH_InitTypeDef` sin `DuplexMode`, `HAL_ETH_ConfigMAC` inexistente...). |
| `variants/.../PeripheralPins_BLACK_F407VX.c` | Comenta los pines MII de `PinMap_Ethernet` y deja solo los 9 de RMII | `HAL_ETH_MspInit()` configura **todos** los pines de `PinMap_Ethernet`; la tabla de serie incluye todos los de MII (PA0, PA3, PB0, PB1, PB5, PB8, PB10, PC2, PC3, PE2). |
| `system/STM32F4xx/stm32f4xx_hal_conf_default.h` | `LAN8742A_PHY_ADDRESS` de `0x00U` a `0x01U` | El LAN8720A del módulo responde en la dirección MDIO 1. Con 0 no hay comunicación MAC↔PHY y el MAC queda a 10 Mbps mientras el PHY enlaza a 100 Mbps (ping falla). |
| `platform.local.txt` (en el directorio del core) | `busybox=/usr/bin/busybox`, `openocd_dir=...`, `tools.openocd_upload.path=...` | Workaround para Arduino IDE 1.8.19: su uploader Java no expande `{busybox}` ni `{openocd_dir}` del `platform.txt` del core 3.x. Solo afecta a la subida desde el IDE. |

Reinicia el Arduino IDE después de ejecutar el script.

## 4. Uso: servidor web con `ethernet_test`

### 4.1 Desde Arduino IDE

1. Abre `ethernet_test/ethernet_test.ino`.
2. Configura **Tools**:
   - *Board*: **Generic STM32F4 series**
   - *Board part number*: **Black F407VE**
   - *Upload method*: **OpenOCD DapLink (SWD)**
   - *USB support*: **Enabled (generic 'Serial')** (Monitor Serie USB CDC)
3. Conecta la sonda SWD a la placa (SWDIO=PA13, SWCLK=PA14, GND, 3V3/Vref;
   nRST opcional) y el módulo LAN8720A.
4. Sube el sketch y abre el **Monitor Serie a 115200** (necesita cable USB de
   datos y `USB support` en *generic Serial*).

Salida esperada (la primera línea puede perderse si el USB CDC enumera después
de arrancar):

```
STM32F407 + LAN8720A: iniciando Ethernet...
DHCP no respondio, usando IP fija 192.168.1.177
Link: ON
IP: 192.168.1.177
UID: 001D001F3336471636363339
Flash: 512 KB
```

### 4.2 Probar la red

**Opción A — cable directo al PC** (como en el desarrollo): configura la
interfaz Ethernet del PC en `192.168.1.100/24`. Con NetworkManager:

```bash
nmcli connection modify "Conexión cableada 1" \
  ipv4.method manual ipv4.addresses 192.168.1.100/24 ipv4.never-default yes
nmcli connection up "Conexión cableada 1"
```

Para volver a DHCP normal después:

```bash
nmcli connection modify "Conexión cableada 1" \
  ipv4.method auto ipv4.addresses "" ipv4.never-default no
```

Pruebas:

```bash
ping 192.168.1.177
curl http://192.168.1.177/api/status
curl "http://192.168.1.177/api/led?b=50"
# o abrir http://192.168.1.177/ en el navegador
```

**Opción B — conectado a un router/switch**: la placa pedirá DHCP y la IP
asignada se muestra en el Monitor Serie.

### 4.3 Dashboard y API

El dashboard (`GET /`) es una página autocontenida (se actualiza cada segundo
con `fetch`) que muestra:

- IP/MAC, estado del enlace y latencia de la petición.
- **Temperatura interna** del STM32F407 (sensor del chip, calibrado con
  `TS_CAL1/TS_CAL2` y compensado con `VREFINT`).
- **VDDA** estimada a partir de `VREFINT` y sus valores de calibración.
- **Uptime**, contador de peticiones HTTP y gráfica de la temperatura.
- **LED D2 (PA6)** con slider PWM de 0 a 100 % y botones rápidos (el LED es
  activo a bajo; el PWM usa TIM3 a 1 kHz). *D3 (PA7) está ocupado por
  `CRS_DV`, no se puede usar como GPIO.*
- **UID** de 96 bits, tamaño de flash, Device ID y modelo.

Endpoints:

| Método | Ruta | Descripción |
|---|---|---|
| `GET` | `/` | Dashboard HTML (CSS/JS embebidos en flash) |
| `GET` | `/api/status` | JSON con `ip`, `mac`, `link`, `uptime_ms`, `temp_c`, `vdda_v`, `led_brightness`, `requests`, `uid`, `flash_kb`, `device_id` |
| `GET` | `/api/led?b=0..100` | Ajusta el brillo PWM del LED D2 (también acepta `on=1` / `on=0`); devuelve `{"ok":true,"brightness":N}` |
| `GET` | `/favicon.ico` | `204 No Content` |

Ejemplo de `/api/status`:

```json
{"ip":"192.168.1.177","mac":"02:00:00:12:34:56","link":true,"uptime_ms":11882,"temp_c":30.5,"vdda_v":3.29,"led_brightness":0,"requests":1,"uid":"001D001F3336471636363339","flash_kb":512,"device_id":"413"}
```

Nota: el sketch formatea los decimales con enteros (`formatFixed`) porque
Newlib Nano no implementa `%f` en `snprintf` por defecto.

### 4.4 Alternativa: arduino-cli + pyOCD

```bash
# compilar (usb=CDCgen activa el Serial USB)
arduino-cli compile \
  --fqbn "STMicroelectronics:stm32:GenF4:pnum=BLACK_F407VE,usb=CDCgen" \
  --build-path build ethernet_test

# instalar pyOCD en un venv (solo la primera vez)
python3 -m venv ~/.local/share/pyocd-venv
~/.local/share/pyocd-venv/bin/pip install pyocd
~/.local/share/pyocd-venv/bin/pyocd pack install STM32F407VETx

# flashear y verificar
~/.local/share/pyocd-venv/bin/pyocd flash --target stm32f407vetx \
  build/ethernet_test.ino.elf
```

### 4.5 Alternativa: USB DFU (sin sonda)

Solo para grabar (no depura). En el header J3 de la placa las primeras filas
son:

```
3V3  3V3
3V3  3V3
BT0  BT1
GND  GND
GND  GND
```

Para entrar en DFU (`BOOT0=1`, `BOOT1=0`): puentea **BT0 ↔ 3V3** (el 3V3
inmediatamente encima, columna izquierda) y **BT1 ↔ GND** (el GND
inmediatamente debajo, columna derecha), y pulsa RST o reconecta el USB. El
chip aparece como `0483:df11` en `lsusb`. Flashea un `.bin` en `0x08000000`:

```bash
~/.arduino15/packages/arduino/tools/dfu-util/0.11.0-arduino5/dfu-util \
  -d 0483:df11 -a 0 -s 0x08000000 -D build/ethernet_test.ino.bin
```

Después pon los jumpers en **BT0 ↔ GND** y **BT1 ↔ GND** (arranque normal desde
flash) y pulsa RST. Este método sirve también para recuperar la placa si una
grabación por SWD se interrumpe y deja la flash corrupta. (El método
*STM32CubeProgrammer (DFU)* del IDE requiere STM32CubeProgrammer instalado;
`dfu-util` no.)

## 5. Depuración y flasheo con OpenOCD

`openocd.cfg` usa SWD a 500 kHz con `interface/cmsis-dap.cfg` y
`target/stm32f4x.cfg`:

```bash
openocd -f openocd.cfg
# en otra terminal: telnet localhost 4444  (o GDB en localhost:3333)

# comandos de una sola vez
openocd -f openocd.cfg -c "init" -c "reset halt" -c "reg pc" -c "mdw 0x40020014 1" -c "shutdown"
```

Notas:

- Con el clon CMSIS-DAP probado, **JTAG** encontraba los TAPs pero fallaba en
  las transacciones DAP (`Invalid ACK (4)`); **SWD** funciona.
- El OpenOCD 0.12.0 de la distribución fallaba al **escribir flash** con este
  clon (`CMSIS-DAP transfer count mismatch`, `corrupted fifo read pointer` y
  segfault). Por eso se usa **pyOCD** para flashear o el OpenOCD
  0.12.0+dev que trae el core (`xpack-openocd`, es el que usa el IDE con
  *OpenOCD DapLink (SWD)*). Con sondas genuinas (ST-Link, J-Link) no ocurre.
- Para depurar el estado de la Ethernet por SWD, `0x40028010` es
  `ETH_MACMIIAR` y `0x40028014` es `ETH_MACMIIDR`; el IDR de GPIO son
  `0x40020010` (GPIOA) y `0x40020810` (GPIOC).

## 6. Estructura del proyecto

```
.
├── README.md / README.en.md
├── LICENSE
├── openocd.cfg                  # OpenOCD por SWD (CMSIS-DAP + stm32f4x)
├── ethernet_test/               # Sketch Arduino: DHCP + fallback + web server
├── docs/images/                 # Fotos del montaje
└── scripts/
    └── patch_stm32_core.py      # Parches idempotentes del core STM32duino
```

## 7. Resumen del funcionamiento del sketch Ethernet

- `Serial` es el USB CDC de la placa; `Serial1` es USART1 (TX=PA9, RX=PA10).
- `Ethernet.begin(mac, 8000)` intenta DHCP durante 8 s; si falla, se configura
  `192.168.1.177/24` con gateway/DNS `192.168.1.1`.
- `EthernetServer server(80)` atiende peticiones HTTP: sirve el dashboard en
  `/`, JSON en `/api/status` y controla el LED en `/api/led`. El servidor lee
  la línea de petición, drena cabeceras con timeout y cierra la conexión.
- El dashboard y su JavaScript van en una cadena `const char[]` en flash
  (`R"HTML(...)HTML"`), sin recursos externos; el navegador hace polling a
  `/api/status` cada segundo.
- La telemetría interna usa `analogReadResolution(12)` y los canales
  `ATEMP`/`AVREF`; la temperatura se calcula con las constantes de calibración
  de fábrica `TS_CAL1` (`0x1FFF7A2C`), `TS_CAL2` (`0x1FFF7A2E`) y
  `VREFINT_CAL` (`0x1FFF7A2A`) leídas de la system memory.
- El LED D2 (PA6) se controla con `analogWrite` (TIM3_CH1, 1 kHz) invertido
  porque es activo a bajo: brillo `b` → duty `255*(100-b)/100`.
- La pila LwIP se procesa con un temporizador de 1 ms (`TIM14`) que llama a
  `stm32_eth_scheduler()`; no hace falta llamar a `Ethernet.maintain()` en el
  `loop()`.

## 8. Problemas encontrados y soluciones (troubleshooting)

| Síntoma | Causa / solución |
|---|---|
| Arduino IDE 1.8.19: `Cannot run program "{busybox}"` | Falta `platform.local.txt`; ejecuta `scripts/patch_stm32_core.py`. No uses el método *STM32CubeProgrammer (SWD)* sin tener CubeProgrammer. |
| Arduino IDE: `Cannot run program "{openocd_dir}/bin/openocd"` | Igual: el script fija `openocd_dir` y `tools.openocd_upload.path` en `platform.local.txt`. |
| OpenOCD: `No J-Link device found` / USB `error -71` | J-Link que no enumera (hardware/cable/clon). Usa una sonda que funcione. |
| OpenOCD al flashear: `CMSIS-DAP transfer count mismatch`, segfault | Bug del firmware de este clon CMSIS-DAP con el driver de OpenOCD 0.12.0; usa pyOCD o el xpack-openocd del core (IDE *OpenOCD DapLink*). |
| El PHY no responde por MDIO (todo `0xFFFF`) | Revisa alimentación 3,3 V/GND del módulo, MDC→PC1 y MDIO→PA2, y la dirección PHY. Comprueba con SWD leyendo `0x40028010/0x40028014` (PA bits 15:11, MR bits 10:6). |
| El enlace con el PC va a 100 Mbps pero `ping` no responde | El MAC estaba a 10 Mbps porque la librería usaba PHY addr 0; el módulo está en addr 1. Aplica el parche (`LAN8742A_PHY_ADDRESS 0x01U`). |
| No aparece `/dev/ttyACM0` | USB de la placa con cable solo-carga o firmware sin *USB support: Enabled (generic 'Serial')*. |
| Monitor Serie vacío | El sketch imprime antes de que el USB CDC enumere; pulsa RST con el puerto abierto/reabriéndolo. |
| `Link: OFF` o no hay IP | Cable de red no conectado al otro extremo, módulo sin 50 MHz en `nINT/REFCLK`, o `CRS` cargado por el LED D3 (quita R14). |
| `temp_c` o `vdda_v` salen vacíos en el JSON | Newlib Nano no formatea `%f` en `snprintf`; el sketch ya usa `formatFixed()` con enteros. Si modificas el código, evita `%f` o añade `-u _printf_float`. |
| La placa deja de responder tras cortarse una grabación SWD | La flash puede quedar corrupta a medias; recupera por USB DFU (sección 4.5): `0483:df11` + `dfu-util`. |
| Los jumpers BT0/BT1 sin poner y la placa no arranca | BOOT0 queda flotante; para arranque normal puentea BT0 y BT1 a GND. |
| Tras actualizar el core STM32duino nada compila/falla | Vuelve a ejecutar `python3 scripts/patch_stm32_core.py` (detecta la nueva versión). |

## 9. Referencias

- Placa Black F407VE (esquemático, pinout): https://github.com/mcauser/BLACK_F407VE
- STM32duino Arduino core: https://github.com/stm32duino/Arduino_Core_STM32
- STM32duino LwIP: https://github.com/stm32duino/LwIP
- STM32duino STM32Ethernet: https://github.com/stm32duino/STM32Ethernet
- pyOCD: https://github.com/pyocd/pyOCD
- OpenOCD: https://openocd.org/
- STM32F407VE: https://www.st.com/en/microcontrollers-microprocessors/stm32f407ve.html

## 10. Licencia

MIT — ver `LICENSE`.
