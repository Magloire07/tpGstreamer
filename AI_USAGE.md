1- Répartition impartiale des tâches entre les trois membres du groupe (fichier CAHIER_DES_SPECIFICATIONS.md).

## Ounissa SADAOUI — Network transmission and debugging

### AI tool used

ChatGPT was used as a technical assistant throughout the development and debugging of the RTP/JPEG network branch.

### Accepted suggestions

- Using `identity` to verify effective reception of decoded video buffers.
- Implementing a dynamic cropping correction in the receiver.
- Creating a dedicated `add_network_branch()` function in the native C++ application.

### Personal verification

All proposed implementations were tested manually in GitHub Codespaces.

Observed results included:

- 100 decoded buffers received during the initial standalone pipeline test.
- Identification of the RTP/JPEG resolution discrepancy from 800×450 to 800×456.
- Successful restoration of the expected 800×450 decoded resolution.
- Successful compilation of the native C++ sender.
- 105 decoded buffers received during a native sender test configured for 10 seconds.
- Successful EOS handling and transition to the NULL state.
- Successful graphical reception through noVNC.

### Learning outcomes

This work helped me understand RTP encapsulation, UDP transmission, GStreamer caps negotiation, JPEG dimension constraints, pipeline branching, native GStreamer programming and systematic debugging.

AI-generated suggestions were not considered valid until they were tested against actual execution results.