# Controls reference

**Generated from the plugin. Do not edit by hand.** It is regenerated when someone runs this, not on every build, so it can be behind the code:

```bash
scripts/run-in-container.sh ./build-linux/Tests "[.write-controls-doc]"
```

How the signal path works: [ARCHITECTURE.md](ARCHITECTURE.md). Default MIDI CCs: the capsule's `midi-map.json` (`source/capsules/<name>/midi-map.json`).

## Every parameter

| Control | Id | Type | Range | Default |
|---|---|---|---|---|
| Position | `position_1` | Knob | 0 to 100 % | 0 % |
| Input | `input_level` | Knob | -24 to 12 dB | 0 dB |
| Size | `size_1` | Knob | 0 to 100 % | 100 % |
| Pitch | `pitch_1` | Knob | -24 to 24 st | 0 st |
| Speed | `speed_1` | Knob | -2 to 2 x | 1 x |
| Grain | `grain_1` | Knob | 0 to 0.5 s | 0 s |
| Pan | `pan_1` | Knob | -1 to 1 | 0 |
| FX Send | `send_1` | Knob | 0 to 100 % | 0 % |
| Gain | `gain_1` | Knob | 0 to 36 dB | 0 dB |
| Window Level | `level_1` | Knob | 0 to 100 % | 100 % |
| Off slices | `off_1` | Knob | 0 to 65535 | 0 |
| Slice Chance | `lock_chance` | Knob | 0 to 100 % | 100 % |
| Slice Pitch | `lock_pitch` | Knob | -24 to 24 st | 0 st |
| Slice Level | `lock_level` | Knob | 0 to 100 % | 100 % |
| Slice FX Send | `lock_send` | Knob | 0 to 100 % | 0 % |
| Slice Pitch Vary | `lock_vpitch` | Knob | 0 to 12 | 0 |
| Slice Level Vary | `lock_vlevel` | Knob | 0 to 1 | 0 |
| Slice Retrig Vary | `lock_vretrig` | Knob | 0 to 1 | 0 |
| Slice Nudge Vary | `lock_vnudge` | Knob | 0 to 0.3 | 0 |
| Slice Send Vary | `lock_vsend` | Knob | 0 to 1 | 0 |
| Slice Rev Vary | `lock_vrev` | Knob | 0 to 1 | 0 |
| Slice Nudge | `lock_nudge` | Knob | -0.5 to 0.5 | 0 |
| Slice 1 Chance | `lock_0_chance` | Knob | 0 to 1 | 1 |
| Slice 1 Pitch | `lock_0_pitch` | Knob | -24 to 24 | 0 |
| Slice 1 Level | `lock_0_level` | Knob | 0 to 1 | 1 |
| Slice 1 Rev | `lock_0_rev` | Knob | 0 to 1 | 0 |
| Slice 1 Retrig | `lock_0_retrig` | Knob | 1 to 8 | 1 |
| Slice 1 Nudge | `lock_0_nudge` | Knob | -0.5 to 0.5 | 0 |
| Slice 1 FX Send | `lock_0_send` | Knob | 0 to 1 | 0 |
| Slice 1 Pitch Vary | `lock_0_vpitch` | Knob | 0 to 12 | 0 |
| Slice 1 Level Vary | `lock_0_vlevel` | Knob | 0 to 1 | 0 |
| Slice 1 Retrig Vary | `lock_0_vretrig` | Knob | 0 to 1 | 0 |
| Slice 1 Nudge Vary | `lock_0_vnudge` | Knob | 0 to 0.3 | 0 |
| Slice 1 Send Vary | `lock_0_vsend` | Knob | 0 to 1 | 0 |
| Slice 1 Rev Vary | `lock_0_vrev` | Knob | 0 to 1 | 0 |
| Slice 2 Chance | `lock_1_chance` | Knob | 0 to 1 | 1 |
| Slice 2 Pitch | `lock_1_pitch` | Knob | -24 to 24 | 0 |
| Slice 2 Level | `lock_1_level` | Knob | 0 to 1 | 1 |
| Slice 2 Rev | `lock_1_rev` | Knob | 0 to 1 | 0 |
| Slice 2 Retrig | `lock_1_retrig` | Knob | 1 to 8 | 1 |
| Slice 2 Nudge | `lock_1_nudge` | Knob | -0.5 to 0.5 | 0 |
| Slice 2 FX Send | `lock_1_send` | Knob | 0 to 1 | 0 |
| Slice 2 Pitch Vary | `lock_1_vpitch` | Knob | 0 to 12 | 0 |
| Slice 2 Level Vary | `lock_1_vlevel` | Knob | 0 to 1 | 0 |
| Slice 2 Retrig Vary | `lock_1_vretrig` | Knob | 0 to 1 | 0 |
| Slice 2 Nudge Vary | `lock_1_vnudge` | Knob | 0 to 0.3 | 0 |
| Slice 2 Send Vary | `lock_1_vsend` | Knob | 0 to 1 | 0 |
| Slice 2 Rev Vary | `lock_1_vrev` | Knob | 0 to 1 | 0 |
| Slice 3 Chance | `lock_2_chance` | Knob | 0 to 1 | 1 |
| Slice 3 Pitch | `lock_2_pitch` | Knob | -24 to 24 | 0 |
| Slice 3 Level | `lock_2_level` | Knob | 0 to 1 | 1 |
| Slice 3 Rev | `lock_2_rev` | Knob | 0 to 1 | 0 |
| Slice 3 Retrig | `lock_2_retrig` | Knob | 1 to 8 | 1 |
| Slice 3 Nudge | `lock_2_nudge` | Knob | -0.5 to 0.5 | 0 |
| Slice 3 FX Send | `lock_2_send` | Knob | 0 to 1 | 0 |
| Slice 3 Pitch Vary | `lock_2_vpitch` | Knob | 0 to 12 | 0 |
| Slice 3 Level Vary | `lock_2_vlevel` | Knob | 0 to 1 | 0 |
| Slice 3 Retrig Vary | `lock_2_vretrig` | Knob | 0 to 1 | 0 |
| Slice 3 Nudge Vary | `lock_2_vnudge` | Knob | 0 to 0.3 | 0 |
| Slice 3 Send Vary | `lock_2_vsend` | Knob | 0 to 1 | 0 |
| Slice 3 Rev Vary | `lock_2_vrev` | Knob | 0 to 1 | 0 |
| Slice 4 Chance | `lock_3_chance` | Knob | 0 to 1 | 1 |
| Slice 4 Pitch | `lock_3_pitch` | Knob | -24 to 24 | 0 |
| Slice 4 Level | `lock_3_level` | Knob | 0 to 1 | 1 |
| Slice 4 Rev | `lock_3_rev` | Knob | 0 to 1 | 0 |
| Slice 4 Retrig | `lock_3_retrig` | Knob | 1 to 8 | 1 |
| Slice 4 Nudge | `lock_3_nudge` | Knob | -0.5 to 0.5 | 0 |
| Slice 4 FX Send | `lock_3_send` | Knob | 0 to 1 | 0 |
| Slice 4 Pitch Vary | `lock_3_vpitch` | Knob | 0 to 12 | 0 |
| Slice 4 Level Vary | `lock_3_vlevel` | Knob | 0 to 1 | 0 |
| Slice 4 Retrig Vary | `lock_3_vretrig` | Knob | 0 to 1 | 0 |
| Slice 4 Nudge Vary | `lock_3_vnudge` | Knob | 0 to 0.3 | 0 |
| Slice 4 Send Vary | `lock_3_vsend` | Knob | 0 to 1 | 0 |
| Slice 4 Rev Vary | `lock_3_vrev` | Knob | 0 to 1 | 0 |
| Slice 5 Chance | `lock_4_chance` | Knob | 0 to 1 | 1 |
| Slice 5 Pitch | `lock_4_pitch` | Knob | -24 to 24 | 0 |
| Slice 5 Level | `lock_4_level` | Knob | 0 to 1 | 1 |
| Slice 5 Rev | `lock_4_rev` | Knob | 0 to 1 | 0 |
| Slice 5 Retrig | `lock_4_retrig` | Knob | 1 to 8 | 1 |
| Slice 5 Nudge | `lock_4_nudge` | Knob | -0.5 to 0.5 | 0 |
| Slice 5 FX Send | `lock_4_send` | Knob | 0 to 1 | 0 |
| Slice 5 Pitch Vary | `lock_4_vpitch` | Knob | 0 to 12 | 0 |
| Slice 5 Level Vary | `lock_4_vlevel` | Knob | 0 to 1 | 0 |
| Slice 5 Retrig Vary | `lock_4_vretrig` | Knob | 0 to 1 | 0 |
| Slice 5 Nudge Vary | `lock_4_vnudge` | Knob | 0 to 0.3 | 0 |
| Slice 5 Send Vary | `lock_4_vsend` | Knob | 0 to 1 | 0 |
| Slice 5 Rev Vary | `lock_4_vrev` | Knob | 0 to 1 | 0 |
| Slice 6 Chance | `lock_5_chance` | Knob | 0 to 1 | 1 |
| Slice 6 Pitch | `lock_5_pitch` | Knob | -24 to 24 | 0 |
| Slice 6 Level | `lock_5_level` | Knob | 0 to 1 | 1 |
| Slice 6 Rev | `lock_5_rev` | Knob | 0 to 1 | 0 |
| Slice 6 Retrig | `lock_5_retrig` | Knob | 1 to 8 | 1 |
| Slice 6 Nudge | `lock_5_nudge` | Knob | -0.5 to 0.5 | 0 |
| Slice 6 FX Send | `lock_5_send` | Knob | 0 to 1 | 0 |
| Slice 6 Pitch Vary | `lock_5_vpitch` | Knob | 0 to 12 | 0 |
| Slice 6 Level Vary | `lock_5_vlevel` | Knob | 0 to 1 | 0 |
| Slice 6 Retrig Vary | `lock_5_vretrig` | Knob | 0 to 1 | 0 |
| Slice 6 Nudge Vary | `lock_5_vnudge` | Knob | 0 to 0.3 | 0 |
| Slice 6 Send Vary | `lock_5_vsend` | Knob | 0 to 1 | 0 |
| Slice 6 Rev Vary | `lock_5_vrev` | Knob | 0 to 1 | 0 |
| Slice 7 Chance | `lock_6_chance` | Knob | 0 to 1 | 1 |
| Slice 7 Pitch | `lock_6_pitch` | Knob | -24 to 24 | 0 |
| Slice 7 Level | `lock_6_level` | Knob | 0 to 1 | 1 |
| Slice 7 Rev | `lock_6_rev` | Knob | 0 to 1 | 0 |
| Slice 7 Retrig | `lock_6_retrig` | Knob | 1 to 8 | 1 |
| Slice 7 Nudge | `lock_6_nudge` | Knob | -0.5 to 0.5 | 0 |
| Slice 7 FX Send | `lock_6_send` | Knob | 0 to 1 | 0 |
| Slice 7 Pitch Vary | `lock_6_vpitch` | Knob | 0 to 12 | 0 |
| Slice 7 Level Vary | `lock_6_vlevel` | Knob | 0 to 1 | 0 |
| Slice 7 Retrig Vary | `lock_6_vretrig` | Knob | 0 to 1 | 0 |
| Slice 7 Nudge Vary | `lock_6_vnudge` | Knob | 0 to 0.3 | 0 |
| Slice 7 Send Vary | `lock_6_vsend` | Knob | 0 to 1 | 0 |
| Slice 7 Rev Vary | `lock_6_vrev` | Knob | 0 to 1 | 0 |
| Slice 8 Chance | `lock_7_chance` | Knob | 0 to 1 | 1 |
| Slice 8 Pitch | `lock_7_pitch` | Knob | -24 to 24 | 0 |
| Slice 8 Level | `lock_7_level` | Knob | 0 to 1 | 1 |
| Slice 8 Rev | `lock_7_rev` | Knob | 0 to 1 | 0 |
| Slice 8 Retrig | `lock_7_retrig` | Knob | 1 to 8 | 1 |
| Slice 8 Nudge | `lock_7_nudge` | Knob | -0.5 to 0.5 | 0 |
| Slice 8 FX Send | `lock_7_send` | Knob | 0 to 1 | 0 |
| Slice 8 Pitch Vary | `lock_7_vpitch` | Knob | 0 to 12 | 0 |
| Slice 8 Level Vary | `lock_7_vlevel` | Knob | 0 to 1 | 0 |
| Slice 8 Retrig Vary | `lock_7_vretrig` | Knob | 0 to 1 | 0 |
| Slice 8 Nudge Vary | `lock_7_vnudge` | Knob | 0 to 0.3 | 0 |
| Slice 8 Send Vary | `lock_7_vsend` | Knob | 0 to 1 | 0 |
| Slice 8 Rev Vary | `lock_7_vrev` | Knob | 0 to 1 | 0 |
| Slice 9 Chance | `lock_8_chance` | Knob | 0 to 1 | 1 |
| Slice 9 Pitch | `lock_8_pitch` | Knob | -24 to 24 | 0 |
| Slice 9 Level | `lock_8_level` | Knob | 0 to 1 | 1 |
| Slice 9 Rev | `lock_8_rev` | Knob | 0 to 1 | 0 |
| Slice 9 Retrig | `lock_8_retrig` | Knob | 1 to 8 | 1 |
| Slice 9 Nudge | `lock_8_nudge` | Knob | -0.5 to 0.5 | 0 |
| Slice 9 FX Send | `lock_8_send` | Knob | 0 to 1 | 0 |
| Slice 9 Pitch Vary | `lock_8_vpitch` | Knob | 0 to 12 | 0 |
| Slice 9 Level Vary | `lock_8_vlevel` | Knob | 0 to 1 | 0 |
| Slice 9 Retrig Vary | `lock_8_vretrig` | Knob | 0 to 1 | 0 |
| Slice 9 Nudge Vary | `lock_8_vnudge` | Knob | 0 to 0.3 | 0 |
| Slice 9 Send Vary | `lock_8_vsend` | Knob | 0 to 1 | 0 |
| Slice 9 Rev Vary | `lock_8_vrev` | Knob | 0 to 1 | 0 |
| Slice 10 Chance | `lock_9_chance` | Knob | 0 to 1 | 1 |
| Slice 10 Pitch | `lock_9_pitch` | Knob | -24 to 24 | 0 |
| Slice 10 Level | `lock_9_level` | Knob | 0 to 1 | 1 |
| Slice 10 Rev | `lock_9_rev` | Knob | 0 to 1 | 0 |
| Slice 10 Retrig | `lock_9_retrig` | Knob | 1 to 8 | 1 |
| Slice 10 Nudge | `lock_9_nudge` | Knob | -0.5 to 0.5 | 0 |
| Slice 10 FX Send | `lock_9_send` | Knob | 0 to 1 | 0 |
| Slice 10 Pitch Vary | `lock_9_vpitch` | Knob | 0 to 12 | 0 |
| Slice 10 Level Vary | `lock_9_vlevel` | Knob | 0 to 1 | 0 |
| Slice 10 Retrig Vary | `lock_9_vretrig` | Knob | 0 to 1 | 0 |
| Slice 10 Nudge Vary | `lock_9_vnudge` | Knob | 0 to 0.3 | 0 |
| Slice 10 Send Vary | `lock_9_vsend` | Knob | 0 to 1 | 0 |
| Slice 10 Rev Vary | `lock_9_vrev` | Knob | 0 to 1 | 0 |
| Slice 11 Chance | `lock_10_chance` | Knob | 0 to 1 | 1 |
| Slice 11 Pitch | `lock_10_pitch` | Knob | -24 to 24 | 0 |
| Slice 11 Level | `lock_10_level` | Knob | 0 to 1 | 1 |
| Slice 11 Rev | `lock_10_rev` | Knob | 0 to 1 | 0 |
| Slice 11 Retrig | `lock_10_retrig` | Knob | 1 to 8 | 1 |
| Slice 11 Nudge | `lock_10_nudge` | Knob | -0.5 to 0.5 | 0 |
| Slice 11 FX Send | `lock_10_send` | Knob | 0 to 1 | 0 |
| Slice 11 Pitch Vary | `lock_10_vpitch` | Knob | 0 to 12 | 0 |
| Slice 11 Level Vary | `lock_10_vlevel` | Knob | 0 to 1 | 0 |
| Slice 11 Retrig Vary | `lock_10_vretrig` | Knob | 0 to 1 | 0 |
| Slice 11 Nudge Vary | `lock_10_vnudge` | Knob | 0 to 0.3 | 0 |
| Slice 11 Send Vary | `lock_10_vsend` | Knob | 0 to 1 | 0 |
| Slice 11 Rev Vary | `lock_10_vrev` | Knob | 0 to 1 | 0 |
| Slice 12 Chance | `lock_11_chance` | Knob | 0 to 1 | 1 |
| Slice 12 Pitch | `lock_11_pitch` | Knob | -24 to 24 | 0 |
| Slice 12 Level | `lock_11_level` | Knob | 0 to 1 | 1 |
| Slice 12 Rev | `lock_11_rev` | Knob | 0 to 1 | 0 |
| Slice 12 Retrig | `lock_11_retrig` | Knob | 1 to 8 | 1 |
| Slice 12 Nudge | `lock_11_nudge` | Knob | -0.5 to 0.5 | 0 |
| Slice 12 FX Send | `lock_11_send` | Knob | 0 to 1 | 0 |
| Slice 12 Pitch Vary | `lock_11_vpitch` | Knob | 0 to 12 | 0 |
| Slice 12 Level Vary | `lock_11_vlevel` | Knob | 0 to 1 | 0 |
| Slice 12 Retrig Vary | `lock_11_vretrig` | Knob | 0 to 1 | 0 |
| Slice 12 Nudge Vary | `lock_11_vnudge` | Knob | 0 to 0.3 | 0 |
| Slice 12 Send Vary | `lock_11_vsend` | Knob | 0 to 1 | 0 |
| Slice 12 Rev Vary | `lock_11_vrev` | Knob | 0 to 1 | 0 |
| Slice 13 Chance | `lock_12_chance` | Knob | 0 to 1 | 1 |
| Slice 13 Pitch | `lock_12_pitch` | Knob | -24 to 24 | 0 |
| Slice 13 Level | `lock_12_level` | Knob | 0 to 1 | 1 |
| Slice 13 Rev | `lock_12_rev` | Knob | 0 to 1 | 0 |
| Slice 13 Retrig | `lock_12_retrig` | Knob | 1 to 8 | 1 |
| Slice 13 Nudge | `lock_12_nudge` | Knob | -0.5 to 0.5 | 0 |
| Slice 13 FX Send | `lock_12_send` | Knob | 0 to 1 | 0 |
| Slice 13 Pitch Vary | `lock_12_vpitch` | Knob | 0 to 12 | 0 |
| Slice 13 Level Vary | `lock_12_vlevel` | Knob | 0 to 1 | 0 |
| Slice 13 Retrig Vary | `lock_12_vretrig` | Knob | 0 to 1 | 0 |
| Slice 13 Nudge Vary | `lock_12_vnudge` | Knob | 0 to 0.3 | 0 |
| Slice 13 Send Vary | `lock_12_vsend` | Knob | 0 to 1 | 0 |
| Slice 13 Rev Vary | `lock_12_vrev` | Knob | 0 to 1 | 0 |
| Slice 14 Chance | `lock_13_chance` | Knob | 0 to 1 | 1 |
| Slice 14 Pitch | `lock_13_pitch` | Knob | -24 to 24 | 0 |
| Slice 14 Level | `lock_13_level` | Knob | 0 to 1 | 1 |
| Slice 14 Rev | `lock_13_rev` | Knob | 0 to 1 | 0 |
| Slice 14 Retrig | `lock_13_retrig` | Knob | 1 to 8 | 1 |
| Slice 14 Nudge | `lock_13_nudge` | Knob | -0.5 to 0.5 | 0 |
| Slice 14 FX Send | `lock_13_send` | Knob | 0 to 1 | 0 |
| Slice 14 Pitch Vary | `lock_13_vpitch` | Knob | 0 to 12 | 0 |
| Slice 14 Level Vary | `lock_13_vlevel` | Knob | 0 to 1 | 0 |
| Slice 14 Retrig Vary | `lock_13_vretrig` | Knob | 0 to 1 | 0 |
| Slice 14 Nudge Vary | `lock_13_vnudge` | Knob | 0 to 0.3 | 0 |
| Slice 14 Send Vary | `lock_13_vsend` | Knob | 0 to 1 | 0 |
| Slice 14 Rev Vary | `lock_13_vrev` | Knob | 0 to 1 | 0 |
| Slice 15 Chance | `lock_14_chance` | Knob | 0 to 1 | 1 |
| Slice 15 Pitch | `lock_14_pitch` | Knob | -24 to 24 | 0 |
| Slice 15 Level | `lock_14_level` | Knob | 0 to 1 | 1 |
| Slice 15 Rev | `lock_14_rev` | Knob | 0 to 1 | 0 |
| Slice 15 Retrig | `lock_14_retrig` | Knob | 1 to 8 | 1 |
| Slice 15 Nudge | `lock_14_nudge` | Knob | -0.5 to 0.5 | 0 |
| Slice 15 FX Send | `lock_14_send` | Knob | 0 to 1 | 0 |
| Slice 15 Pitch Vary | `lock_14_vpitch` | Knob | 0 to 12 | 0 |
| Slice 15 Level Vary | `lock_14_vlevel` | Knob | 0 to 1 | 0 |
| Slice 15 Retrig Vary | `lock_14_vretrig` | Knob | 0 to 1 | 0 |
| Slice 15 Nudge Vary | `lock_14_vnudge` | Knob | 0 to 0.3 | 0 |
| Slice 15 Send Vary | `lock_14_vsend` | Knob | 0 to 1 | 0 |
| Slice 15 Rev Vary | `lock_14_vrev` | Knob | 0 to 1 | 0 |
| Slice 16 Chance | `lock_15_chance` | Knob | 0 to 1 | 1 |
| Slice 16 Pitch | `lock_15_pitch` | Knob | -24 to 24 | 0 |
| Slice 16 Level | `lock_15_level` | Knob | 0 to 1 | 1 |
| Slice 16 Rev | `lock_15_rev` | Knob | 0 to 1 | 0 |
| Slice 16 Retrig | `lock_15_retrig` | Knob | 1 to 8 | 1 |
| Slice 16 Nudge | `lock_15_nudge` | Knob | -0.5 to 0.5 | 0 |
| Slice 16 FX Send | `lock_15_send` | Knob | 0 to 1 | 0 |
| Slice 16 Pitch Vary | `lock_15_vpitch` | Knob | 0 to 12 | 0 |
| Slice 16 Level Vary | `lock_15_vlevel` | Knob | 0 to 1 | 0 |
| Slice 16 Retrig Vary | `lock_15_vretrig` | Knob | 0 to 1 | 0 |
| Slice 16 Nudge Vary | `lock_15_vnudge` | Knob | 0 to 0.3 | 0 |
| Slice 16 Send Vary | `lock_15_vsend` | Knob | 0 to 1 | 0 |
| Slice 16 Rev Vary | `lock_15_vrev` | Knob | 0 to 1 | 0 |
| Space Size | `space_size` | Knob | 0.5 to 2 x | 1.2 x |
| Space Decay | `space_decay` | Knob | 0.5 to 2 x | 1.6 x |
| Space Tone | `space_tone` | Knob | 0 to 100 % | 50 % |
| Space Return | `space_return` | Knob | 0 to 100 % | 100 % |
| Rate | `speed` | Knob | 0 to 2 | 0.1 |
| Balance | `balance` | Knob | 0 to 100 % | 100 % |
| Position Mod | `position_1_mod` | Knob | -100 to 100 % | 0 % |
| Size Mod | `size_1_mod` | Knob | -100 to 100 % | 0 % |
| Pitch Mod | `pitch_1_mod` | Knob | -100 to 100 % | 0 % |
| Speed Mod | `speed_1_mod` | Knob | -100 to 100 % | 0 % |
| Grain Mod | `grain_1_mod` | Knob | -100 to 100 % | 0 % |
| Pan Mod | `pan_1_mod` | Knob | -100 to 100 % | 0 % |
| FX Send Mod | `send_1_mod` | Knob | -100 to 100 % | 0 % |
| Gain Mod | `gain_1_mod` | Knob | -100 to 100 % | 0 % |
| Window Level Mod | `level_1_mod` | Knob | -100 to 100 % | 0 % |
| Space Size Mod | `space_size_mod` | Knob | -100 to 100 % | 0 % |
| Space Decay Mod | `space_decay_mod` | Knob | -100 to 100 % | 0 % |
| Space Tone Mod | `space_tone_mod` | Knob | -100 to 100 % | 0 % |
| Space Return Mod | `space_return_mod` | Knob | -100 to 100 % | 0 % |
| Balance Mod | `balance_mod` | Knob | -100 to 100 % | 0 % |
| Slices | `slices_1` | Steps | None, 2, 4, 8, 16 | None |
| Slice Retrig | `lock_retrig` | Steps | 1, 2, 3, 4, 8 | 1 |
| Space Type | `space_type` | Steps | Room, Chamber, Hall, Plate, Spring, Shimmer, Space | Hall |
| Edge | `edge` | Steps | Window, Start, End | Window |
| Input Mute | `input_mute` | Switch | Off, On | Off |
| Rec | `rec` | Switch | Off, On | On |
| Stop | `stop` | Switch | Off, On | Off |
| Play | `play` | Switch | Off, On | Off |
| Rev | `rev` | Switch | Off, On | Off |
| RTZ | `rtz` | Switch | Off, On | Off |
| Eject | `eject` | Switch | Off, On | Off |
| Cut into 2 | `count_2` | Switch | Off, On | Off |
| Cut into 4 | `count_4` | Switch | Off, On | Off |
| Cut into 8 | `count_8` | Switch | Off, On | Off |
| Cut into 16 | `count_16` | Switch | Off, On | Off |
| Slice Mute | `mute` | Switch | Off, On | Off |
| Slice All | `all` | Switch | Off, On | Off |
| Slice Rev | `lock_rev` | Switch | Off, On | Off |
| Slice Unselect | `slice_clear` | Switch | Off, On | Off |
| Slice Invert | `slice_invert` | Switch | Off, On | Off |
| Reset Slice | `lock_reset` | Switch | Off, On | Off |
| Clear Count | `lock_reset_all` | Switch | Off, On | Off |
| Hold End | `hold_end` | Switch | Off, On | Off |
| Space Reset | `space_reset` | Switch | Off, On | Off |
| Space Reset Mod | `space_mod_reset` | Switch | Off, On | Off |
| Grain Tight | `grain_tight` | Switch | Off, On | Off |
| Grain Normal | `grain_normal` | Switch | Off, On | Off |
| Grain Smooth | `grain_smooth` | Switch | Off, On | Off |
| Window Reset | `w1_reset` | Switch | Off, On | Off |
| Window Reset Mod | `w1_mod_reset` | Switch | Off, On | Off |
| Mix Reset | `mix_reset` | Switch | Off, On | Off |
| Mix Reset Mod | `mix_mod_reset` | Switch | Off, On | Off |
| Fine | `fine` | Switch | Off, On | Off |
| Zoom | `zoom` | Switch | Off, On | Off |
| Sync | `sync` | Switch | Off, On | On |
