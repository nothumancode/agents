# Supported Govee models

Govee's [model guide](https://developer.govee.com/docs/support-product-model) lists 327 SKUs (updated 12 November 2025). For a connected account, use [device discovery](https://developer.govee.com/reference/get-you-devices) to check availability and capabilities. The guide can lag behind the API. For example, the [sensor example](https://developer.govee.com/reference/get-devices-status) uses H5140, which is absent here.

## Device types

The [discovery reference](https://developer.govee.com/reference/get-you-devices) lists these suffixes for `devices.types.` (for example, `devices.types.light`). Use the returned type when available.

```text
light socket box timer fan heater air_purifier humidifier dehumidifier
aroma_diffuser thermometer sensor air_quality_monitor kettle ice_maker
frozen_treat_maker kitchen_composter
```

## Product models

Match one whole SKU per pattern. Brackets mean any **one** of the enclosed characters. For example, `H605[01246789ABCD]` includes `H605C` and excludes `H6053`. Send the exact SKU returned by discovery.

```text
H5051 H5071 H508[01236]
H510[03] H5127 H516[01] H5179
H600[234689AD] H601[01ABCD] H602[02] H603[89] H604[23679ABCD]
H605[01246789ABCD] H606[1235679A] H607[1235689C] H608[56789ABCD]
H609[123789] H60A[01]
H610[49AB] H611[07ABZ] H612[1ABCDEF] H613[57G] H614[123489ABCE]
H615[49ABCDE] H616[03789] H617[2356] H618[28ACEF] H619[589ABCDEZ]
H61A[0123589] H61B[12356ACE] H61C[235] H61D[35] H61E[0156] H61F[256]
H660[123489] H6611 H663[01] H664[01]
H6800 H681[01] H682[012] H6840
H700[578] H701[234] H702[0128] H703[123789AB] H704[12] H705[0123578ABCDEF]
H706[012356789ABC] H707[0258] H7086 H70A[123] H70B[1345] H70C[12456789B]
H70D[123]
H710[01236] H711[12] H712[012346789C] H713[012345678ABCDE] H714[01235789E]
H715[01] H716[012] H717[012358ACD] H7184
H801[BC] H805[7ABC] H8069 H807[26C] H808A H80C4 H80D1
```
