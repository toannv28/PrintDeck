# Release validation record

Date: 2026-12-31 · Tag: v10.0.0-alpha.1

| Check | Result |
|---|---|
| Source baseline SHA-256 | PASS: 49a848138633f5370fe006ccd356e8241bf0948abb71a97612f4e66094b6d2ad |
| Byte-for-byte reconstruction after explicit reversals | PASS: 710664 bytes |
| Ordered Arduino tabs / brace balance | PASS: 20 tabs |
| HTML source vs generated headers | PASS: dashboard, personalization, intelligence |
| Node JS syntax | PASS: 3 scripts |
| Native C++11 telemetry/profile checks | PASS |
| Native extracted C++ font/icon/HTML headers | PASS (host PROGMEM stub only) |
| CAD archive integrity / extracted text source | PASS |
| Complete ESP32 compile | NOT RUN: Arduino CLI/ESP32 toolchain not installed |
| Flash, hardware, 72-hour soak | NOT RUN: physical device not connected |
| Fresh CAD print or assembly | NOT RUN: retained original CAD |

Repeat with:
```bash
python3 tools/verify_foundation.py
bash tools/test_native.sh
sha256sum -c hardware/cad/SHA256SUMS
unzip -t hardware/cad/PrintDeck_CAD_V1_1_2.zip
```

Native tests prove only isolated module behavior and the static asset declarations in a host stub environment. Source equivalence does not establish identical boot behavior, Arduino preprocessor output, ESP32 binary size, or runtime performance.
