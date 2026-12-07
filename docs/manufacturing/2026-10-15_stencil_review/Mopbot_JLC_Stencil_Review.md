# Mopbot — JLC stencil production review

**Created:** 15 October 2026.  
**Updated:** 15 October 2026, America/Chicago.  
**Scope:** Review manufacturer production folder SO12610130002 supplied with Evan's stencil-confirmation email. No reply, approval, manufacturing-artwork edit, PCB edit or Fusion action.

## Disposition — functional reassessment after user's follow-up

**Engineering recommendation: expect this stencil to work as supplied for the first prototype; no mandatory aperture correction identified.** Earlier recommendation to request a revised proof was conservative process-conformance advice based on the 1:1 instruction mismatch, not a demonstrated soldering defect. That mismatch remains factual, but should not be described as proof that the current artwork is unusable or needs revision to function. User has asked whether unchanged production will work; this is not recorded as their acceptance or manufacturing approval.

Functional evidence: all original aperture locations represented, no unrelated extra openings in the board pattern, correct scale/registration, C40 omission retained and driver thermal windows unchanged. At indicated 0.10 mm thickness, the smallest calculated production aperture area-to-wall ratio is approximately 0.814, above the commonly used 0.66 paste-release screening value. This is one useful release criterion, not proof of actual paste volume, wetting, reflow joints or driver thermal performance. The manufacturer-style narrower/rounded lead apertures, passive notches and large-pad webs are consistent with its published standard processing. No evidence here requires rejecting those normal changes for the prototype.

User may reasonably accept these production aperture changes while retaining 0.10 mm thickness and requested electropolishing. Inspect the first printed paste deposits before placing/reflowing parts. If literal 1:1 remains a user requirement, the earlier revised-proof route is still available as a specification choice. No message/approval/order sent.

## Inputs and verification

- Supplied folder: C:/Users/jassu/Downloads/SO12610130002, containing .cam, .dxf, .GBX, .LMD and .pdf. Unmodified copies preserved in this review's production/ folder.
- PDF rendered and visually inspected. Its vector/Type3 text is not usefully extractable, so title/specification text was read from the rendered page. Drawing indicates 20 × 25 CM and T = 0.10 MM; sheet outline geometry is 250 × 200 mm. It does not establish electropolishing or other unprinted order options.
- Actual GBX aperture contours compared against submitted main_stm_board-F_Paste.gtp and the same member inside BOTH the PCB fab ZIP and stencil ZIP. Those two ZIP members remain byte-identical. Their SHA-256 is 4b6ded13472afa0fd4281b0f66acf25086242e5cf1dcb59d20b6f5e177df828e.
- Current saved PCB c920881753dbd800371a36a088ba5d7fdc84c15f8fe14687d0840927e3551a76 exported READ-ONLY to a new review directory. Its current F.Paste contains the same 398 openings; polygon symmetric difference against submitted paste is 0.0 mm². Current source therefore still agrees with the submitted paste despite the historical manufacturing manifest's different whole-board hash.
- An orthogonal-transform search identified translation only: add (+122.319, -82.562) mm to production GBX coordinates to register them with submitted Gerber coordinates. No mirror/rotation/scale was needed. This is artwork coordinate registration, not a measured factory accuracy guarantee.
- Production has 402 aperture regions; every original opening has corresponding production geometry and every production opening maps to an original. C4/C45 pad splitting explains the extra four regions. Extra text/identification and sheet-outline artwork is outside the PCB pattern.
- Independent DXF extraction found the same 402 closed aperture contours, each matched one-to-one to the GBX contours; maximum approximated contour difference about 0.0028 mm. This supports the aperture interpretation independently of the PDF thumbnail.
- Arc curves approximated to 0.0005 mm for area comparison; shape comparisons simplified at 0.001 mm. Percentages below are rounded. Neither .cam nor .LMD proprietary machining instructions were decoded; they are preserved unchanged.
- Strict Gerber parsing of the WHOLE GBX encounters undefined aperture D11 in later identification-text strokes. All physical board aperture regions precede this selection and parse without alteration. Analysis excluded that later metadata block; independent DXF supports the aperture contours. This is a parsing limitation/metadata issue, not evidence of a missing component opening. No original file was patched.

## Confirmed matches

- Sheet dimensions and indicated thickness agree with 250 × 200 mm / 0.10 mm request.
- Correct one-board top-side component layout; overall aperture pattern aligns with the submitted board without scaling or mirroring.
- All 398 original paste-opening locations are represented. No missing reference or extra unrelated aperture identified within the board pattern.
- C40 remains intentionally unpopulated with no paste openings. Its local pad region has 0.0 mm² production paste.
- U5/U6/U7 each retain all 12 original central exposed-pad apertures, 4.4475 mm² total per driver. This thermal pattern was not resized, merged or filled. Lead apertures are changed separately; do not conflate them with the exposed-pad windows.
- Nominal 140 × 80 mm board outline is centered on 250 × 200 sheet with nominal 55 mm and 60 mm edge margins; no sheet-edge clipping was found.

## Changes from the requested 1:1 artwork

| Feature | Submitted | Production | Effect |
|---|---|---|---|
| U2 MCU | Typical 0.30 mm lead width | 0.24 mm, rounder ends | Total opening area about 21.9% lower |
| U3 magnetometer | 0.45 × 0.30 rectangular apertures | 0.45 × 0.24 rounded capsules | Area about 29.2% lower |
| U4 IMU | Original small rectangular apertures | Narrowed/rounded | Total area about 11.2% lower |
| U5/U6/U7 leads | 16 original lead apertures per driver | Narrowed/rounded | Lead-only area about 33.6% lower; central thermal windows unchanged |
| Typical 0805 passives, e.g. R4 | Rounded rectangular apertures | Inward notches | R4 total area about 11.9% lower |
| C4 and C45 | Two large pad openings per component | Each divided into two | Four openings per component; about 7.4% less area |
| L1 | Two rectangular openings | Added inward notches | About 11.1% less area |

Approximate total pattern opening area changes from 539.73 to 479.19 mm², about 11.2% less. 346 of 398 original openings have more than 0.003 mm² symmetric-difference area; 52 remain effectively unchanged under that numerical criterion. These geometry/nominal-volume changes do not predict actual printed paste volume, solder joint quality or board thermal behavior.

The comparison image shows examples at matched scale per panel. It is an audit visualization generated from parsed geometry, not an edited production file.

![Submitted versus production stencil apertures](C:/Users/jassu/UIUC/Class_Files/ECE395/Mopbot/docs/manufacturing/2026-10-15_stencil_review/stencil_comparison.png)

## Earlier specification-conformance option — superseded as a functional requirement

Ask Evan to have JLCPCB preserve supplied F.Paste apertures 1:1 as originally requested, including C40 omission and split U5/U6/U7 thermal windows, and provide a revised proof before confirmation. Retain 0.10 mm thickness and requested electropolishing. Do not demand a PCB redesign or changes to accepted U5 copper/silkscreen compromises; this discrepancy concerns stencil processing only. If JLC explains a fabrication constraint requiring a specific change, review that exact change separately.

JLCPCB states its engineers normally optimize apertures and that customers wanting the paste layer exactly preserved should leave a remark: https://jlcpcb.com/help/article/opening-process-standard-of-stencil (checked 15 October). IC narrowing/rounding, passive solder-bead notches and bridging of large apertures match categories in that published process. The user's prepared request explicitly asked 1:1; whether that remark reached the actual factory order is not established by the provided email.

## Evidence and limits

Detailed numerical aperture comparison, input hashes, source export, DXF check, analysis scripts, full-page rendered proof and comparison PNG are in .local/reviews/2026-10-15-jlc-stencil/. Current source/ZIP/production inputs were hashed again after review. Original production files remain unchanged. No fresh electrical DRC/ERC or physical stencil/assembly test was performed. Stencil production approval remains pending the user's decision and TA/manufacturer clarification. No email sent.


### Functional screening sources, checked 15 October

- JLC default IC rounding/narrowing, passive notch and large-opening bridge rules: https://jlcpcb.com/help/article/opening-process-standard-of-stencil . Such changes are normal process adjustments; the user's 1:1 request was a separate specification.
- Texas Instruments QFN and SON PCB Attachment, revision C, sections 4.3/4.4 (pages 10–11): https://www.ti.com/lit/an/slua271b/slua271b.pdf . Discusses reductions for fine-pitch lead apertures and the 0.66 area-ratio screening threshold. The threshold is a general stencil-release guide, not qualification of the exact Mopbot paste/reflow process.
