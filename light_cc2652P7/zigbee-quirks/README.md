# Achdjian Electronics ZLightP7 - Zigbee Quirks

Custom quirks for Home Assistant ZHA integration exposing LD2410 radar sensor attributes.

**Generated:** 2026-01-09
**Source:** Application/zcl_data.c
**Total Custom Attributes:** 25

## Installation

### Option 1: Custom Quirks Directory (Recommended)

1. **Create custom quirks directory:**
   ```bash
   mkdir -p /config/custom_zha_quirks
   ```

2. **Copy the quirks file:**
   ```bash
   # Copy achdjian_zlightp7.py to Home Assistant
   cp achdjian_zlightp7.py /config/custom_zha_quirks/
   ```

3. **Edit `configuration.yaml`:**
   ```yaml
   zha:
     custom_quirks_path: /config/custom_zha_quirks/
   ```

4. **Restart Home Assistant**

5. **Remove and re-pair the device** (required to apply quirks)

### Option 2: Contribute to zha-device-handlers

You can contribute this quirk to the official repository:
- Fork: https://github.com/zigpy/zha-device-handlers
- Add file to `zhaquirks/achdjian/`
- Create a pull request

## Exposed Attributes

### Cluster: OccupancySensing (Cluster ID: 0x0406 / 1030)

#### Custom Manufacturer Attributes

| Attr ID | Name | Type | Access | Description |
|---------|------|------|--------|-------------|
| 0x8000 | `moving_distance` | uint16 | READ | Moving target distance (cm) |
| 0x8001 | `stationary_distance` | uint16 | READ | Stationary target distance (cm) |
| 0x8002 | `moving_energy` | uint8 | READ | Moving target energy (0-100) |
| 0x8003 | `stationary_energy` | uint8 | READ | Stationary target energy (0-100) |
| 0x8010 | `max_motion_gate` | uint8 | READ/WRITE | Max motion gate (2-8) |
| 0x8011 | `max_static_gate` | uint8 | READ/WRITE | Max static gate (2-8) |
| 0x8012 | `no_people_duration` | uint16 | READ/WRITE | No-people duration (seconds) |
| 0x8020 | `gate0_motion_sensitivity` | uint8 | READ/WRITE | Gate 0 motion sensitivity (0-100%) |
| 0x8021 | `gate0_static_sensitivity` | uint8 | READ/WRITE | Gate 0 static sensitivity (0-100%) |
| 0x8022 | `gate1_motion_sensitivity` | uint8 | READ/WRITE | Gate 1 motion sensitivity (0-100%) |
| 0x8023 | `gate1_static_sensitivity` | uint8 | READ/WRITE | Gate 1 static sensitivity (0-100%) |
| 0x8024 | `gate2_motion_sensitivity` | uint8 | READ/WRITE | Gate 2 motion sensitivity (0-100%) |
| 0x8025 | `gate2_static_sensitivity` | uint8 | READ/WRITE | Gate 2 static sensitivity (0-100%) |
| 0x8026 | `gate3_motion_sensitivity` | uint8 | READ/WRITE | Gate 3 motion sensitivity (0-100%) |
| 0x8027 | `gate3_static_sensitivity` | uint8 | READ/WRITE | Gate 3 static sensitivity (0-100%) |
| 0x8028 | `gate4_motion_sensitivity` | uint8 | READ/WRITE | Gate 4 motion sensitivity (0-100%) |
| 0x8029 | `gate4_static_sensitivity` | uint8 | READ/WRITE | Gate 4 static sensitivity (0-100%) |
| 0x802A | `gate5_motion_sensitivity` | uint8 | READ/WRITE | Gate 5 motion sensitivity (0-100%) |
| 0x802B | `gate5_static_sensitivity` | uint8 | READ/WRITE | Gate 5 static sensitivity (0-100%) |
| 0x802C | `gate6_motion_sensitivity` | uint8 | READ/WRITE | Gate 6 motion sensitivity (0-100%) |
| 0x802D | `gate6_static_sensitivity` | uint8 | READ/WRITE | Gate 6 static sensitivity (0-100%) |
| 0x802E | `gate7_motion_sensitivity` | uint8 | READ/WRITE | Gate 7 motion sensitivity (0-100%) |
| 0x802F | `gate7_static_sensitivity` | uint8 | READ/WRITE | Gate 7 static sensitivity (0-100%) |
| 0x8030 | `gate8_motion_sensitivity` | uint8 | READ/WRITE | Gate 8 motion sensitivity (0-100%) |
| 0x8031 | `gate8_static_sensitivity` | uint8 | READ/WRITE | Gate 8 static sensitivity (0-100%) |

## Home Assistant Integration

This quirk automatically creates Home Assistant entities using the QuirkBuilder v2 API:

### Sensor Entities (Read-Only)
- **Moving Distance** - Distance to moving target in cm
- **Stationary Distance** - Distance to stationary target in cm
- **Moving Energy** - Energy level of moving target (%)
- **Stationary Energy** - Energy level of stationary target (%)

### Number Entities (Configuration)
- **Max Motion Gate** - Maximum motion detection gate (2-8)
- **Max Static Gate** - Maximum static detection gate (2-8)
- **No People Duration** - Delay before "no person" report (seconds)
- **Gate 0-8 Motion Sensitivity** - Sensitivity for each distance gate (0-100%)
- **Gate 0-8 Static Sensitivity** - Static sensitivity for each distance gate (0-100%)

All entities will be automatically discovered and appear in Home Assistant after pairing!

## Manual Attribute Access

### Reading Attributes

If you need to manually read attributes using the `zha.read_attribute` service:

```yaml
service: zha.read_attribute
data:
  ieee: "xx:xx:xx:xx:xx:xx:xx:xx"  # Your device IEEE address
  endpoint_id: 8
  cluster_id: 1030  # 0x0406 (OccupancySensing)
  attribute: 0x8000  # Example: moving_distance
```

### Writing Attributes

For configuration attributes, use `zha.write_attribute`:

```yaml
service: zha.write_attribute
data:
  ieee: "xx:xx:xx:xx:xx:xx:xx:xx"
  endpoint_id: 8
  cluster_id: 1030
  attribute: 0x8010  # Example: max_motion_gate
  value: 8
```

## LD2410 Sensor Notes

This quirk exposes all LD2410C radar sensor configuration parameters:

- **Gates 0-8** represent distance zones (each gate ~0.75m, total ~6m range)
- **Sensitivity values** range from 0-100 (higher = more sensitive)
- **Energy values** indicate detection strength (0-100)
- Gates 0-1 static sensitivity cannot be configured (hardware limitation)

For optimal performance:
1. Start with default sensitivity values
2. Adjust per-gate sensitivity based on your environment
3. Use `max_motion_gate` and `max_static_gate` to limit detection range
4. Tune `no_people_duration` to prevent false "occupied" states

## Debugging

### Verify Quirk is Loaded

Check Home Assistant logs for:
```
Successfully loaded custom quirk for Achdjian Electronics ZLightP7
```

### Check Device Signature

In ZHA integration, navigate to:
**Configuration → Devices → Your Device → Zigbee Device Signature**

Verify that:
- Manufacturer: `Achdjian Electronics`
- Model: `ZLightP7`
- Endpoint 8 shows `CustomOccupancySensing` cluster

### Enable Debug Logging

Add to `configuration.yaml`:
```yaml
logger:
  default: info
  logs:
    zhaquirks: debug
    zigpy: debug
    zigpy.zcl: debug
```

### Common Issues

**Quirk not loading:**
- Ensure file is in correct directory
- Check `configuration.yaml` syntax
- Restart Home Assistant completely
- Verify device was removed and re-paired after installing quirk

**Entities not appearing:**
- Check ZHA integration device page
- Look for custom entities in Developer Tools → States
- Enable debug logging to see quirk registration

**Attributes not updating:**
- Verify BDB reporting is configured on device
- Check ZHA event logs for attribute reports
- Try manually reading attribute to verify connectivity

## Cluster IDs Reference

Common cluster IDs for manual service calls:

| Cluster Name | Cluster ID (Hex) | Cluster ID (Dec) |
|--------------|------------------|------------------|
| Basic | 0x0000 | 0 |
| Identify | 0x0003 | 3 |
| Groups | 0x0004 | 4 |
| Scenes | 0x0005 | 5 |
| OnOff | 0x0006 | 6 |
| Level Control | 0x0008 | 8 |
| Occupancy Sensing | 0x0406 | 1030 |

## Support

For issues or questions:
- Home Assistant Community: https://community.home-assistant.io/c/configuration/zigbee2mqtt-zha
- zigpy Issues: https://github.com/zigpy/zigpy/issues
- zha-device-handlers: https://github.com/zigpy/zha-device-handlers

## License

This quirk follows the same license as zha-device-handlers (GPL-3.0).

---

*Generated by [generate_quirks](https://github.com/anthropics/claude-code) skill*
