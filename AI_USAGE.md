# AI Usage and Validation

## Ounissa SADAOUI — network transmission and debugging

ChatGPT was used as a technical assistant during development and debugging of
the RTP/JPEG network branch.

### Suggestions used

- Using `identity` to verify effective reception of decoded video buffers.
- Implementing a dynamic cropping correction in the receiver.
- Creating a dedicated `add_network_branch()` function in the native C++
  application.

### Human validation

The reported suggestions were tested manually in GitHub Codespaces. Observed
results included:

- 100 decoded buffers received during an initial standalone pipeline test.
- Identification of the RTP/JPEG resolution discrepancy from 800×450 to
  800×456 and restoration of the expected 800×450 decoded resolution.
- Successful compilation of the native C++ sender.
- 105 decoded buffers received during a native sender test configured for
  10 seconds.
- Successful EOS handling and transition to the NULL state.
- Successful graphical reception through noVNC.

AI-generated suggestions were not considered valid until tested against
execution results.

## Scope of this declaration

This file records the AI use declared by Ounissa. It does not establish whether
Kokou KOMBEDE or Aissatou CISS used AI tools. Each member should add an explicit
statement, representative examples if applicable, and how the results were
validated. Missing declarations must not be interpreted as confirmation that
no AI tools were used.
