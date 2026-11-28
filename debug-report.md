# Debug Report — RTP/JPEG Resolution Mismatch

**Author:** Ounissa SADAOUI

## 1. Context and observed symptom

During the development of the RTP/UDP transmission and reception pipelines, I encountered a resolution mismatch between the sender and the receiver.

The network configuration of our team is:

| Parameter | Value |
|---|---|
| Video pattern | ball |
| Resolution | 800 × 450 |
| Frame rate | 10 FPS |
| UDP port | 5102 |
| Network codec | JPEG |
| RTP payload type | 26 |

The initial network test successfully transmitted and decoded video frames. However, the decoded video buffers had a size of 547200 bytes instead of the expected 540000 bytes for an 800 × 450 I420 frame.

Further inspection of the negotiated caps revealed that the received resolution was 800 × 456 instead of 800 × 450.

The transmission was functional, but the received resolution did not match the team configuration.

## 2. Initial hypotheses

I considered four possible explanations:

- The video source was producing an incorrect resolution.
- The JPEG encoder was modifying the image dimensions.
- The JPEG decoder was adding extra pixel rows during decoding.
- The RTP/JPEG encapsulation mechanism was modifying the representation of the image dimensions.

The objective of the investigation was to identify the pipeline stage responsible for the resolution mismatch.

## 3. Investigation and diagnostic methods

### 3.1. Method 1: GStreamer verbose caps inspection

I used the `-v` option of `gst-launch-1.0` to inspect the negotiated caps between the pipeline elements.

The following commands reproduce the original problem.

**Terminal 1 — Receiver:**

```bash
mkdir -p artifacts

gst-launch-1.0 -v \
    udpsrc port=5102 \
    caps="application/x-rtp,media=video,encoding-name=JPEG,payload=26,clock-rate=90000" \
    ! rtpjpegdepay \
    ! jpegdec \
    ! identity silent=false \
    ! fakesink sync=false \
    2>&1 | tee artifacts/network-receiver.log
```

**Terminal 2 — Sender:**

```bash
gst-launch-1.0 -v \
    videotestsrc is-live=true pattern=ball num-buffers=100 \
    ! video/x-raw,width=800,height=450,framerate=10/1 \
    ! videoconvert \
    ! video/x-raw,format=I420 \
    ! jpegenc \
    ! rtpjpegpay pt=26 \
    ! udpsink host=127.0.0.1 port=5102 \
    2>&1 | tee artifacts/network-sender.log
```

After the sender terminated, I stopped the receiver using Ctrl+C and inspected the logs with the following commands:

```bash
grep "image/jpeg" artifacts/network-sender.log
grep "image/jpeg" artifacts/network-receiver.log
grep "video/x-raw" artifacts/network-receiver.log
```

The caps inspection showed that the JPEG encoder produced an image with the correct resolution of 800 × 450.

However, the output caps of `rtpjpegdepay` indicated a resolution of 800 × 456, even before JPEG decoding.

### 3.2. Method 2: GST_DEBUG traces

To investigate the RTP elements more precisely, I enabled their internal debug categories.

**Terminal 1 — Receiver:**

```bash
GST_DEBUG="rtpjpegdepay:6" gst-launch-1.0 -v \
    udpsrc port=5102 \
    caps="application/x-rtp,media=video,encoding-name=JPEG,payload=26,clock-rate=90000" \
    ! rtpjpegdepay \
    ! jpegdec \
    ! fakesink sync=false \
    2>&1 | tee artifacts/debug-receiver.log
```

**Terminal 2 — Sender:**

```bash
GST_DEBUG="rtpjpegpay:6" gst-launch-1.0 -v \
    videotestsrc is-live=true pattern=ball num-buffers=30 \
    ! video/x-raw,width=800,height=450,framerate=10/1 \
    ! videoconvert \
    ! video/x-raw,format=I420 \
    ! jpegenc \
    ! rtpjpegpay pt=26 \
    ! udpsink host=127.0.0.1 port=5102 \
    2>&1 | tee artifacts/debug-sender.log
```

I then extracted the relevant information:

```bash
grep -Ei "width|height|dimension" artifacts/debug-sender.log | head -n 15
grep -Ei "width|height|dimension" artifacts/debug-receiver.log | head -n 15
```

### 3.3. Selected diagnostic evidence

The following extracts were selected from the actual execution logs. Long caps and debug lines have been shortened to retain only the relevant information.

```text
GstJpegEnc:jpegenc0.GstPad:src: caps = image/jpeg, ... width=(int)800, height=(int)450
GstRtpJPEGPay:rtpjpegpay0.GstPad:sink: caps = image/jpeg, ... width=(int)800, height=(int)450
gst_rtp_jpeg_pay_read_sof:<rtpjpegpay0> got dimensions 450x800
gst_rtp_jpeg_depay_process:<rtpjpegdepay0> frag 0, type 1, Q 255, width 800, height 456
GstRtpJPEGDepay:rtpjpegdepay0.GstPad:src: caps = image/jpeg, ... width=(int)800, height=(int)456
GstJpegDec:jpegdec0.GstPad:sink: caps = image/jpeg, ... width=(int)800, height=(int)456
GstJpegDec:jpegdec0.GstPad:src: caps = video/x-raw, ... width=(int)800, height=(int)456
```

These traces show that the original dimensions are preserved before RTP encapsulation, but the reconstructed JPEG stream has a different height after RTP depayloading.

## 4. Root cause

The identified root cause is the representation of image dimensions in the RTP/JPEG payload header.

According to RFC 2435, the width and height fields represent image dimensions in units of eight pixels.

The configured width is divisible by eight:

```text
800 / 8 = 100
```

However, the configured height is not:

```text
450 / 8 = 56.25
```

The height is represented using 57 units of eight pixels:

```text
57 × 8 = 456
```

This explains why the receiver reconstructs an image with a height of 456 pixels instead of 450 pixels.

Reference: [RFC 2435 — RTP Payload Format for JPEG-compressed Video, Section 3.1](https://www.rfc-editor.org/rfc/rfc2435.html#section-3.1).

### 4.1. Experimental confirmation

To confirm this explanation, I repeated the transmission test with a height of 448 pixels, which is divisible by eight.

I restarted the original receiver and used the following sender pipeline:

```bash
gst-launch-1.0 -v \
    videotestsrc is-live=true pattern=ball num-buffers=30 \
    ! video/x-raw,width=800,height=448,framerate=10/1 \
    ! videoconvert \
    ! video/x-raw,format=I420 \
    ! jpegenc \
    ! rtpjpegpay pt=26 \
    ! udpsink host=127.0.0.1 port=5102
```

The receiver successfully decoded frames with a resolution of 800 × 448.

| Sent resolution | Received resolution | Height difference |
|---|---|---|
| 800 × 450 | 800 × 456 | +6 pixels |
| 800 × 448 | 800 × 448 | 0 pixels |

This controlled comparison supports the identified root cause.

The team configuration was not modified. The resolution of 800 × 448 was used only for diagnostic purposes.

## 5. Alternative diagnosis considered and rejected

One alternative hypothesis was that `jpegdec` was responsible for adding six extra pixel rows during decoding.

However, the caps inspection showed that the input of `jpegdec` already had a resolution of 800 × 456.

The same resolution was present at the output of `rtpjpegdepay`.

Therefore, the JPEG decoder was not responsible for the original change in dimensions. This hypothesis was rejected based on the negotiated caps and the internal RTP debug traces.

The hypothesis involving the JPEG encoder was also rejected because its output caps retained the original resolution of 800 × 450.

## 6. Implemented correction

Changing the configured resolution was not an appropriate solution because the team must respect the assigned video dimensions.

Instead, I added a `videocrop` element after `jpegdec` in the receiver pipeline.

The corrected pipeline is:

```text
udpsrc
    → rtpjpegdepay
    → jpegdec
    → videocrop
    → video/x-raw,width=800,height=450
    → identity
    → fakesink
```

The correction was initially tested using:

```bash
gst-launch-1.0 -v \
    udpsrc port=5102 \
    caps="application/x-rtp,media=video,encoding-name=JPEG,payload=26,clock-rate=90000" \
    ! rtpjpegdepay \
    ! jpegdec \
    ! videocrop bottom=6 \
    ! video/x-raw,width=800,height=450 \
    ! identity silent=false \
    ! fakesink sync=false \
    2>&1 | tee artifacts/receiver-corrected.log
```

The original 800 × 450 sender pipeline was used again to validate the correction.

The `videocrop` element removes the six additional rows from the bottom of the decoded frame without resizing the entire image.

In the final implementation of `scripts/receiver.sh`, the crop values are calculated dynamically from the dimensions defined in `config/team.conf`:

```bash
CROP_RIGHT=$(( (8 - WIDTH % 8) % 8 ))
CROP_BOTTOM=$(( (8 - HEIGHT % 8) % 8 ))
```

For the current team configuration, these expressions produce:

```text
CROP_RIGHT=0
CROP_BOTTOM=6
```

An explicit raw video caps filter is also used after cropping to enforce the expected output dimensions.

## 7. Validation of the correction

After implementing the correction, I inspected the output caps of `videocrop` and verified that decoded buffers continued to reach the `identity` element.

Selected evidence from the corrected receiver:

```text
GstVideoCrop:videocrop0.GstPad:src: caps = video/x-raw, ... width=(int)800, height=(int)450
GstIdentity:identity0: last-message = chain ... (540000 bytes, ... pts: 0:00:14.990480737, ...)
GstIdentity:identity0: last-message = chain ... (540000 bytes, ... pts: 0:00:15.090521775, ...)
GstIdentity:identity0: last-message = chain ... (540000 bytes, ... pts: 0:00:15.190469402, ...)
```

The results were:

| Indicator | Before correction | After correction |
|---|---|---|
| Decoded resolution | 800 × 456 | 800 × 450 |
| Reported buffer size | 547200 bytes | 540000 bytes |
| Frame reception | Functional | Functional |
| Resolution compliance | No | Yes |

I then tested the implemented receiver script:

```bash
./scripts/receiver.sh --test \
    2>&1 | tee artifacts/receiver-script.log
```

Using the original sender pipeline with 100 buffers, I obtained the following result:

```bash
grep -c "last-message = chain" artifacts/receiver-script.log
```

```text
100
```

All 100 transmitted frames were observed at the decoded-frame inspection point during this local test.

The output caps of `videocrop` also confirmed that the receiver script produced the expected resolution of 800 × 450.

The timestamps of consecutive decoded frames were approximately 100 ms apart, which is consistent with the configured frame rate of 10 FPS.

## 8. Reproducibility and limitations

To reproduce the original fault:

1. Open two terminals in the same environment.
2. Start the uncorrected receiver described in Section 3.1.
3. Start the original sender with a resolution of 800 × 450.
4. Wait for the sender to terminate.
5. Stop the receiver using Ctrl+C.
6. Inspect the negotiated caps and observe the reconstructed height of 456 pixels.

To verify the correction, repeat the transmission using `scripts/receiver.sh --test` and inspect the output caps of `videocrop`.

The tests were performed in a GitHub Codespaces environment using standalone GStreamer sender pipelines.

The corrected resolution and effective frame reception were validated in headless mode. Visual inspection of the corrected image and integration testing with the native sender remain to be completed.

The successful local transmission does not establish that UDP transmission is loss-free under other network conditions.

## 9. Conclusion

The investigation identified a resolution mismatch caused by the representation of image dimensions in the RTP/JPEG payload header.

By combining verbose caps inspection, internal GStreamer debug traces and a controlled comparison, I located the cause of the problem and rejected alternative explanations.

The dynamic cropping correction restores the configured resolution without changing the team configuration.

The implemented receiver successfully received and decoded all 100 frames during the final local headless test, while producing the expected resolution of 800 × 450.

## Native sender integration validation

After implementing the RTP/JPEG network branch in `src/monitor_sender.cpp`, the project was successfully compiled using `./scripts/build.sh`.

The native sender was executed in headless mode for a configured duration of 10 seconds, using the assigned team configuration: 800×450 resolution, 10 FPS, JPEG encoding, RTP payload type 26 and UDP port 5102.

The receiver was started using `./scripts/receiver.sh --test`.

### Results

| Validation criterion | Observed result |
|---|---|
| Native sender compilation | PASS |
| RTP/JPEG network configuration | PASS |
| Decoded buffers received | 105 |
| Resolution after cropping | 800×450 |
| Dynamic property updates | Observed at 5 and 10 seconds |
| EOS handling | PASS |
| Sender cleanup | SENDER_STATE=NULL |

The test confirms that the receiver-side resolution correction remains effective when using the native C++ sender instead of the standalone gst-launch pipeline.

### Evidence

- `artifacts/native-sender.log`
- `artifacts/native-receiver.log`

### Limitations

Graphical rendering and visual image quality have not yet been validated because the Codespaces environment does not provide a graphical display server by default.

The recording branch was still a placeholder during this test. Therefore, recording functionality was outside the scope of this validation.

## Graphical validation in GitHub Codespaces

The default Codespaces environment did not provide an X11 or Wayland display server. Consequently, graphical rendering initially failed with a "Could not open display" error.

To overcome this environmental limitation, a virtual X11 display was configured using Xvfb, x11vnc and noVNC.

The native C++ sender was launched in headless mode for a configured duration of 60 seconds, while the receiver was executed in graphical mode.

The received video was successfully displayed in the browser through noVNC.

The screenshot captured at 55 seconds confirms:

- Successful graphical rendering of the received RTP/JPEG stream.
- Visibility of the ball test pattern.
- Visibility of all three team members' names.
- Correct resolution and FPS information in the overlay.
- Visibility of the elapsed-time counter.
- Dynamic runtime text updated to 55 seconds.
- No apparent visual distortion in the captured frame after the receiver-side cropping correction.

Evidence: `evidence/rtp-graphical-validation.png`.

The screenshot complements the previous headless tests, which confirmed the decoded resolution of 800×450 and effective frame reception. It does not independently measure the actual frame rate or establish the absence of visual defects throughout the entire stream.

No modification to the receiver implementation was required to support graphical rendering.

During graphical validation, non-fatal warnings related to XDG_RUNTIME_DIR and the automatically selected OpenGL video sink were observed. These warnings did not prevent successful video rendering. The native sender completed its configured duration, handled EOS successfully and returned to the NULL state. The warnings were not further investigated.