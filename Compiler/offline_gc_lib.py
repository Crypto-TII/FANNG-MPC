# Copyright (c) 2024, Technology Innovation Institute, Yas Island, Abu Dhabi, United Arab Emirates.

from Compiler.instructions import OGC


class Circuit:
    ONLY_ANDS = 66001
    ANDS_XORS = 66002


def persist_circuits(circuit_id, total):
    OGC(circuit_id, total)
