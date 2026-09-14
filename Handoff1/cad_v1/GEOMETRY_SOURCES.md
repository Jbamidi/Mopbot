# Component geometry sources

| CAD part | Basis / limitation | Source |
|---|---|---|
| Motor_Right | Manufacturer 75/99:1 encoder model. | https://www.pololu.com/product/4866 |
| Bracket_Right | Pololu supplied bracket and M3 motor screws. | https://www.pololu.com/product/2676 |
| Hub_Right |  | https://www.pololu.com/product/1997 |
| Wheel_Right | Wheel hub recess faces inward. Verify shaft insertion during dry fit. | https://www.pololu.com/product/1425 |
| Caster_953 |  | https://www.pololu.com/product/953 |
| Battery_Tenergy_31013 | Published envelope; leads routed out of cradle. | https://power.tenergy.com/at-tenergy-li-ion-11-1v-2600mah-rechargeable-battery-pack-w-pcb-3s1p-28-86wh-5a-rate/ |
| Pump_Adafruit_1150_ENVELOPE | 72 mm length, 27 mm motor; head shape is a conservative envelope, measure actual head and tube exits. | https://www.adafruit.com/product/1150 |
| Tank_DUBRO_408_ENVELOPE | Published outer dimensions; stopper and cap represented within envelope, verify fittings and removal path. | https://www.dubro.com/products/fuel-tanks |
| EStop_A165E_S_02_ENVELOPE | Mechanical envelope only. Electrical correction: supplier minimum load is 5 V / 150 mA; earlier direct 3.3 V logic-loop suggestion must be revised. | https://files.omron.eu/downloads/latest/datasheet/en/a165e_emergency_stop_switch_(16mm_dia.)_datasheet_en.pdf |
| Start_1504_ENVELOPE |  | https://www.adafruit.com/product/1504 |
| Master_S1A_ENVELOPE |  | https://www.digikey.com/en/products/detail/nkk-switches/S1A/1049381 |
| Controller_PCB_MECHANICAL_ONLY | 120 x 85 mm mechanical placeholder; four 3.2 mm holes on 110 x 75 mm rectangle. No routing or electrical validation. |  |
| STM32_PA0091 | Board envelope / simplified components; connector access allowance required. | https://www.chipquik.com/store/product_info.php?products_id=2210102 |
| MCP23017_5346 | Board envelope / simplified components; connector access allowance required. | https://www.adafruit.com/product/5346 |
| Buck_5V_4739 | Board envelope / simplified components; connector access allowance required. | https://github.com/adafruit/Adafruit-MPM3610-PCB |
| DRV8876_4036_1 | Manufacturer STEP. | https://www.pololu.com/product/4036 |
| Encoder_interface_and_safety_logic | Board envelope / simplified components; connector access allowance required. | Prior schematic proposal |
| Motor_bulk_capacitor_1 | 470 uF envelope; verify selected capacitor height. |  |
| IMU_LSM6DSOX_4438 | Board envelope / simplified components; connector access allowance required. | https://www.adafruit.com/product/4438 |
| ToF_2490_1 |  | https://www.pololu.com/product/2490 |
| Cliff_QTR4201_1 | Lowest sensor envelope at 5 mm above floor. | https://www.pololu.com/product/4201 |
| Microfiber_pad | Cloth thickness/compression approximate. |  |
| Bumper_switch_Left | SS-01GL2 simplified envelope and illustrative preloaded lever pose; 19.8 x 10.2 x 6.4 body, 9.5 mm mounting pitch. Physical calibration required. | https://omronfs.omron.com/en_US/ecb/products/pdf/en-ss.pdf |
