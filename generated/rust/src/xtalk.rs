// @generated from devices/xtalk/registers.toml by defs-gen - do not edit, change the source
// SPDX-License-Identifier: BSD-3-Clause
// defs-gen 5
// input sha256 91a5e57e9ff9813078368e1d2860dfcc709ce760941f84abb0f65cb2ba68a4c0
// expected power-up values of the host interface's crosstalk
#![allow(dead_code)]
#![allow(clippy::doc_markdown)]
#![cfg_attr(rustfmt, rustfmt_skip)]

/// Link-layer configuration, window offset 0x4c. The crosstalk widget header in the IRIX kernel sources puts the retry limit in bits 25:16, the null-pack (software expectation)
pub mod llp_config {
    pub const WIDTH: u32 = 32;
    pub mod retry_limit { // bits 25:16, software expectation
        pub const SHIFT: u32 = 16;
        pub const MASK: u32 = 0x3ff;
        pub const fn get(v: u32) -> u32 {
            (v >> SHIFT) & MASK
        }
        pub const fn set(v: u32, x: u32) -> u32 {
            (v & !(MASK << SHIFT)) | ((x & MASK) << SHIFT)
        }
    }
    pub mod null_timeout { // bits 15:10, software expectation
        pub const SHIFT: u32 = 10;
        pub const MASK: u32 = 0x3f;
        pub const fn get(v: u32) -> u32 {
            (v >> SHIFT) & MASK
        }
        pub const fn set(v: u32, x: u32) -> u32 {
            (v & !(MASK << SHIFT)) | ((x & MASK) << SHIFT)
        }
    }
    pub mod max_burst { // bits 9:0, software expectation
        pub const SHIFT: u32 = 0;
        pub const MASK: u32 = 0x3ff;
        pub const fn get(v: u32) -> u32 {
            (v >> SHIFT) & MASK
        }
        pub const fn set(v: u32, x: u32) -> u32 {
            (v & !(MASK << SHIFT)) | ((x & MASK) << SHIFT)
        }
    }
}
/// Widget control word, window offset 0x24. Fields from the crosstalk widget header in the IRIX kernel sources: bad-packet force at bit 16, crossbar cred (software expectation)
pub mod widget_control {
    pub const WIDTH: u32 = 32;
    pub mod force_bad_packet { // bits 16:16, software expectation
        pub const SHIFT: u32 = 16;
        pub const MASK: u32 = 0x1;
        pub const fn get(v: u32) -> u32 {
            (v >> SHIFT) & MASK
        }
        pub const fn set(v: u32, x: u32) -> u32 {
            (v & !(MASK << SHIFT)) | ((x & MASK) << SHIFT)
        }
    }
    pub mod crossbar_credit { // bits 15:12, software expectation
        pub const SHIFT: u32 = 12;
        pub const MASK: u32 = 0xf;
        pub const fn get(v: u32) -> u32 {
            (v >> SHIFT) & MASK
        }
        pub const fn set(v: u32, x: u32) -> u32 {
            (v & !(MASK << SHIFT)) | ((x & MASK) << SHIFT)
        }
    }
    pub mod clear_receive_count { // bits 11:11, software expectation
        pub const SHIFT: u32 = 11;
        pub const MASK: u32 = 0x1;
        pub const fn get(v: u32) -> u32 {
            (v >> SHIFT) & MASK
        }
        pub const fn set(v: u32, x: u32) -> u32 {
            (v & !(MASK << SHIFT)) | ((x & MASK) << SHIFT)
        }
    }
    pub mod clear_transmit_count { // bits 10:10, software expectation
        pub const SHIFT: u32 = 10;
        pub const MASK: u32 = 0x1;
        pub const fn get(v: u32) -> u32 {
            (v >> SHIFT) & MASK
        }
        pub const fn set(v: u32, x: u32) -> u32 {
            (v & !(MASK << SHIFT)) | ((x & MASK) << SHIFT)
        }
    }
    pub mod system_endian { // bits 9:9, inferred
        pub const SHIFT: u32 = 9;
        pub const MASK: u32 = 0x1;
        pub const fn get(v: u32) -> u32 {
            (v >> SHIFT) & MASK
        }
        pub const fn set(v: u32, x: u32) -> u32 {
            (v & !(MASK << SHIFT)) | ((x & MASK) << SHIFT)
        }
    }
    pub mod max_transactions { // bits 8:4, software expectation
        pub const SHIFT: u32 = 4;
        pub const MASK: u32 = 0x1f;
        pub const fn get(v: u32) -> u32 {
            (v >> SHIFT) & MASK
        }
        pub const fn set(v: u32, x: u32) -> u32 {
            (v & !(MASK << SHIFT)) | ((x & MASK) << SHIFT)
        }
    }
    pub mod widget_number { // bits 3:0, software expectation
        pub const SHIFT: u32 = 0;
        pub const MASK: u32 = 0xf;
        pub const fn get(v: u32) -> u32 {
            (v >> SHIFT) & MASK
        }
        pub const fn set(v: u32, x: u32) -> u32 {
            (v & !(MASK << SHIFT)) | ((x & MASK) << SHIFT)
        }
    }
}
/// Error command word, window offset 0x44: the command word of the first packet that caused an error. Fields from the crosstalk widget header in the IRIX (software expectation)
pub mod widget_err_cmd {
    pub const WIDTH: u32 = 32;
    pub mod destination_id { // bits 31:28, software expectation
        pub const SHIFT: u32 = 28;
        pub const MASK: u32 = 0xf;
        pub const fn get(v: u32) -> u32 {
            (v >> SHIFT) & MASK
        }
        pub const fn set(v: u32, x: u32) -> u32 {
            (v & !(MASK << SHIFT)) | ((x & MASK) << SHIFT)
        }
    }
    pub mod source_id { // bits 27:24, software expectation
        pub const SHIFT: u32 = 24;
        pub const MASK: u32 = 0xf;
        pub const fn get(v: u32) -> u32 {
            (v >> SHIFT) & MASK
        }
        pub const fn set(v: u32, x: u32) -> u32 {
            (v & !(MASK << SHIFT)) | ((x & MASK) << SHIFT)
        }
    }
    pub mod packet_type { // bits 23:20, software expectation
        pub const SHIFT: u32 = 20;
        pub const MASK: u32 = 0xf;
        pub const fn get(v: u32) -> u32 {
            (v >> SHIFT) & MASK
        }
        pub const fn set(v: u32, x: u32) -> u32 {
            (v & !(MASK << SHIFT)) | ((x & MASK) << SHIFT)
        }
    }
    pub mod transaction_number { // bits 19:15, software expectation
        pub const SHIFT: u32 = 15;
        pub const MASK: u32 = 0x1f;
        pub const fn get(v: u32) -> u32 {
            (v >> SHIFT) & MASK
        }
        pub const fn set(v: u32, x: u32) -> u32 {
            (v & !(MASK << SHIFT)) | ((x & MASK) << SHIFT)
        }
    }
    pub mod coherent { // bits 14:14, software expectation
        pub const SHIFT: u32 = 14;
        pub const MASK: u32 = 0x1;
        pub const fn get(v: u32) -> u32 {
            (v >> SHIFT) & MASK
        }
        pub const fn set(v: u32, x: u32) -> u32 {
            (v & !(MASK << SHIFT)) | ((x & MASK) << SHIFT)
        }
    }
    pub mod data_size { // bits 13:12, software expectation
        pub const SHIFT: u32 = 12;
        pub const MASK: u32 = 0x3;
        pub const fn get(v: u32) -> u32 {
            (v >> SHIFT) & MASK
        }
        pub const fn set(v: u32, x: u32) -> u32 {
            (v & !(MASK << SHIFT)) | ((x & MASK) << SHIFT)
        }
    }
    pub mod bandwidth_reservation { // bits 11:11, software expectation
        pub const SHIFT: u32 = 11;
        pub const MASK: u32 = 0x1;
        pub const fn get(v: u32) -> u32 {
            (v >> SHIFT) & MASK
        }
        pub const fn set(v: u32, x: u32) -> u32 {
            (v & !(MASK << SHIFT)) | ((x & MASK) << SHIFT)
        }
    }
    pub mod valid_byte_per_message { // bits 10:10, software expectation
        pub const SHIFT: u32 = 10;
        pub const MASK: u32 = 0x1;
        pub const fn get(v: u32) -> u32 {
            (v >> SHIFT) & MASK
        }
        pub const fn set(v: u32, x: u32) -> u32 {
            (v & !(MASK << SHIFT)) | ((x & MASK) << SHIFT)
        }
    }
    pub mod error { // bits 9:9, software expectation
        pub const SHIFT: u32 = 9;
        pub const MASK: u32 = 0x1;
        pub const fn get(v: u32) -> u32 {
            (v >> SHIFT) & MASK
        }
        pub const fn set(v: u32, x: u32) -> u32 {
            (v & !(MASK << SHIFT)) | ((x & MASK) << SHIFT)
        }
    }
    pub mod barrier { // bits 8:8, software expectation
        pub const SHIFT: u32 = 8;
        pub const MASK: u32 = 0x1;
        pub const fn get(v: u32) -> u32 {
            (v >> SHIFT) & MASK
        }
        pub const fn set(v: u32, x: u32) -> u32 {
            (v & !(MASK << SHIFT)) | ((x & MASK) << SHIFT)
        }
    }
}
/// Widget identification word, the board's first word after the HQ revision word at window offset 0x04. The field split is the crosstalk widget layout in (software expectation)
pub mod widget_id {
    pub const WIDTH: u32 = 32;
    pub mod revision { // bits 31:28, software expectation
        pub const SHIFT: u32 = 28;
        pub const MASK: u32 = 0xf;
        pub const fn get(v: u32) -> u32 {
            (v >> SHIFT) & MASK
        }
        pub const fn set(v: u32, x: u32) -> u32 {
            (v & !(MASK << SHIFT)) | ((x & MASK) << SHIFT)
        }
    }
    pub mod part { // bits 27:12, software expectation
        pub const SHIFT: u32 = 12;
        pub const MASK: u32 = 0xffff;
        pub const fn get(v: u32) -> u32 {
            (v >> SHIFT) & MASK
        }
        pub const fn set(v: u32, x: u32) -> u32 {
            (v & !(MASK << SHIFT)) | ((x & MASK) << SHIFT)
        }
    }
    pub mod manufacturer { // bits 11:1, software expectation
        pub const SHIFT: u32 = 1;
        pub const MASK: u32 = 0x7ff;
        pub const fn get(v: u32) -> u32 {
            (v >> SHIFT) & MASK
        }
        pub const fn set(v: u32, x: u32) -> u32 {
            (v & !(MASK << SHIFT)) | ((x & MASK) << SHIFT)
        }
    }
}
/// Interrupt destination, upper word, window offset 0x34 in the widget header's layout (the kernel's stores for the HQ4 copy of the pair land at 0x30 and (software expectation)
pub mod widget_intdest_upper {
    pub const WIDTH: u32 = 32;
    pub mod vector { // bits 31:24, software expectation
        pub const SHIFT: u32 = 24;
        pub const MASK: u32 = 0xff;
        pub const fn get(v: u32) -> u32 {
            (v >> SHIFT) & MASK
        }
        pub const fn set(v: u32, x: u32) -> u32 {
            (v & !(MASK << SHIFT)) | ((x & MASK) << SHIFT)
        }
    }
    pub mod target_widget { // bits 19:16, software expectation
        pub const SHIFT: u32 = 16;
        pub const MASK: u32 = 0xf;
        pub const fn get(v: u32) -> u32 {
            (v >> SHIFT) & MASK
        }
        pub const fn set(v: u32, x: u32) -> u32 {
            (v & !(MASK << SHIFT)) | ((x & MASK) << SHIFT)
        }
    }
    pub mod address_high { // bits 15:0, software expectation
        pub const SHIFT: u32 = 0;
        pub const MASK: u32 = 0xffff;
        pub const fn get(v: u32) -> u32 {
            (v >> SHIFT) & MASK
        }
        pub const fn set(v: u32, x: u32) -> u32 {
            (v & !(MASK << SHIFT)) | ((x & MASK) << SHIFT)
        }
    }
}
/// Widget status word, window offset 0x0c. The crosstalk widget header in the IRIX kernel sources puts the link-layer receive counter in bits 31:24, the  (software expectation)
pub mod widget_status {
    pub const WIDTH: u32 = 32;
    pub mod llp_receive_count { // bits 31:24, software expectation
        pub const SHIFT: u32 = 24;
        pub const MASK: u32 = 0xff;
        pub const fn get(v: u32) -> u32 {
            (v >> SHIFT) & MASK
        }
        pub const fn set(v: u32, x: u32) -> u32 {
            (v & !(MASK << SHIFT)) | ((x & MASK) << SHIFT)
        }
    }
    pub mod llp_transmit_count { // bits 23:16, software expectation
        pub const SHIFT: u32 = 16;
        pub const MASK: u32 = 0xff;
        pub const fn get(v: u32) -> u32 {
            (v >> SHIFT) & MASK
        }
        pub const fn set(v: u32, x: u32) -> u32 {
            (v & !(MASK << SHIFT)) | ((x & MASK) << SHIFT)
        }
    }
    pub mod pending { // bits 4:0, software expectation
        pub const SHIFT: u32 = 0;
        pub const MASK: u32 = 0x1f;
        pub const fn get(v: u32) -> u32 {
            (v >> SHIFT) & MASK
        }
        pub const fn set(v: u32, x: u32) -> u32 {
            (v & !(MASK << SHIFT)) | ((x & MASK) << SHIFT)
        }
    }
}
pub const CONTROL_EXPECT: u32 = 0x32f; // software expectation
pub const ERR_ADDR_HI_EXPECT: u32 = 0x0; // software expectation
pub const ERR_ADDR_LO_EXPECT: u32 = 0x0; // software expectation
pub const ERR_CMD_EXPECT: u32 = 0x0; // software expectation
pub const ID_EXPECT: u32 = 0xe001d55; // software expectation
pub const INTR_DEST_HI_EXPECT: u32 = 0x0; // software expectation
pub const INTR_DEST_LO_EXPECT: u32 = 0x0; // software expectation
pub const LLP_CONFIG_EXPECT: u32 = 0x3ff1810; // software expectation
pub const REQ_TIMEOUT_EXPECT: u32 = 0xfffff; // software expectation
pub const STATUS_EXPECT: u32 = 0x0; // software expectation
pub const TARGET_FLUSH_EXPECT: u32 = 0x0; // software expectation

#[cfg(test)]
mod tests {
    use super::*;

    #[test]
    fn llp_config_3ff1810() {
        assert_eq!(llp_config::null_timeout::get(0x3ff1810), 6);
        assert_eq!(llp_config::retry_limit::get(0x3ff1810), 1023);
        assert_eq!(llp_config::max_burst::get(0x3ff1810), 16);
    }

    #[test]
    fn widget_control_32f() {
        assert_eq!(widget_control::crossbar_credit::get(0x32f), 0);
        assert_eq!(widget_control::system_endian::get(0x32f), 1);
        assert_eq!(widget_control::max_transactions::get(0x32f), 18);
        assert_eq!(widget_control::widget_number::get(0x32f), 15);
    }

    #[test]
    fn widget_id_c003555() {
        assert_eq!(widget_id::revision::get(0xc003555), 0);
        assert_eq!(widget_id::part::get(0xc003555), 49155);
        assert_eq!(widget_id::manufacturer::get(0xc003555), 682);
    }
}
