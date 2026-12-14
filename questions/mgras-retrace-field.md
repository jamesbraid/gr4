# Retrace interrupt and the two-field formats

Question from the Octane MXI work: does a two-field VC3 table (for example `2RSS/1280x1024_60_2f`, 2,133 lines of 840 VC3 clocks) raise the vertical retrace interrupt once per frame or once per field? The answer (once per frame, inferred) and the open questions about the interrupt's source are on [the VC3 behaviour page](../devices/vc3/behaviour.md#interrupts). What is left here is about the two-field timing files themselves.

## Still open

| Question | What would settle it |
|---|---|
| Which boards make Smoke's `GraphicsGetVersion()` return 0, so it picks `_60_2f` rather than `_30f` or the combination name? | Tracing the global behind `0x10f05a90` in `smoke_IRIX_6.5_ip30` to its writer. |
| What `FormatInfo_UnbalancedSwaps` (set in all `_2f` files) is for. | A consumer: only `vfc` and `setmon` name it, neither traced past the string. |
| Do the kernel and X server patched by 3133 (IRIX 6.2) or 3366 (IRIX 6.4) treat their `_2f` file's `SwapsPerFrame` 2 differently? | Reading those patches' `mgras.a`; not done. Patch 3133's `_2f` file was not extracted. |
