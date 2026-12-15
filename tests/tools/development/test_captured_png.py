"""Exercise mixed PNG scanlines used by the native capture checks."""
import struct
import sys
import unittest
import zlib
from pathlib import Path

sys.path.insert(0, str(Path(__file__).resolve().parents[1] / "client"))
from test_startup import PNG_SIGNATURE, chunk, decoded_png


def capture_png(width, height, color, scanlines):
    header = struct.pack(">IIBBBBB", width, height, 8, color, 0, 0, 0)
    return (PNG_SIGNATURE + chunk(b"IHDR", header) +
            chunk(b"IDAT", zlib.compress(scanlines)) + chunk(b"IEND", b""))


class CapturedPngTests(unittest.TestCase):
    def test_filters_keep_previous_unmodified_row_for_rgb_and_rgba(self):
        methods = (0, 1, 0, 2, 3, 4, 0, 4)
        width = 3
        for channels, color in ((3, 2), (4, 6)):
            with self.subTest(channels=channels):
                stride = width * channels
                previous = bytes(stride)
                encoded = bytearray()
                expected = bytearray()
                for y, method in enumerate(methods):
                    line = bytes((59 * x + 97 * y + x * x * y) % 256 for x in range(stride))
                    encoded.append(method)
                    for x, value in enumerate(line):
                        left = line[x - channels] if x >= channels else 0
                        corner = previous[x - channels] if x >= channels else 0
                        above = previous[x]
                        estimate = left + above - corner
                        paeth = min((left, above, corner), key=lambda sample: abs(estimate - sample))
                        predictor = (0, left, above, (left + above) // 2, paeth)[method]
                        encoded.append((value - predictor) % 256)
                    for x in range(0, stride, channels):
                        expected.extend(line[x:x + channels])
                        if channels == 3:
                            expected.append(255)
                    previous = line
                png = capture_png(width, len(methods), color, encoded)
                self.assertEqual(decoded_png(png), (width, len(methods), bytes(expected)))

    def test_rejects_unknown_filter_after_unfiltered_row(self):
        png = capture_png(1, 2, 6, bytes((0, 1, 2, 3, 4, 5, 11, 12, 13, 14)))
        with self.assertRaisesRegex(AssertionError, "PNG scanline filter"):
            decoded_png(png)


if __name__ == "__main__":
    unittest.main()
