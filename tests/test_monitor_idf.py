"""Teste pentru clasificarea liniilor ESP-IDF, fără monitor activ sau placă."""

import unittest
from unittest.mock import patch

from monitor_idf import Operation


class MonitorTests(unittest.TestCase):
    @patch('monitor_idf.emit')
    def test_esptool_image_and_flash(self, emit):
        job = Operation('1', False)
        for line in ('Command: ninja all', 'esptool v5.7.0', 'Creating ESP32-C3 image...',
                     'Successfully created ESP32-C3 image.'):
            job.line(line.encode())
            emit.assert_called_with(94, '[BUILD] ' + line)
        self.assertFalse(job.flash)

        for command in ('Command: ninja flash', 'Command: ninja app-flash',
                        'Command: esptool.py write_flash 0x20000 app.bin'):
            job = Operation('2', False)
            job.line(command.encode())
            job.line(b'esptool v5.7.0')
            self.assertTrue(job.flash)
            emit.assert_called_with(95, '[FLASH] esptool v5.7.0')

    def test_object_progress(self):
        lines = [
            '[393/525] Building C object esp-idf/mbedtls/mbedtls/library/CMakeFiles/mbedx509.dir/error.c.obj',
            r'[2/3] Building CXX object D:\proiect cu spatii\warning.cpp.obj',
            '[3/3] Building ASM object driver/error.S.o',
            '[1/1] Building C object components/error-handler.c.obj',
        ]
        for verbose in (False, True):
            with patch('monitor_idf.emit') as emit:
                job = Operation('1', verbose)
                for line in lines:
                    job.line(line.encode())
                    emit.assert_called_with(94, '[BUILD] ' + line)
                self.assertEqual((job.errors, job.warnings), (0, 0))
                self.assertFalse(job.success)

    def test_diagnostics(self):
        cases = [
            ('error.c:12:8: error: invalid type', 'EROARE'),
            ('error.c:17:2: warning: unused variable', 'AVERTISMENT'),
            ('warning.c:18:1: fatal error: missing.h', 'EROARE'),
            ('src/error/module.c:4:2: warning: unused parameter', 'AVERTISMENT'),
            ('[4/5] Building C object file.c.obj: error: cannot open other.obj', 'EROARE'),
            ('[4/5] Building C object error.c.obj: warning: unused option', 'AVERTISMENT'),
            ('FAILED: error.c.obj', 'EROARE'),
            ('ninja: build stopped: subcommand failed.', 'EROARE'),
            ('CMake Error at CMakeLists.txt:3 (include):', 'EROARE'),
            ('A fatal error occurred: Failed to connect', 'EROARE'),
            ('\x1b[33mwarning: simulated warning\x1b[0m', 'AVERTISMENT'),
        ]
        for verbose in (False, True):
            for line, tag in cases:
                with self.subTest(line=line, verbose=verbose), patch('monitor_idf.emit') as emit:
                    job = Operation('1', verbose)
                    job.line(line.encode())
                    self.assertTrue(emit.call_args.args[1].startswith('[' + tag + ']'))
                    expected = (1, 0) if tag == 'EROARE' else (0, 1)
                    self.assertEqual((job.errors, job.warnings), expected)
