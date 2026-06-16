# Encoder–Decoder (Data Communication)

A C program for Linux that takes **digital** or **analog** input, applies line
coding / scrambling / modulation, visualises the resulting digital signal with
**gnuplot**, and (for line codes) decodes it back to the original bit stream.
It also reports the **longest palindromic substring** of the encoded bit string
using Manacher's algorithm.

> Built as *Assignment 1* for a Data Communication course (Nov 2024).

## Features

- **Digital input** → choose a line-coding scheme:
  - NRZ-L
  - NRZ-I
  - Manchester
  - Differential Manchester
  - AMI — with optional **scrambling**: B8ZS or HDB3
- **Analog input** → normalise samples, then modulate with:
  - PCM (Pulse Code Modulation)
  - DM (Delta Modulation)

  The modulated bits are then NRZ-L line-coded.
- **Plotting** of the encoded digital signal via gnuplot.
- **Decoding** of NRZ-L / NRZ-I / Manchester / Differential Manchester / AMI back to bits.
- **Longest palindromic substring** of the encoded bit string (Manacher's algorithm, linear time).

## Requirements

- A C compiler (`gcc`)
- `gnuplot` (for the signal plots; the program runs without it, but no plot window appears)
- A Linux environment — the program uses POSIX system calls (`fork`, `execlp`, `waitpid`).

On Debian/Ubuntu:

```bash
sudo apt install gcc gnuplot
```

On Arch:

```bash
sudo pacman -S gcc gnuplot
```

## Build

```bash
gcc EncoderDecoder.c -o EncoderDecoder -lm
```

## Run

```bash
./EncoderDecoder
```

Then follow the interactive prompts.

### Example — digital input (NRZ-L)

```
Digital signal generation:
1. Digital input
2. Analog input
Enter your choice: 1
Enter the digital input: 0101100
Select line coding scheme:
1. NRZ-L
2. NRZ-I
3. Manchester
4. Differential Manchester
5. AMI
Enter your choice: 1
Output signal: -11-111-1-1
Longest palindromic substring: 0110
Length: 4
Decoded data: 0101100
```

A gnuplot window showing the encoded waveform opens; close it to continue.

### Example — analog input (PCM)

```
Enter your choice: 2
Enter the number of analog samples: 4
Enter the analog input samples:
1.2 -0.5 2.7 -3.1
Select modulation technique:
1. PCM
2. Delta Modulation
Enter your choice: 1
```

Analog amplitudes are quantised to the range ±3.5 (max 4 units of amplitude).

## How it works

| Stage | Key functions |
|-------|---------------|
| Read bit input | `getInput` |
| Line coding | `applyLineCoding` |
| Scrambling (B8ZS / HDB3) | `applyScrambling`, `find8` / `findLoc8`, `find4` / `findLoc4` |
| Analog quantisation | `roundDef`, `valuesNormalizer` |
| Modulation (PCM / DM) | `applyModulation` |
| Plotting | `plotDigitalSignal` (generates a `.gp` script + `.dat` file, invokes gnuplot, cleans up) |
| Decoding | `decodeLineEncoding` |
| Longest palindrome | `preprocess`, `findLongestPalindromicSubstring` |

The plotter writes temporary files `digital_signal.dat` and
`plot_digital_signal.gp`, runs gnuplot on them via `fork`/`execlp`, and removes
them afterwards.

## Known limitations

- **Decoding is fed the encoded signal directly**, not a signal re-sampled from
  the plot. The original plan was to use gnuplot's sampling to reconstruct the
  waveform from file, but that wasn't completed.
- Manchester / Differential Manchester are plotted using mid-bit transitions but
  stored as one value per bit.
- Menu selections are assumed well-formed (an out-of-range choice falls through
  to a default scheme rather than being rejected). Input lengths are bounded.

