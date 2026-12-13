# re4

Raster Engine 4 (RE4) and Raster Subsystem (RSS) Architecture for SGI Impact (GR4).

Raster engine registers of the Impact graphics subsystem.

Source: driver and traffic readings.

[RE4.h](RE4.h) is the commented C description of the chip; the values are in [registers.toml](registers.toml), each graded and sourced, and the generated reference page is [registers.md](registers.md).

## More in this directory

- [RE4 2D transactions in the public OpenBSD driver](2d-transactions.md)
- [Transfer mode register (XFRMODE, raster register 0x159)](transfer-mode.md)

## Used by

- [MGRAS HQ4 host interface](../../software/kernel/hq4-host-interface.md)
- [MGRAS pixel texture state](../../software/opengl/pixel-texture.md)
