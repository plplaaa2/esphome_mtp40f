# MTP40F CO₂ sensor for ESPHome

Read CO₂ concentration in ppm from an MTP40F module over UART. This external component was developed with AI assistance for a Tuya CO₂ monitor using the MTP40F. Check the module marking before using it with another monitor.

## Quick start

Add the following to your ESPHome device configuration. Merge any existing YAML sections. The example uses ESP32 pins and a 9600 baud UART. Check the pins and serial settings for your hardware. Connect the module's TX to the board's RX, its RX to the board's TX, and share ground.

```yaml
external_components:
  - source:
      type: git
      url: https://github.com/plplaaa2/esphome_mtp40f
      ref: main
      path: esphome/components
    components: [mtp40f]

uart:
  id: uart_mtp40f
  tx_pin: GPIO17
  rx_pin: GPIO16
  baud_rate: 9600

sensor:
  - platform: mtp40f
    id: mtp40f_component
    uart_id: uart_mtp40f
    co2:
      name: "CO₂"
    self_calibration: true
    warmup_time: 60s
    update_interval: 60s
```

The first reading arrives on a poll after warm-up. A warming-up warning is expected during this period. If reads keep failing afterwards, check the TX/RX connections, baud rate and whether the logger shares the same UART.

## Sensor settings

| Option | Default | Behavior |
| --- | --- | --- |
| `co2` | Required | Publishes CO₂ concentration in ppm. |
| `self_calibration` | `true` | Enables or disables automatic baseline calibration at each boot. |
| `warmup_time` | `60s` | Delays readings after startup. |
| `update_interval` | `60s` | Sets the polling interval. The driver skips reads less than two seconds apart. |
| `external_air_pressure` | Unset | Uses an existing pressure sensor ID to update the module's reference in hPa. |
| `air_pressure_reference` | Unset | Reports the reference stored on the module in hPa. |

### Pressure compensation

To supply local pressure and monitor the reference, add these lines under the same `platform: mtp40f` entry, aligned with `co2`. Replace `local_pressure` with a sensor ID that reports hPa. The driver accepts updates strictly between 700 and 1100 hPa and drops the fractional part. To read the stored reference alone, omit `external_air_pressure`.

```yaml
    external_air_pressure: local_pressure
    air_pressure_reference:
      name: "MTP40F Pressure Reference"
```

### Calibration controls

**Automatic calibration switch** — Use the switch to change automatic baseline calibration until the next reboot. At every boot, the component sends the YAML setting (`self_calibration`, default `true`).

At startup and after each toggle, the switch publishes the requested state only after receiving a reply with a valid checksum. If the command times out or the checksum fails, the component leaves the last published state unchanged. It does not independently read back the module's setting.

**400 ppm calibration button** — The button sends a one-time command. Pressing it does not confirm that calibration has finished. Only press it when the sensor has stabilized in a known 400 ppm reference environment. Calibrating in occupied indoor air can skew subsequent readings.

```yaml
switch:
  - platform: mtp40f
    name: "MTP40F Self Calibration"
    mtp40f_id: mtp40f_component

button:
  - platform: template
    name: "MTP40F Calibrate at 400 ppm"
    on_press:
      - mtp40f.calibrate_400ppm: mtp40f_component
```

## References

The protocol examples below may differ from the behavior of the module used to develop this component.

[Module photo](https://github.com/user-attachments/assets/4f413618-9613-429e-9ac8-0ac42dc5b43b) · [Datasheet](https://robu.in/wp-content/uploads/2024/01/DataSheet-5.pdf) · [Basic protocol](basicprotocol.png) · [Command examples](guide.png)

## License

C++ runtime files are licensed under GPLv3. Python and other files are licensed under MIT. See [LICENSE.txt](LICENSE.txt) for both license texts and copyright notices.
