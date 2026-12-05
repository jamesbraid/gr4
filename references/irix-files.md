# Required IRIX 6.5.0 Distribution Files for MGRAS Reverse Engineering

This document lists the proprietary Silicon Graphics (SGI) binaries and files required for reverse engineering the historic **SGI Impact Graphics (GR4 / MGRAS)** subsystem.

For legal and clean-room licensing reasons, proprietary SGI binaries are **not tracked in source control**. Instead, users must copy them from an authentic **IRIX 6.5.0** installation, CD distribution, or sysgen tree into the local `root/` subdirectory.

The directories `software/xsgi/`, `software/opengl/`, `software/irisgl/`, `software/kernel/` and `software/ucode/`, and the file `tools/ge11dump`, use relative symbolic links pointing to their respective targets under `root/`.

### 0. What `root/` holds now

`root/` is an extraction from the June 1998 IRIX 6.5 base CDs. Its files are listed in the extraction index kept beside it, and the 46 files the inventory reads are pinned in `tools/config/inventory-root.sha256`.

- `unix` is a candidate only. It is the miniroot `unix.IP28`, not confirmed to be the running kernel. The inventory does not read it.
- `unix.map` is not held.
- The GE11 diagnostic is at `usr/gfx/MGRAS/HQ3/ge11dump.HQ3`. `usr/gfx/MGRAS/ge11dump` is a link to it.
- The boot modules are under `usr/cpu/sysgen/IP28boot/` and also under `var/sysgen/boot/`, byte-identical. The inventory reads the `usr/cpu/sysgen/IP28boot/` copies.

---

## 1. Directory Structure Overview

All files should be installed into `root/` mirroring their authentic IRIX paths:

```
root/
├── unix                                       <- candidate only: the miniroot unix.IP28, unverified as the running kernel
├── unix.map                                   <- not held
├── usr/
│   ├── gfx/
│   │   ├── arch/
│   │   │   ├── IP28GR432/
│   │   │   │   ├── libGLcore.so               <- OpenGL Core Driver (N32 with DWARF symbols)
│   │   │   │   └── libGL.so                   <- OpenGL API Library (N32 with DWARF symbols)
│   │   │   ├── IGLOO32/
│   │   │   │   └── libgl.so                   <- IrisGL Compatibility Library (N32 with DWARF)
│   │   │   └── GENERIC/
│   │   │       └── Xsgi                       <- SGI X11 Server
│   │   ├── MGRAS/
│   │   │   └── ge11dump                       <- GE11 Diagnostic & register dump utility
│   │   └── ucode/
│   │       ├── ge11.bin                       <- GE11 ASIC microcode binary
│   │       ├── hq3.bin                        <- HQ3 Host Interface microcode binary
│   │       ├── MGRAS/
│   │       │   └── hq3.u                      <- HQ3 microcode assembler listing
│   │       ├── MG/
│   │       │   ├── mgras_ge.hex               <- GE11 microcode hex dump
│   │       │   ├── mgras_ge.u                 <- GE11 microcode assembler listing
│   │       │   └── mgras_geif.u               <- GE11 Interface microcode assembler listing
│   │       └── MGRAS/vof/                     <- Video Output Format (VOF) timing binaries
│   ├── lib/
│   │   └── X11/dyDDX/
│   │       ├── impactpc.so                    <- X11 MGRAS DDX Driver
│   │       └── glx.so                         <- X11 GLX extension module
│   └── lib32/
│       └── libfm.so                           <- IrisGL Font Manager library (N32)
└── var/
    └── sysgen/
        ├── boot/
        │   ├── mgras.a                        <- MGRAS driver module archive
        │   ├── gfx.o                          <- Core gfx module (DWARF symbols)
        │   ├── rrm.o                          <- Rendering Resource Manager (DWARF symbols)
        │   └── mgras_*.o                      <- 14 extracted driver modules (see below)
        └── master.d/
            ├── mgras                          <- Device configuration
            └── mgrasstubs                     <- Stub configuration
```

---

## 2. File Checklist

### A. Kernel Driver Modules (`software/kernel/`)
Extracted from `root/var/sysgen/boot/mgras.a` or installed in `root/var/sysgen/boot/`:

| File | Source Path in IRIX | Symlink in Repository | DWARF Status |
|---|---|---|---|
| `gfx.o` | `/var/sysgen/boot/gfx.o` | `software/kernel/gfx.o` | Full DWARF-2 |
| `rrm.o` | `/var/sysgen/boot/rrm.o` | `software/kernel/rrm.o` | Full DWARF-2 |
| `mgras.o` | inside `/var/sysgen/boot/mgras.a` | `software/kernel/mgras.o` | Full DWARF-2 |
| `mgras_init.o` | inside `/var/sysgen/boot/mgras.a` | `software/kernel/mgras_init.o` | Full DWARF-2 |
| `mgras_dma.o` | inside `/var/sysgen/boot/mgras.a` | `software/kernel/mgras_dma.o` | Full DWARF-2 |
| `mgras_ccv.o` | inside `/var/sysgen/boot/mgras.a` | `software/kernel/mgras_ccv.o` | Full DWARF-2 |
| `mgras_retrace.o` | inside `/var/sysgen/boot/mgras.a` | `software/kernel/mgras_retrace.o` | Full DWARF-2 |
| `mgras_timing.o` | inside `/var/sysgen/boot/mgras.a` | `software/kernel/mgras_timing.o` | Full DWARF-2 |
| `mgras_tport.o` | inside `/var/sysgen/boot/mgras.a` | `software/kernel/mgras_tport.o` | Full DWARF-2 |
| `mgras_tex.o` | inside `/var/sysgen/boot/mgras.a` | `software/kernel/mgras_tex.o` | Full DWARF-2 |
| `mgras_texsr.o` | inside `/var/sysgen/boot/mgras.a` | `software/kernel/mgras_texsr.o` | Full DWARF-2 |
| `mgras_tex_io.o` | inside `/var/sysgen/boot/mgras.a` | `software/kernel/mgras_tex_io.o` | Full DWARF-2 |
| `mgras_corona_i2c.o` | inside `/var/sysgen/boot/mgras.a` | `software/kernel/mgras_corona_i2c.o` | Full DWARF-2 |
| `mgras_mco.o` | inside `/var/sysgen/boot/mgras.a` | `software/kernel/mgras_mco.o` | Full DWARF-2 |
| `mgras_share.o` | inside `/var/sysgen/boot/mgras.a` | `software/kernel/mgras_share.o` | Full DWARF-2 |
| `mgras_pipeend.o` | inside `/var/sysgen/boot/mgras.a` | `software/kernel/mgras_pipeend.o` | Full DWARF-2 |

*Note*: If you only have `mgras.a`, extract it into `root/var/sysgen/boot/`:
```bash
cd root/var/sysgen/boot && ar x mgras.a
```

### B. OpenGL Core Driver (`software/opengl/`)
| File | Source Path in IRIX | Symlink in Repository | DWARF Status |
|---|---|---|---|
| `libGLcore.so` | `/usr/gfx/arch/IP28GR432/libGLcore.so` | `software/opengl/libGLcore.so` | Full DWARF-2 (62 CUs) |
| `libGL.so` | `/usr/gfx/arch/IP28GR432/libGL.so` | `software/opengl/libGL.so` | Full DWARF-2 |

### C. IrisGL Compatibility Layer (`software/irisgl/`)
| File | Source Path in IRIX | Symlink in Repository | DWARF Status |
|---|---|---|---|
| `libgl.so` | `/usr/gfx/arch/IGLOO32/libgl.so` | `software/irisgl/libgl.so` | Full DWARF-2 (159 CUs) |
| `libfm.so` | `/usr/lib32/libfm.so` | `software/irisgl/libfm.so` | Full DWARF-2 |

### D. X11 DDX Driver (`software/xsgi/`)
| File | Source Path in IRIX | Symlink in Repository | Symbols |
|---|---|---|---|
| `impactpc.so` | `/usr/lib/X11/dyDDX/impactpc.so` | `software/xsgi/impactpc.so` | Dynamic symbols & relocs |
| `glx.so` | `/usr/lib/X11/dyDDX/glx.so` | `software/xsgi/glx.so` | Dynamic symbols & relocs |

### E. Diagnostic & Microcode Binaries
| File | Source Path in IRIX | Symlink in Repository |
|---|---|---|
| `ge11dump` | `/usr/gfx/MGRAS/ge11dump` | `tools/ge11dump` |
| `ge11.bin` | `/usr/gfx/ucode/ge11.bin` | `software/ucode/ge11.bin` |
| `hq3.bin` | `/usr/gfx/ucode/hq3.bin` | `software/ucode/hq3.bin` |
| `hq3.u` | `/usr/gfx/ucode/MGRAS/hq3.u` | `software/ucode/hq3.u` |
| `mgras_ge.hex` | `/usr/gfx/ucode/MG/mgras_ge.hex` | `software/ucode/mgras_ge.hex` |
| `mgras_ge.u` | `/usr/gfx/ucode/MG/mgras_ge.u` | `software/ucode/mgras_ge.u` |
| `mgras_geif.u` | `/usr/gfx/ucode/MG/mgras_geif.u` | `software/ucode/mgras_geif.u` |

The decode table (`tools/ghidra/processors/ge11/tools/ge11_decode.py`) is learnt from all six `mgras_ge*.hex` / `mgras_ge*.u` pairs in `/usr/gfx/ucode/MG`, so copy that directory whole.

### F. Later IMPACT Kernel Objects (6.5.22, 6.5.30)
These sit under a release prefix in `root/`, since the install paths repeat across releases. The unprefixed `IP28boot/mgras.a` above is the 6.5.0 copy.
| File | Source Path in IRIX | Root Path |
|---|---|---|
| `mgras.a` (IP27) | `/usr/cpu/sysgen/IP27boot/mgras.a` | `6.5.22/usr/cpu/sysgen/IP27boot/mgras.a`, `6.5.30/usr/cpu/sysgen/IP27boot/mgras.a` |
| `mgras.a` (IP28) | `/usr/cpu/sysgen/IP28boot/mgras.a` | `6.5.22/usr/cpu/sysgen/IP28boot/mgras.a` |
| `mgras.a` (IP30) | `/usr/cpu/sysgen/IP30boot/mgras.a` | `6.5.22/usr/cpu/sysgen/IP30boot/mgras.a`, `6.5.30/usr/cpu/sysgen/IP30boot/mgras.a` |
| `gfxinit` | `/usr/gfx/gfxinit` | `6.5.22/usr/gfx/gfxinit`, `6.5.30/usr/gfx/gfxinit` |

---

## 3. How to Populate `root/` from an IRIX 6.5 System or CD

From a running IRIX 6.5.0 system with Impact Graphics installed:

```bash
# 1. On IRIX host, create tar archive of the required paths:
tar -cvf /tmp/mgras_root.tar \
    /unix /unix.map \
    /usr/lib/X11/dyDDX/impactpc.so \
    /usr/lib/X11/dyDDX/glx.so \
    /usr/lib32/libfm.so \
    /usr/gfx/arch/IP28GR432/libGLcore.so \
    /usr/gfx/arch/IP28GR432/libGL.so \
    /usr/gfx/arch/IGLOO32/libgl.so \
    /usr/gfx/MGRAS/ge11dump \
    /usr/gfx/ucode/ge11*.bin \
    /usr/gfx/ucode/hq3*.bin \
    /usr/gfx/ucode/MGRAS \
    /usr/gfx/ucode/MG \
    /var/sysgen/boot/mgras.a \
    /var/sysgen/boot/gfx.o \
    /var/sysgen/boot/rrm.o

# 2. Extract into root/ in the repository:
cd ignore/gr4/root
tar -xvf /path/to/mgras_root.tar

# 3. Extract the mgras.a kernel archive:
cd var/sysgen/boot && ar x mgras.a
```
