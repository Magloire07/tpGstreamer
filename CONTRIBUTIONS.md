
# Contributions consignées

## Ounissa SADAOUI — transmission réseau et diagnostic

- Design and implementation of the RTP/JPEG network transmission branch.
- Implementation of UDP transmission on the assigned port 5102.
- Development of `scripts/receiver.sh` with graphical and headless test modes.
- Validation of effective reception and decoding of video buffers.
- Investigation of the RTP/JPEG resolution discrepancy using GStreamer debugging tools.
- Implementation and validation of receiver-side resolution correction.
- Integration of the network branch into `src/monitor_sender.cpp`.
- Compilation and testing of the native C++ sender.
- Validation of network transmission, EOS handling and sender termination.
- Configuration of a virtual graphical environment using Xvfb and noVNC.
- Graphical validation of the received video stream.
- Writing and updating `debug-report.md`.
- Communication of network integration and reception verification requirements to the other team members.

### Files contributed to

- `scripts/receiver.sh`
- `src/monitor_sender.cpp`
- `debug-report.md`
- `AI_USAGE.md`
- `CONTRIBUTIONS.md`

## Intégration finale — attribution individuelle non consignée

- Integrated the H.264/MPEG-TS recording branch into the native C++ application.
- Completed the automated verification script, including RTP reception checks, separate logs and receiver process cleanup.
- Corrected the recording playback script to support headless decoding verification.
- Implemented the configuration-driven `sender.sh` script.
- Updated the architecture documentation and generated the final pipeline graph.
- Updated the README to reflect the completed system.
- Performed the final clean-build-verification procedure, obtaining `OVERALL=PASS`.

The repository does not identify which member completed each integration task.
It also does not record individual tests or cross-reviews for Kokou KOMBEDE and
Aissatou CISS. Their roles are listed in `README.md`; this file should be
completed with their actual contributions, tests and reviews before submission.

