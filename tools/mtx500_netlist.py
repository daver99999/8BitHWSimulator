#!/usr/bin/env python3
"""Memotech MTX500 computer board 4000-04: netlist generator.

Source: MTX 500/512 Service Manual, Appendix 5 "Electronic circuit schematic MTX500 4000-04", sets 1 and 2
(the clean redraw, PDF pages 58-59).  Set 3 is the PAL video daughterboard (analog) and is not modelled.

Parts are named by the board grid location the drawing gives (U9F = grid 9F), because that is how the
schematic labels them and it is also what the silkscreen grid shows.  The IC number from the parts list is
carried in the value text where it is certain (see ICNUM).  Pins are as drawn.  Nothing is guessed silently:
every doubtful read is in unsure()."""
import os, sys
here = os.path.dirname(os.path.abspath(__file__))
chips = {}; nets = {}; UNSURE = []
V5, V12, VN5, VNEG, GND = '+5V', '+12V', '-5V', '-V', 'GND'


def part(ref, typ, pins, val=''):
    chips[ref] = (typ, val, pins)


def net(name, *pins):
    nets.setdefault(name, []).extend(pins)


def unsure(s):
    UNSURE.append(s)


def U(loc):
    return 'U' + loc


# parts-list IC numbers that are certain (single chip of its type, or matched by function)
ICNUM = {'10A': 'IC7', '8A': 'IC6', '6A': 'IC4', '9F': 'IC40', '5E': 'IC30', '10E': 'IC35', '6E': 'IC31',
         '9E': 'IC34', '9C': 'IC18', '8H': 'IC45', '9H': 'IC46', '7A': 'IC5', '5B': 'IC9', '7E': 'IC32',
         '8B': 'IC11'}


def ic(loc, typ, pins, val=''):
    tag = ICNUM.get(loc)
    part(U(loc), typ, pins, (tag + ' ' if tag else '') + val)


def rc(ref, typ, val, a, b):
    """two-pin passive between nets a and b"""
    part(ref, typ, 2, val)
    net(a, ref + '.1'); net(b, ref + '.2')


def pwr(loc, vcc, gnd):
    net(V5, U(loc) + '.%d' % vcc); net(GND, U(loc) + '.%d' % gnd)


def bus(prefix, pins, loc, n=8):
    for i, p in enumerate(pins):
        net('%s%d' % (prefix, i), '%s.%d' % (U(loc), p))


A = ['A%d' % i for i in range(16)]
D = ['D%d' % i for i in range(8)]

# ======================================================================================================================
# SHEET 2: CPU, CTC, ROMs, decode, memory, clock
# ----------------------------------------------------------------------------------------------------------------------
# Z80A CPU 10A (IC7)
ic('10A', 'Z80A', 40, 'Z80A CPU'); pwr('10A', 11, 29)
for n, p in zip(A, [30, 31, 32, 33, 34, 35, 36, 37, 38, 39, 40, 1, 2, 3, 4, 5]): net(n, U('10A') + '.%d' % p)
for n, p in zip(D, [14, 15, 12, 8, 7, 9, 10, 13]): net(n, U('10A') + '.%d' % p)
for n, p in (('M1', 27), ('MREQ', 19), ('IORQ', 20), ('RD', 21), ('WR', 22), ('RFSH', 28), ('HALT', 18), ('WAIT', 24),
             ('INT', 16), ('NMI', 17), ('BUSRQ', 25), ('BUSAK', 23), ('RESET', 26), ('CPUPHI', 6)):
    net(n, U('10A') + '.%d' % p)
# 4 x 1K pull-ups: R19 WAIT, R10 INT, R11 NMI, R20 BUSRQ (the dots on the drawing)
for r, n in (('R19', 'WAIT'), ('R10', 'INT'), ('R11', 'NMI'), ('R20', 'BUSRQ')):
    rc(r, 'R', '1K', V5, n)
unsure('R19/R10/R11/R20 (4 x 1K) pull-up order: read from the dots on the drawing (R19 WAIT, R10 INT, R11 NMI, R20 BUSRQ); '
       'electrically all four are the same value so it makes no difference to behaviour.')

# Z80A CTC 8A (IC6).  Vcc/GND are not drawn; standard Z80 CTC DIP28 (+5V pin 5, GND pin 24).
ic('8A', 'Z80CTC', 28, 'Z80A CTC'); pwr('8A', 5, 24)
net('CT3', U('8A') + '.20'); net('CK13', U('8A') + '.22', U('8A') + '.21'); net('VDPINT', U('8A') + '.23')
rc('R9', 'R', '4K7', V5, 'CTC_IEI'); net('CTC_IEI', U('8A') + '.13')
net('CTCPHI', U('8A') + '.15'); net('RESET', U('8A') + '.17'); net('RD', U('8A') + '.6'); net('IORQ', U('8A') + '.10')
net('M1', U('8A') + '.14'); net('PE8T11', U('8A') + '.16'); net('A0', U('8A') + '.18'); net('A1', U('8A') + '.19')
net('INT', U('8A') + '.12'); net('IE0', U('8A') + '.11')
for i, p in enumerate([25, 26, 27, 28, 1, 2, 3, 4]): net('D%d' % i, U('8A') + '.%d' % p)
net('CTC_ZC0', U('8A') + '.7')            # NC on the drawing
net('CTC_ZC1', U('8A') + '.8'); net('CTC_ZC2', U('8A') + '.9')
# ZC1 / ZC2 -> serial clock outputs through two sections of 74LS04 6B
ic('6B', 'LS04', 14, '74LS04'); pwr('6B', 14, 7)
net('CTC_ZC1', U('6B') + '.3'); net('SERP1', U('6B') + '.4')
net('CTC_ZC2', U('6B') + '.1'); net('SERP2', U('6B') + '.2')

# ROM A 9H (16K, IC46) and ROM B 8H (8K, IC45).  28-pin mask ROMs, pins as drawn.
for loc in ('9H', '8H'):
    ic(loc, 'ROM16K' if loc == '9H' else 'ROM8K', 28, '16K OS/BASIC' if loc == '9H' else '8K ASSEM')
    u = U(loc)
    net(V5, u + '.1', u + '.28'); net(GND, u + '.14')
    for i, p in enumerate([10, 9, 8, 7, 6, 5, 4, 3]): net('A%d' % i, u + '.%d' % p)
    net('A8', u + '.25'); net('A9', u + '.24'); net('A10', u + '.21')
    for i, p in enumerate([11, 12, 13, 15, 16, 17, 18, 19]): net('D%d' % i, u + '.%d' % p)
net('CEA', U('9H') + '.22'); net('CE64B', U('8H') + '.22')
# The two ROMs share link-selected pins 2, 20, 23, 26 and 27.
for n in ('ROM_P2', 'ROM_P23', 'ROM_P20', 'ROM_P26', 'ROM_P27'):
    pass
net('ROM_P2', U('9H') + '.2', U('8H') + '.2')
net('ROM_P26', U('9H') + '.26', U('8H') + '.26')
net('ROM_P23', U('9H') + '.23', U('8H') + '.23')
net('ROM_P20', U('9H') + '.20', U('8H') + '.20')
net('ROM_P27', U('9H') + '.27', U('8H') + '.27')
# links.  Parts list says which are fitted (wire links LK1c, 2c, 3h, 4c, 5c, 6 (2r 4c), 7 (4), 10, 11).
# Each lettered position is its own 2-pad link; a fitted one is a wire (modelled as a 0 ohm resistor).
def link(ref, a, b, fitted, why=''):
    part(ref, 'LINK' if not fitted else 'WIRELINK', 2, 'fitted' if fitted else 'DASHED (not fitted)')
    net(a, ref + '.1'); net(b, ref + '.2')

link('LK1ab', 'ROM_P26', V5, False);   link('LK1c', 'ROM_P26', 'A13', True)
link('LK2ab', 'ROM_P23', 'A12', False); link('LK2c', 'ROM_P23', 'A11', True)
link('LK4ab', 'ROM_P20', 'A11', False); link('LK4c', 'ROM_P20', 'RD', True)
link('LK5a', 'ROM_P2', GND, False);     link('LK5b', 'ROM_P2', 'A13', False); link('LK5c', 'ROM_P2', 'A12', True)
link('LK13h', 'ROM_P27', V5, True);     link('LK13l', 'ROM_P27', GND, False)
unsure('ROM links: which positions are fitted comes from the parts list text ("LK1c, 2c, 3h, 4c, 5c, 6 (2r4c), 7 (4), 10, 11"); '
       'it was written for the 4000-04 production board.  "3h" is read as LK13 position h (the drawing has no LK3 on this sheet). '
       'The user board links must be checked against the photos.')
unsure('ROM A is taken as the 16K IC46 (it is the one enabled by CEA) and ROM B as the 8K IC45 (enabled by CE64B); the grid-to-IC numbering for '
       'these two is read from the parts list sizes, not from the silkscreen.')

# PAL 6A (IC4, PAL14L4).  Outputs O1 CEA, O2 (->6B inverter), O3 NA15, O4 (-> RAS/CAS timing).
# Inputs are drawn as bare arrows with NO signal names, so the input nets are named after the pin.
ic('6A', 'PAL14L4', 20, 'PAL14L4'); pwr('6A', 20, 10)
# MEASURED on David's board 2026-11-29 (continuity, one pin at a time): the PAL's inputs.  Pin 11 is tied to +5V (not to ground as the LK7 reading suggested).
PAL_INFERRED = {1: 'A13', 2: 'A14', 3: 'A15', 4: 'P2', 5: 'R1', 6: 'R2', 7: 'P1', 8: 'MREQ', 9: 'RD', 12: 'P0', 13: 'RECPM', 18: 'P3', 19: 'R0'}
for p in (1, 2, 3, 4, 5, 6, 7, 8, 9, 12, 13, 18, 19):
    net(PAL_INFERRED[p], U('6A') + '.%d' % p)
net('CEA', U('6A') + '.17'); net('PAL_O2', U('6A') + '.16', U('6B') + '.11'); net('NA15', U('6A') + '.15')
net('PAL_O4', U('6A') + '.14')
# LK7 chooses pin 11 (I10): position 2 = +5V, position 4 = 0V.  MEASURED on David's board: pin 11 is at +5V (continuity to IC4 pin 20), so position 2 is the fitted one
# (the parts list "7 (4)" does not apply to his board).
net('PAL_I11', U('6A') + '.11')
link('LK7p2', 'PAL_I11', V5, True); link('LK7p4', 'PAL_I11', GND, False)
unsure('PAL IC4 (PAL14L4): the INPUT pins are measured on David\'s board (A13 A14 A15 P2 R1 R2 P1 /MREQ /RD +5V P0 RECPM P3 R0 on pins 1-9, 11-13, 18, 19); the OUTPUT '
       'pins are as drawn and still to be measured; the fuse map is in no document, so the machine model uses a behavioural PAL built from MEMU\'s memory map.')
# R0/R1/R2 wired-AND with a 4K7 pull-up (R13): they feed ROM chip-select logic
net('ROMX', U('6B') + '.9'); rc('R13', 'R', '4K7', V5, 'ROMX')
for r, n in (('DR0', 'R0'), ('DR1', 'R1'), ('DR2', 'R2')):
    part('D' + r, 'DIODE', 2, '1N4148 anode ROMX')
    net('ROMX', 'D' + r + '.1'); net(n, 'D' + r + '.2')
net('PAL_O2B', U('6B') + '.10')
ic('5B', 'LS00', 14, '74LS00'); pwr('5B', 14, 7)
net('ROMX', U('5B') + '.12')
net('PAL_O2B', U('5B') + '.4', U('5B') + '.13')
net('ROMXB', U('6B') + '.8', U('5B') + '.5')
net('CE64B', U('5B') + '.6'); net('GROM', U('5B') + '.11')
unsure('R0/R1/R2 wired-AND diodes: the drawing shows three 1N4148 with the cathodes toward R0/R1/R2 (bar to the left) and a common node with the 4K7 R13; '
       'gate 5B/6B arrangement read from the drawing (CE64B = NAND(NOT ROMX, PAL_O2B), GROM = NAND(PAL_O2B, ROMX)).')

# RAS/CAS timing chain (74LS14 2B)
ic('2B', 'LS14', 14, '74LS14'); pwr('2B', 14, 7)
net('PAL_O4', U('2B') + '.3')
rc('R14', 'R', '680R', 'N2B4', 'N14'); net('N2B4', U('2B') + '.4')
net('N14', U('2B') + '.5'); rc('C6', 'C', '68pF', 'N14', GND)
net('MPX', U('2B') + '.6'); rc('R15', 'R', '330R', 'MPX', 'N15'); net('N15', U('2B') + '.9'); rc('C5', 'C', '47pF', 'N15', GND)
net('N2B8', U('2B') + '.8', U('5B') + '.10'); net('RFSH', U('5B') + '.9'); net('CAS', U('5B') + '.8')
net('RD', U('2B') + '.11'); net('READ', U('2B') + '.10')
net('MREQ', U('2B') + '.13'); net('N2B12', U('2B') + '.12', U('2B') + '.1'); net('RAS', U('2B') + '.2')
unsure('The 4000-04 timing-chain modification (October 1984, manual p.44): R14 680R -> 330R and C6 68pF -> 33pF (or left out) to cure intermittent '
       'fire-ups.  The drawing shows the ORIGINAL values 680R / 68pF.  If the owner board has been modified, set those two values to match.')

# I/O decode (74LS27 7A, 74LS04 6B, 74LS08 7E, 74LS138 7C/7D, 74LS00 5B gate 4)
ic('7A', 'LS27', 14, '74LS27'); pwr('7A', 14, 7)
for p, n in ((13, 'A7'), (1, 'A6'), (2, 'A5')): net(n, U('7A') + '.%d' % p)
net('NR765', U('7A') + '.12', U('6B') + '.13', U('7E') + '.5')
net('NR765B', U('6B') + '.12', U('7A') + '.5')
net('A4', U('7A') + '.4', U('7A') + '.11'); net('A2', U('7A') + '.3')
net('NR_A', U('7A') + '.6', U('5B') + '.2')
net('A3', U('5B') + '.1'); net('PE8T11', U('5B') + '.3')
net('M1', U('6B') + '.5'); net('M1B', U('6B') + '.6', U('7A') + '.9'); net('IORQ', U('7A') + '.10')
net('IOEN2', U('7A') + '.8', U('7E') + '.4')
ic('7E', 'LS08', 14, '74LS08'); pwr('7E', 14, 7)
net('IOEN', U('7E') + '.6')
for loc in ('7C', '7D'):
    ic(loc, 'LS138', 16, '74LS138'); pwr(loc, 16, 8)
    net('IOEN', U(loc) + '.6'); net('A3', U(loc) + '.4')
    net('A2', U(loc) + '.3'); net('A1', U(loc) + '.2'); net('A0', U(loc) + '.1')
net('RD', U('7C') + '.5'); net('WR', U('7D') + '.5')
for i, p in ((0, 15), (3, 12), (4, 11), (5, 10), (6, 9), (7, 7)): net('IN%d' % i, U('7C') + '.%d' % p)
net('IN1', U('7C') + '.14', U('7E') + '.9'); net('IN2', U('7C') + '.13', U('7E') + '.10'); net('VDPRD', U('7E') + '.8')
for i, p in ((0, 15), (3, 12), (4, 11), (5, 10), (6, 9), (7, 7)): net('OUT%d' % i, U('7D') + '.%d' % p)
net('OUT1', U('7D') + '.14', U('7E') + '.12'); net('OUT2', U('7D') + '.13', U('7E') + '.13'); net('VDPWR', U('7E') + '.11')
unsure('7A LS27: the second A4 label (to pin 11) and the A4 (pin 4) label on the drawing are both "A4"; the IORQ/M1/A4 gate is read as '
       'NOR(A4, NOT M1, IORQ) and the PE8T11 gate as NAND(A3, NOR(A4, A2, NOT NOR(A7,A6,A5))): CTC at ports 8-11.')

# Clock (74S04 9D + XTAL1), divide by 193 9E
ic('9D', 'S04', 14, '74S04'); pwr('9D', 14, 7)
net('N9D1', U('9D') + '.1'); net('N9D2', U('9D') + '.2'); net('N9D3', U('9D') + '.3'); net('N9D4', U('9D') + '.4', U('9D') + '.5')
rc('R33', 'R', '560R', 'N9D1', 'N9D2'); rc('C14', 'C', '47nF', 'N9D2', 'N9D3'); rc('R32', 'R', '560R', 'N9D3', 'N9D4')
part('XTAL1', 'XTAL', 2, '4.000 MHz'); rc('C13', 'C', '27pF', 'N9D1', 'XT1A'); net('XT1A', 'XTAL1.1'); net('N9D4', 'XTAL1.2')
net('CLKX', U('9D') + '.6', U('9D') + '.11', U('9D') + '.9', U('9D') + '.13')
net('CPUPHI', U('9D') + '.10'); net('CTCPHI', U('9D') + '.8'); net('PHI', U('9D') + '.12')
rc('R35', 'R', '330R', V5, 'CPUPHI'); rc('R36', 'R', '330R', V5, 'CTCPHI')
ic('9E', 'LS193', 16, '74LS193'); pwr('9E', 16, 8)
net('CLKX', U('9E') + '.4'); net(V5, U('9E') + '.5', U('9E') + '.15', U('9E') + '.10', U('9E') + '.9')
net(GND, U('9E') + '.1', U('9E') + '.14'); net('CK13', U('9E') + '.7')
net('E_BORROW', U('9E') + '.13', U('9E') + '.11'); net('E_QA', U('9E') + '.3'); net('E_QB', U('9E') + '.2')
net('E_QC', U('9E') + '.6'); net('E_CARRY', U('9E') + '.12')

# DRAM address multiplexers (74LS157 6C, 6D) and LK6, 8 x 4164 on the main board
for loc, ins in (('6C', ((2, 3, 4), (14, 13, 12), (5, 6, 7), (11, 10, 9))), ('6D', ((2, 3, 4), (5, 6, 7), (11, 10, 9), (14, 13, 12)))):
    ic(loc, 'LS157', 16, '74LS157'); pwr(loc, 16, 8); net('MPX', U(loc) + '.1'); net(GND, U(loc) + '.15')
net('MA_6C_A1', U('6C') + '.2'); net('MA_6C_B1', U('6C') + '.3')
net('A13', U('6C') + '.14'); net('A6', U('6C') + '.13'); net('A12', U('6C') + '.5'); net('A5', U('6C') + '.6')
net('A11', U('6C') + '.11'); net('A4', U('6C') + '.10')
net('MPA7', U('6C') + '.4'); net('MPA6', U('6C') + '.12'); net('MPA5', U('6C') + '.7'); net('MPA4', U('6C') + '.9')
for a_pin, b_pin, an, bn in ((2, 3, 'A10', 'A3'), (5, 6, 'A9', 'A2'), (11, 10, 'A8', 'A1'), (14, 13, 'A7', 'A0')):
    net(an, U('6D') + '.%d' % a_pin); net(bn, U('6D') + '.%d' % b_pin)
net('MPA3', U('6D') + '.4'); net('MPA2', U('6D') + '.7'); net('MPA1', U('6D') + '.9'); net('MPA0', U('6D') + '.12')
# LK6 as measured on David's board: pad 2 (A14) -> R via a wire -> 6C.3 (mux B, column address bit 7); the top-middle pad (+5V) -> H via a
# wire -> 6C.2 (mux A, row address bit 7 tied high).  NA15 goes only to the "4" pad, which is not wired to anything.
link('LK6_2R', 'A14', 'MA_6C_B1', True); link('LK6_CH', V5, 'MA_6C_A1', True)
link('LK6_4', 'NA15', 'LK6_4_NC', False)
unsure('LK6 (measured): A14 -> mux B (column bit 7), +5V -> mux A (row bit 7), NA15 unused.  Row bit 7 tied high and A15 unused means only '
       '32K of the 64K DRAM array is addressed; the chips (OKI M3732H-20RS) are 32K x 1 parts, i.e. this is a 32K MTX500.')
MEM = ['5C', '2D', '3D', '4D', '4C', '5D', '2C', '3C']
for i, loc in enumerate(MEM):
    ic(loc, 'DRAM64K', 16, '4164')
    u = U(loc)
    net(V5, u + '.8'); net(GND, u + '.16')
    for pin, n in ((5, 'MPA0'), (7, 'MPA1'), (6, 'MPA2'), (12, 'MPA3'), (11, 'MPA4'), (10, 'MPA5'), (13, 'MPA6'), (9, 'MPA7')):
        net(n, u + '.%d' % pin)
    net('CAS', u + '.15'); net('RAS', u + '.4'); net('READ', u + '.3')
    net('D%d' % i, u + '.2', u + '.14')
unsure('Main RAM 4164 data-bit order: the drawing shows an unlabelled arrow below each chip.  Left-to-right on the drawing (5C,2D,3D,4D,4C,5D,2C,3C) is taken '
       'as D0..D7.  Needs a continuity check on the board.')

# Reset circuit (4070B 9C, J1/19 reset button) and tape-in (TL081 10E, 4070B)
ic('9C', 'CD4070', 14, 'CD4070B'); pwr('9C', 14, 7)
net('J1_19', 'J1.19'); rc('R17', 'R', '33R', 'J1_19', 'RSTN'); rc('R18', 'R', '10K', V5, 'RSTN')
part('D13', 'DIODE', 2, '1N4148 anode RSTN'); net('RSTN', 'D13.1'); net(V5, 'D13.2')
rc('C11', 'C', '10uF', 'RSTN', GND); rc('R16', 'R', '100K', 'RSTN', 'RSTG')
net('RSTG', U('9C') + '.1'); net(GND, U('9C') + '.2', 'J1.20'); net('RESET', U('9C') + '.3'); rc('R64', 'R', '820K', 'RESET', 'RSTG')
net(V5, U('9C') + '.12', U('9C') + '.13'); net('NC9C11', U('9C') + '.11')
# tape output: 74LS74 6E section 2 -> XOR 9C -> C60 -> R28a -> J3
ic('6E', 'LS74', 14, '74LS74'); pwr('6E', 14, 7)
net('OUT3', U('6E') + '.3'); net('LCD0', U('6E') + '.2'); net(V5, U('6E') + '.4', U('6E') + '.1'); net('NC6E6', U('6E') + '.6')
net('CSTT_Q', U('6E') + '.5', U('9C') + '.9'); net(GND, U('9C') + '.8'); net('CSTT_X', U('9C') + '.10')
rc('C60', 'C', '100nF', 'CSTT_X', 'CSTT_N'); rc('R28a', 'R', '470R', 'CSTT_N', 'CSTT_OUT'); rc('R27A', 'R', '470R', 'CSTT_OUT', GND)
part('J3', 'CONN', 2, 'tape out jack'); net('CSTT_OUT', 'J3.1'); net(GND, 'J3.2')
unsure('R28a is read as 470R on the drawing label "R28a 470R" and R27A as 470R (the parts list has R28a 47K); check against the board.')
# strobe flip-flop (6E second half): PRE=RESET, CLK=IN4, D=+5V, CLR=IN0, Q=/STROBE
net('RESET', U('6E') + '.10'); net('IN4', U('6E') + '.11'); net(V5, U('6E') + '.12'); net('IN0', U('6E') + '.13')
net('STROBE', U('6E') + '.9'); net('NC6E8', U('6E') + '.8')
# tape-in op-amp 10E (TL081)
ic('10E', 'TL081', 8, 'TL081CP'); net(V12, U('10E') + '.7'); net(VNEG, U('10E') + '.4')
rc('R40', 'R', '560R', V5, 'TBIAS'); rc('R34', 'R', '560R', 'TBIAS', GND)
rc('R39', 'R', '10K', 'TBIAS', 'TPLUS'); net('TPLUS', U('10E') + '.3')
rc('R37', 'R', '10K', 'TBIAS', 'TMINUS'); net('TMINUS', U('10E') + '.2')
rc('R38', 'R', '10K', 'TMINUS', 'TIN'); rc('C58', 'C', '100nF', 'TIN', 'J2_1'); part('J2', 'CONN', 2, 'tape in jack')
net('J2_1', 'J2.1'); net(GND, 'J2.2')
net('TOUT', U('10E') + '.6'); rc('R29', 'R', '820K', 'TOUT', 'TPLUS')
rc('C61', 'C', '100nF', V12, GND); rc('C59', 'C', '100nF', VNEG, GND)
rc('R31', 'R', '4K7', 'TOUT', 'TCMP'); rc('R30', 'R', '100K', 'TCMP', 'TCMP2'); rc('C12', 'C', '68pF', 'TCMP2', GND)
part('ZD1', 'ZENER', 2, '4V7'); net('TCMP', 'ZD1.1'); net(GND, 'ZD1.2')
net('TCMP', U('9C') + '.5'); net('TCMP2', U('9C') + '.6'); net('CT3', U('9C') + '.4')
unsure('TAPE-IN analog (TL081 10E, R29-R40): R29 820K is read as positive feedback to the + input; the exact node joining R29/R39/the bias divider '
       'is hard to see on the drawing.  Pin 1/5/8 are not connected.  Not needed for logic simulation; kept for fault tracing.')

# ======================================================================================================================
# SHEET 1: ports, keyboard, printer, sound, video, power
# ----------------------------------------------------------------------------------------------------------------------
# 2E 74LS244: D bus -> LCD bus (both enables grounded)
ic('2E', 'LS244', 20, '74LS244'); pwr('2E', 20, 10); net(GND, U('2E') + '.1', U('2E') + '.19')
for i, (a, y) in enumerate(zip([8, 11, 6, 13, 4, 15, 2, 17], [12, 9, 14, 7, 16, 5, 18, 3])):
    net('D%d' % i, U('2E') + '.%d' % a); net('LCD%d' % i, U('2E') + '.%d' % y)
# 3A 74LS273: keyboard drive latch (OUT 5) with diodes to DR0..DR7
ic('3A', 'LS273', 20, '74LS273'); pwr('3A', 20, 10)
for i, (d, q) in enumerate(zip([13, 14, 17, 18, 3, 4, 7, 8], [12, 15, 16, 19, 2, 5, 6, 9])):
    net('LCD%d' % i, U('3A') + '.%d' % d); net('DQ%d' % i, U('3A') + '.%d' % q)
net('OUT5', U('3A') + '.11'); net('RESET', U('3A') + '.1')
for i, dn in enumerate(['D4', 'D3', 'D2', 'D1', 'D5', 'D6', 'D7', 'D8']):
    part(dn, 'DIODE', 2, '1N4148 anode DR%d' % i); net('DR%d' % i, dn + '.1'); net('DQ%d' % i, dn + '.2')
# 2A 74LS244: keyboard columns KB0..KB7 with 8 x 10K pull-ups (IN 5)
ic('2A', 'LS244', 20, '74LS244'); pwr('2A', 20, 10); net('IN5', U('2A') + '.1', U('2A') + '.19')
for i, (a, y) in enumerate(zip([11, 13, 15, 17, 2, 4, 6, 8], [9, 7, 5, 3, 18, 16, 14, 12])):
    net('KB%d' % i, U('2A') + '.%d' % a); net('D%d' % i, U('2A') + '.%d' % y)
for r, i in (('R5', 0), ('R6', 1), ('R7', 2), ('R8', 3), ('R1', 4), ('R2', 5), ('R3', 6), ('R4', 7)):
    rc(r, 'R', '10K', V5, 'KB%d' % i)
unsure('Keyboard column pull-up order R5,R6,R7,R8,R1,R2,R3,R4 -> KB0..KB7 is read left to right on the drawing; all are 10K so behaviour is the same.')
# 1D 74LS244: KB8/KB9 + language switch (IN 6) and printer status (IN 4)
ic('1D', 'LS244', 20, '74LS244'); pwr('1D', 20, 10)
net('IN6', U('1D') + '.1'); net('IN4', U('1D') + '.19')
for d, y in ((0, 12), (1, 18), (2, 16), (3, 14)): net('D%d' % d, U('1D') + '.%d' % y)
net('KB8', U('1D') + '.8'); net('KB9', U('1D') + '.2'); net('SWA_A', U('1D') + '.4'); net('SWA_B', U('1D') + '.6')
for r, n in (('R23', 'KB8'), ('R22', 'KB9'), ('R25', 'SWA_A'), ('R24', 'SWA_B')): rc(r, 'R', '10K', V5, n)
part('SWA', 'SWITCH', 4, 'language switch'); net('SWA_A', 'SWA.2'); net('SWA_B', 'SWA.1'); net(GND, 'SWA.3', 'SWA.4')
for d, y, a, nm in ((0, 9, 11, 'BUSY'), (1, 3, 17, 'ERROR'), (2, 5, 15, 'PE'), (3, 7, 13, 'SLCT')):
    net('D%d' % d, U('1D') + '.%d' % y); net(nm, U('1D') + '.%d' % a)
rc('R21', 'R', '1K', V5, 'BUSY')
unsure('SWA language switch: drawn as two switch contacts (pins 1 and 2) to 0V; a 4-pin part with the two common pins grounded is modelled.  '
       'R22/R23/R24/R25 pull-up assignment (KB8, KB9, A2, A3 lines) read left to right.')
# 8B 74LS373: parallel input PIN0..PIN7 (OC = IN 7, G = INSTB with 4K7 pull-up R26)
ic('8B', 'LS373', 20, '74LS373'); pwr('8B', 20, 10)
for i, (q, d) in enumerate(zip([12, 15, 16, 19, 2, 5, 6, 9], [13, 14, 17, 18, 3, 4, 7, 8])):
    net('D%d' % i, U('8B') + '.%d' % q); net('PIN%d' % i, U('8B') + '.%d' % d)
net('IN7', U('8B') + '.1'); net('INSTB', U('8B') + '.11'); rc('R26', 'R', '4K7', V5, 'INSTB')
# 8E 74LS374: parallel output POT0..POT7 (CLK = OUT 7, OC = OTSTB)
ic('8E', 'LS374', 20, '74LS374'); pwr('8E', 20, 10)
for i, (d, q) in enumerate(zip([13, 8, 7, 14, 17, 4, 18, 3], [12, 9, 15, 6, 16, 5, 19, 2])):
    net('LCD%d' % i, U('8E') + '.%d' % d); net('POT%d' % i, U('8E') + '.%d' % q)
net('OUT7', U('8E') + '.11'); net('OTSTB', U('8E') + '.1')
# 5A 74LS273 (drawn "75LS375"): bank / paging latch (OUT 0), RESET clears
ic('5A', 'LS273', 20, '74LS273 (drawn 75LS375)'); pwr('5A', 20, 10)
for i, (d, q, nm) in enumerate(zip([13, 14, 17, 18, 3, 4, 7, 8], [12, 15, 16, 19, 2, 5, 6, 9],
                                   ['P0', 'P1', 'P2', 'P3', 'R0', 'R1', 'R2', 'RECPM'])):
    net('LCD%d' % i, U('5A') + '.%d' % d); net(nm, U('5A') + '.%d' % q)
net('OUT0', U('5A') + '.11'); net('RESET', U('5A') + '.1')
unsure('5A is drawn as "75LS375" but has 8 D, 8 Q, a clock and a clear: it is the 74LS273 of the parts list (IC2/IC3).  Q6 is labelled "P2"/"R2" '
       'overprinted on the drawing; it is taken as R2 (the PAL and the edge connector use R0/R2).')
# 1E 74LS374: second output port (OUT 4), outputs not connected on this sheet
ic('1E', 'LS374', 20, '74LS374'); pwr('1E', 20, 10); net(GND, U('1E') + '.1')
for i, (d, q) in enumerate(zip([13, 8, 7, 14, 17, 4, 18, 3], [12, 9, 6, 15, 16, 5, 2, 19])):
    net('LCD%d' % i, U('1E') + '.%d' % d); net('PRD%d' % i, U('1E') + '.%d' % q)
net('OUT4', U('1E') + '.11')
unsure('1E (OUT 4) is the printer data latch (MEMU: OUT 4 = printer data); its outputs end in unlabelled dots on the drawing and are taken as PRD0-PRD7 on J6.  4E OC pin 1 is not drawn: taken to ground.')
# 4E 74LS374 + 5E SN76489A sound
ic('4E', 'LS374', 20, '74LS374'); pwr('4E', 20, 10); net(GND, U('4E') + '.1'); net('OUT6', U('4E') + '.11')
ic('5E', 'SN76489', 16, 'SN76489AN')
for i, (d, q, s) in enumerate(zip([8, 13, 14, 7, 4, 17, 18, 3], [9, 12, 15, 6, 5, 16, 19, 2], [10, 11, 12, 13, 15, 1, 2, 3])):
    net('LCD%d' % i, U('4E') + '.%d' % d); net('SD%d' % i, U('4E') + '.%d' % q, U('5E') + '.%d' % s)
net(V5, U('5E') + '.16'); net(GND, U('5E') + '.8'); net('AUDHI_RAW', U('5E') + '.7')
net('SN_WE', U('5E') + '.4', U('5E') + '.5', U('7E') + '.2'); rc('R41', 'R', '2K2', V5, 'SN_WE')
net('IN3', U('7E') + '.1'); net('SN_CE', U('7E') + '.3', U('5E') + '.6'); net('PHI', U('5E') + '.14'); net('NC5E9', U('5E') + '.9')
rc('C57', 'CE', '10uF', V5, GND); rc('C17', 'C', '100nF', 'AUDHI_RAW', 'AUDHI')
unsure('SN76489 5E: WE and READY (pins 5, 4) are tied together and pulled up by R41 2K2; CE (pin 6) is driven by the AND (7E) of IN 3 and that node.  '
       'C57 10uF is drawn between +5V and the chip ground pin (pin 8); AUDLO is the 0V reference.')
# printer connector J6 (36 way), keyboard/joystick connectors J1, J4, J5, parallel port J7
part('J6', 'CONN', 36, 'printer port')
for p, n in ((1, 'STROBE'),) + ((11, 'BUSY'), (12, 'PE'), (13, 'SLCT'), (32, 'ERROR')):
    net(n, 'J6.%d' % p)
net(GND, 'J6.16', 'J6.17', 'J6.33', *['J6.%d' % p for p in range(19, 31)])
for i in range(8):
    net('PRD%d' % i, 'J6.%d' % (2 + i))
unsure('J6 right-hand pins 19-30 and 33 are read as the 0V returns (standard Centronics); pin 31 is not connected.')
part('J4', 'CONN', 9, 'keyboard connector 4')
for p, n in ((1, 'DR2'), (2, 'DR6'), (3, 'DR3'), (4, 'DR4'), (6, 'DR5'), (8, 'KB7')): net(n, 'J4.%d' % p)
part('J5', 'CONN', 9, 'keyboard connector 5')
for p, n in ((1, 'KB2'), (2, 'KB3'), (3, 'KB0'), (4, 'KB1'), (6, 'KB8'), (8, 'DR7')): net(n, 'J5.%d' % p)
part('J7', 'CONN', 20, 'user I/O port (8C)')
for p, n in ((1, 'POT0'), (2, 'POT2'), (3, 'POT4'), (4, 'POT6'), (5, 'OTSTB'), (6, 'PIN0'), (7, 'PIN2'), (8, 'PIN4'), (9, 'PIN6'), (10, 'INSTB'),
             (12, 'PIN7'), (13, 'PIN5'), (14, 'PIN3'), (15, 'PIN1'), (17, 'POT7'), (18, 'POT5'), (19, 'POT3'), (20, 'POT1')):
    net(n, 'J7.%d' % p)
net(V5, 'J7.11'); net(GND, 'J7.16')
part('J1', 'CONN', 20, 'keyboard ribbon')
for p, n in ((1, 'KB9'), (2, 'KB8'), (3, 'KB7'), (4, 'KB6'), (5, 'KB5'), (6, 'KB4'), (7, 'KB3'), (8, 'KB2'), (9, 'KB1'), (10, 'KB0'),
             (11, 'DR0'), (12, 'DR1'), (13, 'DR2'), (14, 'DR3'), (15, 'DR4'), (16, 'DR5'), (17, 'DR6'), (18, 'DR7')):
    net(n, 'J1.%d' % p)
# J1 pins 19 / 20 are the reset button (nets J1_19 and GND above)

# VDP TMS9929A 9F (IC40) and 8 x 4116 video RAM
ic('9F', 'TMS9929', 40, 'TMS9929A')
u = U('9F')
net('A1', u + '.13'); net('VDPRD', u + '.15'); net('VDPWR', u + '.14')
for i, p in enumerate([17, 18, 19, 20, 21, 22, 23, 24]): net('D%d' % i, u + '.%d' % p)
net('VDPV', u + '.33'); link('LK10', 'VDPV', V5, True, 'ferrite bead')
net('VDPRST', u + '.34'); link('LK9', 'VDPRST', 'RESET', True)
net('VDPINT', u + '.16'); net('VDPGND', u + '.12'); link('LK11', 'VDPGND', GND, True, 'ferrite bead')
net('XTAL2A', u + '.39'); net('XTAL2B', u + '.40'); part('XTAL2', 'XTAL', 2, '10.6875 MHz'); net('XTAL2A', 'XTAL2.1'); net('XTAL2B', 'XTAL2.2')
net('R-Y', u + '.38'); net('B-Y', u + '.35'); net('Y', u + '.36')
net('VWE', u + '.11'); net('VCAS', u + '.2'); net('VRAS', u + '.1')
for i, p in enumerate([10, 9, 8, 7, 6, 5, 4, 3]): net('VAD%d' % i, u + '.%d' % p)
for i, p in enumerate([32, 31, 30, 29, 28, 27, 26, 25]): net('RD%d' % i, u + '.%d' % p)
VRAM = [('4G', 7), ('4F', 6), ('5G', 5), ('5F', 4), ('6F', 3), ('7F', 2), ('7G', 1), ('6G', 0)]
for loc, rd in VRAM:
    ic(loc, 'DRAM16K', 16, '4116'); v = U(loc)
    net('VWE', v + '.3'); net('VRAS', v + '.4'); net('VCAS', v + '.15')
    net(V12, v + '.8'); net(V5, v + '.9'); net(VN5, v + '.1'); net(GND, v + '.16')
    for pin, ad in ((5, 0), (7, 1), (6, 2), (12, 3), (11, 4), (10, 5), (13, 6)): net('VAD%d' % ad, v + '.%d' % pin)
    net('RD%d' % rd, v + '.2', v + '.14')
unsure('TMS9929A (measured): RESET is pin 34 via LK9, Y is pin 36 (to J13 pin 5), LK10 fitted.  The 4116 data-OUT pins (14) are confirmed against the VDP RD pins: '
       '4G=RD7 (VDP pin 25), 4F=RD6, 5G=RD5, 5F=RD4, 6F=RD3, 7F=RD2, 7G=RD1, 6G=RD0 (VDP pin 32).  The 4116 data-IN pin (2) did NOT beep to VDP pin 25 on '
       '4G or to pin 25 of any other 4116: where pin 2 goes is unresolved, so the netlist still ties pin 2 to the same RD net (unverified).')
unsure('TMS9929A bit naming: the drawing calls pin 17 "CD0" and ties it to D0; the VDP datasheet numbers the same pin CD7.  The drawing is followed.')
# VDP-side links to the PAL video board (J13)
part('J13', 'CONN', 5, 'PAL board 5 way'); net('AUDHI', 'J13.1'); net(GND, 'J13.2'); net('B-Y', 'J13.3'); net('R-Y', 'J13.4')
net('Y', 'J13.5')
unsure('J13 (PAL video board connector): drawing sheet 1 shows R-Y -> J13/4, B-Y -> J13/3, Y -> J13/2 and audio on J13/1; sheet 3 (PAL board) shows Y on pin 5 '
       'and 0V on pin 2.  The VDP-board sheet number is used for R-Y/B-Y and the PAL-board sheet for Y (pin 5) and 0V (pin 2).')

# power supply (J9 DIN, sheet 1)
part('J9', 'CONN', 5, 'power DIN 5')
part('D14', 'DIODE', 2, 'IN4004'); part('D19', 'DIODE', 2, 'IN4004'); part('D15', 'DIODE', 2, 'IN5402'); part('D17', 'DIODE', 2, 'IN5402')
part('D16', 'DIODE', 2, 'IN4002'); part('D18', 'DIODE', 2, 'IN4002')
net('J9_1', 'J9.1', 'D14.1', 'D19.1'); net('P12R', 'D14.2', 'D19.2')
net('J9_2', 'J9.2', 'D15.1', 'D17.1', 'D16.2'); net('P5R', 'D15.2', 'D17.2')
net(GND, 'J9.3', 'J9.4'); net('J9_5', 'J9.5', 'D18.2'); net(VNEG, 'D18.1', 'D16.1')
unsure('Power supply (J9, D14-D19, REG1/REG2, Q4): J9/1 and J9/5 are drawn joined by a vertical wire in the drawing; the 4000-04 supply is modelled as '
       'two AC taps with half-wave rectifiers.  Unregulated nodes are labelled P12R / P5R.  Not needed for logic simulation.')
part('REG1', 'REG7812', 3, 'UA7812CKC'); net('P12R', 'REG1.1'); net(GND, 'REG1.2'); net(V12, 'REG1.3')
part('REG2', 'REG7805', 3, 'UA7805CKC'); net('P5B', 'REG2.1'); net(GND, 'REG2.2'); net(V5, 'REG2.3')
part('FS1', 'FUSE', 2, '3.15A'); net('P5R', 'FS1.1'); net('P5F', 'FS1.2')
part('Q4', 'PNP', 3, 'TIP2955'); net('P5F', 'Q4.2'); net('P5B', 'Q4.1'); net(V5, 'Q4.3')
rc('R62', 'R', '10R', 'P5F', 'P5B')
part('ZD2', 'ZENER', 2, '5V6'); net(V5, 'ZD2.1'); net(GND, 'ZD2.2')
part('ZD3', 'ZENER', 2, '5V1'); net(VN5, 'ZD3.1'); net(GND, 'ZD3.2')
rc('R60', 'R', '1K', VNEG, VN5)
for ref, val, a, b in (('C38', '1uF', V12, GND), ('C39', '1uF', 'P5B', GND), ('C40', '1uF', V5, GND), ('C49', '10uF', VN5, GND),
                       ('C51', '4700uF', 'P12R', GND), ('C52', '100nF', 'P12R', GND), ('C53', '100uF', VNEG, GND), ('C54', '100nF', VNEG, GND),
                       ('C55', '100nF', 'P5R', GND), ('C56', '4700uF', 'P5R', GND)):
    rc(ref, 'C', val, a, b)
unsure('Supply: Q4 TIP2955 (PNP) is drawn emitter from FS1, base through R62 10R, REG2 7805 input at the base node, collector on +5V; pin order is the order '
       'used by this simulator (1=base, 2=emitter, 3=collector), not the real package.  The note on the drawing says C51 = 4700uF and C53 = 100uF are '
       'correct and the MTX Operators Manual (1000uF / 470uF) is wrong.')

# edge connector J0/J10 (30 x 2, rows A and B)
part('J10', 'CONN', 60, 'expansion bus (A1-A30, B1-B30; pin 60+n = B n)')
EDGE_A = ['GROM', 'A1', 'A3', 'A5', None, 'A6', 'A8', 'A10', 'A12', 'A14', 'D0', 'D2', 'D4', 'D6', V5, V12, GND, 'RESET', 'IORQ', 'WR', 'PHI', 'HALT',
          'WAIT', 'NMI', 'IEO', 'P1', 'P3', 'R1', 'RECPM', 'SERP2']
EDGE_B = ['A0', 'A2', 'A4', GND, None, 'A7', 'A9', 'A11', 'A13', 'A15', 'D1', 'D3', 'D5', 'D7', V5, VNEG, GND, 'MREQ', 'RD', 'M1', 'RFSH', 'BUSAK',
          'BUSRQ', 'INT', 'P0', 'P2', 'R0', 'R2', 'SERP1', GND]
for i, n in enumerate(EDGE_A):
    if n: net(n, 'J10.%d' % (i + 1))
for i, n in enumerate(EDGE_B):
    if n: net(n, 'J10.%d' % (i + 31))
link('LK12', 'IE0', 'IEO', False)
unsure('Expansion edge connector rows 25-30 follow the Memotech Speculator schematic (Tony Brewer / Dave Stevenson, 2013), which lists each of the 5A outputs once: '
       'A25 CTCIEO, A26 P1, A27 P3, A28 R1, A29 /RE_CPM, A30 SER02; B25 P0, B26 P2, B27 R0, B28 R2, B29 SER01, B30 0V.  The MTX drawing repeated P1/P2 on those pins (misprint).  Row A pins 1-30 are J10.1-30 and row B pins 1-30 are J10.31-60 in this netlist.  The drawing labels pin A5/B5 "KEYWAY" (no '
       'contact).  LK12 (IE0 to the connector IEO) is shown as a 2-pad link, open (not in the parts list as fitted).  GROM on A1 is the /GROM output of 5B.')
net('GROM', 'J10.1')

# decoupling: 0.1 uF ceramics across the 5V rail near the logic (parts list: C16, C18, C21, C23-C27, C58-C61 etc; exact positions not drawn)
unsure('Decoupling capacitors from the parts list (C7-C10 47nF, C16/C18/C21/C23-C27 100nF, C17 etc.) are not placed individually; the schematic does not '
       'show them.  The drawn caps C5, C6, C11, C12, C13, C14, C17, C38-C40, C49-C61 are included.')


def write(out):
    with open(out, 'w') as f:
        for ref in sorted(chips, key=lambda r: (r.rstrip('0123456789ABCDEFGH'), r)):
            typ, val, n = chips[ref]
            f.write('chip %s %s|%s|%d\n' % (ref, typ, val, n))
        for name in sorted(nets):
            if nets[name]:
                f.write('net %s: %s\n' % (name, ' '.join(nets[name])))


if __name__ == '__main__':
    out = sys.argv[1] if len(sys.argv) > 1 else os.path.join(here, 'mtx500-netlist-src', 'mtx500.net')
    os.makedirs(os.path.dirname(out), exist_ok=True)
    seen = {}; bad = 0
    for name, pins in nets.items():
        for p in pins:
            if p in seen and seen[p] != name:
                print('PIN IN TWO NETS: %s in %s and %s' % (p, seen[p], name)); bad += 1
            seen[p] = name
    # every pin used must belong to a declared part and be within its pin count
    for name, pins in nets.items():
        for p in pins:
            ref, _, pin = p.rpartition('.')
            if ref not in chips:
                print('UNDECLARED PART: %s in net %s' % (ref, name)); bad += 1
            elif int(pin) > chips[ref][2] or int(pin) < 1:
                print('PIN OUT OF RANGE: %s in net %s' % (p, name)); bad += 1
    write(out)
    print('%s: %d parts, %d nets, %d errors' % (out, len(chips), len([n for n in nets if nets[n]]), bad))
    for u in UNSURE:
        print('  UNSURE:', u)
