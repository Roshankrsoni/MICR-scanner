# react-native-check-scan-micr

Free offline check scanner for React Native. No license key. No yearly fee. No time limit.

Scan a cheque photo and get the MICR line back as clean data. It reads the routing number, account number, and cheque number, fast and offline on the phone.

This library does one service only: check scanning with MICR. It does that one service well.

## The better choice for MICR check scanning

Scanbot Check Scanner is the MICR service from Scanbot. It is a good service, but it is paid, it needs a license, and it is one module inside a large paid SDK.

This library is built only for MICR check scanning. No extra modules. No license. No fee. Just scan and get your result.

| MICR check scanning only | react-native-check-scan-micr | Scanbot Check Scanner |
|---|---|---|
| Price | Free, MIT license, free forever | Paid, commercial license. Pricing on request, generally from $2,500 a year |
| License key | None needed, ever | Needed for full use |
| Time limit | None. Scan as much as you want, for as long as you want | Without a license it stops after 60 seconds per app session. 7 day trial license available |
| Works offline | Yes, fully on the device, nothing sent to a server | Yes, fully on the device |
| What it does | MICR check scanning only, purpose built | MICR check scanning, as one module in a large SDK |
| Check formats | US, Canada, India, with deep parsing for each | US, Canada, France, Australia, India, Israel, Kuwait, UAE |
| US routing check | Yes, routing checksum check built in | Reads routing number |
| India MICR parsing | Yes, 9 digit MICR code, city code, bank code, branch code, account field, transaction code, amount field | Reads MICR data for India |
| Canada parsing | Yes, branch number, institution number, transit number, account number | Reads MICR data for Canada |
| Setup | One function: scanMICR(imageUri) | Full SDK setup with license and config |
| Size and focus | Light, small, one job only | Large SDK with many scan types |
| Platforms | React Native, Android and iOS | React Native, Flutter, native, web, and more |

Why this library wins for MICR:

- Free beats paid. You pay $0, not $2,500 a year, for the same core job: read a MICR line from a cheque.
- No license beats a license. You install it and scan. No key, no sales call, no 60 second limit, no trial expiry.
- Focus beats size. Scanbot has to serve documents, barcodes, MRZ, and more. This library serves MICR only, so all of its engine is built for MICR characters.
- Simple beats heavy. One import, one function, one result. No large SDK to learn and maintain.
- Deep parsing beats basic reading. It does not just return digits. It splits the line into groups, checks the US routing checksum, and parses Indian and Canadian fields in detail.

## What it reads

It reads E-13B MICR characters from a local cheque photo.

Supported layouts:

- US: routing number with checksum check, account number, cheque number
- Canada: 5 digit branch number, 3 digit institution number, transit number, account number
- India: 9 digit MICR code with city code, bank code, and branch code, plus account field, transaction code, and amount field

It returns raw text, digit groups, status, and layout. Status is review, partial, or unreadable. A question mark marks an uncertain glyph.

It does not check if a cheque or account is real. Always compare the result with the photo and confirm it through a trusted banking workflow. Do not use this library alone to authorise payments.

## Built for high accuracy on MICR

This engine is built only for MICR, not for general text. It uses a shared C++ recognition engine with native Android and iOS bridges. The classifier was trained with 1,200,000 synthetic digit draws from two E-13B fonts and two custom prototype sets. Recognition uses adaptive thresholding, baseline fitting, and a retry for tilted bands.

Version 0.4.1 adds a second shape check for ambiguous 2 and 5 glyphs, an extra threshold retry for uncertain lines, and filtering for guide marks below the baseline.

Synthetic test, version 0.4.1: 30 fresh synthetic sources, each rendered in 7 scenes, scored 30 out of 30 in every scene: clean, slanted, exposure gradient, mild blur, gradient with tilt blur and noise, 65 percent size with rotation and clutter, and 48 percent size with rotation and clutter.

These are synthetic results. They do not support a real world accuracy claim. They exclude field assignment and camera capture. Test it on your own authorised cheque photos, split by device and bank, and review every result. That is the fair test for any MICR scanner, including Scanbot.

## Install

```sh
npm install react-native-check-scan-micr
```

This package uses a native module. Expo Go cannot load it. After install, rebuild your native Android and iOS apps.

For iOS:

```sh
cd ios
pod install
cd ..
npx react-native run-ios
```

For Android:

```sh
npx react-native run-android
```

Requirements: React Native 0.76 or later, Android API 28 or later, iOS 15.1 or later.

## Use it

Pass a local image URI to scanMICR:

```js
import { scanMICR } from 'react-native-check-scan-micr';

try {
  const result = await scanMICR(imageUri);
  console.log(result.raw);
  console.log(result.layout, result.status);
  console.log(result.routingNumber, result.accountNumber);
} catch (error) {
  console.error('MICR scan failed:', error);
}
```

Use a file:// URI on Android and iOS. Android also accepts a local content:// URI. Remote URLs are not accepted. Images are decoded locally and resized for scanning. Nothing is sent to a server.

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

This is example output, not proof that a routing number or account is valid.

### Result fields

- raw: recognized line, with control symbols and inferred spaces
- groups: digit groups split around control symbols or spaces. Leading zeroes are kept
- status: review, partial, or unreadable
- layout: US, CA, IN, AU, FR, IL, KW, AE, or null
- routingNumber: US routing number when found
- routingChecksumValid: true if the US routing checksum maths passes. This does not validate the cheque or account
- cityCode, bankCode, branchCode: parts of an Indian MICR code
- micrCode: Indian MICR code when found
- accountField: Indian account field when found. It may not be complete
- transactionCode: Indian transaction code when found
- amountField, amountFieldINRPaise: amount fields when found
- chequeNumber: cheque or serial number when found
- branchNumber, institutionNumber, transitNumber: Canadian fields when found
- accountNumber: account field when found. Its meaning depends on the layout

Fields other than raw, groups, status, and layout are optional. See index.d.ts for the full TypeScript types.

Control symbols in raw use these tokens: T is Transit, A is Amount, U is On-us, D is Dash.

### Choosing a format

Use `scanMICR(imageUri, 'AUSCheck')` to select a profile. The default is
`auto`. Rebuild the native modules alongside the JS update because the
readLine bridge signature changed. The new optional fields are documented
in index.d.ts. A selected country is a hint supplied by the caller.

| Profile | Recognition scope |
|---|---|
| USACheck, CANCheck, INDCheck | Existing E-13B heuristics, automatic or selected |
| FRACheck | Experimental CMC-7 for straight, high contrast 7 / 12 / 12 digit zones. Select France for partial reads. Spaces represent separators. |
| AUSCheck | Select Australia for cheque, six-digit BSB, account and optional transaction code |
| ISRCheck | Select Israel for a cheque, two-digit bank, three-digit branch and account in separate groups |
| KWTCheck, UAECheck | Select the country for tentative serial, sort and account groups in that order |

The five experimental profiles return partial results. A matched length alone
cannot establish a bank's field order. They have no measured real-world accuracy
or formal standards certification. Reference materials include
[AusPayNet MICR specifications](https://auspaynet.com.au/sites/default/files/2017-10/MICR%20Technical%20Specifications.pdf),
[Bank of Israel clearing specifications](https://boi.org.il/media/hggbbc3r/513.pdf)
and [Doubango CMC-7 examples](https://github.com/DoubangoTelecom/tesseractMICR/tree/master/datasets/cmc7).

## Demo

Try it before you install it. The Android demo app has US, Canadian, and Indian sample images, camera capture, image picker, and an adjustable scan band.

Download the demo APK from the v0.4.1 release:
https://github.com/Roshankrsoni/react-native-check-scan-micr/releases/tag/v0.4.1

The demo asks for no internet permission. Use fictional samples only. Do not submit private cheque photos or customer account details.

## Version 0.5.3

The Android demo shows the full cheque above the JSON with Copy, Scan and Adjust controls below. History keeps JSON only. The reader checks short stems against adjacent transit blocks before accepting them as digits. When the initial E-13B scan finds no plausible line, it searches overlapping strips across the image. Small, blurred or rotated text can still require manual adjustment or a new photo.

### Missing MICR line

If no recognisable line is found, the Android demo shows **No MICR code found**
and offers a retry or manual crop. The API returns `status: "unreadable"`,
empty raw text and groups, a null layout and the same message. The E-13B
reader requires control marks and a plausible digit run. Crops that exclude
the symbols may be rejected. CMC-7 uses its separate stroke detector.

### Live camera guidance in 0.5.2

The Android demo checks the centre guide on a background thread. It reads
the luminance plane of one preview frame at a time and requests the next
frame after a 240 ms delay. Three consecutive unreadable frames trigger
“No MICR code found”. Partial and detected results update the status pill.
Preview results never enter scan history. Use the circular camera button
for a full-resolution read. Camera controls have accessible names.

## Android demo build

From the repository root, run: bash build-apk.sh
It creates OpenMICR.apk in the repository root. It needs JDK 17, Android SDK platform 36 and build tools 36.0.0, Android NDK 27.1.12297006, zip, and ANDROID_HOME set. To install on a connected device: adb install -r OpenMICR.apk. This is a test signed build.

## Tests

```sh
npm test
```

The suite covers the C++ recognition fixtures, layout and field parsing, and the JavaScript API wrapper. The iOS module was compiled for the simulator. It was not tested on a physical iOS device in a host app during that build. Run device checks before release.

## Training and evaluation

To reproduce training and synthetic measurements, run on macOS with Swift, AppKit, sips, and a C++17 compiler: bash training/rebuild.sh, then npm test, then bash build-apk.sh. The training script retrains the classifier and rewrites cpp/weights.hpp. No dataset is bundled in the npm package.

Project code is MIT licensed. Third party training assets keep their own licences. GnuMICR is a GPL training input obtained separately, its font binary is not bundled. E-13B font is SIL OFL 1.1. Doubango tesseractMICR is BSD-3-Clause.

## License

MIT.

## Links

- Repo: https://github.com/Roshankrsoni/react-native-check-scan-micr
- Issues: https://github.com/Roshankrsoni/react-native-check-scan-micr/issues
- Demo release: https://github.com/Roshankrsoni/react-native-check-scan-micr/releases/tag/v0.4.1
