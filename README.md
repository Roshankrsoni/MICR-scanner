# OpenMICR

**OpenMICR 0.4.1** is an experimental, offline MICR reader for React Native. It uses a shared C++ recognition engine with native Android and iOS bridges. The repository also includes an Android demonstration app.

The scanner reads a MICR line from a local image and returns the raw recognition plus heuristic field parsing. It supports common US, Canadian, and Indian cheque layouts, but it does not determine whether a cheque or account is genuine.

> **Safety:** Treat every result as unverified. Always compare it with the image and confirm it through a trusted banking workflow. Do not use this library by itself to authorise payments or authenticate cheques.

## Features

- Local image processing; the recognition engine does not send images to a server.
- Shared C++ recognition engine for Android and iOS.
- Raw text and partial results, including uncertain glyphs.
- Heuristic parsing for common US, Canadian, and Indian layouts.
- Android demo app with sample images, camera capture, image selection, and adjustable scan band.

The engine targets E-13B MICR characters. It can miss or misread characters when the line is blurred, skewed, folded, obscured, or printed in a non-standard layout.

## Compatibility

| Requirement | Supported version |
|---|---|
| React Native | 0.76 or later |
| Android | API 28 or later |
| iOS | 15.1 or later |

This package uses React Native's native-module bridge and interoperability support. **Expo Go cannot load it.** After installing the package, rebuild the native Android and iOS apps.

## Install

From this repository, create a package tarball:

```sh
npm pack
```

Install the generated `react-native-openmicr-0.4.1.tgz` in your React Native app:

```sh
npm install /path/to/react-native-openmicr-0.4.1.tgz
```

For iOS, install the pods and rebuild the app:

```sh
cd ios
pod install
cd ..
npx react-native run-ios
```

For Android, rebuild the app:

```sh
npx react-native run-android
```

The Android library is built with Android SDK 36. The Android demo build instructions are below.

## Use the API

Pass a local image URI to `scanMICR`:

```js
import { scanMICR } from 'react-native-openmicr';

try {
  const result = await scanMICR(imageUri);
  console.log(result.raw);
  console.log(result.layout, result.status);
} catch (error) {
  console.error('MICR scan failed:', error);
}
```

Use a `file://` URI on Android and iOS. Android also accepts a local `content://` URI. Remote URLs are not accepted. Images are decoded locally and resized for scanning.

Example result:

```json
{
  "raw": "T021000021T00341234U1234",
  "groups": ["021000021", "00341234", "1234"],
  "status": "review",
  "layout": "US",
  "routingNumber": "021000021",
  "routingChecksumValid": true,
  "accountNumber": "00341234",
  "chequeNumber": "1234"
}
```

The values above are an example of parser output, not proof that a routing number, account, or cheque is valid.

### Result fields

| Field | Type | Description |
|---|---|---|
| `raw` | string | Recognized line, including control symbols and inferred spaces. |
| `groups` | string[] | Digit groups split around control symbols or spaces. Leading zeroes are preserved. |
| `status` | string | `review`, `partial`, or `unreadable`. See below. |
| `layout` | string or null | `US`, `CA`, `IN`, or `null`, as guessed by the heuristic parser. |
| `routingNumber` | string | US routing number when recognized. |
| `routingChecksumValid` | boolean | Whether the US routing-number checksum arithmetic passes. This does not validate the cheque or account. |
| `cityCode`, `bankCode`, `branchCode` | string | Components parsed from an Indian MICR code. |
| `micrCode` | string | Indian MICR code when recognized. |
| `accountField` | string | Optional Indian account field when recognized; it may not be a complete account number. |
| `transactionCode` | string | Indian transaction code when recognized. |
| `amountField`, `amountFieldINRPaise` | string | Amount-related fields when recognized by the parser. |
| `chequeNumber` | string | Cheque or serial number when recognized. |
| `branchNumber`, `institutionNumber`, `transitNumber` | string | Canadian branch, institution, and combined transit fields when recognized. |
| `accountNumber` | string | Account field when recognized; interpretation depends on the layout. |

Fields other than `raw`, `groups`, `status`, and `layout` are optional. See [index.d.ts](index.d.ts) for the TypeScript declarations.

### Status and raw symbols

- `unreadable`: no characters were detected.
- `partial`: one or more characters are uncertain, or the parser could not confidently assign a supported layout or required fields.
- `review`: the parser recognized a layout without flagging an uncertain character. A result with this status still needs human review.

Control symbols in `raw` use these tokens:

| Token | MICR meaning |
|---|---|
| `T` | Transit |
| `A` | Amount |
| `U` | On-us |
| `D` | Dash |

A `?` marks an uncertain detected glyph. A missed glyph may be absent without a marker. Spaces are inferred, so compare both `raw` and `groups` with the source image.

## Layout support and limitations

The parser uses heuristics for common layouts; it does not implement every bank's format.

- **US:** Recognizes common personal and auxiliary-on-us arrangements. A routing checksum checks arithmetic only. A passing checksum does not confirm that the number belongs to a bank or that the cheque is valid.
- **Canada:** Supports common cheque layouts with a 5-digit branch number, 3-digit institution number, and account groups.
- **India:** Supports a 9-digit MICR code, optional account field, and transaction code. The parsed account field may be incomplete.

Ambiguous layouts, non-standard on-us ordering, merged characters, touching digits, strong perspective, folds, and overlapping marks can produce errors. Always inspect the raw recognition and original image.

## Android demo

The demo runs the native engine directly. It includes US, Canadian, and Indian sample images. You can select a horizontal cheque image or use the system camera. To retry a scan, move the scan band over the MICR line, adjust its height, and tap **Read selected line**. Tap or select the JSON result to copy it.

The demo requests no Internet permission. The external camera and image picker have their own privacy policies. Camera output is temporarily cached in app storage; an interruption may leave the cached file behind. Use fictional samples and do not submit private cheque photos or customer account details.

### Build the demo APK

From the repository root, run:

```sh
bash build-apk.sh
```

The script creates `OpenMICR.apk` in the repository root. It requires:

- JDK 17
- Android SDK platform 36 and build tools 36.0.0
- Android NDK 27.1.12297006
- `zip`
- Android SDK path set in `ANDROID_HOME`, or installed at `$HOME/Library/Android/sdk`

To install on a connected device with Android Debug Bridge:

```sh
adb install -r OpenMICR.apk
```

This is a test-signed build. The script creates `build/debug.keystore`; keep that key private and do not use it to sign a production release.

## Tests

Run the repository test suite with Bash, Node.js 20 or later, and a C++17 compiler:

```sh
npm test
```

The suite covers the C++ recognition fixtures, layout and field parsing, and the JavaScript API wrapper. The iOS module was compiled for the simulator; it was not exercised on a physical iOS device or inside an integrated React Native host during that build. Run device and host-app checks before release.

## Training and evaluation

To reproduce training and synthetic measurements, run this on macOS with Swift, AppKit, `sips`, and a C++17 compiler:

```sh
bash training/rebuild.sh
npm test
bash build-apk.sh
```

The training script rasterizes fonts and validation strips, retrains the classifier, rewrites `cpp/weights.hpp`, prints benchmark results, and rebuilds three fictional demo images. No dataset is bundled in the npm package. On its first run, it downloads a pinned, checksum-verified GnuMICR training font. For offline retraining, stage `build/GnuMICR.ttf` using the revision and SHA-256 listed in [training/font-source.sh](training/font-source.sh). App builds and inference use the checked-in weights and do not fetch fonts.

The classifier is multinomial logistic regression trained with 1,200,000 synthetic digit draws from two E-13B fonts and two custom prototype sets. The generated samples vary resolution, ink spread, erosion, contrast, tilt, shear, and noise. Recognition uses adaptive thresholding, baseline fitting, and a retry for tilted bands.

### Synthetic evaluation

Each strip was rendered in seven simulated scenes. A result counts as correct only when every digit and control symbol is recognized in order, ignoring whitespace. A missed read counts as a failure. The 30 additional source strips have no SHA-256 duplicates among the 138 development strips, but they are synthetic and share a generator.

| Scene | v0.4 development | v0.3 fresh | v0.4 fresh |
|---|---:|---:|---:|
| Clean | 138/138 | 30/30 | 30/30 |
| Slanted | 138/138 | 13/30 | 30/30 |
| Exposure gradient | 138/138 | 0/30 | 30/30 |
| Mild blur | 138/138 | 30/30 | 30/30 |
| Gradient, tilt, blur, and noise | 138/138 | 0/30 | 30/30 |
| 65% size, rotation, and clutter | 138/138 | 15/30 | 30/30 |
| 48% size, rotation, and clutter | 133/138 | 2/30 | 30/30 |

The 30 fresh samples are 30 unique sources, not 210 independent cheques. These measurements exclude field assignment and camera capture. They do not support a real-world accuracy claim. Before deployment, evaluate on authorised photos separated by device and bank, and review every result.

## Licensing and data sources

Project code is MIT licensed. Third-party assets keep their own licences.

- [GnuMICR by Eric Sandeen](https://github.com/alerque/gnumicr/tree/1e94676f26709922ce5627621f8ccb8590e5c35a) is a GPL training input obtained separately. Its font binary is not bundled in the app, source archive, or npm package.
- [E-13B font by Zachary Schneider](https://github.com/zaxbux/MICR_E13-B_Font) is licensed under SIL OFL 1.1; see [training/font/LICENCE.md](training/font/LICENCE.md). The SVGs are renamed by shape. Digits come from U+0030 through U+0039; T, A, U, and D come from U+2446 through U+2449.
- [Doubango tesseractMICR](https://github.com/DoubangoTelecom/tesseractMICR) is BSD-3-Clause; see [training/benchmark/LICENSE](training/benchmark/LICENSE). Its original A/B/C/D control labels map to T/A/U/D. The source IDs used for training and evaluation are documented in `training/holdout.txt`, `training/final.txt`, and `training/unseen/`.
- Layout references: [Payments Canada Standard 006](https://www.payments.ca/sites/default/files/standard006eng.pdf), [Federal Reserve image cash letter documentation](https://www.frbservices.org/), and [Reserve Bank of India publications](https://www.rbi.org.in/).

## Version 0.4.1

This version adds a second shape check for ambiguous 2 and 5 glyphs, an extra threshold retry for uncertain lines, and filtering for guide marks that extend below the baseline. For some US lines, it can infer serial-first ordering when a short serial follows the routing field and a spaced account ends with an on-us symbol. This remains heuristic. Failed checksums are preserved, and uncertain reads continue to use `?`.
