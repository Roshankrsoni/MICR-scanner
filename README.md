# react-native-check-scan-micr

[![npm version](https://img.shields.io/npm/v/react-native-check-scan-micr.svg)](https://www.npmjs.com/package/react-native-check-scan-micr)
[![npm downloads](https://img.shields.io/npm/dm/react-native-check-scan-micr.svg)](https://www.npmjs.com/package/react-native-check-scan-micr)
[![License: MIT](https://img.shields.io/npm/l/react-native-check-scan-micr.svg)](https://www.npmjs.com/package/react-native-check-scan-micr)
[![Product Hunt](https://img.shields.io/badge/Product%20Hunt-OpenMICR-DA552F?logo=producthunt&logoColor=white)](https://www.producthunt.com/products/openmicr)
[![React Native Directory](https://img.shields.io/badge/React%20Native%20Directory-Listed-61DAFB?logo=react&logoColor=white)](https://reactnative.directory/package/react-native-check-scan-micr)
[![DevHunt](https://img.shields.io/badge/DevHunt-OpenMICR-FFFF00)](https://devhunt.org/tool/openmicr)

**Read the MICR line from a cheque photo on Android and iOS, entirely on device.** Pass a local image URI to `scanMICR` to get the recognised line, digit groups and any fields the parser can identify.

[Quick start](#quick-start) · [API](#api) · [Cheque formats](#cheque-formats) · [Troubleshooting](#troubleshooting) · [Android demo](#android-demo) · [Releases](https://github.com/Roshankrsoni/react-native-check-scan-micr/releases)

The library reads the printed characters along the bottom of a cheque using a shared C++ engine. It requires no API key, network connection or model download at runtime. Your app supplies the photo and controls the review screen. The [Android demo](#android-demo) includes a camera and photo picker.

> **Review every result.** A readable line or a valid routing checksum cannot establish that a cheque is genuine or that an account exists. The scanner does not read handwriting, signatures or the amount written on the cheque.

## Quick start

Use React Native 0.76 or later with Android API 28+ or iOS 15.1+. The Android library compiles against SDK 36 and uses CMake and the NDK. Expo projects need a development build with the native module included. Expo Go cannot load it.

```sh
npm install react-native-check-scan-micr
```

For iOS, install the native dependencies from your project root.

```sh
(cd ios && pod install)
```

Rebuild the app for your target platform after installing or upgrading the package. Reloading JavaScript alone leaves the previous native module in place.

### Scan a photo

Call this function with the URI returned by your camera or image picker. The example distinguishes an unreadable photo from a failure to open the file.

```js
import { scanMICR } from 'react-native-check-scan-micr';

export async function readCheque(uri) {
  try {
    const result = await scanMICR(uri);

    if (result.status === 'unreadable') {
      return { screen: 'retake', message: result.message ?? 'No MICR code found' };
    }

    // Keep partial reads available for manual correction.
    return { screen: 'review', result };
  } catch (error) {
    if (error.code === 'E_IMAGE') {
      return { screen: 'choosePhoto', message: 'Please select a readable local photo.' };
    }
    throw error;
  }
}
```

| Platform | Accepted input |
| --- | --- |
| Android | A readable `content://` or `file://` URI. Keep the read grant active until the scan finishes. |
| iOS | A local `file:///` URI. Export Photos assets such as `ph://` references to a temporary file first. |

For a plain filesystem path, use your filesystem library to obtain a file URI. Remote URLs and Base64 data strings are unsupported.

## API

```ts
scanMICR(uri: string, checkType?: CheckType | 'auto'): Promise<ScanResult>
```

The default is `'auto'`. If your app knows the country, pass its profile as the second argument, for example `await scanMICR(uri, 'AUSCheck')`. A selected profile guides parsing. It cannot recover missing digits or confirm the country of issue.

### Example response

This Canadian example comes from the [parser test fixtures](tests/api.test.js). Notice how the branch and account numbers retain their leading zeroes.

```json
{
  "raw": "U854UT00428D934T009D158D2U",
  "groups": ["854", "00428", "934", "009", "158", "2"],
  "status": "review",
  "layout": "CA",
  "chequeNumber": "854",
  "branchNumber": "00428",
  "institutionNumber": "934",
  "transitNumber": "00428-934",
  "accountNumber": "009-158-2",
  "checkType": "CANCheck",
  "layoutSource": "inferred"
}
```

### Handling results

| `status` | Meaning | Recommended action |
| --- | --- | --- |
| `review` | The parser identified a familiar layout without flagging a known issue. | Show the photo and fields for confirmation. |
| `partial` | Some characters or fields are uncertain, a checksum failed, or the profile is experimental. | Show the raw line and available fields. Allow correction or a rescan. |
| `unreadable` | The scanner could not identify a usable MICR line. | Display `message` and offer another photo. |

Every response includes `raw`, `groups`, `status` and `layout`. The layout can be `null`. When available, `layoutSource` identifies whether the profile was `inferred` or `selected`. See the [TypeScript definitions](index.d.ts) for all optional fields.

In E-13B output, `T` means transit, `U` means on-us, `D` means dash and `A` means amount. A `?` marks an uncertain character. **Keep identifiers as strings** and preserve unknown characters. Removing a `?` can turn an incomplete account number into a plausible but incorrect one.

## Cheque formats

Automatic detection covers common US, Canadian and Indian layouts. It also checks for a French CMC-7 line with three matching zones. Select the other profiles explicitly.

| Country | `checkType` | `layout` | Fields the parser can return |
| --- | --- | --- | --- |
| United States | `USACheck` | `US` | `routingNumber`, `routingChecksumValid`, `accountNumber`, `chequeNumber` |
| Canada | `CANCheck` | `CA` | `chequeNumber`, `branchNumber`, `institutionNumber`, `transitNumber`, `accountNumber` |
| India | `INDCheck` | `IN` | `chequeNumber`, `micrCode`, `cityCode`, `bankCode`, `branchCode`, `accountField`, `transactionCode`, `amountFieldINRPaise` |
| France | `FRACheck` | `FR` | `chequeNumber`, `bankZone`, `accountZone` |
| Australia | `AUSCheck` | `AU` | `chequeNumber`, `bsb`, `accountNumber`, `transactionCode` |
| Israel | `ISRCheck` | `IL` | `chequeNumber`, `bankCode`, `branchCode`, `accountNumber` |
| Kuwait | `KWTCheck` | `KW` | `chequeNumber`, `sortCode`, `accountNumber` |
| United Arab Emirates | `UAECheck` | `AE` | `chequeNumber`, `sortCode`, `accountNumber` |

France, Australia, Israel, Kuwait and the UAE are **experimental**. Recognised lines for these profiles return `partial`. The French reader expects straight, high-contrast CMC-7 groups of 7, 12 and 12 digits. Kuwait and UAE parsing assumes cheque number, sort code and account number in that order. Bank layouts vary, and the profiles have no formal standards certification.

For India, `accountField` may contain only part of the account identifier. The optional `amountFieldINRPaise` comes from the encoded MICR line.

## Troubleshooting

| Symptom | What to check |
| --- | --- |
| No MICR code found | Include the full printed line and the symbols at both ends. Keep the cheque level, in focus and free of glare. |
| A small cheque in a large photo is missed | Crop excess background while keeping the entire line. Native decoders limit the longest edge to 2,400 pixels, so distant characters can lose detail. |
| Correct digits but missing fields | Check `raw` and `groups`. Try the known country profile. An unexpected field order can prevent parsing. |
| `E_IMAGE` | Confirm the file exists, the app can read it and the device can decode it. Reopen the picker if URI access has expired. |
| `Expected a local image URI` | Pass the URI string itself, rather than the picker response object. |
| `Unknown cheque format` | Use the exact case-sensitive profile name from the table or `'auto'`. |
| `OpenMicr is missing` | Check native autolinking, install iOS pods if applicable and rebuild the app. |

## Android demo

[Download a demo APK from GitHub Releases](https://github.com/Roshankrsoni/react-native-check-scan-micr/releases) or build one from the repository.

1. Choose a format or leave automatic detection enabled.
2. Open the camera or choose a photo. The live guide displays **No MICR code found** after repeated misses. Flash and zoom depend on the device.
3. Review the photo and highlighted JSON. Use the three actions to copy JSON, scan another cheque or adjust the scan area.

The Android demo keeps up to five JSON results in memory. History excludes photos. Clipboard copies can outlive the session. Avoid sending cheque images or scan results to analytics, logs or crash reports.

### Build locally

From the repository root, use JDK 17, Android SDK platform 36, Build Tools 36.0.0, NDK 27.1.12297006 and `zip`. Set `ANDROID_HOME` to your SDK directory. The script produces a test-signed `OpenMICR.apk`.

```sh
bash build-apk.sh
adb install -r OpenMICR.apk
```

## Development and evaluation

Run `npm test` with Node.js, Bash and a C++17 compiler. The suite covers recognition fixtures, field parsing and the JavaScript wrapper. Test camera capture, picker access and native integration separately on your target devices.

Run `npm run benchmark` after the [one-time setup](benchmark/README.md) to score the shipped reader without retraining. See the [interactive synthetic results](https://openmicr.vercel.app/benchmark.html) or use a private manifest of independently labelled photos. The report separates full-line matches, field matches, missed reads, false positives and native timing.

To reproduce the synthetic evaluation on macOS, run `bash training/rebuild.sh` with Swift, AppKit, `sips` and a C++17 compiler. **This retrains the classifier and overwrites [cpp/weights.hpp](cpp/weights.hpp).** Review the changes and rerun the tests before packaging.

Synthetic recognition results do not establish real-world accuracy. For a deployment, measure exact line matches, individual field matches and unreadable rates on authorised photos from different banks and devices. Keep evaluation images separate from training inputs.

[Report an issue](https://github.com/Roshankrsoni/react-native-check-scan-micr/issues) with the package version, device, OS, selected format and a fictional reproduction. Keep real cheque photos and customer details private.

## License

Project code is available under the [MIT License](LICENSE). Third-party training assets retain their own licences. GnuMICR is a separately obtained GPL training input. Its font binary is excluded from the npm package. The E-13B font uses SIL OFL 1.1, and Doubango tesseractMICR uses BSD-3-Clause.
