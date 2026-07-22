# VideoPipe Intelligent Analysis Integration

VMS-lite vendors the editable upstream VideoPipe source under `vendor/videopipe`.
The source is distributed under Apache-2.0; retain its `LICENSE` and applicable
upstream notices when redistributing a modified version.

## Runtime Boundary

The repository builds `vms-videopipe` from the editable source under
`vendor/videopipe`. VMS-lite starts one runtime process for each running plan via
`POST /api/intelligence/runtime`; stopping VMS-lite also stops those child processes.
The bundled runtime uses VideoPipe's `vp_app_src_node -> vp_node -> vp_app_des_node`
pipeline, reads the camera RTSP URL through OpenCV/FFmpeg, runs the built-in HOG
person detector (with MOG2 foreground detection as a fallback), and posts normalized
detection boxes to the VMS callback endpoint. This is a working CPU baseline that
can be replaced by a model-backed VideoPipe detector in `src/videopipe_runtime.cpp`
without changing the VMS event contract.

The runtime executable is resolved in this order: configured
`server.videopipe_runtime_path`, `./build/vms-videopipe`, `./vms-videopipe`, and
`/opt/vms-lite/bin/vms-videopipe`.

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
`confidence`. `detections` and `objects` are accepted as aliases for `boxes`.

The bundled runtime writes a JPEG for each triggered detection under
`data/intelligence_evidence/` and sets `triggerSnapshotUrl` to
`/api/intelligence/evidence/<file>.jpg`. The intelligent-analysis live view shows
the latest cropped target image (`triggerCropUrl`) in the right-side space beside
the live video. The event detail retains the full trigger image, recovery image,
video link, and both evidence-chain hashes.

## WebRTC Frame Alignment

The intelligent-analysis live view prefers MediaMTX WHEP/WebRTC when the stream
is published through MediaMTX. Video is carried by the WebRTC media track. Do
not put encoded video frames in a generic data channel: that loses browser media
pipeline features such as jitter buffering, hardware decoding, and A/V sync.

Detection metadata is carried by the `KLV` WebRTC DataChannel that MediaMTX
creates for a KLV metadata track. The KLV value must contain UTF-8 JSON with this
shape:

```json
{
  "schema": "vms.analysis.v1",
  "deviceId": "34020000001320000001",
  "planId": "plan-perimeter-01",
  "mediaTime": 12.346,
  "frameIndex": 185,
  "frameWidth": 1920,
  "frameHeight": 1080,
  "level": "重要",
  "boxes": [
    {"x": 0.18, "y": 0.24, "width": 0.22, "height": 0.53, "label": "person", "confidence": 93}
  ]
}
```

`mediaTime` is mandatory for real-time overlay. It is the presentation time in
seconds on the same RTP timeline as the video frame, not wall-clock time. The
browser receives each decoded video frame through `requestVideoFrameCallback()`
and applies the closest metadata packet only when its `mediaTime` is within 120
milliseconds. Older metadata is discarded, preventing boxes from drifting onto
later frames.

The VideoPipe publisher must publish H.264/H.265 video and the KLV metadata
track to the same MediaMTX path with matched RTP timestamps. The existing HTTP
callback remains responsible for immutable alarm evidence and historical
records; it is not used to draw the live overlay.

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

Configure with `-DVMS_LITE_BUILD_VIDEOPIPE=ON` (the default) and build the target:

```bash
cmake -S . -B build
cmake --build build --target vms-videopipe
```

The current baseline only requires OpenCV. A model-backed detector can be added to
the same VideoPipe middle node and continue sending `boxes` to the existing callback.
