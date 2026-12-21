"""generated from devices/xtalk/registers.toml by defs-gen - do not edit, change the source
SPDX-License-Identifier: BSD-3-Clause
defs-gen 5
input sha256 91a5e57e9ff9813078368e1d2860dfcc709ce760941f84abb0f65cb2ba68a4c0
expected power-up values of the host interface's crosstalk"""

UNIT = 'xtalk'
REGISTERS = {}
WORDS = {'LLP_CONFIG': {'width': 32, 'grade': 'software expectation'}, 'WIDGET_CONTROL': {'width': 32, 'grade': 'software expectation'}, 'WIDGET_ERR_CMD': {'width': 32, 'grade': 'software expectation'}, 'WIDGET_ID': {'width': 32, 'grade': 'software expectation'}, 'WIDGET_INTDEST_UPPER': {'width': 32, 'grade': 'software expectation'}, 'WIDGET_STATUS': {'width': 32, 'grade': 'software expectation'}}
FIELDS = {'LLP_CONFIG': {'retry_limit': (25, 16), 'null_timeout': (15, 10), 'max_burst': (9, 0)}, 'WIDGET_CONTROL': {'force_bad_packet': (16, 16), 'crossbar_credit': (15, 12), 'clear_receive_count': (11, 11), 'clear_transmit_count': (10, 10), 'system_endian': (9, 9), 'max_transactions': (8, 4), 'widget_number': (3, 0)}, 'WIDGET_ERR_CMD': {'destination_id': (31, 28), 'source_id': (27, 24), 'packet_type': (23, 20), 'transaction_number': (19, 15), 'coherent': (14, 14), 'data_size': (13, 12), 'bandwidth_reservation': (11, 11), 'valid_byte_per_message': (10, 10), 'error': (9, 9), 'barrier': (8, 8)}, 'WIDGET_ID': {'revision': (31, 28), 'part': (27, 12), 'manufacturer': (11, 1)}, 'WIDGET_INTDEST_UPPER': {'vector': (31, 24), 'target_widget': (19, 16), 'address_high': (15, 0)}, 'WIDGET_STATUS': {'llp_receive_count': (31, 24), 'llp_transmit_count': (23, 16), 'pending': (4, 0)}}
ENUMS = {}
FIELD_ENUM = {}
CONSTANTS = {'CONTROL_EXPECT': {'value': 815, 'count': 1, 'stride': 1}, 'ERR_ADDR_HI_EXPECT': {'value': 0, 'count': 1, 'stride': 1}, 'ERR_ADDR_LO_EXPECT': {'value': 0, 'count': 1, 'stride': 1}, 'ERR_CMD_EXPECT': {'value': 0, 'count': 1, 'stride': 1}, 'ID_EXPECT': {'value': 234888533, 'count': 1, 'stride': 1}, 'INTR_DEST_HI_EXPECT': {'value': 0, 'count': 1, 'stride': 1}, 'INTR_DEST_LO_EXPECT': {'value': 0, 'count': 1, 'stride': 1}, 'LLP_CONFIG_EXPECT': {'value': 67049488, 'count': 1, 'stride': 1}, 'REQ_TIMEOUT_EXPECT': {'value': 1048575, 'count': 1, 'stride': 1}, 'STATUS_EXPECT': {'value': 0, 'count': 1, 'stride': 1}, 'TARGET_FLUSH_EXPECT': {'value': 0, 'count': 1, 'stride': 1}}
TESTS = [('LLP_CONFIG', 67049488, {'null_timeout': 6, 'retry_limit': 1023, 'max_burst': 16}), ('WIDGET_CONTROL', 815, {'crossbar_credit': 0, 'system_endian': 1, 'max_transactions': 18, 'widget_number': 15}), ('WIDGET_ID', 201340245, {'revision': 0, 'part': 49155, 'manufacturer': 682})]


def decode(name, value):
    """Field name -> value for a register or word."""
    return {f: (value >> lo) & ((1 << (hi - lo + 1)) - 1) for f, (hi, lo) in FIELDS[name].items()}


def encode(name, **fields):
    v = 0
    for f, x in fields.items():
        hi, lo = FIELDS[name][f]
        if x >> (hi - lo + 1):
            raise ValueError('%s.%s: %d does not fit' % (name, f, x))
        v |= x << lo
    return v


def describe(name, value):
    """decode, with enum labels where the field has an enum."""
    out = {}
    for f, x in decode(name, value).items():
        e = ENUMS.get(FIELD_ENUM.get('%s.%s' % (name, f)))
        out[f] = e.get(x, x) if e else x
    return out


def selftest():
    for name, value, expect in TESTS:
        got = decode(name, value)
        for f, want in expect.items():
            assert got[f] == want, (name, hex(value), f, got[f], want)
    return len(TESTS)


if __name__ == '__main__':
    print('%s: %d vectors ok' % (UNIT, selftest()))
