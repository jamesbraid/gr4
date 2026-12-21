// @generated from devices/cmap/registers.toml by defs-gen - do not edit, change the source
// SPDX-License-Identifier: BSD-3-Clause
// defs-gen 5
// input sha256 8ce92bb3235bab5c4d22d69932a064b04c57c17ede12a7c146fa680b999344bd
// CMAP colour map chips of the Impact graphics subsystem
#![allow(dead_code)]
#![allow(clippy::doc_markdown)]
#![cfg_attr(rustfmt, rustfmt_skip)]

/// Port: low byte of the palette address, sent first on the wire. The sixteen-bit address port at 0x30 is this port followed by addr_hi in one store. No  (inferred)
pub mod addr_lo {
    pub const WIDTH: u32 = 8;
    pub const OFFSET: u64 = 0x8;
}
/// Port: palette entry address, a sixteen-bit store that the bus splits into the low byte for addr_lo and then the high byte for addr_hi, so software sto (software expectation)
pub mod addr {
    pub const WIDTH: u32 = 16;
    pub const OFFSET: u64 = 0x30;
    pub mod entry { // bits 12:0, inferred
        pub const SHIFT: u32 = 0;
        pub const MASK: u32 = 0x1fff;
        pub const fn get(v: u32) -> u32 {
            (v >> SHIFT) & MASK
        }
        pub const fn set(v: u32, x: u32) -> u32 {
            (v & !(MASK << SHIFT)) | ((x & MASK) << SHIFT)
        }
    }
}
/// Port: high byte of the palette address, sent second on the wire. Reached by the second byte of the sixteen-bit address store. No separate store to it  (inferred)
pub mod addr_hi {
    pub const WIDTH: u32 = 8;
    pub const OFFSET: u64 = 0x88;
}
/// Port: palette entry data, a three-byte access. A write stores one entry at the current address and steps it; a read returns one entry. The loaders pac (software expectation)
pub mod pal {
    pub const WIDTH: u32 = 32;
    pub const OFFSET: u64 = 0x118;
    pub mod red { // bits 31:24, software expectation
        pub const SHIFT: u32 = 24;
        pub const MASK: u32 = 0xff;
        pub const fn get(v: u32) -> u32 {
            (v >> SHIFT) & MASK
        }
        pub const fn set(v: u32, x: u32) -> u32 {
            (v & !(MASK << SHIFT)) | ((x & MASK) << SHIFT)
        }
    }
    pub mod green { // bits 23:16, software expectation
        pub const SHIFT: u32 = 16;
        pub const MASK: u32 = 0xff;
        pub const fn get(v: u32) -> u32 {
            (v >> SHIFT) & MASK
        }
        pub const fn set(v: u32, x: u32) -> u32 {
            (v & !(MASK << SHIFT)) | ((x & MASK) << SHIFT)
        }
    }
    pub mod blue { // bits 15:8, software expectation
        pub const SHIFT: u32 = 8;
        pub const MASK: u32 = 0xff;
        pub const fn get(v: u32) -> u32 {
            (v >> SHIFT) & MASK
        }
        pub const fn set(v: u32, x: u32) -> u32 {
            (v & !(MASK << SHIFT)) | ((x & MASK) << SHIFT)
        }
    }
}
/// Port: command. The diagnostic, the PROM library and the kernel write 3 (the library's name is unmask pipes; the diagnostic says enable the timing pipe (software expectation)
pub mod cmd {
    pub const WIDTH: u32 = 8;
    pub const OFFSET: u64 = 0x188;
}
/// Port: status, read per chip. The loaders wait on it between runs of palette writes: the older builds wait until bit 3 is set and the Octane build wait (software expectation)
pub mod status {
    pub const WIDTH: u32 = 8;
    pub const OFFSET: u64 = 0x208;
    pub mod ready { // bits 3:3, inferred
        pub const SHIFT: u32 = 3;
        pub const MASK: u32 = 0x1;
        pub const fn get(v: u32) -> u32 {
            (v >> SHIFT) & MASK
        }
        pub const fn set(v: u32, x: u32) -> u32 {
            (v & !(MASK << SHIFT)) | ((x & MASK) << SHIFT)
        }
    }
    pub mod busy { // bits 2:2, inferred
        pub const SHIFT: u32 = 2;
        pub const MASK: u32 = 0x1;
        pub const fn get(v: u32) -> u32 {
            (v >> SHIFT) & MASK
        }
        pub const fn set(v: u32, x: u32) -> u32 {
            (v & !(MASK << SHIFT)) | ((x & MASK) << SHIFT)
        }
    }
}
/// Port: chip revision, read per chip. The diagnostic masks the low three bits, requires each chip to be at least REVISION_MIN, checking each one separat (software expectation)
pub mod rev {
    pub const WIDTH: u32 = 8;
    pub const OFFSET: u64 = 0x308;
    pub mod revision { // bits 2:0, software expectation
        pub const SHIFT: u32 = 0;
        pub const MASK: u32 = 0x7;
        pub const fn get(v: u32) -> u32 {
            (v >> SHIFT) & MASK
        }
        pub const fn set(v: u32, x: u32) -> u32 {
            (v & !(MASK << SHIFT)) | ((x & MASK) << SHIFT)
        }
    }
}
/// Port: the last select. The diagnostic's read-back writes 0 to it before reading a palette and reads it once afterwards, with a comment that this puts  (software expectation)
pub mod reserved {
    pub const WIDTH: u32 = 8;
    pub const OFFSET: u64 = 0x388;
}
pub const CMD_ENABLE_TIMING_PIPES: u32 = 0x3; // software expectation
pub const DCB_DEVICE_ALL: u32 = 0x3; // software expectation
pub const DCB_DEVICE_CMAP0: u32 = 0x4; // software expectation
pub const DCB_DEVICE_CMAP1: u32 = 0x5; // software expectation
pub const ENTRIES: u32 = 0x2000; // software expectation
pub const ENTRY_BITS: u32 = 0x18; // inferred
pub const REVISION_MAX_EXPECTED: u32 = 0x4; // software expectation
pub const REVISION_MIN: u32 = 0x2; // software expectation

#[cfg(test)]
mod tests {
    use super::*;

    #[test]
    fn pal_12345600() {
        assert_eq!(pal::red::get(0x12345600), 18);
        assert_eq!(pal::green::get(0x12345600), 52);
        assert_eq!(pal::blue::get(0x12345600), 86);
    }
}
