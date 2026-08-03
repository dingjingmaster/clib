# clib Unicode IDNA data metadata

- Upstream: Unicode Consortium Unicode 17.0.0 IDNA data
- Source directory: https://www.unicode.org/Public/17.0.0/idna/
- `Idna2008-17.0.0.txt` SHA-256: `e4a7526a8a37539c0defa4da25f5dbf77d0212a14d4762d455cadea608a8921c`
- `IdnaTestV2-17.0.0.txt` SHA-256: `beb5d0be20e896189b03209a82fdc34f06351502bbd4b8e2523583fc2954d9cf`
- `IdnaMappingTable-17.0.0.txt` SHA-256: `87f05505dc026fdb2bff16132bdc68a8014675836882a9a2b1844540ad3be382`
- License: Unicode License v3; see the copyright and terms referenced in each data file and at https://www.unicode.org/copyright.html.

`Idna2008-17.0.0.txt` is the Unicode-published convenience listing of the
RFC 5892 IDNA2008 derived property. `IdnaTestV2-17.0.0.txt` is retained as
the conformance-vector source. Normal builds use generated static C ranges and
do not read these files or access the network.

`generate-uts46.py` regenerates `src/core/generated/idna-uts46-mapping.h` from the
mapping table.

Upgrade requires a deliberate Unicode version change, fresh hashes, regenerated
ranges, review of the Unicode license, and rerunning the IDNA conformance and
full clib validation suites.
