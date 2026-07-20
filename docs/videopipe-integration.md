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

## Plan Configuration and ROI

`GET /api/intelligence/config` returns the current algorithm plans. Each plan is
bound to one camera. When an operator applies a batch configuration in the VMS
console, VMS stores one independent plan for every selected camera so it can be
enabled, tuned, and audited independently.

```json
{
  "id": "plan-perimeter-01",
  "deviceId": "34020000001320000001",
  "type": "intrusion",
  "targetTypes": ["person", "vehicle"],
  "confidence": 75,
  "regionOverlap": 20,
  "trackingFrames": 15,
  "cooldownSeconds": 30,
  "enableWhitelist": true,
  "whitelistThreshold": 85,
  "roi": [{"x": 92, "y": 438}, {"x": 446, "y": 112}, {"x": 831, "y": 454}],
  "recordEnabled": true,
  "maxRecordSeconds": 60,
  "preSeconds": 10,
  "postSeconds": 20,
  "armed": true,
  "running": true
}
```

ROI points use a `1000 x 563` normalized canvas, not source-pixel coordinates.
Map each point to the input frame before applying it in VideoPipe:

```text
frame_x = roi.x / 1000 * frame_width
frame_y = roi.y / 563 * frame_height
```

Use `confidence`, `regionOverlap`, and `trackingFrames` in the matching
detector/tracker/behavior nodes. Honor `cooldownSeconds` before sending another
callback for the same rule and target. `enableWhitelist` and
`whitelistThreshold` control target filtering. When `recordEnabled` is true,
retain the requested pre/post event window without exceeding
`maxRecordSeconds`.

`running` controls the analysis task for its individual camera. The top-level
`enabled` value remains the global VideoPipe runtime switch; a running plan is
processed only while that switch is enabled.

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
  "boxes": [{"x": 0.18, "y": 0.24, "width": 0.22, "height": 0.53, "label": "person", "confidence": 93}],
  "triggerSnapshotUrl": "https://analysis-host/evidence/20260717/trigger.jpg",
  "recoverySnapshotUrl": "https://analysis-host/evidence/20260717/recovery.jpg",
  "videoUrl": "https://analysis-host/evidence/20260717/record.mp4",
  "recoveryTime": 1784516940,
  "status": "recovered"
}
```

`type` is free-form. The VMS console provides standard values such as `person`,
`vehicle`, `intrusion`, `line-crossing`, `parking`, `smoke-fire`, and `face`.
Confidence is normalized to the 0-100 range. `snapshotUrl` and `clipUrl` remain
accepted as backward-compatible aliases for `triggerSnapshotUrl` and `videoUrl`.
Use `status: "triggered"` for an active event, or send the recovery fields with
`status: "recovered"` once the rule is cleared.

`boxes` is optional. Supply an array of detection rectangles to show real-time
boxes over the selected camera. Coordinates may be normalized `0..1`, or source
pixel coordinates when each box (or the event) includes `frameWidth` and
`frameHeight`. Each box may include `x`, `y`, `width`, `height`, `label`, and
`confidence`. `detections` is accepted as an alias for `boxes`.

## Evidence Chain

For each accepted event, VMS-lite persists an NDJSON record containing the event ID,
receipt time, previous evidence hash, and a SHA-256 chain hash. The event payload is
reduced to the analysis fields above before persistence so the callback token is not
stored as evidence. A later record always references the prior hash, allowing the
chain to be audited from `GET /api/intelligence/events`.

The intelligent analysis page provides a live monitoring view and a searchable
historical backtracking view. Both show the linked plan, camera, trigger image,
recovery image, video record, and chain hashes. Acknowledgement metadata is stored in
the control configuration; the immutable event payload and evidence hash chain are
never altered.

## Source Development

The vendored source is intentionally not built as part of the default VMS-lite CMake
target. VideoPipe needs OpenCV, GStreamer, and model/backend dependencies that are
not required by the lightweight VMS process. Build it independently from the source
directory according to its upstream CMake options, then set the produced pipeline
path and model root in the VMS-lite Intelligent Analysis page.
