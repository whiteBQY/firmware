# Meshtastic preference recovery on ESP32 and nRF52

Borys Kindrat — Field Huddle Engineering · Host regression evidence · December 14, 2026

This review branch carries tests and patch files only. No flashable release or vendor certification. The tested paths are relevant to the LILYGO T-Deck family and RAK4631 family when using the corresponding upstream source. Check the board revision and installed build before applying results to a specific unit.

## Reproduce

Use a Linux host with Python 3, git, tar, GCC/G++ with UBSan, a firmware clone containing both commits below, and the [Nanopb 0.4.9.1 source directory](https://github.com/nanopb/nanopb/tree/0.4.9.1). From this directory run

    python3 run.py /path/to/firmware /path/to/nanopb

The script creates temporary trees. It compiles extracted upstream functions including readcb, loadProto, restorePreferences and saveToDisk with the generated protobuf descriptors for each commit. Architecture defines and FSCom selection come from the corresponding source headers. Both filesystem names point to an in-memory host adapter. No physical storage drivers, board builds, radio, encrypted storage, boot or power-loss tests are involved. The lock, power, final save and format operations are simulated.

## Results

The six digits in each row are restore return values for a missing backup, open failure after existence check, invalid protobuf byte 0x80, absent channels, section version 23 and valid version 24. The request includes all four admin restore segments. Rejections must leave sentinel values for all four unchanged and skip save. A separate check forces write failure with empty device state and a readable config beginning with zero. Format counts are calls to a harmless counter.

* **54e0d8d (2.7.26 Beta)** — Both paths change from 011111 to 000111 with [PR 12677](https://github.com/meshtastic/firmware/pull/12677). The release has an older nRF52-only direct format path. The new readability guard is absent there.
* **ca22ccb (develop)** — The same restore change passes. The format counter goes from one to zero on both paths after adding [PR 12679](https://github.com/meshtastic/firmware/pull/12679). The failed save still returns false.
* **Experimental follow-ups on develop** — After restore.patch, presence.patch rejects missing requested sections. minimum.patch additionally rejects requested config, module config and channel sections below the startup minimum before changing live preferences. These are proposals for review, separate from the two upstream PRs. They do not provide atomic multi-file saves or decide forward compatibility.

The stages are cumulative. Only the test fixture simulates the failures. The script asserts the observed behavior at every stage, including pre-fix failures. Review expectations if rebasing.

## Recorded output

```text
54e0d8d esp32 LittleFS stock 011111 format=0 writes=2
54e0d8d nrf52 InternalFS stock 011111 format=1 writes=2
54e0d8d esp32 LittleFS restore 000111 format=0 writes=2
54e0d8d nrf52 InternalFS restore 000111 format=1 writes=2
ca22ccb esp32 LittleFS stock 011111 format=1 writes=4
ca22ccb nrf52 InternalFS stock 011111 format=1 writes=4
ca22ccb esp32 LittleFS restore 000111 format=1 writes=4
ca22ccb nrf52 InternalFS restore 000111 format=1 writes=4
ca22ccb esp32 LittleFS both 000111 format=0 writes=3
ca22ccb nrf52 InternalFS both 000111 format=0 writes=3
ca22ccb esp32 LittleFS presence 000011 format=0 writes=3
ca22ccb nrf52 InternalFS presence 000011 format=0 writes=3
ca22ccb esp32 LittleFS minimum 000001 format=0 writes=3
ca22ccb nrf52 InternalFS minimum 000001 format=0 writes=3
```
