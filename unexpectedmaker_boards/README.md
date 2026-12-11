# Unexpected Maker boards for ESP Board Manager

This ESP-IDF component provides board definitions for Unexpected Maker ESP32-S3 boards and modules. It depends on `espressif/esp_board_manager`.

## Select a board

From an ESP-IDF application, add the local package to `main/idf_component.yml`.

```yaml
dependencies:
  unexpectedmaker_boards:
    path: /absolute/path/to/esp32s3/unexpectedmaker_boards
```

With the ESP-IDF environment active, configure the application once so that ESP-IDF can load the Board Manager extension. Then select a profile by its board name.

```sh
idf.py set-target esp32s3
idf.py bmgr -b unexpectedmaker_feathers3
idf.py build
```

Call `esp_board_manager_init()` to initialize the board. Use `esp_board_manager_get_periph_handle()` for named peripherals and `esp_board_manager_get_device_handle()` for devices.

## Board support

All profiles expose `i2c_main` on GPIO8 (SDA) and GPIO9 (SCL). `spi_main` uses GPIO36/35/37 (SCLK/MOSI/MISO) where provided, with the OMGS3 mapping shown below. The application supplies each external SPI device's chip select. The blue LED is active high and starts off. BOOT switches on the development boards pull GPIO0 low. Each Series[D] RF switch defaults to the onboard antenna and selects u.FL at logic high.

| BMGR board | LED data / active-high supply GPIO | Sense, BOOT and RF GPIO | Schematic and pinout |
| --- | --- | --- | --- |
| `unexpectedmaker_feathers3` | 40 / LDO2 39, blue 13 | VBAT 2, light 4, VBUS 34, BOOT 0 | [P7 drawing](../schematics/schematic-feathers3_p7.pdf), [P8 drawing](../schematics/schematic-feathers3_p8.pdf), [pinout](../Pinout%20Cards/FeatherS3_Pin_Reference.png) |
| `unexpectedmaker_feathers3_p4` | 40 / LDO2 39, blue 13 | VBAT 2, light 4, VBUS 34, BOOT 0 | [P4 drawing](../schematics/schematic-feathers3_p4.pdf), [MicroPython pin definitions](../code/micropython/helper%20libraries/feathers3/feathers3.py) |
| `unexpectedmaker_feathers3_neo` | 40 and 49-pixel matrix on 16 / shared LDO2 39, blue 13 | VBAT 2, light 4, VBUS 15, BOOT 0 | [Schematic](../schematics/schematic-feathers3-neo.pdf), [pinout](../Pinout%20Cards/FeatherS3Neo_Pin_Reference.png), [shipping RGB configuration](../code/circuitpython/shipping%20files/feathers3_neo/feathers3neo.py) |
| `unexpectedmaker_feathers3d` | 40 / LDO2 39, blue 13 | Light 4, VBUS 34, BOOT 0, gauge ALERT 2, RF 41 | [Schematic](../series_d/schematics/schematic-feathers3d-p1.pdf), [pinout](../series_d/pinout_cards/feathers3d_pinout.jpg) |
| `unexpectedmaker_tinys3` | 18 / GPIO17 | VBAT 10, VBUS 33, BOOT 0 | [Schematic](../schematics/schematic-tinys3.pdf), [pinout](../Pinout%20Cards/TinyS3_Pin_Reference.png), [MicroPython pin definitions](../code/micropython/helper%20libraries/tinys3/tinys3.py) |
| `unexpectedmaker_tinys3d` | 18 / GPIO17 | VBUS 33, BOOT 0, gauge ALERT 10, RF 38 | [Schematic](../series_d/schematics/schematic-tinys3d-p1.pdf), [pinout](../series_d/pinout_cards/tinys3d_pinout.jpg) |
| `unexpectedmaker_pros3` | 18 / LDO2 17 | VBAT 10, VBUS 33, BOOT 0 | [Schematic](../schematics/schematic-pros3.pdf), [pinout](../Pinout%20Cards/ProS3_Pin_Reference.png), [MicroPython pin definitions](../code/micropython/helper%20libraries/pros3/pros3.py) |
| `unexpectedmaker_pros3d` | 18 / LDO2 17 | VBUS 33, BOOT 0, gauge ALERT 10, RF 11 | [Schematic](../series_d/schematics/schematic-pros3d-p1.pdf), [pinout](../series_d/pinout_cards/pros3d_pinout.jpg) |
| `unexpectedmaker_nanos3` | 41 (MTDI) / GPIO42 (MTMS) | Module exposes BOOT GPIO0 on a pad | [Schematic](../schematics/schematic-nanos3.pdf), [pinout](../Pinout%20Cards/NanoS3_Pin_Reference.png) |
| `unexpectedmaker_omgs3` | 35 / GPIO34 | VBUS 33, gauge ALERT 21, SPI on 4/6/5, BOOT pad on 0 | [Schematic](../schematics/schematic-omgs3.pdf), [pinout](../Pinout%20Cards/OMGS3_Pin_Reference.png) |
| `unexpectedmaker_edges3d` | — | Gauge ALERT 6, RF 38, BOOT pad on 0. I2C on the M.2 connector | [Schematic](../series_d/schematics/schematic-edges3d-p1.pdf), [pinout](../series_d/pinout_cards/edges3d_pinout.jpg) |

The FeatherS3 P4 drawing wires both STEMMA connectors to `i2c_main`. The FeatherS3 P7/P8 drawings and FeatherS3[D] wire vertical STEMMA to GPIO16 (SDA) and GPIO15 (SCL). On those profiles `i2c_stemma2` is available on demand. Initialize the board to turn on LDO2 through `rgb_led`, then acquire the bus with `esp_board_periph_ref_handle()`. Release the bus with `esp_board_periph_unref_handle()` and keep LDO2 enabled while using its connector. The main STEMMA connector uses LDO1.

The addressable pixels use the RMT `led_strip` device, with byte order from the shipping CircuitPython examples. The FeatherS3 Neo matrix is wired as a single chain of 49 SK1010 pixels. Its shipping helper uses the same NeoPixel interface for the matrix and WS2812B status pixel. BMGR exposes two LED strips that share LDO2. The application maps matrix coordinates to pixel indices. [Original examples](../code/circuitpython/shipping%20files/), [Series[D] examples](../series_d/code/circuitpython/).

`adc_sense` on FeatherS3 and FeatherS3 Neo samples VBAT (ADC1 CH1) and ambient light (ADC1 CH3) through a single continuous ADC handle. Start sampling through `periph_adc_handle_t.continuous` and use the channel identifiers to identify each sample. The original TinyS3 and ProS3 expose `adc_vbat` (ADC1 CH9) as a one-shot ADC. FeatherS3[D] exposes `adc_ambient_light` (ADC1 CH3). Convert calibrated VBAT input voltage to battery voltage using the 442 kΩ / 160 kΩ divider shown in the schematics.

### MAX17048 fuel gauge

The `fuel_gauge` device is available on these boards.

- `unexpectedmaker_feathers3d`
- `unexpectedmaker_tinys3d`
- `unexpectedmaker_pros3d`
- `unexpectedmaker_omgs3`
- `unexpectedmaker_edges3d`

The MAX17048 driver uses ESP-IDF's native I2C master API. The gauge uses `i2c_main` at 7-bit address `0x36` and 100 kHz. After `esp_board_manager_init()`, retrieve the `fuel_gauge` device handle and use the public API in [`um_max17048.h`](components/um_max17048/include/um_max17048.h).

```c
#include <stddef.h>
#include "esp_board_manager.h"
#include "um_max17048.h"

esp_err_t read_battery(float *volts, float *percent)
{
    void *handle = NULL;
    esp_err_t ret = esp_board_manager_get_device_handle("fuel_gauge", &handle);
    if (ret != ESP_OK) {
        return ret;
    }
    um_max17048_handle_t gauge = handle;
    ret = um_max17048_get_cell_voltage(gauge, volts);
    if (ret != ESP_OK) {
        return ret;
    }
    return um_max17048_get_cell_percent(gauge, percent);
}
```

The API also supports signed charge rate in percent per hour, IC version, quick-start, alert threshold and status, and sleep control. BMGR owns the handle. Finish all gauge calls before deinitializing the device or board. Initialization registers the I2C device without transferring data, so it works with the gauge unpowered. Register reads or writes can fail until the gauge has power. `gpio_fuel_gauge_alert` exposes the active-low ALRT signal.

BMGR adds the `um_max17048` component as a public dependency when it generates `fuel_gauge`. Include `um_max17048.h` directly in your application in either board selection mode. To select a board with `-c`, declare `espressif/esp_board_manager` in `main/idf_component.yml` and pass the package's `boards` directory to BMGR.

```sh
idf.py bmgr -b unexpectedmaker_feathers3d -c /absolute/path/to/esp32s3/unexpectedmaker_boards/boards
```

### Flash and PSRAM defaults

| Profiles | QSPI flash | PSRAM | Source |
| --- | --- | --- | --- |
| FeatherS3 P4/P7/P8 | 16 MB | 8 MB Quad | W25Q128JVSIQ and LY68L6400SLIT1 in the flash and PSRAM blocks |
| FeatherS3[D], ProS3[D] | 16 MB | 8 MB Quad | W25Q128JVSIQ and external Quad wiring. [Vendor PSRAM table](https://help.unexpectedmaker.com/docs/coding/psram/) |
| FeatherS3 Neo, OMGS3 | 8 MB | 2 MB Quad | ESP32-S3-PICO-1-N8R2. [SiP datasheet](https://documentation.espressif.com/esp32-s3-pico-1_datasheet_en.pdf#page=9) |
| TinyS3, NanoS3 | 8 MB | 8 MB Quad | LY68L6400SLIT. [TinyS3 specifications](https://esp32s3.com/tinys3.html), [NanoS3 specifications](https://esp32s3.com/nanos3.html) |
| TinyS3[D] | 8 MB | 8 MB Quad | ESP32-S3FN8 and external Quad wiring. [Vendor specifications](https://esp32s3.com/tinys3d.html) |
| ProS3 | 4 MB | 8 MB Quad | The repository drawing specifies W25Q32FV and LY68L6400SLIT1. The product page lists 16 MB flash. The board defaults follow the drawing. [ProS3 specifications](https://esp32s3.com/pros3.html), [Winbond device guide](https://www.winbond.com/export/sites/winbond/product/files/SerialFlashProductSelectionGuide012517.pdf#page=2) |
| EdgeS3[D] | 8 MB | Application setting | The P1 drawing labels GPIO33–37 as used by Octal PSRAM. The product page lists 2 MB Quad PSRAM in its features and 2 MB / 8 MB in its comparison table. Select the ESP-IDF PSRAM mode for the installed SiP. [Vendor specifications](https://esp32s3.com/edges3d.html) |

### Hardware left to the application or carrier

- EdgeS3[D] exposes the FXL6408 through `i2c_main`, matching the scope of the vendor helper. An application can attach an FXL6408 driver to use XIO0–XIO7 on the M.2 connector. The EdgeS3[D] pinout leaves SPI assignment to the application or carrier.
- The original FeatherS3, ProS3 and TinyS3 u.FL versions share GPIO assignments with their respective onboard-antenna versions. Their pinout cards show the different antenna hardware. Only the Series[D] versions have a GPIO-controlled RF switch. [Pinout cards](../Pinout%20Cards/).
- The module profiles describe the NanoS3, OMGS3 and EdgeS3[D] modules. Their reference carriers add GPIO0 BOOT and EN/RESET switches. The NanoS3 carrier also has jumper-selectable sense circuits on GPIO10 and GPIO33. Model those carrier features in an application overlay. [NanoS3 carrier](../kicad/NanoS3%20Carrier/NanoS3_Carrier.kicad_sch), [OMGS3 carrier](../kicad/OMGS3%20Carrier/OMGS3_Carrier_R1.kicad_sch), [EdgeS3[D] carrier](../series_d/KiCAD/EdgeS3D_Carrier_P1/EdgeS3D_Carrier_P1.kicad_sch).
- RESET acts on the SoC `CHIP_PU` circuit. Power and charge indicators are wired in hardware. The reviewed circuits have no onboard SD socket or clocked APA102/DotStar LED. EdgeS3[D] also has no onboard RGB LED or VBUS sense GPIO.

## License metadata

The repository root has no `LICENSE` file or license declaration in its README. The upstream license files are scoped to helper code (MIT) and hardware drawings (CERN OHL v1.2). [Main helper code](../code/LICENSE), [Series[D] helper code](../series_d/code/LICENSE), [schematics](../schematics/LICENSE), [KiCad files](../kicad/LICENSE).

The MAX17048 driver and its board registration code are licensed under [MIT](https://spdx.org/licenses/MIT.html).
