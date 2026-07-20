"""The PARADIME hardware test rig: a wire-format mirror, a serial client, and a flasher.

This package is the Python side of the hardware-in-the-loop test suite: it
speaks the same framed protocol as the test-shell firmware so that pytest can
exercise real silicon over a serial connection.
"""
