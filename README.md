# OTTO 0.3.0

OTTO lives in the full 320 × 480 portrait window. The two eyes, small smile, books and replies share an 80 × 120 amber cell grid. There are no on-screen controls or spoken answers.

## First run

Extract the Windows x64 ZIP and open `OTTO.exe`. The executable is unsigned. Linux users can build from the source ZIP with [BUILD.md](BUILD.md). Let OTTO finish its short power-on sequence. Idle performances vary each run. After three minutes without interaction it finishes its activity, yawns and naps.

| Input | Result |
| --- | --- |
| Press and drag | OTTO follows the contact and puts any prop away |
| One short tap while awake | Start a microphone request after the double-tap window. Watch for the small amber dot |
| Double tap | A wink and a grin |
| Three quick taps | Surprise and a mildly annoyed glance |
| Touch during a request or answer | Cancel or dismiss |
| Touch during dozing or sleep | Get OTTO's attention or wake it, without recording |
| P | Power down or start up |
| F1 | Toggle a separate development window |
| Escape | Close the focused developer window or quit the simulator |

## Microphone and answers

A deliberate tap lasts 35–320 ms, moves at most 12 pixels and is followed by a 325 ms pause. OTTO waits until its prop is out of the way. The amber indicator covers microphone initialization and up to five seconds of capture. The desktop may ask for permission. Touch, loss of focus, simulated network loss or power-off cancels the current request. Cancellation cannot recall audio already delivered to a server. OTTO never automatically retries an upload.

The default **local mock** uses the desktop microphone after activation, discards the samples and returns a fixed arithmetic example, **42** for **6 × 7**. No recording is sent to a server in this mode. The preview and automated replay use simulated input throughout and never open a real microphone. OTTO stores no recordings or transcripts on disk.

## Developer window

Use left/right for all 13 facial presets and up/down for the eight activities. A/S change speed and J/K change brightness. B cycles simulated battery charge in ten-point steps. Zero powers down, and the next B restores 100%. N toggles the simulated network with a reconnect delay. P controls power. M deliberately starts a local microphone test and selects the mock. H edits the HTTPS URL, Enter applies it and O selects the local mock. Settings last until exit. For a case-sensitive URL, set `OTTO_ENDPOINT` before launch because the developer lettering is uppercase.

## Optional HTTPS service

Set `OTTO_ENDPOINT` to a trusted HTTPS URL or use H in the developer window. This opts in to sending recorded audio to that endpoint. The server supplies transcription and inference. Keep credentials on the server. Use a credential-free URL.

OTTO sends one POST with an `audio/wav` body containing mono signed 16-bit PCM at 16 kHz. Return HTTP 200, `application/json`, at most 2,048 bytes and one to three nonblank lines of up to 16 characters each.

```json
{"lines":["21 C","CLEAR"],"reaction":"happy"}
```

Supported characters are Latin letters, digits, spaces and `-+.%/:!?=`. Display lettering is uppercase. The optional reaction is one of `neutral happy curious surprised confused amused embarrassed sad focused sleepy annoyed affectionate excited`. Unknown or duplicate fields, escapes, invalid glyphs, redirects and oversized responses are rejected. The connection uses TLS 1.2 or newer with certificate and hostname verification. Linux also honors `SSL_CERT_FILE`. The default deadline is ten seconds. A new deliberate tap starts a fresh request after an error.

See [HANDOFF.md](HANDOFF.md) for platform limits and [BUILD.md](BUILD.md) for reproduction.
