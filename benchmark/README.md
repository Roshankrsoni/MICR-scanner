# Measure OpenMICR on your own images

Run from the repository root with a C++17 compiler, Node.js and Python 3.13 or 3.14. This measures the shipped native auto reader. It does not change the model.

```sh
python3 -m venv build/bench-env
source build/bench-env/bin/activate
python3 -m pip install -r benchmark/requirements.txt
npm run benchmark
```

Open `build/benchmark-synthetic.html` locally or inspect the adjacent JSON. The [public report](https://openmicr.vercel.app/benchmark.html) contains only synthetic data. CI checks the counts in [baseline.json](baseline.json). Timing varies by machine and is excluded from the gate.

## What the public run tests

The 30 labelled Doubango strips under `training/unseen` include partial lines. Each is placed on a blank canvas and tested unchanged, rotated 3°, blurred at 1.2 px, at reduced contrast and at half resolution. Eight single-group strips with only one mark fail the reader's line plausibility check. All 40 attempts remain in the denominator. Labels A/B/C/D map to T/A/U/D. Three additional synthetic demo images test field parsing for US, Canadian and Indian layouts. Twelve controls contain blank paper, horizontal rules or invoice text.

These are repeated, previously evaluated fixtures. Treat the numbers as regression checks. They cannot predict accuracy on real cheques or establish performance in eight countries.

## Private evaluation

Use only authorised images. Keep originals and labels outside version control on a protected device. Have two reviewers independently transcribe the line and resolve discrepancies before running the reader. Keep a separate development set. Exclude training images and earlier bug reports, hold out entire cheque identities and templates, and include multiple banks, phones and lighting conditions. Use one prespecified capture per cheque for the primary result. Report repeat shots separately.

Create a UTF-8 JSONL manifest alongside the images. This example uses fictional identifiers.

```jsonl
{"image":"ca.png","country":"CA","raw":"U243U T00005D123T 123D456D7U","fields":{"branchNumber":"00005","institutionNumber":"123","accountNumber":"123-456-7","chequeNumber":"243"}}
{"image":"receipt.jpg","country":"CA","raw":""}
```

Use US, CA, IN, FR, AU, IL, KW or AE. The country groups results and is never passed to the reader. Preserve leading zeroes, punctuation and control marks. An empty raw string is a negative control. Omit raw only for field-only examples, which do not contribute to line accuracy. Use the field names in [index.d.ts](../index.d.ts).

```sh
npm run benchmark -- --manifest /path/to/private/labels.jsonl
```

The runner rejects repeated pixel-identical images. Check near-duplicates manually. It honours EXIF orientation, converts to greyscale and limits the longest edge to 2400 pixels. The native phone decoders can differ. Camera behaviour and device timings require separate on-device testing. Results stay in `build/benchmark-private.json` and `build/benchmark-private.html`. Review small groups before sharing even aggregate reports.

## Scoring

- Line match requires all digits and control symbols in order after removing whitespace. A missing read fails a labelled line.
- Character error rate is total edit distance divided by total reference characters. Missing reads contribute deletions.
- Detection means a nonempty raw line. False positives are detections on negative controls.
- Each labelled field must match exactly. A form passes when every labelled field matches, including on partial results. This measures transcription, not cheque validity.
- p50 and p95 use nearest-rank wall time for one C++ read per input. They exclude file decoding and UI overhead.

For a public real-world study, freeze the release and sample plan first. Publish counts by country, device and capture condition, including misses and negative controls. Keep the test set sealed when tuning. Rerun on fresh data after developing against a failure.
