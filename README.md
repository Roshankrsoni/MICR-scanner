# OpenMICR 0.4.1

Experimental offline MICR reader for React Native and an Android demonstration app.
All recognition happens in the shared C++ engine. Never use an unverified read
to initiate a payment or authenticate a cheque.

## Demo

Install the test-signed Android 9+ APK. The demo runs the native engine directly.
Tap a US, CA or IN sample to check the JSON. Select a horizontal cheque photo
or use the system camera. For a retry, drag the band to the line, pinch to adjust
its height, then tap Read selected line. Select the JSON text to copy it.
The app requests no Internet permission. The external camera and picker have
their own privacy policies. Camera output is temporarily cached in app storage.
Interruption may leave the file there. Use fictional samples for testing.

## Integration

Run `npm pack`, install the local tarball in the app and rebuild the native projects.
Run pod install on iOS. Build with Android SDK 36 / minimum Android 28 or iOS 15.1+.
Uses native bridge interoperability. Expo Go cannot load this module.

```js
import { scanMICR } from 'react-native-openmicr';
const result = await scanMICR(localImageUri);
const displayText = JSON.stringify(result, null, 2);
```

Use file:// on both platforms or a local content:// URI on Android.
The application receives an object, including partial results.
Raw tokens T, A, U and D represent transit, amount, on-us and dash.
Spaces are inferred. A question mark indicates an uncertain detected glyph.
Skipped glyphs can be absent without a marker. Groups preserve leading zeroes.
The status is unreadable when nothing is detected, partial for uncertain or
unclassified reads, and review for recognised layouts. Review does not imply validity.

Common layouts supported by the heuristic parser include US personal and
auxiliary-on-us layouts, Canadian cheque / 5-digit branch / 3-digit institution /
account groups and Indian cheque / 9-digit sort code / optional account field /
transaction code. US checksum results test arithmetic only. An Indian account field
is not necessarily a complete account number. Ambiguous layouts, nonstandard
on-us ordering and merged characters may be wrong. Check the raw data.
The API types in index.d.ts document optional fields.

## Tests and builds

Run `npm test` with Bash, Node 20+ and C++17. Run `bash build-apk.sh` with JDK 17,
Android platform and build tools 36.0.0, NDK 27.1.12297006, zip and ANDROID_HOME.
The script creates a local signing key under build/. Keep that key private.
Builds of the JS package use the checked-in weights. No dataset is bundled in npm.
The iOS module was compiled for the simulator. Neither a physical device nor
an integrated React Native host was exercised during this build.

## Reproducing training and measurement

Run `bash training/rebuild.sh` from this directory on macOS with Swift, AppKit,
sips and C++17. The script rasterises the font and validation strips, retrains
the classifier, rewrites cpp/weights.hpp, prints benchmark results and rebuilds
the three fictional demo images. Then run `npm test` and rebuild the app.

The seeded trainer now makes 1,200,000 synthetic digit draws using two E-13B
fonts and two custom prototype sets. Sampling resolution, ink spread, erosion,
contrast cutoff, tilt, shear and pixel noise vary. The classifier is multinomial
logistic regression. Control marks are handled separately. Recognition uses
three fixed thresholds and an adaptive local mean, fits a baseline from
aligned components and retries tilted bands with bilinear resampling.
Strong perspective, folds, overlapping signatures and touching digits can
still cause missed characters. Only E-13B is targeted.

The training script obtains a pinned, checksum-verified copy of GnuMICR
on the first run. For offline retraining pre-stage build/GnuMICR.ttf using
the revision and SHA-256 in training/font-source.sh. App builds and inference
use the checked-in weights and never need to fetch fonts.

## Synthetic evaluation

Each strip was placed in seven simulated scenes. Scores below require every
digit and control symbol in order, ignoring whitespace. A missed read fails.
Source images for the 30 additional strips have no SHA-256 duplicates in
the 138 development strips. All are synthetic and share a generator.
The two columns on the right compare the same 30 strips on each release.

| Scene | v0.4 development | v0.3 fresh | v0.4 fresh |
|---|---:|---:|---:|
| Clean | 138/138 | 30/30 | 30/30 |
| Slanted | 138/138 | 13/30 | 30/30 |
| Exposure gradient | 138/138 | 0/30 | 30/30 |
| Mild blur | 138/138 | 30/30 | 30/30 |
| Gradient, tilt, blur and noise | 138/138 | 0/30 | 30/30 |
| 65% size, rotation and clutter | 138/138 | 15/30 | 30/30 |
| 48% size, rotation and clutter | 133/138 | 2/30 | 30/30 |

The fresh sample is 30 unique sources, not 210 independent cheques. These
metrics exclude field assignment and camera capture. No real-world 99%
claim is supported. Evaluate on authorised, device- and bank-disjoint photos
before deployment. Do not submit private cheque photos or customer account
details. The stress harness is tests/stress.cpp. Set DETAIL=1 to see errors
on the synthetic fixtures.

## Sources and licences

Project code is MIT. Third-party assets retain their own licences.

- [GnuMICR by Eric Sandeen](https://github.com/alerque/gnumicr/tree/1e94676f26709922ce5627621f8ccb8590e5c35a)
  is a GPL training input, obtained separately. No GnuMICR font binary is
  bundled in the application, source archive or npm package.
- [Zachary Schneider E-13B font](https://github.com/zaxbux/MICR_E13-B_Font)
  under SIL OFL 1.1, see training/font/LICENCE.md. SVGs renamed by shape.
  Digits originate from u0030 through u0039. T, A, U, D come from u2446 through u2449.
- [Doubango tesseractMICR](https://github.com/DoubangoTelecom/tesseractMICR)
  under BSD-3-Clause, see training/benchmark/LICENSE. For numeric ID N the
  original names are datasets/e13b/tesseract_e13b_font_generator_ plus N
  padded to eight digits and .tif or .gt.txt. Local labels are trimmed.
  Original A/B/C/D controls map to T/A/U/D. training/holdout.txt identifies
  the 26 and training/final.txt the 22 formerly held out in v0.3. All 138
  are development strips for v0.4. The 30 new pairs are in training/unseen.
- [Payments Canada Standard 006](https://www.payments.ca/sites/default/files/standard006eng.pdf)
- [Federal Reserve image cash letter documentation](https://www.frbservices.org/)
- [Reserve Bank of India publications](https://www.rbi.org.in/)

## 0.4.1 recognition changes

Ambiguous 2 and 5 shapes get a second check of their opposing open strokes
and horizontal bars. The decoder can retry uncertain lines at an additional
threshold. Guide marks extending below the baseline are excluded when grouping
symbols. For a US routing field followed by a short serial and a spaced account
ending in an on-us symbol, the parser can infer serial-first ordering. This
remains a heuristic. Compare the raw groups against the original. The scanner
preserves failed checksums and continues to emit ? on uncertain reads.
