#!/usr/bin/env python3
"""Buzón de depuración del plugin rbmulti a través del depurador de PPSSPP.
mpdbg.py [-p PUERTO] state | cmd N [a0 a1 ...] | log"""
import struct, sys
sys.path.insert(0, '/home/deck/rbu-re/tools')
from ppdbg import PP

FIELDS = ['phase', 'role', 'my_mask', 'host_mask', 'frame', 'net_state', 'net_peers', 'n_sent', 'n_applied',
          'n_dropped', 'out_head', 'peer_ack', 'in_expect', 'last_rx', 'offset_ms', 'song_hash', 'thread_fb', 'n_stalls']
PHASES = ['OFF', 'MENU', 'LINK', 'PICK', 'SETUP', 'LOAD', 'HOLD', 'PLAY', 'PAUSE', 'END']

class MP:
    def __init__(self, port=34101):
        self.pp = PP(port)
        self.base = None
        for m in self.pp.modules():
            if m['name'] == 'rbmulti':
                data = self.pp.read(m['address'], m['size'])
                i = data.find(b'DBG!RMBU')
                if i >= 0:
                    self.base = m['address'] + i
        if self.base is None:
            raise RuntimeError('plugin rbmulti no encontrado')

    def state(self):
        raw = self.pp.read(self.base + 36, 4 * len(FIELDS) + 32)
        v = struct.unpack('<%dI' % len(FIELDS), raw[:4 * len(FIELDS)])
        d = dict(zip(FIELDS, v))
        d['phase'] = PHASES[d['phase']] if d['phase'] < len(PHASES) else d['phase']
        d['offset_ms'] = struct.unpack('<i', struct.pack('<I', d['offset_ms']))[0]
        x = self.pp.read(self.base + 36 + 4 * len(FIELDS) + 32, 40)
        if len(x) == 40:
            d.update(zip(['n_phr_sent', 'n_phr_appl', 'n_mult_ev', 'n_rel', 'mult100', 'captured', 'dbl', 'ext', 'raw_dbl', 'own_dbl'], struct.unpack('<10I', x)))
        d['song_hash'] = '%08x' % d['song_hash']
        d['top'] = raw[4 * len(FIELDS):].split(b'\0')[0].decode('latin1')
        return d

    def cmd(self, n, *args):
        a = list(args) + [0] * (6 - len(args))
        self.pp.write(self.base + 12, struct.pack('<6i', *[x if x < 0x80000000 else x - (1 << 32) for x in a]))
        self.pp.w32(self.base + 8, n)

if __name__ == '__main__':
    a = sys.argv[1:]
    port = 34101
    if a and a[0] == '-p':
        port = int(a[1]); a = a[2:]
    m = MP(port)
    if not a or a[0] == 'state':
        print(m.state())
    elif a[0] == 'cmd':
        m.cmd(int(a[1]), *[int(x, 0) for x in a[2:]])
        print('ok')
