# VideoPipe Intelligent Analysis Integration

VMS-lite vendors the editable upstream VideoPipe source under `vendor/videopipe`.
The source is distributed under Apache-2.0; retain its `LICENSE` and applicable
upstream notices when redistributing a modified version.

## Runtime Boundary

VideoPipe remains an external analysis runtime. This keeps OpenCV, GStreamer,
model files, hardware acceleration, and their failure domains outside the VMS-lite
control process. VMS-lite owns the control plan, alert records, and evidence chain.

Build a VideoPipe pipeline from `vendor/videopipe` with the node combination needed
for a plan. Typical pipelines use a stream source, detector, tracker, behavior node,
and a custom data proxy node. The proxy sends a JSON event to VMS-lite whenever a
rule is triggered.

## Callback Endpoint

`POST /api/intelligence/videopipe/event`

The callback token is configured in the VMS-lite Intelligent Analysis page. If the
token is non-empty, the same value must be supplied in the JSON payload.

```json
{
  "token": "configured-callback-token",
  "planId": "plan-perimeter-01",
  "deviceId": "34020000001320000001",
  "type": "intrusion",
  "level": "重要",
  "confidence": 93,
  "description": "人员进入周界区域",
  "snapshotUrl": "https://analysis-host/evidence/20260717/frame.jpg",
  "clipUrl": "https://analysis-host/evidence/20260717/clip.mp4"
}
```

`type` is free-form. The VMS console provides standard values such as `person`,
`vehicle`, `intrusion`, `line-crossing`, `parking`, `smoke-fire`, and `face`.
Confidence is normalized to the 0-100 range.

## Evidence Chain

For each accepted event, VMS-lite persists an NDJSON record containing the event ID,
receipt time, previous evidence hash, and a SHA-256 chain hash. The event payload is
reduced to the analysis fields above before persistence so the callback token is not
stored as evidence. A later record always references the prior hash, allowing the
chain to be audited from `GET /api/intelligence/events`.

## Source Development

The vendored source is intentionally not built as part of the default VMS-lite CMake
target. VideoPipe needs OpenCV, GStreamer, and model/backend dependencies that are
not required by the lightweight VMS process. Build it independently from the source
directory according to its upstream CMake options, then set the produced pipeline
path and model root in the VMS-lite Intelligent Analysis page.
