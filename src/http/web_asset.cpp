#include "vms_lite/web_asset.hpp"

namespace vms_lite {

std::string_view embeddedIndexHtml() {
    static constexpr char kHtml[] = R"HTML(<!doctype html>
<html lang="zh-CN">
<head>
  <meta charset="utf-8">
  <meta name="viewport" content="width=device-width,initial-scale=1">
  <title>VMS-lite</title>
  <style>
    :root {
      color-scheme: light;
      --top: #566879;
      --top-dark: #4d5f70;
      --side: #202a33;
      --side-active: #121a21;
      --bg: #e9eef4;
      --panel: #ffffff;
      --line: #dde4eb;
      --line-dark: #cbd5df;
      --ink: #3f4b56;
      --muted: #7a8793;
      --blue: #00a7dd;
      --blue-dark: #2d78b8;
      --green: #16883a;
      --orange: #f39800;
      --red: #d9534f;
      --btn: #526477;
    }
    * { box-sizing: border-box; }
    body {
      margin: 0;
      min-width: 1120px;
      color: var(--ink);
      background: var(--bg);
      font: 14px/1.45 Arial, "Microsoft YaHei", sans-serif;
    }
    button, input, select {
      font: inherit;
    }
    button {
      border: 0;
      cursor: pointer;
      white-space: nowrap;
    }
    button:disabled {
      cursor: default;
      opacity: .45;
    }
    .topbar {
      height: 50px;
      display: flex;
      align-items: center;
      justify-content: space-between;
      background: var(--top);
      color: #fff;
    }
    .brand {
      width: 176px;
      height: 50px;
      display: flex;
      align-items: center;
      padding-left: 42px;
      font-size: 20px;
      background: var(--top-dark);
    }
    .hamburger {
      width: 44px;
      height: 50px;
      margin-left: 8px;
      color: #fff;
      background: transparent;
      font-size: 18px;
    }
    .top-left, .top-right {
      display: flex;
      align-items: center;
      height: 50px;
    }
    .top-right {
      gap: 24px;
      padding-right: 16px;
      font-size: 13px;
    }
    .net {
      color: #d5dee7;
      line-height: 1.2;
      text-align: right;
      font-size: 12px;
    }
    .layout {
      display: grid;
      grid-template-columns: 176px minmax(0, 1fr);
      min-height: calc(100vh - 50px);
    }
    .sidebar {
      background: var(--side);
      color: #d8e0e8;
      padding-top: 2px;
    }
    .nav-item {
      height: 44px;
      display: flex;
      align-items: center;
      gap: 10px;
      padding: 0 17px;
      color: #d8e0e8;
      background: transparent;
      width: 100%;
      text-align: left;
      border-left: 3px solid transparent;
    }
    .nav-item.active {
      color: #fff;
      background: var(--side-active);
      border-left-color: #7fa6c8;
      font-weight: 700;
    }
    .nav-icon {
      width: 14px;
      text-align: center;
      color: #cfdae3;
    }
    .main {
      padding: 16px 15px 44px;
      min-height: calc(100vh - 50px);
      position: relative;
    }
    .page-title {
      height: 40px;
      display: flex;
      align-items: center;
      justify-content: center;
      color: var(--top-dark);
      font-size: 18px;
      font-weight: 700;
      border-top: 3px solid var(--top);
      background: #fff;
      margin-bottom: 0;
    }
    .panel {
      background: var(--panel);
      border: 1px solid var(--line);
      border-radius: 4px;
    }
    .toolbar {
      display: flex;
      align-items: center;
      gap: 14px;
      padding: 18px 10px 20px;
      background: #fff;
      border-left: 1px solid var(--line);
      border-right: 1px solid var(--line);
    }
    .toolbar label {
      display: flex;
      align-items: center;
      gap: 7px;
      color: #333;
    }
    .input, .select {
      height: 30px;
      border: 1px solid var(--line-dark);
      border-radius: 3px;
      padding: 0 10px;
      color: var(--ink);
      background: #fff;
      outline: none;
    }
    .input:focus, .select:focus {
      border-color: #8fb2cf;
    }
    .input.search {
      width: 220px;
    }
    .select {
      min-width: 90px;
    }
    .btn {
      height: 30px;
      padding: 0 10px;
      border-radius: 3px;
      color: #fff;
      background: var(--btn);
    }
    .btn.active-layout {
      background: var(--top);
    }
    .btn.blue { background: var(--blue); }
    .btn.orange { background: var(--orange); }
    .btn.red { background: var(--red); }
    .btn.ghost {
      color: var(--ink);
      border: 1px solid var(--line-dark);
      background: #fff;
    }
    .btn + .btn {
      margin-left: 4px;
    }
    .overview-grid {
      display: grid;
      grid-template-columns: repeat(3, minmax(0, 1fr));
      gap: 8px;
    }
    .metric-card {
      min-height: 336px;
      padding: 18px 28px;
      background: #fff;
      border: 1px solid var(--line);
      border-radius: 5px;
      overflow: hidden;
    }
    .metric-title {
      text-align: center;
      margin: 0 0 28px;
      color: #333;
      font-size: 20px;
      font-weight: 700;
    }
    .rings {
      display: flex;
      align-items: center;
      justify-content: space-around;
      min-height: 190px;
    }
    .ring {
      width: 82px;
      height: 82px;
      border-radius: 50%;
      display: grid;
      place-items: center;
      background: conic-gradient(var(--blue-dark) var(--p), #e6ebf1 0);
      position: relative;
      color: #555;
      font-size: 12px;
    }
    .ring::before {
      content: "";
      width: 68px;
      height: 68px;
      border-radius: 50%;
      background: #fff;
      position: absolute;
    }
    .ring span {
      position: relative;
    }
    .ring-label {
      text-align: center;
      margin-top: 10px;
      line-height: 1.7;
    }
    .ring-label b {
      color: var(--blue-dark);
    }
    .bar-chart {
      height: 205px;
      display: flex;
      align-items: flex-end;
      justify-content: space-around;
      border-bottom: 1px solid #c8d0d8;
      background: repeating-linear-gradient(to top, transparent 0, transparent 31px, #d0d0d0 32px);
      padding: 0 20px;
    }
    .bar {
      width: 60px;
      background: #5f99c9;
      min-height: 4px;
    }
    .bar-name {
      display: flex;
      justify-content: space-around;
      padding-top: 8px;
      font-size: 12px;
      color: #333;
    }
    .spark {
      height: 205px;
      border-left: 1px solid #c8d0d8;
      border-bottom: 1px solid #c8d0d8;
      background: repeating-linear-gradient(to top, transparent 0, transparent 39px, #d0d0d0 40px),
                  repeating-linear-gradient(to right, transparent 0, transparent 118px, #d0d0d0 119px);
      position: relative;
      overflow: hidden;
    }
    .spark svg {
      width: 100%;
      height: 100%;
      display: block;
    }
    .table-wrap {
      background: #fff;
      border: 1px solid var(--line);
      overflow-x: auto;
    }
    #deviceTable .device-table {
      width: 100%;
      min-width: 0;
      table-layout: fixed;
    }
    #deviceTable .device-table th,
    #deviceTable .device-table td {
      height: auto;
      min-height: 42px;
      padding: 8px 8px;
    }
    #deviceTable .device-table th:nth-child(1),
    #deviceTable .device-table td:nth-child(1) { width: 15%; }
    #deviceTable .device-table th:nth-child(2),
    #deviceTable .device-table td:nth-child(2) { width: 12%; }
    #deviceTable .device-table th:nth-child(3),
    #deviceTable .device-table td:nth-child(3) { width: 8%; }
    #deviceTable .device-table th:nth-child(4),
    #deviceTable .device-table td:nth-child(4) { width: 8%; }
    #deviceTable .device-table th:nth-child(5),
    #deviceTable .device-table td:nth-child(5) { width: 12%; }
    #deviceTable .device-table th:nth-child(6),
    #deviceTable .device-table td:nth-child(6) { width: 8%; }
    #deviceTable .device-table th:nth-child(7),
    #deviceTable .device-table td:nth-child(7) { width: 11%; }
    #deviceTable .device-table th:nth-child(8),
    #deviceTable .device-table td:nth-child(8) { width: 11%; }
    #deviceTable .device-table th:nth-child(9),
    #deviceTable .device-table td:nth-child(9) {
      width: 15%;
      white-space: normal;
    }
    #deviceTable .device-table .actions {
      flex-wrap: wrap;
      row-gap: 4px;
    }
    table {
      width: 100%;
      min-width: 1180px;
      border-collapse: collapse;
      table-layout: fixed;
    }
    th, td {
      height: 48px;
      padding: 0 10px;
      border-bottom: 1px solid var(--line);
      color: #4f5963;
      text-align: left;
      vertical-align: middle;
      overflow: hidden;
      text-overflow: ellipsis;
      white-space: nowrap;
    }
    th {
      color: #6d7781;
      font-weight: 700;
      background: #fff;
    }
    tbody tr:nth-child(odd) {
      background: #fff;
    }
    tbody tr:nth-child(even) {
      background: #f7f7f7;
    }
    tbody tr:hover {
      background: #eef3f7;
    }
    tbody tr.active-row {
      background: #eef6fb;
    }
    .online { color: var(--green); }
    .offline { color: #a8b3bd; }
    .name-link {
      color: #ff7900;
      font-weight: 700;
      cursor: pointer;
    }
    .actions {
      display: flex;
      align-items: center;
      gap: 4px;
      white-space: nowrap;
    }
    .pager {
      height: 64px;
      display: flex;
      justify-content: flex-end;
      align-items: center;
      gap: 24px;
      padding-right: 28px;
      background: #fff;
      border: 1px solid var(--line);
      border-top: 0;
    }
    .footer {
      position: fixed;
      left: 176px;
      right: 0;
      bottom: 0;
      height: 34px;
      display: flex;
      align-items: center;
      justify-content: center;
      background: rgba(255,255,255,.92);
      border-top: 1px solid var(--line);
      color: #333;
      font-size: 13px;
    }
    .footer a { color: #0b8bd5; text-decoration: none; }
    .empty {
      height: 140px;
      display: grid;
      place-items: center;
      color: var(--muted);
      background: #fff;
    }
    .toast {
      min-width: 280px;
      color: #e8eef5;
      font-size: 12px;
      text-align: right;
    }
    .modal-backdrop {
      position: fixed;
      inset: 0;
      display: none;
      align-items: flex-start;
      justify-content: center;
      padding-top: 30px;
      background: rgba(0,0,0,.62);
      z-index: 20;
    }
    .modal-backdrop.show { display: flex; }
    .modal {
      width: 760px;
      max-height: calc(100vh - 60px);
      background: #fff;
      border: 1px solid #8996a3;
      box-shadow: 0 8px 30px rgba(0,0,0,.25);
      overflow: auto;
    }
    .modal.player-modal {
      width: min(1200px, calc(100vw - 80px));
    }
    .modal.analysis-plan-modal {
      width: min(1040px, calc(100vw - 48px));
    }
    .modal-head {
      height: 58px;
      display: flex;
      align-items: center;
      justify-content: center;
      position: relative;
      color: var(--top-dark);
      font-size: 18px;
      font-weight: 700;
      border-bottom: 1px solid var(--line);
    }
    .modal-close {
      position: absolute;
      right: 14px;
      top: 10px;
      width: 34px;
      height: 34px;
      color: #b7c0c8;
      background: transparent;
      font-size: 24px;
    }
    .form-grid {
      display: grid;
      grid-template-columns: 120px minmax(0, 1fr) 120px minmax(0, 1fr);
      gap: 13px 10px;
      padding: 22px 28px;
      align-items: center;
    }
    .form-grid label {
      color: #4e5963;
      text-align: right;
    }
    .form-grid .wide-input {
      grid-column: span 3;
    }
    .modal-actions {
      display: flex;
      justify-content: flex-end;
      gap: 10px;
      padding: 14px 28px;
      border-top: 1px solid var(--line);
      background: #f8fafc;
    }
    .detail-grid {
      display: grid;
      grid-template-columns: 120px minmax(0, 1fr);
      gap: 0;
      padding: 18px 24px 24px;
    }
    .detail-grid dt, .detail-grid dd {
      min-height: 38px;
      display: flex;
      align-items: center;
      border-bottom: 1px solid var(--line);
    }
    .detail-grid dt {
      color: #6d7781;
      font-weight: 700;
    }
    .detail-grid dd {
      margin: 0;
      overflow-wrap: anywhere;
    }
    .player-body {
      display: grid;
      grid-template-columns: minmax(0, 1fr) 330px;
      gap: 20px;
      padding: 10px;
    }
    video {
      width: 100%;
      aspect-ratio: 16 / 9;
      background: #111;
      display: block;
    }
    .webrtc-frame {
      width: 100%;
      aspect-ratio: 16 / 9;
      border: 0;
      background: #111;
      display: block;
    }
    .protocol-panel {
      width: 100%;
      aspect-ratio: 16 / 9;
      display: grid;
      place-items: center;
      padding: 24px;
      color: #dce6ef;
      background: #111820;
      border: 1px solid #1f2831;
      text-align: center;
    }
    .protocol-panel h3 {
      margin: 0 0 10px;
      color: #fff;
      font-size: 18px;
    }
    .protocol-panel p {
      margin: 4px 0;
      color: #aebdcc;
      overflow-wrap: anywhere;
    }
    .protocol-panel code {
      display: block;
      margin-top: 12px;
      padding: 8px 10px;
      color: #e8eef5;
      background: rgba(255,255,255,.08);
      border-radius: 4px;
      overflow-wrap: anywhere;
    }
    .ptz {
      display: grid;
      grid-template-columns: repeat(3, 48px);
      justify-content: center;
      align-items: center;
      gap: 6px;
      margin: 16px 0 20px;
    }
    .ptz button {
      width: 48px;
      height: 38px;
      background: #fff;
      color: #333;
      font-size: 24px;
    }
    .mic {
      width: 50px;
      height: 50px;
      border-radius: 50%;
      background: #d8dde3 !important;
      font-size: 20px !important;
    }
    .stream-info {
      border-top: 2px solid var(--line-dark);
      padding-top: 10px;
      font-size: 13px;
    }
    .stream-info h3 {
      margin: -12px 0 10px;
      color: var(--top-dark);
      font-size: 14px;
      display: inline-block;
      padding-right: 18px;
      border-bottom: 2px solid var(--top-dark);
      line-height: 34px;
    }
    .info-row {
      display: grid;
      grid-template-columns: 72px 1fr 72px 1fr;
      min-height: 28px;
      align-items: center;
    }
    .player-foot {
      display: flex;
      align-items: center;
      justify-content: space-between;
      padding: 16px;
      border-top: 1px solid var(--line);
    }
    .tabs {
      display: flex;
    }
    .tab {
      height: 32px;
      padding: 0 18px;
      color: var(--top-dark);
      border: 1px solid var(--line-dark);
      border-left: 0;
      background: #fff;
    }
    .tab:first-child { border-left: 1px solid var(--line-dark); }
    .tab.active {
      color: #fff;
      background: var(--top);
      border-color: var(--top);
    }
    .module-strip {
      display: grid;
      grid-template-columns: repeat(4, minmax(0, 1fr));
      gap: 8px;
      margin-bottom: 8px;
    }
    .module-stat {
      min-height: 82px;
      padding: 14px 18px;
      background: #fff;
      border: 1px solid var(--line);
      border-radius: 4px;
    }
    .module-stat span {
      display: block;
      color: var(--muted);
      font-size: 12px;
    }
    .module-stat b {
      display: block;
      margin-top: 8px;
      color: #2f3c48;
      font-size: 24px;
    }
    .module-layout {
      display: grid;
      grid-template-columns: minmax(0, 1fr) 320px;
      gap: 8px;
    }
    .side-panel {
      background: #fff;
      border: 1px solid var(--line);
      border-radius: 4px;
      overflow: hidden;
    }
    .side-head {
      height: 40px;
      display: flex;
      align-items: center;
      justify-content: space-between;
      padding: 0 12px;
      color: #4e5963;
      font-weight: 700;
      border-bottom: 1px solid var(--line);
      background: #f8fafc;
    }
    .side-list {
      max-height: 520px;
      overflow: auto;
    }
    .side-item {
      display: grid;
      grid-template-columns: minmax(0, 1fr) auto;
      gap: 8px;
      align-items: center;
      min-height: 54px;
      padding: 8px 10px;
      border-bottom: 1px solid var(--line);
      cursor: pointer;
    }
    .side-item:hover,
    .side-item.active {
      background: #eef3f7;
    }
    .side-item strong,
    .cell-title strong {
      display: block;
      overflow: hidden;
      text-overflow: ellipsis;
      white-space: nowrap;
      color: #333;
    }
    .side-item small,
    .cell-title small {
      display: block;
      margin-top: 3px;
      color: var(--muted);
      overflow: hidden;
      text-overflow: ellipsis;
      white-space: nowrap;
    }
    .status-pill {
      display: inline-flex;
      align-items: center;
      justify-content: center;
      min-width: 46px;
      height: 22px;
      padding: 0 8px;
      border-radius: 3px;
      color: #fff;
      background: #98a6b3;
      font-size: 12px;
    }
    .status-pill.ok { background: var(--green); }
    .status-pill.warn { background: var(--orange); }
    .status-pill.off { background: #98a6b3; }
    .status-pill.error { background: var(--red); }
    .split-board {
      display: grid;
      gap: 6px;
      min-height: 520px;
      padding: 6px;
      background: #2d3742;
      border: 1px solid #1f2831;
      border-radius: 4px;
    }
    .split-board.layout-1 { grid-template-columns: 1fr; }
    .split-board.layout-4 { grid-template-columns: repeat(2, minmax(0, 1fr)); }
    .split-board.layout-9 { grid-template-columns: repeat(3, minmax(0, 1fr)); }
    .split-cell {
      min-height: 160px;
      display: grid;
      grid-template-rows: 34px minmax(0, 1fr);
      border: 2px solid transparent;
      background: #111820;
      overflow: hidden;
    }
    .split-cell.active {
      border-color: var(--orange);
    }
    .cell-head {
      display: flex;
      align-items: center;
      justify-content: space-between;
      gap: 8px;
      padding: 0 10px;
      color: #dbe5ee;
      background: rgba(255,255,255,.06);
      font-size: 12px;
    }
    .cell-body {
      position: relative;
      display: grid;
      place-items: center;
      color: #95a5b5;
      background: #0b1117;
    }
    .cell-body video {
      width: 100%;
      height: 100%;
      aspect-ratio: auto;
      object-fit: contain;
      background: #05080b;
    }
    .cell-actions {
      display: flex;
      gap: 4px;
    }
    .map-layout {
      display: grid;
      grid-template-columns: minmax(0, 1fr) 380px;
      gap: 8px;
    }
    .map-workspace {
      min-width: 0;
    }
    .map-stat-strip {
      display: grid;
      grid-template-columns: repeat(4, minmax(0, 1fr));
      gap: 8px;
      margin: 8px 0;
    }
    .map-stat {
      min-height: 62px;
      display: flex;
      align-items: center;
      justify-content: space-between;
      gap: 10px;
      padding: 10px 14px;
      color: #56616b;
      background: #fff;
      border: 1px solid var(--line);
      border-left: 4px solid #98a6b3;
      border-radius: 4px;
      text-align: left;
    }
    .map-stat:hover, .map-stat.active {
      border-color: #8fb2cf;
      background: #f7fbfe;
    }
    .map-stat.online { border-left-color: var(--green); }
    .map-stat.streaming { border-left-color: var(--orange); }
    .map-stat.offline { border-left-color: #98a6b3; }
    .map-stat span {
      display: block;
      color: var(--muted);
      font-size: 12px;
    }
    .map-stat b {
      color: #2f3c48;
      font-size: 21px;
      line-height: 1;
    }
    .map-stage-shell {
      min-width: 0;
    }
    .map-stage {
      min-height: 600px;
      position: relative;
      isolation: isolate;
      background: #dce8f0;
      border: 1px solid var(--line);
      border-radius: 4px;
      overflow: hidden;
      touch-action: none;
      cursor: grab;
    }
    .map-stage.panning { cursor: grabbing; }
    .map-stage:fullscreen {
      width: 100vw;
      min-height: 100vh;
      border: 0;
      border-radius: 0;
    }
    .map-stage.empty-map {
      background: #eef3f7;
    }
    .map-canvas {
      position: absolute;
      inset: 0;
      min-width: 100%;
      min-height: 100%;
      overflow: hidden;
      transform-origin: 0 0;
      background:
        radial-gradient(circle at 18% 22%, rgba(0,167,221,.16), transparent 18%),
        radial-gradient(circle at 78% 72%, rgba(22,136,58,.13), transparent 20%),
        linear-gradient(135deg, #dce8f0, #f9fbfd);
      will-change: transform;
    }
    .map-canvas::after {
      content: "";
      position: absolute;
      inset: 0;
      pointer-events: none;
      opacity: .82;
      background:
        linear-gradient(90deg, rgba(255,255,255,.62) 1px, transparent 1px) 0 0 / 44px 44px,
        linear-gradient(rgba(255,255,255,.62) 1px, transparent 1px) 0 0 / 44px 44px;
    }
    .map-canvas.no-grid::after { display: none; }
    .map-canvas.has-image {
      background: #dce8f0;
    }
    .map-canvas.has-image::before {
      content: "";
      position: absolute;
      inset: 0;
      opacity: var(--map-image-opacity, 1);
      background-image: linear-gradient(rgba(10,30,45,.08), rgba(10,30,45,.08)), var(--map-image);
      background-repeat: no-repeat;
      background-position: center;
      background-size: contain;
    }
    .map-grid-label {
      position: absolute;
      right: 14px;
      bottom: 12px;
      z-index: 1;
      color: rgba(63,75,86,.58);
      font-size: 11px;
      letter-spacing: .08em;
      pointer-events: none;
    }
    .map-empty-message {
      position: absolute;
      inset: 0;
      z-index: 1;
      display: grid;
      place-items: center;
      color: #667788;
      font-size: 14px;
      pointer-events: none;
    }
    .map-legend {
      position: absolute;
      left: 14px;
      top: 14px;
      display: flex;
      gap: 10px;
      padding: 7px 10px;
      color: #50606f;
      background: rgba(255,255,255,.9);
      border: 1px solid var(--line);
      border-radius: 4px;
      font-size: 12px;
      z-index: 4;
      pointer-events: none;
    }
    .map-legend span {
      display: inline-flex;
      align-items: center;
      gap: 5px;
    }
    .map-legend strong {
      padding-right: 8px;
      color: #3d4d5b;
      border-right: 1px solid var(--line);
      font-weight: 700;
    }
    .map-legend i {
      width: 9px;
      height: 9px;
      display: inline-block;
      border-radius: 50%;
      background: #98a6b3;
    }
    .map-legend .ok { background: var(--green); }
    .map-legend .live { background: var(--orange); }
    .map-point {
      position: absolute;
      width: 156px;
      min-height: 50px;
      padding: 7px 9px;
      transform: translate(-50%, -50%);
      color: #2f3c48;
      background: rgba(255,255,255,.95);
      border: 1px solid var(--line-dark);
      border-left: 4px solid #98a6b3;
      border-radius: 4px;
      box-shadow: 0 4px 14px rgba(31,40,49,.12);
      cursor: pointer;
      user-select: none;
      z-index: 2;
    }
    .map-point.online {
      border-left-color: var(--green);
    }
    .map-point.streaming {
      border-left-color: var(--orange);
    }
    .map-point.active {
      outline: 2px solid var(--orange);
      z-index: 3;
    }
    .map-point.dragging {
      cursor: grabbing;
      opacity: .92;
      z-index: 5;
    }
    .map-point strong,
    .map-point span {
      display: block;
      overflow: hidden;
      text-overflow: ellipsis;
      white-space: nowrap;
    }
    .map-point span {
      color: var(--muted);
      font-size: 12px;
    }
    .map-point .point-meta {
      margin-top: 4px;
      display: flex;
      justify-content: space-between;
      gap: 6px;
    }
    .map-point .point-state {
      display: inline-flex;
      align-items: center;
      gap: 4px;
    }
    .map-point .point-state::before {
      content: "";
      width: 6px;
      height: 6px;
      border-radius: 50%;
      background: #98a6b3;
    }
    .map-point.online .point-state::before { background: var(--green); }
    .map-point.streaming .point-state::before {
      background: var(--orange);
      box-shadow: 0 0 0 3px rgba(243,152,0,.18);
    }
    .map-controls {
      position: absolute;
      top: 14px;
      right: 14px;
      z-index: 4;
      display: grid;
      gap: 5px;
    }
    .map-icon-btn {
      width: 32px;
      height: 32px;
      display: grid;
      place-items: center;
      padding: 0;
      color: #43515e;
      background: rgba(255,255,255,.94);
      border: 1px solid var(--line-dark);
      border-radius: 4px;
      box-shadow: 0 2px 8px rgba(31,40,49,.12);
      font-size: 18px;
      line-height: 1;
    }
    .map-icon-btn:hover { color: #176ea7; background: #fff; }
    .map-zoom-readout {
      min-width: 32px;
      padding: 5px 3px;
      color: #5d6c79;
      background: rgba(255,255,255,.94);
      border: 1px solid var(--line-dark);
      border-radius: 4px;
      font-size: 10px;
      text-align: center;
      box-shadow: 0 2px 8px rgba(31,40,49,.12);
    }
    .map-hint {
      position: absolute;
      left: 14px;
      bottom: 14px;
      z-index: 4;
      max-width: calc(100% - 330px);
      padding: 6px 9px;
      color: #5e6d7b;
      background: rgba(255,255,255,.9);
      border: 1px solid var(--line);
      border-radius: 4px;
      font-size: 12px;
      pointer-events: none;
    }
    .map-focus-panel {
      position: absolute;
      right: 14px;
      bottom: 14px;
      width: 270px;
      padding: 12px;
      background: rgba(255,255,255,.94);
      border: 1px solid var(--line);
      border-radius: 4px;
      box-shadow: 0 5px 18px rgba(31,40,49,.14);
      z-index: 4;
    }
    .map-focus-panel h3 {
      margin: 0 0 8px;
      font-size: 15px;
      color: #2f3c48;
    }
    .map-focus-panel p {
      margin: 4px 0;
      color: #697887;
      font-size: 12px;
      overflow-wrap: anywhere;
    }
    .map-focus-panel .actions {
      margin-top: 10px;
    }
    .analysis-layout {
      display: grid;
      grid-template-columns: minmax(0, 1fr) minmax(360px, .78fr);
      gap: 8px;
      margin-top: 8px;
    }
    .analysis-section-title {
      height: 42px;
      display: flex;
      align-items: center;
      justify-content: space-between;
      padding: 0 14px;
      color: #43515e;
      background: #fff;
      border: 1px solid var(--line);
      border-bottom: 0;
      font-weight: 700;
    }
    .analysis-status {
      display: inline-flex;
      align-items: center;
      gap: 5px;
      color: #728190;
      font-size: 12px;
      font-weight: 400;
    }
    .analysis-status::before {
      content: "";
      width: 7px;
      height: 7px;
      border-radius: 50%;
      background: #98a6b3;
    }
    .analysis-status.armed { color: #16883a; }
    .analysis-status.armed::before { background: var(--green); }
    .analysis-status.alert { color: #c76700; }
    .analysis-status.alert::before { background: var(--orange); }
    .analysis-status.pending { color: #2d78b8; }
    .analysis-status.pending::before { background: var(--blue); }
    .analysis-status.failed { color: #c13c3c; }
    .analysis-status.failed::before { background: var(--red); }
    .analysis-type {
      display: inline-block;
      min-width: 62px;
      padding: 2px 6px;
      color: #456171;
      background: #eef5f8;
      border: 1px solid #cfe0e8;
      border-radius: 3px;
      font-size: 12px;
      text-align: center;
    }
    .evidence-hash {
      display: block;
      max-width: 210px;
      overflow: hidden;
      color: #627788;
      font: 11px/1.4 Menlo, Monaco, Consolas, monospace;
      text-overflow: ellipsis;
      white-space: nowrap;
    }
    .analysis-callback {
      color: #667788;
      background: #f5f8fa;
    }
    .analysis-toolbar { flex-wrap: wrap; }
    .analysis-toolbar .input[type="date"] { width: 142px; }
    .analysis-toolbar .select { min-width: 120px; }
    .analysis-toolbar .input.search { width: 190px; }
    .analysis-workbench {
      display: grid;
      grid-template-columns: minmax(250px, 280px) minmax(0, 1fr);
      gap: 8px;
      margin-top: 8px;
    }
    .analysis-camera-tree {
      min-width: 0;
      background: #fff;
      border: 1px solid var(--line);
      overflow: hidden;
    }
    .analysis-camera-list {
      max-height: calc(100vh - 300px);
      overflow: auto;
    }
    .analysis-device-root {
      display: flex;
      align-items: center;
      gap: 7px;
      min-height: 38px;
      padding: 0 14px;
      color: #4c5c6a;
      background: #f7fafc;
      border-bottom: 1px solid #e5edf2;
      font-size: 13px;
      font-weight: 700;
    }
    .analysis-device-root::before {
      content: "▾";
      color: #168ac4;
      font-size: 15px;
    }
    .analysis-camera-item {
      position: relative;
      display: flex;
      align-items: center;
      justify-content: space-between;
      gap: 10px;
      width: 100%;
      padding: 11px 14px 11px 34px;
      color: inherit;
      text-align: left;
      background: #fff;
      border: 0;
      border-bottom: 1px solid #edf1f4;
      cursor: pointer;
    }
    .analysis-camera-item::before {
      position: absolute;
      top: 0;
      bottom: 0;
      left: 18px;
      width: 10px;
      content: "";
      border-left: 1px solid #d3e1e9;
      border-bottom: 1px solid #d3e1e9;
    }
    .analysis-camera-item:last-child::before { bottom: 50%; }
    .analysis-camera-item:hover { background: #f3f8fb; }
    .analysis-camera-item.active { background: #eef6fb; }
    .analysis-camera-main { min-width: 0; }
    .analysis-camera-main b, .analysis-camera-main small {
      display: block;
      overflow: hidden;
      text-overflow: ellipsis;
      white-space: nowrap;
    }
    .analysis-camera-main b { color: #3f4e5b; font-size: 13px; }
    .analysis-camera-main small { margin-top: 3px; color: #788695; font-size: 12px; }
    .analysis-camera-pill {
      flex-shrink: 0;
      padding: 2px 6px;
      color: #456171;
      background: #eef5f8;
      border: 1px solid #cfe0e8;
      border-radius: 3px;
      font-size: 11px;
      white-space: nowrap;
    }
    .analysis-live-content {
      min-width: 0;
      display: grid;
      grid-template-columns: minmax(0, 1fr) minmax(260px, 300px);
      align-items: start;
      gap: 8px;
    }
    .analysis-live-content > .analysis-panel:first-child { grid-column: 1; }
    .analysis-live-content > .analysis-panel:nth-child(2) {
      grid-column: 2;
      grid-row: 1;
      display: flex;
      flex-direction: column;
      max-height: calc(100vh - 128px);
      min-height: 0;
    }
    .analysis-live-content > .analysis-panel:nth-child(2) .table-wrap {
      flex: 1;
      overflow: auto;
    }
    .analysis-live-stage {
      position: relative;
      aspect-ratio: 16 / 9;
      overflow: hidden;
      background: #172c39;
      border: 1px solid #718594;
    }
    .analysis-live-media {
      position: relative;
      width: 100%;
      height: 100%;
      overflow: hidden;
      background:
        linear-gradient(90deg, rgba(255,255,255,.08) 1px, transparent 1px) 0 0 / 10% 100%,
        linear-gradient(rgba(255,255,255,.08) 1px, transparent 1px) 0 0 / 100% 10%,
        linear-gradient(135deg, #304857, #172c39);
    }
    .analysis-live-media::before {
      content: "LIVE";
      position: absolute;
      top: 10px;
      left: 11px;
      z-index: 4;
      padding: 3px 6px;
      color: #fff;
      background: #c94242;
      border-radius: 2px;
      font: 700 11px/1 Arial, sans-serif;
    }
    .analysis-live-media::after {
      content: attr(data-camera);
      position: absolute;
      right: 10px;
      bottom: 8px;
      z-index: 4;
      color: rgba(255,255,255,.78);
      font-size: 12px;
      pointer-events: none;
    }
    .analysis-live-media video {
      position: absolute;
      inset: 0;
      z-index: 1;
      width: 100%;
      height: 100%;
      object-fit: contain;
      background: #172c39;
      pointer-events: none;
    }
    .analysis-live-overlay {
      position: absolute;
      inset: 0;
      z-index: 2;
      pointer-events: none;
    }
    .analysis-live-roi {
      position: absolute;
      inset: 0;
      width: 100%;
      height: 100%;
      overflow: visible;
    }
    .analysis-live-roi polygon {
      fill: rgba(255, 145, 77, .08);
      stroke: #ff914d;
      stroke-width: 4;
      stroke-dasharray: 10 7;
      vector-effect: non-scaling-stroke;
    }
    .analysis-live-box {
      position: absolute;
      border: 2px solid #39c7ff;
      background: rgba(57, 199, 255, .10);
      border-radius: 2px;
      transition: left .18s linear, top .18s linear, width .18s linear, height .18s linear;
      will-change: left, top, width, height;
    }
    .analysis-live-box.critical {
      border-color: #d54141;
      background: rgba(213, 65, 65, .12);
    }
    .analysis-live-box-label {
      position: absolute;
      left: 0;
      top: -18px;
      padding: 2px 5px;
      color: #fff;
      background: rgba(17, 25, 31, .82);
      border-radius: 2px;
      font-size: 12px;
      white-space: nowrap;
    }
    .analysis-record-btn.recording { color: #fff; background: #c83f45; border-color: #c83f45; }
    .analysis-live-count { margin-left: 10px; padding: 3px 8px; color: #0d6d5c; background: #e7f7f2; border: 1px solid #bde4d7; border-radius: 3px; font-size: 12px; }
    .analysis-live-empty {
      position: absolute;
      inset: 0;
      z-index: 3;
      display: grid;
      place-items: center;
      padding: 20px;
      color: #dce6ef;
      background: rgba(16, 27, 36, .38);
      text-align: center;
    }
    .analysis-workspace {
      display: grid;
      grid-template-columns: minmax(0, 1fr) minmax(380px, .82fr);
      gap: 8px;
      margin-top: 8px;
    }
    .analysis-panel {
      min-width: 0;
      background: #fff;
      border: 1px solid var(--line);
    }
    .analysis-panel-head {
      min-height: 44px;
      display: flex;
      align-items: center;
      justify-content: space-between;
      gap: 10px;
      padding: 0 14px;
      border-bottom: 1px solid var(--line);
      color: #43515e;
      font-weight: 700;
    }
    .analysis-panel-head .actions { margin-left: auto; }
    .analysis-alarm-feed {
      display: grid;
      grid-template-columns: minmax(0, 1fr);
      gap: 9px;
      padding: 9px;
      background: #f5f8fa;
    }
    .analysis-alarm-card {
      position: relative;
      width: 100%;
      padding: 0;
      overflow: hidden;
      color: #43515e;
      text-align: left;
      background: #fff;
      border: 1px solid #d7e1e7;
      border-radius: 4px;
      cursor: pointer;
    }
    .analysis-alarm-card:hover { border-color: #8ebdd3; background: #f9fcfd; }
    .analysis-alarm-card.active { border-color: #2893c7; box-shadow: inset 3px 0 0 #2893c7; }
    .analysis-alarm-card-head {
      display: flex;
      align-items: center;
      justify-content: space-between;
      gap: 8px;
      padding: 9px 10px 4px;
    }
    .analysis-alarm-card-head b {
      min-width: 0;
      overflow: hidden;
      color: #3d4c59;
      font-size: 13px;
      text-overflow: ellipsis;
      white-space: nowrap;
    }
    .analysis-alarm-card-status {
      flex: 0 0 auto;
      padding: 3px 8px;
      color: #bf4248;
      background: #fff1f1;
      border: 1px solid #f1c9cc;
      border-radius: 10px;
      font-size: 11px;
      line-height: 1;
    }
    .analysis-alarm-card-status.recovered { color: #137e68; background: #eaf8f3; border-color: #b9e4d6; }
    .analysis-alarm-card-meta {
      display: grid;
      gap: 3px;
      padding: 0 10px 8px;
      color: #657686;
      font-size: 12px;
    }
    .analysis-alarm-card-meta span { overflow: hidden; text-overflow: ellipsis; white-space: nowrap; }
    .analysis-alarm-card-media {
      display: grid;
      grid-template-columns: repeat(2, minmax(0, 1fr));
      gap: 2px;
      background: #dce6ec;
    }
    .analysis-alarm-card-media figure {
      position: relative;
      min-width: 0;
      margin: 0;
      overflow: hidden;
      background: #edf3f6;
    }
    .analysis-alarm-card-media img,
    .analysis-alarm-card-empty {
      display: block;
      width: 100%;
      aspect-ratio: 16 / 10;
      object-fit: cover;
    }
    .analysis-alarm-card-empty {
      display: grid;
      place-items: center;
      padding: 6px;
      color: #7b8c9a;
      font-size: 11px;
      text-align: center;
    }
    .analysis-alarm-card-media figcaption {
      position: absolute;
      left: 50%;
      bottom: 6px;
      transform: translateX(-50%);
      padding: 3px 6px;
      color: #fff;
      background: rgba(196, 61, 67, .9);
      border-radius: 2px;
      font-size: 11px;
      line-height: 1;
      white-space: nowrap;
    }
    .analysis-alarm-card-media .recovered figcaption { background: rgba(22, 138, 116, .92); }
    .analysis-alarm-card-actions {
      position: absolute;
      inset: 0;
      z-index: 5;
      display: flex;
      align-items: center;
      justify-content: center;
      gap: 8px;
      padding: 12px;
      opacity: 0;
      background: rgba(242, 248, 251, .9);
      pointer-events: none;
      transition: opacity .16s ease;
    }
    .analysis-alarm-card:hover .analysis-alarm-card-actions,
    .analysis-alarm-card:focus-within .analysis-alarm-card-actions {
      opacity: 1;
      pointer-events: auto;
    }
    .analysis-alarm-card-action {
      height: 28px;
      display: inline-flex;
      align-items: center;
      justify-content: center;
      padding: 0 9px;
      color: #fff;
      background: #168ac4;
      border: 1px solid #168ac4;
      border-radius: 3px;
      font-size: 12px;
      line-height: 1;
      text-decoration: none;
      white-space: nowrap;
    }
    .analysis-alarm-card-action:hover { background: #0e78b0; }
    .analysis-alarm-card-action.secondary { color: #4d6272; background: #fff; border-color: #b8c9d4; }
    .analysis-alarm-card-action.secondary:hover { color: #168ac4; border-color: #168ac4; }
    .analysis-alarm-card-action.muted { color: #8594a1; background: #f2f5f7; border-color: #d6e0e6; cursor: not-allowed; }
    @media (max-width: 1150px) {
      .analysis-live-content { grid-template-columns: minmax(0, 1fr); }
      .analysis-live-content > .analysis-panel:first-child,
      .analysis-live-content > .analysis-panel:nth-child(2) {
        grid-column: auto;
        grid-row: auto;
      }
      .analysis-live-content > .analysis-panel:nth-child(2) { max-height: none; }
    }
    .analysis-filter-row {
      display: grid;
      grid-template-columns: minmax(0, 1fr) 115px 98px;
      gap: 8px;
      padding: 10px 14px;
      border-bottom: 1px solid var(--line);
      background: #fafcfd;
    }
    .analysis-filter-row .input, .analysis-filter-row .select { width: 100%; min-width: 0; }
    .analysis-scope {
      display: inline-flex;
      overflow: hidden;
      border: 1px solid #bdcbd5;
      border-radius: 4px;
      vertical-align: middle;
    }
    .analysis-scope button {
      min-width: 76px;
      padding: 7px 10px;
      color: #607180;
      background: #fff;
      border: 0;
      border-right: 1px solid #bdcbd5;
      cursor: pointer;
    }
    .analysis-scope button:last-child { border-right: 0; }
    .analysis-scope button.active { color: #fff; background: #168ac4; }
    .analysis-device-picker {
      max-height: 126px;
      padding: 7px 9px;
      overflow: auto;
      border: 1px solid #cdd7df;
      background: #fbfcfd;
    }
    .analysis-device-picker label {
      display: flex;
      align-items: center;
      gap: 7px;
      min-height: 27px;
      color: #4f5e6b;
      font-size: 13px;
      text-align: left;
    }
    .analysis-device-picker input { accent-color: #168ac4; }
    .roi-editor {
      padding: 12px;
      background: #f6f9fb;
      border: 1px solid #d7e0e7;
    }
    .roi-editor-head {
      display: flex;
      align-items: center;
      justify-content: space-between;
      gap: 10px;
      margin-bottom: 8px;
      color: #445563;
      font-size: 13px;
    }
    .roi-editor-head small { color: #718090; }
    .roi-stage {
      position: relative;
      aspect-ratio: 16 / 9;
      overflow: hidden;
      background:
        linear-gradient(90deg, rgba(255,255,255,.08) 1px, transparent 1px) 0 0 / 10% 100%,
        linear-gradient(rgba(255,255,255,.08) 1px, transparent 1px) 0 0 / 100% 10%,
        linear-gradient(135deg, #304857, #172c39);
      border: 1px solid #718594;
      cursor: crosshair;
    }
    .roi-stage::before {
      content: "LIVE";
      position: absolute;
      top: 10px;
      left: 11px;
      z-index: 3;
      padding: 3px 6px;
      color: #fff;
      background: #c94242;
      border-radius: 2px;
      font: 700 11px/1 Arial, sans-serif;
    }
    .roi-stage::after {
      content: attr(data-camera);
      position: absolute;
      right: 10px;
      bottom: 8px;
      z-index: 3;
      color: rgba(255,255,255,.78);
      font-size: 12px;
      pointer-events: none;
    }
    .analysis-roi-video {
      position: absolute;
      inset: 0;
      z-index: 1;
      width: 100%;
      height: 100%;
      object-fit: contain;
      background: #172c39;
      pointer-events: none;
    }
    .roi-stage svg { position: absolute; inset: 0; z-index: 2; width: 100%; height: 100%; pointer-events: none; }
    .roi-shape { fill: rgba(243, 103, 39, .2); stroke: #ff924f; stroke-width: 5; vector-effect: non-scaling-stroke; }
    .roi-draft { fill: none; stroke: #7cd4ff; stroke-width: 4; stroke-dasharray: 10 8; vector-effect: non-scaling-stroke; }
    .roi-point { fill: #fff; stroke: #ff7d37; stroke-width: 4; vector-effect: non-scaling-stroke; }
    .roi-point-start-halo { fill: rgba(57, 199, 255, .16); stroke: #39c7ff; stroke-width: 3; vector-effect: non-scaling-stroke; }
    .roi-point-start { fill: #39c7ff; stroke: #fff; stroke-width: 4; }
    .tripwire-line { fill: none; stroke: #ff914d; stroke-width: 6; vector-effect: non-scaling-stroke; }
    .tripwire-arrow { fill: #ff914d; }
    .roi-toolbar { display: flex; flex-wrap: wrap; gap: 7px; margin-top: 9px; }
    .roi-summary { margin-top: 8px; color: #697988; font-size: 12px; }
    .analysis-reference-gallery { display: flex; flex-wrap: wrap; gap: 8px; margin-top: 9px; }
    .analysis-reference-item { position: relative; width: 76px; height: 76px; overflow: hidden; border: 1px solid #cbd8df; background: #eef3f6; }
    .analysis-reference-item img { width: 100%; height: 100%; object-fit: cover; }
    .analysis-reference-item button { position: absolute; top: 3px; right: 3px; width: 22px; height: 22px; padding: 0; color: #fff; background: rgba(187, 52, 58, .9); border: 0; cursor: pointer; }
    .event-detail-grid {
      display: grid;
      grid-template-columns: 112px minmax(0, 1fr);
      gap: 9px 12px;
      align-items: center;
    }
    .event-detail-grid dt { color: #748392; text-align: right; }
    .event-detail-grid dd { min-width: 0; margin: 0; color: #3f4f5e; overflow-wrap: anywhere; }
    .event-evidence { padding: 11px; background: #f7fafc; border: 1px solid #d9e3e9; }
    .event-evidence .evidence-hash { max-width: none; }
    .analysis-event-modal { width: min(1040px, calc(100vw - 32px)); }
    .analysis-event-snapshots {
      display: grid;
      grid-template-columns: repeat(2, minmax(0, 1fr));
      gap: 10px;
      width: min(100%, 720px);
    }
    .analysis-event-media-card {
      min-width: 0;
      overflow: hidden;
      background: #f7fafc;
      border: 1px solid #d9e3e9;
    }
    .analysis-event-media-head {
      display: flex;
      align-items: center;
      justify-content: space-between;
      gap: 8px;
      padding: 8px 10px;
      color: #526371;
      font-size: 12px;
    }
    .analysis-event-media-head b { min-width: 0; overflow: hidden; text-overflow: ellipsis; white-space: nowrap; }
    .analysis-event-media-state {
      flex: 0 0 auto;
      padding: 3px 6px;
      color: #bf4248;
      background: #fff0f0;
      border-radius: 3px;
      font-size: 11px;
      line-height: 1;
    }
    .analysis-event-media-state.recovered { color: #137e68; background: #eaf8f3; }
    .analysis-event-media-card img,
    .analysis-event-media-card video,
    .analysis-event-media-empty {
      display: block;
      width: 100%;
      aspect-ratio: 16 / 9;
      object-fit: cover;
      background: #1c2b35;
    }
    .analysis-event-media-empty {
      display: grid;
      place-items: center;
      padding: 10px;
      color: #8797a5;
      background: #edf3f6;
      font-size: 12px;
      text-align: center;
    }
    .analysis-event-media-card a { display: block; color: inherit; }
    .analysis-event-video {
      display: block;
      width: min(100%, 720px);
    }
    .analysis-event-media-actions { display: inline-flex; align-items: center; gap: 10px; white-space: nowrap; }
    .analysis-event-detail-container { padding: 18px 24px 24px; }
    .analysis-event-detail { display: grid; gap: 14px; }
    .analysis-event-section { min-width: 0; }
    .analysis-event-section-title {
      display: flex;
      align-items: center;
      gap: 7px;
      margin: 0 0 8px;
      color: #43515e;
      font-size: 14px;
      font-weight: 700;
    }
    .analysis-event-section-title::before {
      width: 4px;
      height: 15px;
      content: "";
      background: #168ac4;
    }
    .analysis-event-info-grid {
      display: grid;
      grid-template-columns: repeat(2, minmax(0, 1fr));
      gap: 1px;
      overflow: hidden;
      background: #dce6ec;
      border: 1px solid #dce6ec;
    }
    .analysis-event-info-item {
      display: grid;
      grid-template-columns: 88px minmax(0, 1fr);
      gap: 8px;
      min-width: 0;
      padding: 10px 12px;
      background: #f7fafc;
    }
    .analysis-event-info-item span { color: #748392; }
    .analysis-event-info-item b { min-width: 0; color: #3f4f5e; font-weight: 500; overflow-wrap: anywhere; }
    .analysis-event-summary {
      padding: 10px 12px;
      color: #536473;
      background: #f7fafc;
      border: 1px solid #dce6ec;
      line-height: 1.65;
    }
    .analysis-event-summary + .analysis-event-summary { margin-top: 8px; }
    .analysis-event-detail .event-evidence { width: min(100%, 720px); }
    .pipeline-toolbar {
      display: flex;
      flex-wrap: wrap;
      align-items: end;
      gap: 8px 12px;
      margin-bottom: 12px;
    }
    .pipeline-toolbar label,
    .pipeline-node-form label {
      display: grid;
      gap: 5px;
      color: #5b6b79;
      font-size: 12px;
    }
    .pipeline-toolbar .select { min-width: 200px; }
    .pipeline-workspace {
      display: grid;
      grid-template-columns: minmax(248px, 290px) minmax(0, 1fr);
      gap: 12px;
    }
    .pipeline-editor-content { display: none; }
    .pipeline-editor-content.show {
      position: fixed;
      inset: 30px 40px;
      z-index: 21;
      display: block;
      overflow: auto;
      padding: 18px;
      background: #fff;
      border: 1px solid #8996a3;
      box-shadow: 0 8px 30px rgba(0,0,0,.28);
    }
    .pipeline-editor-modal-head {
      display: flex;
      align-items: center;
      justify-content: space-between;
      min-height: 38px;
      margin: -4px 0 14px;
      padding-bottom: 10px;
      border-bottom: 1px solid #d9e3e9;
    }
    .pipeline-editor-modal-head h3 { margin: 0; color: #43515e; font-size: 16px; }
    .pipeline-editor-modal-head .modal-close { position: static; width: 30px; height: 30px; font-size: 22px; }
    .pipeline-settings {
      min-width: 0;
      padding: 12px;
      background: #f7fafc;
      border: 1px solid #d7e1e7;
    }
    .pipeline-settings h4 {
      margin: 0 0 10px;
      color: #445563;
      font-size: 14px;
    }
    .pipeline-settings hr {
      height: 1px;
      margin: 14px 0;
      border: 0;
      background: #d8e2e8;
    }
    .pipeline-node-form { display: grid; gap: 9px; }
    .pipeline-node-form .input,
    .pipeline-node-form .select { width: 100%; min-width: 0; }
    .pipeline-node-actions { display: flex; justify-content: flex-end; margin-top: 10px; }
    .config-section-title {
      display: flex;
      align-items: center;
      min-height: 46px;
      margin-top: 18px;
      padding: 0 2px;
      color: #354755;
      border-bottom: 2px solid #9fc5d8;
      font-size: 18px;
      font-weight: 700;
    }
    .pipeline-management-head {
      display: flex;
      align-items: center;
      justify-content: space-between;
      gap: 12px;
      margin-bottom: 12px;
    }
    .pipeline-management-head h3 { margin: 0; }
    .pipeline-management-head .actions { margin-left: auto; }
    #pipelineTable { border: 1px solid #d7e1e7; }
    #pipelineTable table { min-width: 0; }
    #pipelineTable th:last-child,
    #pipelineTable td:last-child { width: 132px; }
    .pipeline-editor {
      min-width: 0;
      overflow: hidden;
      border: 1px solid #cbd9e1;
      background: #fff;
    }
    .pipeline-editor-head {
      display: flex;
      align-items: center;
      justify-content: space-between;
      gap: 10px;
      min-height: 42px;
      padding: 0 12px;
      color: #506170;
      background: #f7fafc;
      border-bottom: 1px solid #d7e1e7;
      font-size: 13px;
      font-weight: 700;
    }
    .pipeline-node-palette { display: flex; flex-wrap: wrap; gap: 5px; }
    .pipeline-node-palette button {
      height: 26px;
      padding: 0 8px;
      color: #486272;
      background: #fff;
      border: 1px solid #bfced8;
      border-radius: 3px;
      font-size: 11px;
    }
    .pipeline-node-palette button:hover { color: #0e78b0; border-color: #69a5c4; background: #f3f9fc; }
    .pipeline-canvas {
      position: relative;
      height: 460px;
      overflow: hidden;
      background-color: #fbfdfe;
      background-image: linear-gradient(#e8eef2 1px, transparent 1px), linear-gradient(90deg, #e8eef2 1px, transparent 1px);
      background-size: 24px 24px;
      touch-action: none;
    }
    .pipeline-flow {
      position: absolute;
      inset: 0;
      z-index: 1;
      width: 100%;
      height: 100%;
      pointer-events: none;
    }
    .pipeline-flow path { fill: none; stroke: #79a9c3; stroke-width: 3; marker-end: url(#pipelineArrow); }
    .pipeline-node {
      position: absolute;
      z-index: 2;
      width: 154px;
      min-height: 70px;
      padding: 9px 10px;
      color: #425462;
      text-align: left;
      background: #fff;
      border: 1px solid #abc1ce;
      border-radius: 4px;
      box-shadow: 0 2px 5px rgba(44, 76, 95, .13);
      cursor: grab;
      user-select: none;
    }
    .pipeline-node:active { cursor: grabbing; }
    .pipeline-node.selected { border-color: #168ac4; box-shadow: 0 0 0 2px rgba(22, 138, 196, .16); }
    .pipeline-node b,
    .pipeline-node small { display: block; overflow: hidden; text-overflow: ellipsis; white-space: nowrap; }
    .pipeline-node b { font-size: 13px; }
    .pipeline-node small { margin-top: 4px; color: #738493; font-size: 11px; }
    .pipeline-node-kind {
      display: inline-flex;
      align-items: center;
      max-width: 100%;
      margin-bottom: 5px;
      padding: 2px 5px;
      color: #1675a6;
      background: #eaf6fb;
      border-radius: 2px;
      font-size: 10px;
      line-height: 1;
    }
    .pipeline-empty {
      position: absolute;
      inset: 0;
      z-index: 2;
      display: grid;
      place-items: center;
      padding: 24px;
      color: #718291;
      text-align: center;
    }
    @media (max-width: 1000px) {
      .analysis-workbench, .analysis-workspace, .analysis-layout, .analysis-event-snapshots, .analysis-event-info-grid, .pipeline-workspace { grid-template-columns: 1fr; }
      .pipeline-canvas { height: 420px; }
    }
    .form-panel {
      padding: 18px;
      background: #fff;
      border: 1px solid var(--line);
      border-radius: 4px;
    }
    .form-panel h3 {
      margin: 0 0 14px;
      color: #333;
      font-size: 16px;
    }
    .config-grid {
      display: grid;
      grid-template-columns: 130px minmax(0, 1fr) 130px minmax(0, 1fr);
      gap: 12px 10px;
      align-items: center;
    }
    .config-grid label {
      text-align: right;
      color: #56616b;
    }
    .config-grid .wide-input {
      grid-column: span 3;
    }
    .mini-form {
      display: flex;
      flex-wrap: wrap;
      gap: 10px;
      align-items: center;
      margin-bottom: 10px;
    }
    .notice {
      padding: 10px 14px;
      color: #56616b;
      background: #f8fafc;
      border: 1px solid var(--line);
      border-radius: 4px;
    }
    .link-text {
      color: #0b8bd5;
      text-decoration: none;
    }
    .hidden { display: none !important; }
  </style>
</head>
<body>
  <header class="topbar">
    <div class="top-left">
      <div class="brand">VMS-lite</div>
      <button class="hamburger" type="button">≡</button>
    </div>
    <div class="top-right">
      <div class="net">接收 ▲：<span id="rxRate">0.000 Mbps</span><br>发送 ▼：<span id="txRate">0.000 Mbps</span></div>
      <div>下载使用</div>
      <div>开发接口</div>
      <div>欢迎, guest</div>
      <div id="toast" class="toast"></div>
    </div>
  </header>

  <div class="layout">
    <aside class="sidebar">
      <button class="nav-item active" data-view="overview"><span class="nav-icon">●</span>概览</button>
      <button class="nav-item" data-view="devices"><span class="nav-icon">■</span>国标设备</button>
      <button class="nav-item" data-view="split"><span class="nav-icon">▦</span>分屏展示</button>
      <button class="nav-item" data-view="map"><span class="nav-icon">◆</span>电子地图</button>
      <button class="nav-item" data-view="cloud"><span class="nav-icon">☁</span>云端录像</button>
      <button class="nav-item" data-view="cascade"><span class="nav-icon">↥</span>国标级联</button>
      <button class="nav-item" data-view="intelligence"><span class="nav-icon">◉</span>智能布控</button>
      <button class="nav-item" data-view="analysis"><span class="nav-icon">▲</span>智能分析</button>
      <button class="nav-item" data-view="alarm-records"><span class="nav-icon">▤</span>报警记录</button>
      <button class="nav-item" data-view="analysis-config"><span class="nav-icon">◌</span>智能配置</button>
      <button class="nav-item" data-view="users"><span class="nav-icon">●</span>用户管理</button>
      <button class="nav-item" data-view="logs"><span class="nav-icon">▣</span>操作日志</button>
      <button class="nav-item" data-view="config"><span class="nav-icon">⚙</span>基础配置</button>
      <button class="nav-item" data-view="version"><span class="nav-icon">◎</span>版本信息</button>
    </aside>

    <main class="main">
      <section id="overviewView">
        <div class="page-title">服务器概览</div>
        <div class="overview-grid">
          <div class="metric-card">
            <h2 class="metric-title">通道信息</h2>
            <div class="rings">
              <div>
                <div class="ring" id="deviceRing" style="--p:0%"><span id="devicePct">0%</span></div>
                <div class="ring-label">在线数:<b id="onlineDevices">0</b><br>总设备:<b id="totalDevices">0</b></div>
              </div>
              <div>
                <div class="ring" id="streamRing" style="--p:0%"><span id="streamPct">0%</span></div>
                <div class="ring-label">在线流:<b id="activeStreams">0</b><br>总通道:<b id="totalChannels">0</b></div>
              </div>
            </div>
          </div>
          <div class="metric-card">
            <h2 class="metric-title">负载信息</h2>
            <div class="bar-chart">
              <div class="bar" id="liveBar" style="height:20%"></div>
              <div class="bar" id="playBar" style="height:20%"></div>
              <div class="bar" id="recordBar" style="height:20%"></div>
            </div>
            <div class="bar-name"><span>直播(<b id="liveCount">0</b>)</span><span>播放(<b id="playCount">0</b>)</span><span>录像(<b>0</b>)</span></div>
          </div>
          <div class="metric-card">
            <h2 class="metric-title">CPU使用</h2>
            <div class="spark">
              <svg viewBox="0 0 500 200" preserveAspectRatio="none">
                <path d="M0 170 C50 166 85 169 120 165 C160 150 170 174 210 166 C250 160 275 163 315 158 C360 145 390 156 430 166 C460 174 485 169 500 166" fill="rgba(83,149,203,.65)" stroke="#2f79bd" stroke-width="2"/>
              </svg>
            </div>
          </div>
          <div class="metric-card">
            <h2 class="metric-title">存储使用</h2>
            <div class="bar-chart" style="align-items:center;flex-direction:column;justify-content:center;gap:16px">
              <div style="width:90%;height:34px;background:linear-gradient(90deg,#3b82bd 68%,#74efc7 0)"></div>
              <div style="width:90%;height:34px;background:linear-gradient(90deg,#3b82bd 55%,#74efc7 0)"></div>
            </div>
          </div>
          <div class="metric-card">
            <h2 class="metric-title">带宽使用(Mbps)</h2>
            <div class="spark">
              <svg viewBox="0 0 500 200" preserveAspectRatio="none">
                <path d="M0 188 L120 188 L150 188 L170 65 L180 188 L300 188 L330 170 L365 175 L385 160 L405 55 L420 188 L500 188" fill="rgba(47,121,189,.35)" stroke="#2f79bd" stroke-width="3"/>
                <path d="M0 180 L120 180 L150 178 L170 175 L180 180 L300 180 L330 165 L365 174 L385 170 L405 160 L420 180 L500 178" fill="none" stroke="#72e7c4" stroke-width="3"/>
              </svg>
            </div>
          </div>
          <div class="metric-card">
            <h2 class="metric-title">内存使用</h2>
            <div class="spark">
              <svg viewBox="0 0 500 200" preserveAspectRatio="none">
                <path d="M0 148 L500 148 L500 200 L0 200 Z" fill="rgba(83,149,203,.7)" stroke="#2f79bd" stroke-width="2"/>
              </svg>
            </div>
          </div>
        </div>
      </section>

      <section id="deviceView" class="hidden">
        <div class="page-title">设备列表</div>
        <div class="toolbar">
          <button class="btn" id="backFromDevices" type="button">返回</button>
          <label>搜索 <input class="input search" id="deviceKeyword" placeholder="关键字"></label>
          <button class="btn" id="clearSearch" type="button">清空</button>
          <button class="btn blue" id="openAdd" type="button">添加设备</button>
          <label>设备类型
            <select class="select" id="typeFilter">
              <option value="">全部</option>
              <option value="gb28181">GB28181</option>
              <option value="rtsp">RTSP</option>
              <option value="rtmp">RTMP</option>
              <option value="flv">FLV</option>
              <option value="webrtc">WebRTC</option>
            </select>
          </label>
          <label>在线状态
            <select class="select" id="statusFilter">
              <option value="">全部</option>
              <option value="1">在线</option>
              <option value="0">离线</option>
            </select>
          </label>
        </div>
        <div class="table-wrap" id="deviceTable"></div>
        <div class="pager"><span id="deviceTotal">共 0 条</span><span>‹</span><b>1</b><span>›</span></div>
      </section>

      <section id="channelView" class="hidden">
        <div class="page-title" id="channelTitle">通道列表</div>
        <div class="toolbar">
          <button class="btn" id="backToDevices" type="button">返回</button>
          <label>搜索 <input class="input search" id="channelKeyword" placeholder="关键字"></label>
          <label>通道类型
            <select class="select"><option>全部</option></select>
          </label>
          <label>在线状态
            <select class="select"><option>全部</option></select>
          </label>
        </div>
        <div class="table-wrap" id="channelTable"></div>
        <div class="pager"><span id="channelTotal">共 0 条</span><span>‹</span><b>1</b><span>›</span></div>
      </section>

      <section id="splitView" class="hidden">
        <div class="page-title">分屏展示</div>
        <div class="toolbar">
          <button class="btn active-layout" data-split-layout="1" type="button">1画面</button>
          <button class="btn" data-split-layout="4" type="button">4画面</button>
          <button class="btn" data-split-layout="9" type="button">9画面</button>
          <span>当前窗口：<b id="splitActiveLabel">1</b></span>
          <button class="btn blue" id="splitRefresh" type="button">刷新通道</button>
          <button class="btn red" id="splitStopAll" type="button">停止全部</button>
        </div>
        <div class="module-layout">
          <div class="split-board layout-4" id="splitBoard"></div>
          <aside class="side-panel">
            <div class="side-head"><span>设备通道</span><span id="splitDeviceTotal">0 路</span></div>
            <div class="side-list" id="splitDeviceList"></div>
          </aside>
        </div>
      </section>

      <section id="mapView" class="hidden">
        <div class="page-title">电子地图</div>
        <div class="map-stat-strip" id="mapStats"></div>
        <div class="toolbar">
          <label>搜索 <input class="input search" id="mapKeyword" placeholder="设备名称 / 编号"></label>
          <label>在线状态
            <select class="select" id="mapStatus">
              <option value="">全部</option>
              <option value="1">在线</option>
              <option value="0">离线</option>
            </select>
          </label>
          <button class="btn blue" id="mapLocateOnline" type="button">定位在线</button>
          <button class="btn" id="mapClearFocus" type="button">清除定位</button>
          <button class="btn" id="mapAutoLayout" type="button">自动布局</button>
          <button class="btn" id="mapSettings" type="button">地图设置</button>
          <button class="btn" id="mapFullscreen" type="button">全屏</button>
          <button class="btn" id="mapSave" type="button">保存点位</button>
          <button class="btn red" id="mapReset" type="button">清空点位</button>
        </div>
        <div class="map-layout">
          <div class="map-stage-shell">
            <div class="map-stage" id="mapStage"></div>
          </div>
          <aside class="side-panel">
            <div class="side-head"><span>设备位置</span><span id="mapDeviceTotal">0 台</span></div>
            <div class="table-wrap" id="mapTable"></div>
          </aside>
        </div>
      </section>

      <section id="intelligenceView" class="hidden">
        <div class="page-title">智能布控</div>
        <section class="analysis-panel">
          <div class="analysis-panel-head"><span>智能布控方案</span><div class="actions"><button class="btn blue" id="analysisPlanAdd" type="button">批量布控</button><button class="btn blue" id="analysisRuntimeStart" type="button">启动智能分析</button><button class="btn red" id="analysisRuntimeStop" type="button">停止智能分析</button><button class="btn" id="analysisRefresh" type="button">刷新</button></div></div>
          <div class="table-wrap" id="analysisPlanTable"></div>
        </section>
      </section>

      <section id="cloudView" class="hidden">
        <div class="page-title">云端录像</div>
        <div class="module-strip">
          <div class="module-stat"><span>在线流</span><b id="cloudStreamCount">0</b></div>
          <div class="module-stat"><span>录像计划</span><b id="cloudPlanCount">0</b></div>
          <div class="module-stat"><span>存储状态</span><b id="cloudStorageState">Lite</b></div>
          <div class="module-stat"><span>回放任务</span><b id="cloudPlaybackCount">0</b></div>
        </div>
        <div class="toolbar">
          <label>搜索 <input class="input search" id="cloudKeyword" placeholder="流 ID / 设备"></label>
          <label>流状态
            <select class="select" id="cloudStatus">
              <option value="">全部</option>
              <option value="1">直播中</option>
              <option value="0">未直播</option>
            </select>
          </label>
          <button class="btn blue" id="cloudRefresh" type="button">刷新</button>
          <button class="btn" id="cloudPlan" type="button">录像计划</button>
        </div>
        <div class="notice">VMS-lite 当前提供直播流地址、按需启动与停止；云端录像计划在轻量版中以本地配置状态展示。</div>
        <div class="table-wrap" id="cloudTable"></div>
        <div class="pager"><span id="cloudTotal">共 0 条</span><span>‹</span><b>1</b><span>›</span></div>
      </section>

      <section id="analysisView" class="hidden">
        <div class="analysis-workbench">
          <aside class="analysis-camera-tree">
            <div class="side-head"><span>设备树</span><span id="analysisCameraTotal">0 台</span></div>
            <div class="analysis-device-root">接入相机</div>
            <div class="analysis-camera-list" id="analysisCameraTree"></div>
          </aside>
          <section class="analysis-live-content">
            <section class="analysis-panel">
              <div class="analysis-panel-head"><span id="analysisLiveTitle">实况监测</span><span id="analysisLiveCount" class="analysis-live-count hidden"></span><div class="actions"><label style="display:inline-flex;align-items:center;gap:6px;color:#5b6976;font-weight:400"><input id="analysisShowBoxes" type="checkbox" checked>显示检测框</label><button class="btn analysis-record-btn" id="analysisRecordLive" type="button">录制</button></div></div>
              <div class="analysis-live-stage" id="analysisLiveStage" data-camera="请选择相机">
                <div class="analysis-live-media" id="analysisLiveMedia" data-camera="请选择相机">
                  <video id="analysisLiveVideo" muted playsinline autoplay></video>
                  <div class="analysis-live-overlay" id="analysisLiveOverlay"></div>
                  <div class="analysis-live-empty hidden" id="analysisLiveEmpty">请选择相机开始实时分析</div>
                </div>
              </div>
            </section>
            <section class="analysis-panel">
              <div class="analysis-panel-head"><span>报警与证据链</span><span id="analysisLiveEvidenceState" class="analysis-status">SHA-256</span></div>
              <div class="table-wrap" id="analysisLiveDetail"></div>
            </section>
          </section>
        </div>
      </section>

      <section id="alarmRecordsView" class="hidden">
        <div class="page-title">报警记录</div>
        <div class="toolbar analysis-toolbar">
          <label>相机 <select class="select" id="alarmRecordDevice"></select></label>
          <label>事件 <select class="select" id="alarmRecordType"></select></label>
          <label>状态 <select class="select" id="alarmRecordStatus"></select></label>
          <label>级别 <select class="select" id="alarmRecordLevel"></select></label>
          <label>开始 <input class="input" id="alarmRecordStart" type="date"></label>
          <label>结束 <input class="input" id="alarmRecordEnd" type="date"></label>
          <button class="btn blue" id="alarmRecordRefresh" type="button">刷新</button>
        </div>
        <section class="analysis-panel">
          <div class="analysis-panel-head"><span>全部报警记录</span><span id="alarmRecordTotal" class="analysis-status">0 条</span></div>
          <div class="table-wrap" id="alarmRecordTable"></div>
          <div class="pager" id="alarmRecordPager"></div>
        </section>
      </section>

      <section id="cascadeView" class="hidden">
        <div class="page-title">国标级联</div>
        <div class="module-strip">
          <div class="module-stat"><span>注册状态</span><b id="cascadeState">未启用</b></div>
          <div class="module-stat"><span>共享设备</span><b id="cascadeSharedCount">0</b></div>
          <div class="module-stat"><span>在线共享</span><b id="cascadeOnlineShared">0</b></div>
          <div class="module-stat"><span>最近结果</span><b id="cascadeLastResult">-</b></div>
        </div>
        <div class="form-panel">
          <h3>上级平台配置</h3>
          <div class="config-grid">
            <label>启用级联</label><select class="select" id="cascadeEnabled"><option value="0">关闭</option><option value="1">开启</option></select>
            <label>平台名称</label><input class="input" id="cascadeName" placeholder="上级平台">
            <label>平台国标编号</label><input class="input wide-input" id="cascadeId" placeholder="34020000002000000002">
            <label>平台域</label><input class="input" id="cascadeDomain" placeholder="3402000000">
            <label>SIP 地址</label><input class="input" id="cascadeHost" placeholder="192.168.1.10">
            <label>SIP 端口</label><input class="input" id="cascadePort" type="number" min="1" max="65535" placeholder="5060">
            <label>认证用户</label><input class="input" id="cascadeUsername" placeholder="可选">
            <label>认证密码</label><input class="input" id="cascadePassword" type="password" placeholder="可选">
          </div>
          <div class="modal-actions">
            <button class="btn blue" id="cascadeSave" type="button">保存配置</button>
            <button class="btn" id="cascadeTest" type="button">连通测试</button>
            <button class="btn blue" id="cascadeStart" type="button">注册上级</button>
            <button class="btn red" id="cascadeStop" type="button">注销级联</button>
            <button class="btn" id="cascadePushCatalog" type="button">推送目录</button>
            <a class="btn ghost" id="cascadeCatalogXml" href="/api/cascade/catalog.xml" target="_blank" rel="noreferrer">目录 XML</a>
          </div>
        </div>
        <div class="toolbar">
          <span>可共享设备</span><span id="cascadeDeviceTotal">0 台</span>
          <button class="btn" id="cascadeSelectOnline" type="button">选择在线</button>
          <button class="btn" id="cascadeSelectAll" type="button">全选</button>
          <button class="btn ghost" id="cascadeClearSelection" type="button">清空选择</button>
        </div>
        <div class="table-wrap" id="cascadeTable"></div>
      </section>

      <section id="usersView" class="hidden">
        <div class="page-title">用户管理</div>
        <div class="form-panel">
          <h3>新增用户</h3>
          <div class="mini-form">
            <input class="input" id="userName" maxlength="32" placeholder="用户名">
            <select class="select" id="userRole"><option>操作员</option><option>访客</option><option>管理员</option></select>
            <select class="select" id="userStatus"><option>启用</option><option>停用</option></select>
            <button class="btn blue" id="userAdd" type="button">添加用户</button>
          </div>
        </div>
        <div class="table-wrap" id="userTable"></div>
      </section>

      <section id="logsView" class="hidden">
        <div class="page-title">操作日志</div>
        <div class="toolbar">
          <label>搜索 <input class="input search" id="logKeyword" placeholder="操作 / 内容"></label>
          <label>级别
            <select class="select" id="logLevel">
              <option value="">全部</option>
              <option value="INFO">INFO</option>
              <option value="WARN">WARN</option>
              <option value="ERROR">ERROR</option>
            </select>
          </label>
          <button class="btn blue" id="logExport" type="button">导出</button>
          <button class="btn red" id="logClear" type="button">清空</button>
        </div>
        <div class="table-wrap" id="logTable"></div>
        <div class="pager"><span id="logTotal">共 0 条</span><span>‹</span><b>1</b><span>›</span></div>
      </section>

      <section id="configView" class="hidden">
        <div class="page-title">基础配置</div>
        <div class="table-wrap" id="baseConfigTable"></div>
      </section>

      <section id="analysisConfigView" class="hidden">
        <div class="page-title">智能配置</div>
        <div class="form-panel" style="margin-top:8px">
          <h3>VideoPipe 运行时配置</h3>
          <div class="config-grid">
            <label>启用智能分析</label><select class="select" id="analysisEnabled"><option value="0">关闭</option><option value="1">开启</option></select>
            <label>运行时状态</label><span id="analysisRuntimeState" class="analysis-status">未配置</span>
            <label>VideoPipe 管线路径</label><input class="input wide-input" id="analysisRuntimePath" maxlength="256" placeholder="/opt/VideoPipe/build/bin/your_pipeline">
            <label>模型目录</label><input class="input wide-input" id="analysisModelRoot" maxlength="256" placeholder="/opt/vp_data/models">
            <label>回调令牌</label><input class="input" id="analysisCallbackToken" type="password" maxlength="128" placeholder="用于 VideoPipe 事件回调">
            <label>事件回调地址</label><input class="input" id="analysisCallbackUrl" readonly>
          </div>
          <div class="modal-actions"><button class="btn blue" id="analysisConfigSave" type="button">保存运行时配置</button></div>
        </div>
        <div class="form-panel" style="margin-top:8px">
          <div class="pipeline-management-head"><h3>VideoPipe Pipeline 管理</h3><div class="actions"><span id="pipelineTotal" class="analysis-status">0 条</span><button class="btn blue" id="pipelineCreate" type="button">新建 Pipeline</button></div></div>
          <div class="table-wrap" id="pipelineTable"></div>
          <section class="pipeline-editor-content" id="pipelineEditorContent">
          <div class="pipeline-editor-modal-head"><h3>Pipeline 编排 <span id="pipelineEditorTitle"></span></h3><button class="modal-close" id="pipelineEditorClose" type="button">×</button></div>
          <div class="pipeline-toolbar">
            <label>Pipeline
              <select class="select" id="pipelineSelect"></select>
            </label>
            <button class="btn red" id="pipelineDelete" type="button">删除 Pipeline</button>
            <span id="pipelineState" class="analysis-status">未配置</span>
          </div>
          <div class="pipeline-workspace">
            <aside class="pipeline-settings">
              <h4>Pipeline 属性</h4>
              <div class="pipeline-node-form">
                <label>名称<input class="input" id="pipelineName" maxlength="64" placeholder="人员检测 Pipeline"></label>
                <label>适用算法类型<select class="select" id="pipelineType"></select></label>
                <label>启用状态<select class="select" id="pipelineEnabled"><option value="1">启用</option><option value="0">停用</option></select></label>
              </div>
              <hr>
              <h4>节点属性</h4>
              <div class="pipeline-node-form" id="pipelineNodeForm">
                <label>节点名称<input class="input" id="pipelineNodeName" maxlength="48" placeholder="请选择或添加节点"></label>
                <label>节点类型<select class="select" id="pipelineNodeKind"></select></label>
                <label>算法类型<select class="select" id="pipelineNodeType"></select></label>
                <label>模型目录<input class="input" id="pipelineNodeModelDir" maxlength="256" placeholder="/opt/vp_data/models/person"></label>
              </div>
              <div class="pipeline-node-actions"><button class="btn red" id="pipelineNodeDelete" type="button">删除节点</button></div>
            </aside>
            <section class="pipeline-editor">
              <div class="pipeline-editor-head"><span>数据流图</span><div class="pipeline-node-palette"><button data-pipeline-node="input" type="button">+ 输入</button><button data-pipeline-node="detector" type="button">+ 检测</button><button data-pipeline-node="tracker" type="button">+ 跟踪</button><button data-pipeline-node="rule" type="button">+ 规则</button><button data-pipeline-node="output" type="button">+ 输出</button></div></div>
              <div class="pipeline-canvas" id="pipelineCanvas"></div>
            </section>
          </div>
          <div class="modal-actions"><button class="btn blue" id="pipelineSave" type="button">保存 Pipeline 配置</button></div>
          </section>
        </div>
      </section>

      <section id="versionView" class="hidden">
        <div class="page-title">版本信息</div>
        <div class="module-strip">
          <div class="module-stat"><span>产品</span><b>VMS-lite</b></div>
          <div class="module-stat"><span>版本</span><b id="versionNo">1.0.0</b></div>
          <div class="module-stat"><span>运行时长</span><b id="versionUptime">0s</b></div>
          <div class="module-stat"><span>协议能力</span><b>GB/RTSP/RTMP/FLV/WebRTC</b></div>
        </div>
        <div class="module-layout">
          <div class="table-wrap" id="versionTable"></div>
          <aside class="side-panel">
            <div class="side-head"><span>模块能力</span><span>Lite</span></div>
            <div class="table-wrap" id="featureTable"></div>
          </aside>
        </div>
      </section>
    </main>
  </div>

  <footer class="footer">Copyright © 2026 <a href="#">VMS-lite</a> All rights reserved.</footer>

  <div class="modal-backdrop" id="pipelineEditorModal"></div>

  <div class="modal-backdrop" id="addModal">
    <section class="modal">
      <div class="modal-head">添加设备<button class="modal-close" data-close="addModal" type="button">×</button></div>
      <form id="deviceForm">
        <div class="form-grid">
          <label>设备编号</label><input class="input wide-input" id="deviceId" maxlength="64" placeholder="34020000001320000001" required>
          <label>名称</label><input class="input" id="deviceName" maxlength="64" placeholder="Camera 01">
          <label>协议</label><select class="select" id="deviceProtocol"><option value="gb28181">GB28181</option><option value="rtsp">RTSP</option><option value="rtmp">RTMP</option><option value="flv">HTTP-FLV</option><option value="webrtc">WebRTC/WHEP</option></select>
          <label id="rtspUrlText" class="hidden">接入 URL</label><input class="input wide-input hidden" id="deviceRtspUrl" maxlength="256" placeholder="rtsp://user:password@192.168.1.64:554/stream1">
          <label>设备 IP</label><input class="input" id="deviceIp" inputmode="decimal" placeholder="192.168.1.64" required>
          <label>端口</label><input class="input" id="devicePort" type="number" min="1" max="65535" value="5060" required>
        </div>
        <div class="modal-actions">
          <button class="btn ghost" data-close="addModal" type="button">取消</button>
          <button class="btn blue" type="submit">保存</button>
        </div>
      </form>
    </section>
  </div>

  <div class="modal-backdrop" id="detailModal">
    <section class="modal">
      <div class="modal-head">设备详情<button class="modal-close" data-close="detailModal" type="button">×</button></div>
      <dl class="detail-grid" id="deviceDetail"></dl>
      <div class="modal-actions">
        <button class="btn red" id="deviceDetailDelete" type="button">删除设备</button>
        <button class="btn ghost" data-close="detailModal" type="button">关闭</button>
      </div>
    </section>
  </div>

  <div class="modal-backdrop" id="mapSettingsModal">
    <section class="modal">
      <div class="modal-head">地图设置<button class="modal-close" data-close="mapSettingsModal" type="button">×</button></div>
      <div class="form-grid">
        <label>地图名称</label><input class="input wide-input" id="mapTitleInput" maxlength="64" placeholder="监控区域总览">
        <label>底图地址</label><input class="input wide-input" id="mapImageInput" maxlength="512" placeholder="https://example.com/site-plan.jpg">
        <label>底图透明度</label><input class="input" id="mapImageOpacity" type="range" min="25" max="100" step="5"><span id="mapImageOpacityValue">100%</span>
        <label>显示网格</label><select class="select" id="mapShowGrid"><option value="1">显示</option><option value="0">隐藏</option></select><span class="notice">点位和地图视图将与服务端同步保存</span>
      </div>
      <div class="modal-actions">
        <button class="btn ghost" id="mapSettingsReset" type="button">恢复默认</button>
        <button class="btn ghost" data-close="mapSettingsModal" type="button">取消</button>
        <button class="btn blue" id="mapSettingsApply" type="button">应用并保存</button>
      </div>
    </section>
  </div>

  <div class="modal-backdrop" id="analysisPlanModal">
    <section class="modal analysis-plan-modal">
      <div class="modal-head"><span id="analysisPlanModalTitle">智能布控</span><button class="modal-close" data-close="analysisPlanModal" type="button">×</button></div>
      <form id="analysisPlanForm">
        <div class="form-grid">
          <label>配置范围</label><div class="wide-input"><div class="analysis-scope"><button class="active" data-analysis-scope="single" type="button">单相机</button><button data-analysis-scope="batch" type="button">批量相机</button></div></div>
          <label>方案名称</label><input class="input wide-input" id="analysisPlanName" maxlength="64" placeholder="北门周界入侵" required>
          <label id="analysisSingleDeviceLabel">绑定相机</label><select class="select wide-input" id="analysisPlanDevice" required></select>
          <label id="analysisBatchDeviceLabel" class="hidden">批量相机</label><div id="analysisBatchDeviceRow" class="wide-input hidden"><div class="analysis-device-picker" id="analysisBatchDevicePicker"></div></div>
          <label>智能 Pipeline</label><select class="select" id="analysisPlanPipeline"></select>
          <label>分析类型</label><select class="select" id="analysisPlanType" disabled><option value="person">人员布控</option><option value="vehicle">车辆布控</option><option value="intrusion">周界布控</option><option value="line-crossing">绊线计数</option><option value="parking">违停检测</option><option value="smoke-fire">烟火检测</option><option value="face">人脸布控</option></select>
          <label class="analysis-spatial-rule">检测对象</label><div class="analysis-spatial-rule"><label style="display:inline-flex;gap:5px;align-items:center;margin-right:11px"><input id="analysisTargetPerson" type="checkbox" checked>人员</label><label style="display:inline-flex;gap:5px;align-items:center"><input id="analysisTargetVehicle" type="checkbox">车辆</label></div>
          <label>置信度阈值</label><input class="input" id="analysisPlanConfidence" type="number" min="1" max="100" value="70" required>
          <label class="analysis-perimeter-rule">区域重合率</label><input class="input analysis-perimeter-rule" id="analysisPlanOverlap" type="number" min="1" max="100" value="20">
          <label>跟踪维持(帧)</label><input class="input" id="analysisPlanTrackFrames" type="number" min="0" max="300" value="15">
          <label>报警冷却(秒)</label><input class="input" id="analysisPlanCooldown" type="number" min="0" max="3600" value="30">
          <label class="analysis-target-rule">目标图片</label><div class="wide-input analysis-target-rule"><input id="analysisReferenceInput" type="file" accept="image/jpeg,image/png,image/webp" multiple><div class="analysis-reference-gallery" id="analysisReferenceGallery"></div></div>
          <label class="analysis-target-rule">白名单过滤</label><div class="analysis-target-rule"><label style="display:inline-flex;gap:5px;align-items:center"><input id="analysisPlanWhitelist" type="checkbox">启用白名单</label></div>
          <label class="analysis-target-rule">白名单阈值</label><input class="input analysis-target-rule" id="analysisPlanWhitelistThreshold" type="number" min="1" max="100" value="85">
          <label class="analysis-perimeter-rule">布控区域名称</label><input class="input wide-input analysis-perimeter-rule" id="analysisPlanZone" maxlength="64" placeholder="北门禁入区">
          <label class="analysis-perimeter-rule" id="analysisSpatialRuleLabel">ROI 防护区</label><div class="wide-input roi-editor analysis-perimeter-rule" id="analysisSpatialRuleEditor">
            <div class="roi-editor-head"><span>在相机画面点击创建多边形区域</span><small id="analysisRoiHint">未绘制</small></div>
            <div class="roi-stage" id="analysisRoiStage" data-camera="请选择相机"><video id="analysisRoiVideo" class="analysis-roi-video" muted playsinline autoplay></video><svg id="analysisRoiSvg" viewBox="0 0 1000 563" preserveAspectRatio="none" aria-label="ROI 区域编辑器"></svg></div>
            <div class="roi-toolbar"><button class="btn blue" id="analysisRoiDraw" type="button">绘制</button><button class="btn" id="analysisRoiClear" type="button">清空</button><button class="btn blue" id="analysisRoiSave" type="button">保存</button></div>
            <div class="roi-summary" id="analysisRoiSummary">至少绘制 3 个点；点击蓝色起点自动闭合。ROI 保存仅确认区域，保存方案后才下发至 VideoPipe。</div>
          </div>
          <label class="analysis-tripwire-rule">绊线与方向</label><div class="wide-input roi-editor analysis-tripwire-rule"><div class="roi-editor-head"><span>依次点击起点和终点；起点侧到终点侧 +1，反向 -1</span><small>双向计数</small></div><div class="roi-stage" id="analysisTripwireStage" data-camera="请选择相机"><video id="analysisTripwireVideo" class="analysis-roi-video" muted playsinline autoplay></video><svg id="analysisTripwireSvg" viewBox="0 0 1000 563" preserveAspectRatio="none" aria-label="绊线编辑器"></svg></div><div class="roi-toolbar"><button class="btn blue" id="analysisTripwireDraw" type="button">绘制</button><button class="btn" id="analysisTripwireClear" type="button">清空</button></div><div class="roi-summary" id="analysisTripwireSummary">请绘制两个点定义绊线和正方向。</div></div>
          <label class="analysis-evidence-video-rule">录像取证</label><div class="analysis-evidence-video-rule"><label style="display:inline-flex;gap:5px;align-items:center"><input id="analysisPlanRecordEnabled" type="checkbox" checked>生成事件录像</label></div>
          <label class="analysis-evidence-video-rule">最长录像(秒)</label><input class="input analysis-evidence-video-rule" id="analysisPlanRecordMax" type="number" min="1" max="60" value="60">
          <label class="analysis-evidence-video-rule">前置取证(秒)</label><input class="input analysis-evidence-video-rule" id="analysisPlanPre" type="number" min="0" max="30" value="10">
          <label class="analysis-evidence-video-rule">后置取证(秒)</label><input class="input analysis-evidence-video-rule" id="analysisPlanPost" type="number" min="0" max="30" value="20">
        </div>
        <div class="modal-actions">
          <button class="btn ghost" data-close="analysisPlanModal" type="button">关闭</button>
          <button class="btn blue" type="submit">保存方案</button>
        </div>
      </form>
    </section>
  </div>

  <div class="modal-backdrop" id="analysisEventModal">
    <section class="modal analysis-event-modal">
      <div class="modal-head"><span id="analysisEventModalTitle">报警与证据详情</span><button class="modal-close" data-close="analysisEventModal" type="button">×</button></div>
      <div class="analysis-event-detail-container" id="analysisEventDetail"></div>
      <div class="modal-actions"><button class="btn blue" id="analysisEventAcknowledge" type="button">确认报警</button><button class="btn ghost" data-close="analysisEventModal" type="button">关闭</button></div>
    </section>
  </div>

  <div class="modal-backdrop" id="playerModal">
    <section class="modal player-modal">
      <div class="modal-head"><span id="playerTitle">实况预览</span><button class="modal-close" data-close="playerModal" type="button">×</button></div>
      <div class="player-body">
        <div id="protocolPanel" class="protocol-panel hidden">
          <div>
            <h3 id="protocolPanelTitle">输出地址</h3>
            <p id="protocolPanelMessage">请打开地址预览</p>
            <code id="protocolPanelUrl">-</code>
          </div>
        </div>
        <video id="player" controls muted playsinline autoplay></video>
        <iframe id="webrtcFrame" class="webrtc-frame hidden" title="WebRTC preview"></iframe>
        <aside>
          <div class="ptz">
            <span></span><button type="button">⌃</button><span></span>
            <button type="button">‹</button><button class="mic" type="button">●</button><button type="button">›</button>
            <span></span><button type="button">⌄</button><span></span>
            <button type="button">+</button><span></span><button type="button">−</button>
          </div>
          <div class="stream-info">
            <h3>流信息</h3>
            <div class="info-row"><span>分辨率:</span><b>--</b><span>帧率:</span><b>--</b></div>
            <div class="info-row"><span>码率:</span><b>--</b><span>丢包率:</span><b>--</b></div>
            <div class="info-row"><span>视频编码:</span><b>--</b><span>音频编码:</span><b>--</b></div>
            <div class="info-row"><span>传输模式:</span><b id="playerTransport">--</b><span>持续时长:</span><b>几秒</b></div>
          </div>
        </aside>
      </div>
      <div class="player-foot">
        <div class="tabs">
          <button class="tab active" data-preview-protocol="hls" type="button">HLS</button>
          <button class="tab" data-preview-protocol="flv" type="button">FLV</button>
          <button class="tab" data-preview-protocol="webrtc" type="button">WEBRTC</button>
          <button class="tab" data-preview-protocol="rtmp" type="button">RTMP</button>
        </div>
        <div>
          <a id="previewLink" class="btn" href="#" target="_blank" rel="noreferrer">打开地址</a>
          <button class="btn ghost" data-close="playerModal" type="button">关闭</button>
        </div>
      </div>
    </section>
  </div>

  <script>
    const defaultConfig = {
      title: 'VMS-lite',
      defaultProtocol: 'HLS',
      sipServerId: '34020000002000000001',
      sipDomain: '3402000000',
      sipIp: '0.0.0.0',
      sipPort: '5060',
      hlsBase: 'http://127.0.0.1:8888',
      rtspBase: 'rtsp://127.0.0.1:8554',
      rtmpBase: 'rtmp://127.0.0.1:1935',
      webrtcBase: 'http://127.0.0.1:8889',
      flvBase: '/flv',
      keepalive: '180',
      maxDevices: '20'
    };
    const defaultCascade = {
      enabled: '0',
      running: 0,
      status: 'disabled',
      name: '',
      platformId: '',
      domain: '3402000000',
      host: '',
      port: '5060',
      username: '',
      password: '',
      sharedDevices: [],
      sharedCount: 0,
      onlineSharedCount: 0,
      lastRegisterTime: 0,
      lastCatalogTime: 0,
      lastTestTime: 0,
      lastResult: ''
    };
    const defaultIntelligence = {
      enabled: false,
      runtimePath: './build/vms-videopipe',
      modelRoot: '',
      callbackToken: '',
      pipelines: [],
      plans: [],
      acknowledgements: {}
    };
    const defaultUsers = [
      { username: 'admin', role: '管理员', status: '启用', lastLogin: '本机控制台' },
      { username: 'guest', role: '访客', status: '启用', lastLogin: '当前会话' }
    ];
    const mapMetaKey = '__vms_map_meta__';
    const defaultMapSettings = {
      title: '中国视频监控地图',
      imageUrl: '/assets/china-map.svg',
      imageOpacity: 100,
      showGrid: false,
      zoom: 1,
      panX: 0,
      panY: 0
    };
    const $ = id => document.getElementById(id);
    const toast = $('toast');
    const player = $('player');
    const webrtcFrame = $('webrtcFrame');
    const previewLink = $('previewLink');
    const protocolPanel = $('protocolPanel');
    const protocolPanelTitle = $('protocolPanelTitle');
    const protocolPanelMessage = $('protocolPanelMessage');
    const protocolPanelUrl = $('protocolPanelUrl');
    let hlsInstance = null;
    let flvInstance = null;
    let roiPreviewHls = null;
    let roiPreviewRequestId = 0;
    let analysisLiveHls = null;
    let analysisLiveWebrtcSession = null;
    let analysisLivePreviewRequestId = 0;
    let analysisLivePreviewDeviceId = '';
    let analysisVideoFrameCallbackId = 0;
    let analysisRealtimeFrames = [];
    let analysisRealtimeDetection = null;
    let analysisLivePollingTimer = null;
    let analysisLivePollingInFlight = false;
    let analysisDetectionPollingTimer = null;
    let analysisDetectionPollingInFlight = false;
    // Keep the realtime overlay close to the decoded frame.  The previous
    // 370ms queue was based on a theoretical HLS delay and made WebRTC boxes
    // visibly trail the video.  WebRTC's actual transport/decode budget is
    // normally below one frame plus the HTTP polling interval, so use a small
    // bounded margin and discard stale boxes instead of replaying the queue.
    const analysisDetectionAlignmentDelayMs = 80;
    let analysisRealtimePendingFrames = [];
    let analysisRealtimeLastFrameIndex = -1;
    let analysisRealtimeAppliedAt = 0;
    let analysisLiveRecording = null;
    let alarmRecordSelectedId = '';
    let alarmRecordPage = 1;
    const alarmRecordPageSize = 15;
    let pipelineEditor = { pipelineId: '', nodeId: '', dragging: null };
    let webrtcSession = null;
    let currentPreview = null;
    let mapDrag = null;
    let mapPan = null;
    let mapSuppressClick = false;
    let analysisPlanEditor = { mode: 'create', scope: 'single', planId: '', roi: [], tripwire: [], referenceImages: [], drawing: false, tripwireDrawing: false };
    const analysisPlanRuntimeStates = new Map();
    let analysisSelectedEventId = '';

    function loadJson(key, fallback) {
      try {
        const raw = localStorage.getItem(key);
        return raw ? JSON.parse(raw) : structuredClone(fallback);
      } catch (err) {
        return Array.isArray(fallback) ? [...fallback] : { ...fallback };
      }
    }
    function saveJson(key, value) {
      try { localStorage.setItem(key, JSON.stringify(value)); } catch (err) {}
    }

    const state = {
      devices: [],
      streams: [],
      selectedDevice: null,
      currentView: 'overview',
      status: {},
      splitLayout: 4,
      activeSplitCell: 0,
      splitCells: Array.from({ length: 9 }, () => null),
      splitHls: {},
      mapFocus: '',
      mapPositions: loadJson('vmsLiteMapPositions', {}),
      mapSettings: loadJson('vmsLiteMapSettings', defaultMapSettings),
      mapQuickFilter: 'all',
      config: loadJson('vmsLiteConfig', defaultConfig),
      cascade: loadJson('vmsLiteCascade', defaultCascade),
      intelligence: loadJson('vmsLiteIntelligence', defaultIntelligence),
      intelligenceEvents: [],
      analysisLiveDeviceId: '',
      analysisLiveEventId: '',
      analysisShowBoxes: true,
      deviceFocusId: '',
      detailDeviceId: '',
      users: loadJson('vmsLiteUsers', defaultUsers),
      logs: loadJson('vmsLiteLogs', []),
      alarms: loadJson('vmsLiteAlarms', [])
    };

    const esc = value => String(value ?? '').replace(/[&<>"']/g, ch => ({
      '&': '&amp;', '<': '&lt;', '>': '&gt;', '"': '&quot;', "'": '&#39;'
    }[ch]));
    const attr = value => esc(value).replace(/`/g, '&#96;');
    const fmtTime = value => value ? new Date(value * 1000).toLocaleString() : '-';
    const fmtDateTime = value => value ? new Date(value).toLocaleString() : '-';
    const show = msg => { toast.textContent = msg || ''; };
    const protocolOf = device => (device?.protocol || 'gb28181').toLowerCase();
    const streamForDevice = id => state.streams.find(stream => stream.deviceId === id);
    const isStreaming = id => Boolean(streamForDevice(id));
    const canPlayDevice = device => isUrlDevice(device) ? Boolean(sourceUrlOf(device)) : Boolean(device?.status);
    const compact = value => {
      const text = String(value || '-');
      return text.length > 36 ? text.slice(0, 18) + '...' + text.slice(-12) : text;
    };
    const browserMediaUrl = value => {
      if (!value) return value;
      try {
        const url = new URL(value, window.location.href);
        const localHosts = ['127.0.0.1', 'localhost', '0.0.0.0'];
        if (localHosts.includes(url.hostname) && !localHosts.includes(window.location.hostname)) {
          url.hostname = window.location.hostname;
        }
        return url.href;
      } catch (err) {
        return value;
      }
    };
    const outputUrls = stream => ({
      hls: browserMediaUrl(stream?.hlsUrl || ''),
      flv: browserMediaUrl(stream?.flvUrl || ''),
      webrtc: browserMediaUrl(stream?.webrtcUrl || ''),
      rtmp: browserMediaUrl(stream?.rtmpUrl || ''),
      rtsp: browserMediaUrl(stream?.rtspUrl || '')
    });
    function hideProtocolPanel() {
      protocolPanel.classList.add('hidden');
      protocolPanelTitle.textContent = '输出地址';
      protocolPanelMessage.textContent = '';
      protocolPanelUrl.textContent = '-';
    }
    function showProtocolPanel(title, message, url) {
      protocolPanelTitle.textContent = title;
      protocolPanelMessage.textContent = message;
      protocolPanelUrl.textContent = url || '-';
      protocolPanel.classList.remove('hidden');
      player.classList.add('hidden');
      webrtcFrame.classList.add('hidden');
    }
    const sourceUrlOf = device => device?.sourceUrl || device?.rtspUrl || '';
    const isUrlDevice = device => ['rtsp', 'rtmp', 'flv', 'webrtc'].includes(protocolOf(device));
    const formatDuration = seconds => {
      seconds = Math.max(0, Number(seconds) || 0);
      const h = Math.floor(seconds / 3600);
      const m = Math.floor((seconds % 3600) / 60);
      const s = Math.floor(seconds % 60);
      return h ? `${h}h ${m}m` : m ? `${m}m ${s}s` : `${s}s`;
    };

    function addLog(level, action, detail) {
      state.logs.unshift({ time: Date.now(), level, action, detail });
      state.logs = state.logs.slice(0, 300);
      saveJson('vmsLiteLogs', state.logs);
      if (state.currentView === 'logs') renderLogs();
    }

    function addAlarm(level, deviceId, content) {
      state.alarms.unshift({
        time: Date.now(),
        level,
        deviceId: deviceId || '-',
        content,
        status: '未确认'
      });
      state.alarms = state.alarms.slice(0, 200);
      saveJson('vmsLiteAlarms', state.alarms);
      if (state.currentView === 'analysis') renderAnalysisLive();
      if (state.currentView === 'alarm-records') renderAlarmRecords();
    }

    function upsertDeviceState(device) {
      if (!device || !device.deviceId) return;
      const next = state.devices.slice();
      const index = next.findIndex(item => item.deviceId === device.deviceId);
      if (index >= 0) {
        next[index] = device;
      } else {
        next.push(device);
      }
      state.devices = next;
      if (state.selectedDevice?.deviceId === device.deviceId) {
        state.selectedDevice = device;
      }
    }

    async function api(path, options) {
      const res = await fetch(path, options);
      const data = await res.json().catch(() => ({}));
      if (!res.ok) throw new Error(data.error || res.statusText);
      return data;
    }

    function openModal(id) { $(id).classList.add('show'); }
    function closeModal(id) {
      $(id).classList.remove('show');
      if (id === 'pipelineEditorModal') $('pipelineEditorContent').classList.remove('show');
      if (id === 'analysisPlanModal') {
        stopAnalysisRoiPreview();
      }
      if (id === 'detailModal') {
        state.detailDeviceId = '';
      }
      if (id === 'playerModal') {
        if (hlsInstance) { hlsInstance.destroy(); hlsInstance = null; }
        if (flvInstance) { flvInstance.destroy(); flvInstance = null; }
        closeWebrtcSession();
        player.removeAttribute('src');
        player.srcObject = null;
        player.load();
        webrtcFrame.src = 'about:blank';
        webrtcFrame.classList.add('hidden');
        player.classList.remove('hidden');
        hideProtocolPanel();
        currentPreview = null;
      }
    }

    function setView(view) {
      if (state.currentView === 'analysis' && view !== 'analysis') stopAnalysisLivePreview();
      state.currentView = view;
      const views = {
        overview: 'overviewView',
        devices: 'deviceView',
        channels: 'channelView',
        split: 'splitView',
        map: 'mapView',
        intelligence: 'intelligenceView',
        analysis: 'analysisView',
        'alarm-records': 'alarmRecordsView',
        cloud: 'cloudView',
        cascade: 'cascadeView',
        'analysis-config': 'analysisConfigView',
        users: 'usersView',
        logs: 'logsView',
        config: 'configView',
        version: 'versionView'
      };
      for (const id of Object.values(views)) $(id).classList.add('hidden');
      const activeView = view === 'channels' ? 'devices' : view;
      document.querySelectorAll('.nav-item').forEach(item => item.classList.toggle('active', item.dataset.view === activeView));
      $(views[view] || 'overviewView').classList.remove('hidden');
      renderCurrentModule(true);
      if (view === 'devices' || view === 'channels' || view === 'analysis') refresh();
      if (view === 'intelligence' || view === 'alarm-records' || view === 'analysis-config') loadIntelligence({ silent: true });
    }

    function loadScript(src, globalName) {
      return new Promise((resolve, reject) => {
        if (globalName && window[globalName]) { resolve(); return; }
        const existing = document.querySelector(`script[src="${src}"]`);
        if (existing) {
          if (!globalName || window[globalName]) { resolve(); return; }
          existing.addEventListener('load', resolve, { once: true });
          existing.addEventListener('error', reject, { once: true });
          return;
        }
        const script = document.createElement('script');
        script.src = src;
        script.onload = resolve;
        script.onerror = reject;
        document.head.appendChild(script);
      });
    }

    function toWhepUrl(value) {
      if (!value) return '';
      try {
        const url = new URL(value, window.location.href);
        const normalized = url.pathname.replace(/\/+$/, '');
        if (!normalized.endsWith('/whep')) {
          url.pathname = normalized + '/whep';
        }
        return url.href;
      } catch (err) {
        return value.endsWith('/whep') ? value : value.replace(/\/+$/, '') + '/whep';
      }
    }

    function waitIceGatheringComplete(pc) {
      if (pc.iceGatheringState === 'complete') return Promise.resolve();
      return new Promise(resolve => {
        const timer = window.setTimeout(resolve, 1800);
        pc.addEventListener('icegatheringstatechange', () => {
          if (pc.iceGatheringState === 'complete') {
            window.clearTimeout(timer);
            resolve();
          }
        });
      });
    }

    function closeWebrtcSession() {
      if (!webrtcSession) return;
      const session = webrtcSession;
      webrtcSession = null;
      if (session.resourceUrl) {
        fetch(session.resourceUrl, { method: 'DELETE' }).catch(() => {});
      }
      if (session.pc) {
        session.pc.getSenders().forEach(sender => sender.track?.stop());
        session.pc.getReceivers().forEach(receiver => receiver.track?.stop());
        session.pc.close();
      }
      if (player.srcObject) {
        player.srcObject.getTracks().forEach(track => track.stop());
        player.srcObject = null;
      }
    }

    async function startWebrtcPlayer(pageUrl) {
      if (!window.RTCPeerConnection) {
        throw new Error('当前浏览器不支持 WebRTC');
      }
      closeWebrtcSession();
      const whepUrl = toWhepUrl(pageUrl);
      const pc = new RTCPeerConnection();
      webrtcSession = { pc, resourceUrl: '' };

      pc.addTransceiver('video', { direction: 'recvonly' });
      pc.addTransceiver('audio', { direction: 'recvonly' });
      pc.ontrack = event => {
        const stream = event.streams?.[0] || new MediaStream([event.track]);
        if (player.srcObject !== stream) {
          player.srcObject = stream;
          player.play().catch(() => {});
        }
      };
      pc.onconnectionstatechange = () => {
        if (['failed', 'disconnected', 'closed'].includes(pc.connectionState)) {
          show(`WebRTC ${pc.connectionState}`);
        }
      };

      const offer = await pc.createOffer();
      await pc.setLocalDescription(offer);
      await waitIceGatheringComplete(pc);

      const response = await fetch(whepUrl, {
        method: 'POST',
        headers: {
          'Content-Type': 'application/sdp',
          'Accept': 'application/sdp'
        },
        body: pc.localDescription.sdp
      });
      if (!response.ok) {
        throw new Error(`WHEP ${response.status} ${response.statusText}`);
      }

      const location = response.headers.get('Location');
      if (webrtcSession && location) {
        webrtcSession.resourceUrl = new URL(location, whepUrl).href;
      }
      const answer = await response.text();
      await pc.setRemoteDescription({ type: 'answer', sdp: answer });
      show('WebRTC 播放中');
    }

    async function selectPreviewProtocol(protocol) {
      if (!currentPreview) return;
      const urls = currentPreview.urls;
      const selected = urls[protocol] || '';
      document.querySelectorAll('[data-preview-protocol]').forEach(btn => {
        btn.classList.toggle('active', btn.dataset.previewProtocol === protocol);
      });
      previewLink.href = selected || '#';
      $('playerTransport').textContent = protocol.toUpperCase();
      if (hlsInstance) { hlsInstance.destroy(); hlsInstance = null; }
      if (flvInstance) { flvInstance.destroy(); flvInstance = null; }
      closeWebrtcSession();
      player.removeAttribute('src');
      player.srcObject = null;
      player.load();
      webrtcFrame.src = 'about:blank';
      webrtcFrame.classList.add('hidden');
      player.classList.remove('hidden');
      hideProtocolPanel();

      if (protocol === 'rtmp') {
        showProtocolPanel('RTMP 输出地址', selected ? '浏览器不直接内嵌播放 RTMP，请用 VLC、ffplay 或 OBS 打开。' : '当前流没有 RTMP 输出地址。', selected);
        show(selected ? 'RTMP 地址已就绪，可点击打开地址' : 'RTMP 地址不可用');
        return;
      }

      if (protocol === 'webrtc' && selected) {
        try {
          await startWebrtcPlayer(selected);
        } catch (err) {
          showProtocolPanel('WebRTC 输出地址', `WebRTC 播放失败：${err.message}。可打开 MediaMTX 播放页或检查 8889/ICE 配置。`, selected);
          show('WebRTC播放失败，可打开地址预览');
        }
        return;
      }

      if (protocol === 'flv' && selected) {
        try {
          await loadScript('https://cdn.jsdelivr.net/npm/flv.js@latest', 'flvjs');
          if (window.flvjs && window.flvjs.isSupported()) {
            flvInstance = window.flvjs.createPlayer(
              { type: 'flv', url: selected, isLive: true },
              {
                enableWorker: true,
                enableStashBuffer: true,
                stashInitialSize: 393216,
                lazyLoad: false,
                autoCleanupSourceBuffer: true,
                autoCleanupMaxBackwardDuration: 30,
                autoCleanupMinBackwardDuration: 10
              }
            );
            flvInstance.on(window.flvjs.Events.ERROR, () => {
              showProtocolPanel('FLV 输出地址', 'FLV 播放中断，可刷新或用支持 HTTP-FLV 的播放器打开。', selected);
              show('FLV 播放中断，可打开地址预览');
            });
            flvInstance.attachMediaElement(player);
            flvInstance.load();
            await player.play().catch(() => {});
            return;
          }
          showProtocolPanel('FLV 输出地址', '当前浏览器不支持 flv.js 内嵌播放，可打开地址预览。', selected);
          show('当前浏览器不支持 FLV 内嵌播放');
          return;
        } catch (err) {
          showProtocolPanel('FLV 输出地址', 'FLV 播放器加载失败，可打开地址预览。', selected);
          show('FLV播放器加载失败，可打开地址预览');
          return;
        }
      }

      if (protocol !== 'hls') {
        show(selected ? `${protocol.toUpperCase()} 地址已切换，可点击打开地址` : `${protocol.toUpperCase()} 地址不可用`);
        return;
      }

      if (!selected) return;
      if (player.canPlayType('application/vnd.apple.mpegurl')) {
        player.src = selected;
        await player.play().catch(() => {});
        return;
      }
      try {
        await loadScript('https://cdn.jsdelivr.net/npm/hls.js@latest', 'Hls');
        if (window.Hls && window.Hls.isSupported()) {
          hlsInstance = new window.Hls({
            lowLatencyMode: true,
            liveSyncDurationCount: 3,
            maxLiveSyncPlaybackRate: 1.5,
            enableWorker: true
          });
          hlsInstance.loadSource(selected);
          hlsInstance.attachMedia(player);
          hlsInstance.on(window.Hls.Events.MANIFEST_PARSED, () => player.play().catch(() => {}));
        }
      } catch (err) {
        showProtocolPanel('HLS 输出地址', 'HLS 播放器加载失败，可打开地址预览。', selected);
        show('HLS播放器加载失败，可打开地址预览');
      }
    }

    async function preview(streamOrUrl, device, preferredProtocol = 'hls') {
      const urls = typeof streamOrUrl === 'string'
        ? { hls: browserMediaUrl(streamOrUrl), flv: '', webrtc: '', rtmp: '' }
        : outputUrls(streamOrUrl);
      const selectedProtocol = urls[preferredProtocol]
        ? preferredProtocol
        : urls.hls ? 'hls' : urls.webrtc ? 'webrtc' : urls.flv ? 'flv' : urls.rtmp ? 'rtmp' : preferredProtocol;
      const playableUrl = urls[selectedProtocol] || '';
      $('playerTitle').textContent = device?.name || device?.deviceId || '实况预览';
      $('playerTransport').textContent = selectedProtocol.toUpperCase();
      previewLink.href = playableUrl;
      openModal('playerModal');
      currentPreview = { urls, device };
      await selectPreviewProtocol(selectedProtocol);
    }

    async function refresh() {
      try {
        const [status, devices, streams] = await Promise.all([
          api('/api/status'), api('/api/devices'), api('/api/streams')
        ]);
        state.status = status;
        state.devices = devices.devices || [];
        state.streams = streams.streams || [];
        renderOverview(status);
        renderDevices();
        if (state.selectedDevice) {
          const fresh = state.devices.find(d => d.deviceId === state.selectedDevice.deviceId);
          if (fresh) renderChannels(fresh);
        }
        renderCurrentModule(false);
        if (state.currentView === 'intelligence' || state.currentView === 'analysis' || state.currentView === 'alarm-records') loadIntelligence({ silent: true });
        $('rxRate').textContent = (Math.random() * .2 + .05).toFixed(3) + ' Mbps';
        $('txRate').textContent = (Math.random() * .2 + .05).toFixed(3) + ' Mbps';
      } catch (err) { show(err.message); }
    }

    function renderCurrentModule(full) {
      if (state.currentView === 'overview') renderOverview(state.status);
      if (state.currentView === 'devices') renderDevices();
      if (state.currentView === 'split') full ? renderSplit() : renderSplitList();
      if (state.currentView === 'map') renderMap();
      if (state.currentView === 'intelligence') {
        renderIntelligence();
      }
      if (state.currentView === 'cloud') renderCloud();
      if (state.currentView === 'analysis') {
        startAnalysisLivePolling();
        renderAnalysisLive();
      } else {
        stopAnalysisLivePolling();
      }
      if (state.currentView === 'alarm-records') renderAlarmRecords();
      if (state.currentView === 'cascade') {
        if (full) fillCascadeForm();
        renderCascade();
      }
      if (state.currentView === 'users') renderUsers();
      if (state.currentView === 'logs') renderLogs();
      if (state.currentView === 'config') {
        renderBaseConfig();
      }
      if (state.currentView === 'analysis-config') {
        if (full) fillIntelligenceForm();
      }
      if (state.currentView === 'version') renderVersion();
    }

    function renderOverview(status) {
      const total = status.devices || 0;
      const online = status.online || 0;
      const streams = status.streams || 0;
      const devicePct = total ? Math.round(online * 100 / total) : 0;
      const streamPct = total ? Math.round(streams * 100 / Math.max(total, 1)) : 0;
      $('onlineDevices').textContent = online;
      $('totalDevices').textContent = total;
      $('activeStreams').textContent = streams;
      $('totalChannels').textContent = total;
      $('devicePct').textContent = devicePct + '%';
      $('streamPct').textContent = streamPct + '%';
      $('deviceRing').style.setProperty('--p', devicePct + '%');
      $('streamRing').style.setProperty('--p', streamPct + '%');
      $('liveCount').textContent = streams;
      $('playCount').textContent = streams;
      $('liveBar').style.height = Math.max(12, streams * 42) + 'px';
      $('playBar').style.height = Math.max(12, streams * 38) + 'px';
      $('recordBar').style.height = '12px';
    }

    function filteredDevices() {
      const keyword = $('deviceKeyword').value.trim().toLowerCase();
      const type = $('typeFilter').value;
      const status = $('statusFilter').value;
      return state.devices.filter(d => {
        const hay = `${d.deviceId} ${d.name || ''} ${d.ip || ''} ${sourceUrlOf(d)}`.toLowerCase();
        if (keyword && !hay.includes(keyword)) return false;
        if (type && (d.protocol || 'gb28181') !== type) return false;
        if (status !== '' && String(d.status ? 1 : 0) !== status) return false;
        return true;
      });
    }

    function renderDevices() {
      const devices = filteredDevices();
      $('deviceTotal').textContent = `共 ${devices.length} 条`;
      if (!devices.length) { $('deviceTable').innerHTML = '<div class="empty">暂无设备</div>'; return; }
      const rows = devices.map(d => `
        <tr data-device-row="${attr(d.deviceId)}" class="${d.deviceId === state.deviceFocusId ? 'active-row' : ''}">
          <td title="${attr(d.deviceId)}">${esc(d.deviceId)}</td>
          <td><span class="name-link" data-action="channels" data-id="${attr(d.deviceId)}">${esc(d.name || d.deviceId)}</span></td>
          <td>${esc((d.protocol || 'gb28181').toUpperCase())}</td>
          <td>${d.status ? '<span class="online">在线 ▥</span>' : '<span class="offline">离线 ▥</span>'}</td>
          <td title="${attr(d.ip || '-')}">${esc(d.ip || '-')}</td>
          <td>${isStreaming(d.deviceId) ? '<span class="online">直播中</span>' : '<span class="offline">未直播</span>'}</td>
          <td>${fmtTime(d.lastKeepalive)}</td>
          <td>${fmtTime(d.registerTime)}</td>
          <td><div class="actions">
            <button class="btn blue" data-action="channels" data-id="${attr(d.deviceId)}">查看通道</button>
            <button class="btn" data-action="play" data-id="${attr(d.deviceId)}" ${canPlayDevice(d) ? '' : 'disabled'}>播放</button>
            <button class="btn" data-action="stop" data-id="${attr(d.deviceId)}" ${isStreaming(d.deviceId) ? '' : 'disabled'}>停止</button>
            <button class="btn orange" data-action="detail" data-id="${attr(d.deviceId)}">详情</button>
            <button class="btn red" data-action="delete" data-id="${attr(d.deviceId)}">删除</button>
          </div></td>
        </tr>`).join('');
      $('deviceTable').innerHTML = `<table class="device-table"><thead><tr><th>设备国标编号</th><th>名称</th><th>设备类型</th><th>在线状态</th><th>出口 IP</th><th>直播状态</th><th>最近心跳</th><th>最近注册</th><th>操作</th></tr></thead><tbody>${rows}</tbody></table>`;
      if (state.deviceFocusId) {
        const row = $('deviceTable').querySelector(`[data-device-row="${CSS.escape(state.deviceFocusId)}"]`);
        if (row) row.scrollIntoView({ block: 'center', behavior: 'smooth' });
        state.deviceFocusId = '';
      }
    }

    function renderChannels(device) {
      state.selectedDevice = device;
      $('channelTitle').textContent = `通道列表(${device.deviceId})`;
      const protocol = protocolOf(device);
      const channelId = isUrlDevice(device) ? `${device.deviceId}_${protocol}` : device.deviceId;
      const keyword = $('channelKeyword').value.trim().toLowerCase();
      if (keyword && !`${channelId} ${device.name || ''}`.toLowerCase().includes(keyword)) {
        $('channelTotal').textContent = '共 0 条';
        $('channelTable').innerHTML = '<div class="empty">暂无通道</div>';
        return;
      }
      $('channelTotal').textContent = '共 1 条';
      $('channelTable').innerHTML = `<table><thead><tr><th>通道号</th><th>通道国标编号</th><th>通道名称</th><th>快照</th><th>在线状态</th><th>开启音频</th><th>按需直播</th><th>云端录像</th><th>在线人数</th><th>厂家</th><th>云台类型</th><th>操作</th></tr></thead><tbody>
        <tr>
          <td>1</td><td>${esc(channelId)}</td><td><span class="name-link">${esc(device.name || channelId)}</span></td>
          <td>--</td><td>${device.status ? '<span class="online">在线 ▥</span>' : '<span class="offline">离线 ▥</span>'}</td>
          <td>○</td><td>●</td><td>○</td><td>0</td><td>${esc(protocol.toUpperCase())}</td><td>球机⌄</td>
          <td><div class="actions"><button class="btn" data-action="play" data-id="${attr(device.deviceId)}" ${canPlayDevice(device) ? '' : 'disabled'}>播放</button><button class="btn" data-action="stop" data-id="${attr(device.deviceId)}" ${isStreaming(device.deviceId) ? '' : 'disabled'}>停止</button><button class="btn blue" data-action="record" data-id="${attr(device.deviceId)}">设备录像</button></div></td>
        </tr></tbody></table>`;
    }

    async function playDevice(id, options = {}) {
      try {
        const device = state.devices.find(d => d.deviceId === id) || await api(`/api/devices/${encodeURIComponent(id)}`);
        show('正在启动实况...');
        addLog('INFO', '播放请求', `${id} ${protocolOf(device).toUpperCase()}`);
        const data = await api(`/api/devices/${encodeURIComponent(id)}/play`, { method: 'POST' });
        const urls = outputUrls(data);
        const hlsUrl = urls.hls;
        show(hlsUrl || urls.webrtc || data.rtspUrl || '已发送播放请求');
        addLog('INFO', '播放成功', `${id} ${data.streamId || ''}`);
        if (options.cellIndex !== undefined && options.cellIndex !== null && hlsUrl) {
          state.splitCells[options.cellIndex] = {
            deviceId: id,
            name: device?.name || id,
            streamId: data.streamId || '',
            hlsUrl,
            rtspUrl: urls.rtsp,
            rtmpUrl: urls.rtmp,
            webrtcUrl: urls.webrtc,
            flvUrl: urls.flv
          };
          renderSplitBoard();
        } else if ((hlsUrl || urls.webrtc || urls.flv || urls.rtmp) && options.previewModal !== false) {
          await preview(data, device, (state.config.defaultProtocol || 'HLS').toLowerCase());
        }
        await refresh();
        return data;
      } catch (err) { show(err.message); }
    }

    async function stopDevice(id) {
      try {
        await api(`/api/devices/${encodeURIComponent(id)}/stop`, { method: 'POST' });
        show('已停止');
        addLog('INFO', '停止直播', id);
        state.splitCells = state.splitCells.map(cell => cell?.deviceId === id ? null : cell);
        renderSplitBoard();
        await refresh();
      } catch (err) { show(err.message); }
    }

    async function showDetail(id) {
      try {
        const d = await api(`/api/devices/${encodeURIComponent(id)}`);
        state.deviceFocusId = d.deviceId;
        state.detailDeviceId = d.deviceId;
        $('deviceDetail').innerHTML = `
          <dt>设备编号</dt><dd>${esc(d.deviceId)}</dd>
          <dt>名称</dt><dd>${esc(d.name || '-')}</dd>
          <dt>协议</dt><dd>${esc((d.protocol || 'gb28181').toUpperCase())}</dd>
          <dt>状态</dt><dd>${d.status ? '<span class="online">在线</span>' : '<span class="offline">离线</span>'}</dd>
          <dt>IP</dt><dd>${esc(d.ip || '-')}</dd>
          <dt>端口</dt><dd>${d.port || '-'}</dd>
          <dt>接入 URL</dt><dd>${esc(sourceUrlOf(d) || '-')}</dd>
          <dt>注册时间</dt><dd>${fmtTime(d.registerTime)}</dd>
          <dt>最后心跳</dt><dd>${fmtTime(d.lastKeepalive)}</dd>`;
        openModal('detailModal');
        addLog('INFO', '查看详情', id);
      } catch (err) { show(err.message); }
    }

    async function deleteDevice(id) {
      if (!confirm(`删除设备 ${id}？`)) return;
      try {
        await api(`/api/devices/${encodeURIComponent(id)}`, { method: 'DELETE' });
        const removedPlanIds = state.intelligence.plans.filter(plan => plan.deviceId === id).map(plan => plan.id);
        let planCleanupFailed = false;
        if (removedPlanIds.length) {
          state.intelligence = normalizeIntelligence({
            ...state.intelligence,
            plans: state.intelligence.plans.filter(plan => plan.deviceId !== id)
          });
          removedPlanIds.forEach(planId => analysisPlanRuntimeStates.delete(planId));
          if (!await saveIntelligence({ silent: true })) {
            planCleanupFailed = true;
          }
        }
        show(planCleanupFailed ? '设备已删除，但关联布控方案清理失败' : '设备已删除');
        addLog('WARN', '删除设备', id);
        closeModal('detailModal');
        state.detailDeviceId = '';
        if (state.deviceFocusId === id) state.deviceFocusId = '';
        state.splitCells = state.splitCells.map(cell => cell?.deviceId === id ? null : cell);
        delete state.mapPositions[id];
        saveMapPositions();
        if (state.selectedDevice?.deviceId === id) {
          state.selectedDevice = null;
          setView('devices');
        }
        refresh();
      } catch (err) { show(err.message); }
    }

    function syncProtocolFields() {
      const protocol = $('deviceProtocol').value;
      const placeholders = {
        rtsp: 'rtsp://user:password@192.168.1.64:554/stream1',
        rtmp: 'rtmp://192.168.1.64:1935/live/stream',
        flv: 'http://192.168.1.64/live/stream.flv',
        webrtc: 'http://192.168.1.64:8889/stream/whep'
      };
      const defaultPorts = { gb28181: 5060, rtsp: 554, rtmp: 1935, flv: 80, webrtc: 8889 };
      const needsUrl = protocol !== 'gb28181';
      $('rtspUrlText').classList.toggle('hidden', !needsUrl);
      $('deviceRtspUrl').classList.toggle('hidden', !needsUrl);
      $('deviceRtspUrl').required = needsUrl;
      $('deviceRtspUrl').placeholder = placeholders[protocol] || '';
      $('deviceIp').required = !needsUrl;
      $('deviceIp').placeholder = needsUrl ? '可选，默认从 URL 解析' : '192.168.1.64';
      $('devicePort').value = defaultPorts[protocol] || 5060;
    }

    function destroySplitVideo(index) {
      if (state.splitHls[index]) {
        state.splitHls[index].destroy();
        delete state.splitHls[index];
      }
      const video = $(`splitVideo${index}`);
      if (video) {
        video.removeAttribute('src');
        video.load();
      }
    }

    function destroyAllSplitVideos() {
      for (let i = 0; i < 9; ++i) destroySplitVideo(i);
    }

    async function attachSplitVideo(index, hlsUrl) {
      hlsUrl = browserMediaUrl(hlsUrl);
      const video = $(`splitVideo${index}`);
      if (!video || !hlsUrl) return;
      destroySplitVideo(index);
      if (video.canPlayType('application/vnd.apple.mpegurl')) {
        video.src = hlsUrl;
        await video.play().catch(() => {});
        return;
      }
      try {
        await loadScript('https://cdn.jsdelivr.net/npm/hls.js@latest', 'Hls');
        if (window.Hls && window.Hls.isSupported()) {
          const hls = new window.Hls({ lowLatencyMode: true });
          state.splitHls[index] = hls;
          hls.loadSource(hlsUrl);
          hls.attachMedia(video);
          hls.on(window.Hls.Events.MANIFEST_PARSED, () => video.play().catch(() => {}));
        }
      } catch (err) {
        show('分屏播放器加载失败，可使用实况预览打开');
      }
    }

    function updateActiveSplitCell() {
      $('splitActiveLabel').textContent = state.activeSplitCell + 1;
      document.querySelectorAll('.split-cell').forEach(cell => {
        cell.classList.toggle('active', Number(cell.dataset.cell) === state.activeSplitCell);
      });
    }

    function renderSplitBoard() {
      destroyAllSplitVideos();
      const count = state.splitLayout;
      $('splitBoard').className = `split-board layout-${count}`;
      const cells = [];
      for (let i = 0; i < count; ++i) {
        const cell = state.splitCells[i];
        cells.push(`<div class="split-cell" data-cell="${i}">
          <div class="cell-head">
            <div class="cell-title"><strong>窗口 ${i + 1}</strong><small>${esc(cell?.name || '未选择通道')}</small></div>
            <div class="cell-actions">${cell ? `<button class="btn" data-cell-open="${i}" type="button">预览</button><button class="btn red" data-cell-stop="${i}" type="button">停止</button>` : ''}</div>
          </div>
          <div class="cell-body">${cell?.hlsUrl ? `<video id="splitVideo${i}" muted playsinline autoplay controls></video>` : '<span>从右侧选择设备开始播放</span>'}</div>
        </div>`);
      }
      $('splitBoard').innerHTML = cells.join('');
      updateActiveSplitCell();
      document.querySelectorAll('[data-split-layout]').forEach(btn => btn.classList.toggle('active-layout', Number(btn.dataset.splitLayout) === count));
      for (let i = 0; i < count; ++i) {
        if (state.splitCells[i]?.hlsUrl) attachSplitVideo(i, state.splitCells[i].hlsUrl);
      }
    }

    function renderSplitList() {
      $('splitDeviceTotal').textContent = `${state.devices.length} 路`;
      if (!state.devices.length) {
        $('splitDeviceList').innerHTML = '<div class="empty">暂无设备</div>';
        return;
      }
      $('splitDeviceList').innerHTML = state.devices.map(device => `
        <div class="side-item" data-split-device="${attr(device.deviceId)}">
          <div><strong>${esc(device.name || device.deviceId)}</strong><small>${esc(device.deviceId)} · ${esc(protocolOf(device).toUpperCase())}</small></div>
          <span class="status-pill ${canPlayDevice(device) ? 'ok' : ''}">${canPlayDevice(device) ? '可播' : '离线'}</span>
        </div>`).join('');
    }

    function renderSplit() {
      renderSplitBoard();
      renderSplitList();
    }

    function filteredMapDevices() {
      const keyword = $('mapKeyword').value.trim().toLowerCase();
      const status = $('mapStatus').value;
      const quickFilter = state.mapQuickFilter || 'all';
      return state.devices.filter(device => {
        const hay = `${device.deviceId} ${device.name || ''} ${device.ip || ''}`.toLowerCase();
        if (keyword && !hay.includes(keyword)) return false;
        if (status !== '' && String(device.status ? 1 : 0) !== status) return false;
        if (quickFilter === 'online' && !device.status) return false;
        if (quickFilter === 'offline' && device.status) return false;
        if (quickFilter === 'streaming' && !streamForDevice(device.deviceId)) return false;
        return true;
      });
    }

    function normalizeMapImageUrl(value) {
      const text = String(value || '').trim();
      if (!text) return '';
      try {
        const url = new URL(text, window.location.href);
        return ['http:', 'https:'].includes(url.protocol) ? url.href : '';
      } catch (err) {
        return '';
      }
    }

    function normalizeMapSettings(value) {
      const raw = value && typeof value === 'object' ? value : {};
      const rawTitle = String(raw.title || '').trim();
      const legacyGridMap = rawTitle === '监控区域总览';
      const numberInRange = (input, fallback, min, max) => {
        const number = Number(input);
        return Number.isFinite(number) ? Math.max(min, Math.min(max, number)) : fallback;
      };
      return {
        title: legacyGridMap ? defaultMapSettings.title : (rawTitle.slice(0, 64) || defaultMapSettings.title),
        imageUrl: normalizeMapImageUrl(raw.imageUrl) || defaultMapSettings.imageUrl,
        imageOpacity: numberInRange(raw.imageOpacity, defaultMapSettings.imageOpacity, 25, 100),
        showGrid: legacyGridMap ? defaultMapSettings.showGrid : (raw.showGrid !== false && raw.showGrid !== '0'),
        zoom: numberInRange(raw.zoom, defaultMapSettings.zoom, 1, 2.5),
        panX: numberInRange(raw.panX, 0, -10000, 10000),
        panY: numberInRange(raw.panY, 0, -10000, 10000)
      };
    }

    function normalizeMapPositions(value) {
      const normalized = {};
      Object.entries(value || {}).forEach(([id, pos]) => {
        if (id === mapMetaKey) return;
        const x = Number(pos?.x);
        const y = Number(pos?.y);
        if (!id || !Number.isFinite(x) || !Number.isFinite(y)) return;
        normalized[id] = {
          x: Math.max(4, Math.min(96, Number(x.toFixed(2)))),
          y: Math.max(7, Math.min(93, Number(y.toFixed(2))))
        };
      });
      return normalized;
    }

    async function loadMapPositions() {
      try {
        const payload = await api('/api/map/positions');
        state.mapPositions = normalizeMapPositions(payload);
        state.mapSettings = normalizeMapSettings(payload?.[mapMetaKey] || state.mapSettings);
        saveJson('vmsLiteMapPositions', state.mapPositions);
        saveJson('vmsLiteMapSettings', state.mapSettings);
        if (state.currentView === 'map') renderMap();
      } catch (err) {
        state.mapPositions = normalizeMapPositions(state.mapPositions);
        state.mapSettings = normalizeMapSettings(state.mapSettings);
      }
    }

    function mapPayload() {
      return {
        ...state.mapPositions,
        [mapMetaKey]: {
          version: 2,
          title: state.mapSettings.title,
          imageUrl: state.mapSettings.imageUrl,
          imageOpacity: state.mapSettings.imageOpacity,
          showGrid: state.mapSettings.showGrid,
          zoom: state.mapSettings.zoom,
          panX: state.mapSettings.panX,
          panY: state.mapSettings.panY
        }
      };
    }

    function saveMapSettingsLocal() {
      state.mapSettings = normalizeMapSettings(state.mapSettings);
      saveJson('vmsLiteMapSettings', state.mapSettings);
    }

    async function saveMapPositions() {
      state.mapPositions = normalizeMapPositions(state.mapPositions);
      state.mapSettings = normalizeMapSettings(state.mapSettings);
      saveJson('vmsLiteMapPositions', state.mapPositions);
      saveJson('vmsLiteMapSettings', state.mapSettings);
      try {
        await api('/api/map/positions', {
          method: 'POST',
          headers: { 'Content-Type': 'application/json' },
          body: JSON.stringify(mapPayload())
        });
        return true;
      } catch (err) {
        return false;
      }
    }

    function mapPosition(device, index) {
      const saved = state.mapPositions[device.deviceId];
      if (saved && Number.isFinite(Number(saved.x)) && Number.isFinite(Number(saved.y))) {
        return {
          x: Math.max(4, Math.min(96, Number(saved.x))),
          y: Math.max(7, Math.min(93, Number(saved.y)))
        };
      }
      const deviceIndex = Math.max(0, state.devices.findIndex(item => item.deviceId === device.deviceId), index);
      const count = Math.max(state.devices.length, 1);
      const cols = Math.ceil(Math.sqrt(count));
      const rows = Math.ceil(count / cols);
      const col = deviceIndex % cols;
      const row = Math.floor(deviceIndex / cols);
      return {
        x: cols === 1 ? 50 : 12 + col * (76 / Math.max(cols - 1, 1)),
        y: rows === 1 ? 50 : 16 + row * (68 / Math.max(rows - 1, 1))
      };
    }

    function mapFocusDevice() {
      return state.devices.find(device => device.deviceId === state.mapFocus) || null;
    }

    function clampMapPan() {
      const stage = $('mapStage');
      if (!stage) return;
      const settings = state.mapSettings;
      const zoom = settings.zoom;
      const minX = stage.clientWidth * (1 - zoom);
      const minY = stage.clientHeight * (1 - zoom);
      settings.panX = Math.max(minX, Math.min(0, Number(settings.panX) || 0));
      settings.panY = Math.max(minY, Math.min(0, Number(settings.panY) || 0));
    }

    function updateMapCanvas() {
      const canvas = $('mapCanvas');
      const stage = $('mapStage');
      if (!canvas || !stage) return;
      state.mapSettings = normalizeMapSettings(state.mapSettings);
      clampMapPan();
      const settings = state.mapSettings;
      canvas.style.transform = `translate(${settings.panX}px, ${settings.panY}px) scale(${settings.zoom})`;
      canvas.classList.toggle('no-grid', !settings.showGrid);
      canvas.classList.toggle('has-image', Boolean(settings.imageUrl));
      if (settings.imageUrl) {
        canvas.style.setProperty('--map-image', `url("${settings.imageUrl.replace(/"/g, '%22')}")`);
        canvas.style.setProperty('--map-image-opacity', String(settings.imageOpacity / 100));
      } else {
        canvas.style.removeProperty('--map-image');
        canvas.style.removeProperty('--map-image-opacity');
      }
      const readout = $('mapZoomReadout');
      if (readout) readout.textContent = `${Math.round(settings.zoom * 100)}%`;
    }

    function setMapZoom(nextZoom, focusX, focusY) {
      const stage = $('mapStage');
      const current = Math.max(1, Math.min(2.5, Number(state.mapSettings.zoom) || 1));
      const next = Math.max(1, Math.min(2.5, Number(nextZoom) || current));
      if (stage && Math.abs(next - current) > .001) {
        const rect = stage.getBoundingClientRect();
        const focalX = Number.isFinite(focusX) ? focusX : rect.width / 2;
        const focalY = Number.isFinite(focusY) ? focusY : rect.height / 2;
        const ratio = next / current;
        state.mapSettings.panX = focalX - (focalX - state.mapSettings.panX) * ratio;
        state.mapSettings.panY = focalY - (focalY - state.mapSettings.panY) * ratio;
      }
      state.mapSettings.zoom = next;
      updateMapCanvas();
      saveMapSettingsLocal();
    }

    function resetMapView() {
      state.mapSettings.zoom = 1;
      state.mapSettings.panX = 0;
      state.mapSettings.panY = 0;
      updateMapCanvas();
      saveMapSettingsLocal();
    }

    function centerMapOnDevice(device) {
      const stage = $('mapStage');
      if (!stage || !device) return;
      const index = state.devices.findIndex(item => item.deviceId === device.deviceId);
      const pos = mapPosition(device, Math.max(index, 0));
      const zoom = state.mapSettings.zoom || 1;
      state.mapSettings.panX = stage.clientWidth / 2 - (pos.x / 100) * stage.clientWidth * zoom;
      state.mapSettings.panY = stage.clientHeight / 2 - (pos.y / 100) * stage.clientHeight * zoom;
      updateMapCanvas();
      saveMapSettingsLocal();
    }

    function autoLayoutMap(devices = state.devices) {
      const count = Math.max(devices.length, 1);
      const cols = Math.ceil(Math.sqrt(count));
      const rows = Math.ceil(count / cols);
      devices.forEach((device, index) => {
        const col = index % cols;
        const row = Math.floor(index / cols);
        state.mapPositions[device.deviceId] = {
          x: cols === 1 ? 50 : 12 + col * (76 / Math.max(cols - 1, 1)),
          y: rows === 1 ? 50 : 16 + row * (68 / Math.max(rows - 1, 1))
        };
      });
      saveMapPositions();
    }

    function moveMapPoint(id, event) {
      const stage = $('mapStage');
      const rect = stage.getBoundingClientRect();
      const zoom = state.mapSettings.zoom || 1;
      const x = Math.max(4, Math.min(96, ((event.clientX - rect.left - state.mapSettings.panX) / (rect.width * zoom)) * 100));
      const y = Math.max(7, Math.min(93, ((event.clientY - rect.top - state.mapSettings.panY) / (rect.height * zoom)) * 100));
      state.mapPositions[id] = { x: Number(x.toFixed(2)), y: Number(y.toFixed(2)) };
      const point = [...stage.querySelectorAll('[data-map-device]')].find(item => item.dataset.mapDevice === id);
      if (point) {
        point.style.left = `${state.mapPositions[id].x}%`;
        point.style.top = `${state.mapPositions[id].y}%`;
      }
    }

    function renderMapStats() {
      const total = state.devices.length;
      const online = state.devices.filter(device => device.status).length;
      const streaming = state.devices.filter(device => streamForDevice(device.deviceId)).length;
      const offline = Math.max(0, total - online);
      const stats = [
        ['all', '设备总数', total, ''],
        ['online', '在线设备', online, 'online'],
        ['streaming', '直播中', streaming, 'streaming'],
        ['offline', '离线设备', offline, 'offline']
      ];
      $('mapStats').innerHTML = stats.map(([key, label, value, className]) => `<button class="map-stat ${className} ${state.mapQuickFilter === key ? 'active' : ''}" data-map-filter="${key}" type="button"><span>${label}</span><b>${value}</b></button>`).join('');
    }

    function renderMap() {
      state.mapSettings = normalizeMapSettings(state.mapSettings);
      const devices = filteredMapDevices();
      const total = state.devices.length;
      $('mapDeviceTotal').textContent = `${devices.length} / ${total} 台`;
      renderMapStats();
      const focused = devices.find(device => device.deviceId === state.mapFocus) || null;
      const focusStream = focused ? streamForDevice(focused.deviceId) : null;
      const focusPos = focused ? mapPosition(focused, devices.findIndex(device => device.deviceId === focused.deviceId)) : null;
      const points = devices.map((device, index) => {
        const pos = mapPosition(device, index);
        const stream = streamForDevice(device.deviceId);
        return `<div class="map-point ${device.status ? 'online' : ''} ${stream ? 'streaming' : ''} ${state.mapFocus === device.deviceId ? 'active' : ''}" data-map-device="${attr(device.deviceId)}" style="left:${pos.x}%;top:${pos.y}%">
          <strong>${esc(device.name || device.deviceId)}</strong><span>${esc(device.ip || sourceUrlOf(device) || '未配置')}</span>
          <div class="point-meta"><span>${esc(protocolOf(device).toUpperCase())}</span><span class="point-state">${stream ? '直播中' : (device.status ? '在线' : '离线')}</span></div>
        </div>`;
      }).join('');
      $('mapStage').classList.toggle('empty-map', !devices.length);
      $('mapStage').innerHTML = `
        <div class="map-canvas" id="mapCanvas">
          ${points}
          ${devices.length ? '' : '<div class="map-empty-message">当前筛选条件下暂无设备</div>'}
          <div class="map-grid-label">${esc(state.mapSettings.title)}</div>
        </div>
        <div class="map-legend"><strong>${esc(state.mapSettings.title)}</strong><span><i class="ok"></i>在线</span><span><i class="live"></i>直播</span><span><i></i>离线</span></div>
        <div class="map-controls">
          <button class="map-icon-btn" data-map-view="zoom-in" type="button" title="放大地图" aria-label="放大地图">+</button>
          <button class="map-icon-btn" data-map-view="zoom-out" type="button" title="缩小地图" aria-label="缩小地图">−</button>
          <div class="map-zoom-readout" id="mapZoomReadout">100%</div>
          <button class="map-icon-btn" data-map-view="reset-view" type="button" title="复位视图" aria-label="复位视图">⌖</button>
          <button class="map-icon-btn" data-map-view="fullscreen" type="button" title="全屏显示" aria-label="全屏显示">⛶</button>
        </div>
        ${focused ? `<div class="map-focus-panel">
          <h3>${esc(focused.name || focused.deviceId)}</h3>
          <p>编号：${esc(focused.deviceId)}</p>
          <p>协议：${esc(protocolOf(focused).toUpperCase())} · ${focused.status ? '在线' : '离线'}${focusStream ? ' · 直播中' : ''}</p>
          <p>位置：${focusPos ? `${focusPos.x.toFixed(1)}%, ${focusPos.y.toFixed(1)}%` : '-'}</p>
          <p>${esc(sourceUrlOf(focused) || focused.ip || '-')}</p>
          <div class="actions">
            <button class="btn blue" data-map-action="play" data-id="${attr(focused.deviceId)}" ${canPlayDevice(focused) ? '' : 'disabled'}>${focusStream ? '预览' : '播放'}</button>
            <button class="btn" data-map-action="detail" data-id="${attr(focused.deviceId)}">详情</button>
          </div>
        </div>` : ''}`;
      updateMapCanvas();
      if (!devices.length) {
        $('mapTable').innerHTML = '<div class="empty">暂无设备</div>';
        return;
      }
      const rows = devices.map(device => `<tr>
        <td>${esc(device.name || device.deviceId)}</td>
        <td>${esc(device.deviceId)}</td>
        <td>${esc(protocolOf(device).toUpperCase())}</td>
        <td>${device.status ? '<span class="online">在线</span>' : '<span class="offline">离线</span>'}</td>
        <td>${streamForDevice(device.deviceId) ? '<span class="online">直播中</span>' : '<span class="offline">未直播</span>'}</td>
        <td>${(() => { const pos = mapPosition(device, devices.indexOf(device)); return `${pos.x.toFixed(1)}%, ${pos.y.toFixed(1)}%`; })()}</td>
        <td><div class="actions"><button class="btn" data-action="focus" data-id="${attr(device.deviceId)}">定位</button><button class="btn blue" data-action="play" data-id="${attr(device.deviceId)}" ${canPlayDevice(device) ? '' : 'disabled'}>${streamForDevice(device.deviceId) ? '预览' : '播放'}</button></div></td>
      </tr>`).join('');
      $('mapTable').innerHTML = `<table><thead><tr><th>名称</th><th>编号</th><th>协议</th><th>状态</th><th>直播</th><th>坐标</th><th>操作</th></tr></thead><tbody>${rows}</tbody></table>`;
    }

    function fillMapSettingsForm() {
      state.mapSettings = normalizeMapSettings(state.mapSettings);
      $('mapTitleInput').value = state.mapSettings.title;
      $('mapImageInput').value = state.mapSettings.imageUrl;
      $('mapImageOpacity').value = String(state.mapSettings.imageOpacity);
      $('mapImageOpacityValue').textContent = `${state.mapSettings.imageOpacity}%`;
      $('mapShowGrid').value = state.mapSettings.showGrid ? '1' : '0';
    }

    async function applyMapSettings() {
      const rawImageUrl = $('mapImageInput').value.trim();
      const imageUrl = normalizeMapImageUrl(rawImageUrl);
      if (rawImageUrl && !imageUrl) {
        show('底图地址仅支持 HTTP 或 HTTPS 图片链接');
        return;
      }
      state.mapSettings = normalizeMapSettings({
        ...state.mapSettings,
        title: $('mapTitleInput').value,
        imageUrl,
        imageOpacity: $('mapImageOpacity').value,
        showGrid: $('mapShowGrid').value === '1'
      });
      renderMap();
      const remoteSaved = await saveMapPositions();
      closeModal('mapSettingsModal');
      show(remoteSaved ? '地图设置已保存' : '地图设置已保存到本机浏览器，服务端暂不可写');
    }

    async function toggleMapFullscreen() {
      const stage = $('mapStage');
      if (!stage) return;
      try {
        if (document.fullscreenElement) {
          await document.exitFullscreen();
        } else if (stage.requestFullscreen) {
          await stage.requestFullscreen();
        }
      } catch (err) {
        show('当前浏览器不支持全屏地图');
      }
    }

    function analysisTypeLabel(type) {
      const labels = {
        person: '人员布控', vehicle: '车辆布控', intrusion: '周界布控',
        'line-crossing': '绊线计数', parking: '违停检测', 'smoke-fire': '烟火检测', face: '人脸布控'
      };
      return labels[type] || type || '自定义分析';
    }

    function analysisEventStatus(event) {
      return event?.status === 'recovered' || Number(event?.recoveryTime) > 0 || Boolean(event?.recoverySnapshotUrl)
        ? 'recovered'
        : 'triggered';
    }

    function analysisScaleBoxValue(value, axis, basis, normalized) {
      const num = Number(value);
      if (!Number.isFinite(num)) return null;
      if (normalized) {
        return Math.abs(num) <= 1 ? num * 100 : num;
      }
      const scale = Number(basis) > 0 ? Number(basis) : axis === 'x' ? 1000 : 563;
      return Math.abs(num) <= 1 ? num * 100 : num / scale * 100;
    }

    function analysisEventBoxes(event) {
      const rawBoxes = Array.isArray(event?.boxes)
        ? event.boxes
        : Array.isArray(event?.detections)
          ? event.detections
          : Array.isArray(event?.objects)
            ? event.objects
            : [];
      const frameWidth = Number(event?.frameWidth || event?.videoWidth || event?.sourceWidth || event?.width) || 0;
      const frameHeight = Number(event?.frameHeight || event?.videoHeight || event?.sourceHeight || event?.height) || 0;
      return rawBoxes.map((box, index) => {
        const raw = Array.isArray(box) ? { x: box[0], y: box[1], width: box[2], height: box[3] } : (box && typeof box === 'object' ? box : {});
        let x = raw.x ?? raw.left ?? raw.x1;
        let y = raw.y ?? raw.top ?? raw.y1;
        let width = raw.width ?? raw.w;
        let height = raw.height ?? raw.h;
        if (raw.x1 !== undefined && raw.x2 !== undefined) {
          x = raw.x1;
          width = raw.x2 - raw.x1;
        }
        if (raw.y1 !== undefined && raw.y2 !== undefined) {
          y = raw.y1;
          height = raw.y2 - raw.y1;
        }
        if (width === undefined && raw.x2 !== undefined && x !== undefined) {
          width = raw.x2 - x;
        }
        if (height === undefined && raw.y2 !== undefined && y !== undefined) {
          height = raw.y2 - y;
        }
        if (x === undefined || y === undefined || width === undefined || height === undefined) return null;
        const normalized = raw.normalized === true || raw.normalized === 1 || raw.percent === true || raw.unit === '%' || String(raw.unit || '').toLowerCase() === 'percent';
        const left = analysisScaleBoxValue(x, 'x', frameWidth, normalized);
        const top = analysisScaleBoxValue(y, 'y', frameHeight, normalized);
        const boxWidth = analysisScaleBoxValue(width, 'x', frameWidth, normalized);
        const boxHeight = analysisScaleBoxValue(height, 'y', frameHeight, normalized);
        if (![left, top, boxWidth, boxHeight].every(Number.isFinite)) return null;
        return {
          id: String(raw.id || raw.trackId || index).slice(0, 48),
          left: Math.max(0, Math.min(100, left)),
          top: Math.max(0, Math.min(100, top)),
          width: Math.max(1, Math.min(100, boxWidth)),
          height: Math.max(1, Math.min(100, boxHeight)),
          label: String(raw.label || raw.name || raw.type || analysisTypeLabel(event?.type) || '目标').slice(0, 32),
          score: Number(raw.score ?? raw.confidence ?? raw.probability ?? event?.confidence ?? 0) || 0
        };
      }).filter(Boolean);
    }

    function analysisEventImageCard(url, label, state, stateLabel) {
      const safeUrl = attr(url || '');
      const image = url
        ? `<a href="${safeUrl}" target="_blank" rel="noreferrer"><img src="${safeUrl}" alt="${attr(label)}" onerror="this.parentElement.classList.add('hidden');this.parentElement.nextElementSibling.classList.remove('hidden')"></a>`
        : '';
      const fallback = `<div class="analysis-event-media-empty ${url ? 'hidden' : ''}">未提供${esc(label)}</div>`;
      return `<section class="analysis-event-media-card"><div class="analysis-event-media-head"><b>${esc(label)}</b><span class="analysis-event-media-state ${state}">${esc(stateLabel)}</span></div>${image}${fallback}</section>`;
    }

    function analysisEventVideoCard(url, eventId) {
      const safeUrl = attr(url || '');
      const media = url
        ? `<video controls playsinline preload="metadata" src="${safeUrl}"></video>`
        : '<div class="analysis-event-media-empty">当前报警未生成录像取证</div>';
      const filename = `${String(eventId || 'alarm').replace(/[^a-zA-Z0-9_-]/g, '_')}-evidence.mp4`;
      const action = url
        ? `<span class="analysis-event-media-actions"><a class="link-text" href="${safeUrl}" target="_blank" rel="noreferrer">新窗口播放</a><a class="link-text" href="${safeUrl}" download="${attr(filename)}">下载视频</a></span>`
        : '<span class="offline">未提供</span>';
      return `<section class="analysis-event-media-card analysis-event-video"><div class="analysis-event-media-head"><b>视频记录</b>${action}</div>${media}</section>`;
    }

    function analysisEventHtml(event) {
      if (!event) return '<div class="empty">暂无可查看的报警记录</div>';
      const plan = state.intelligence.plans.find(item => item.id === event.planId);
      const device = state.devices.find(item => item.deviceId === event.deviceId);
      const acknowledgement = analysisEventAcknowledgement(event);
      const triggerSnapshotUrl = event.triggerSnapshotUrl || event.snapshotUrl || '';
      const recoverySnapshotUrl = event.recoverySnapshotUrl || '';
      const videoUrl = event.videoUrl || event.clipUrl || '';
      const boxes = analysisEventBoxes(event);
      const lifecycle = analysisEventStatus(event);
      const evidenceMode = analysisRuleModeForType(plan?.type || event.type);
      const lifecycleLabel = lifecycle === 'recovered'
        ? `已恢复${event.recoveryTime ? ` · ${fmtTime(event.recoveryTime)}` : ''}`
        : '触发中';
      const targets = boxes.length
        ? boxes.map(box => `${esc(box.label)}${box.score ? ` ${box.score}%` : ''}`).join('、')
        : '未提供检测目标';
      const targetSnapshotUrl = event.triggerCropUrl || triggerSnapshotUrl;
      const snapshots = evidenceMode === 'target' || evidenceMode === 'tripwire'
        ? analysisEventImageCard(targetSnapshotUrl, evidenceMode === 'tripwire' ? '经过图片' : '目标缩略图', '', '检测目标')
        : [
            analysisEventImageCard(triggerSnapshotUrl, '触发图', '', '触发时'),
            analysisEventImageCard(recoverySnapshotUrl, '恢复图', lifecycle === 'recovered' ? 'recovered' : '', lifecycle === 'recovered' ? '已恢复' : '未恢复')
          ].join('');
      const planParameters = plan
        ? evidenceMode === 'target'
          ? `${esc(analysisTypeLabel(plan.type))} · 置信度 >= ${Number(plan.confidence) || 0}% · 目标图片 ${plan.referenceImages?.length || 0} 张`
          : evidenceMode === 'tripwire'
            ? `${esc(analysisTypeLabel(plan.type))} · 置信度 >= ${Number(plan.confidence) || 0}% · 绊线计数 ${event.tripwireCount ?? plan.tripwireCount ?? 0}`
            : `${esc(analysisTypeLabel(plan.type))} · 置信度 >= ${Number(plan.confidence) || 0}% · 区域重合率 >= ${Number(plan.regionOverlap) || 0}%`
        : '未关联布控方案';
      const statusMarkup = `<span class="analysis-status ${lifecycle === 'recovered' ? 'armed' : 'alert'}">${lifecycleLabel}</span>`;
      const confirmation = acknowledgement ? `已确认 · ${fmtTime(acknowledgement.time)}` : '待确认';
      const roiEvidence = evidenceMode === 'target'
        ? '无 ROI · 目标图片布控'
        : evidenceMode === 'tripwire'
        ? `绊线 ${plan?.tripwire?.length === 2 ? '已配置' : '未配置'} · 当前计数 ${event.tripwireCount ?? plan?.tripwireCount ?? 0}`
        : `${plan?.roi?.length >= 3 ? `${plan.roi.length} 点 ROI` : '未绑定 ROI'} · 前 ${plan?.preSeconds ?? 0}s / 后 ${plan?.postSeconds ?? 0}s`;
      return `<div class="analysis-event-detail"><section class="analysis-event-section"><h3 class="analysis-event-section-title">基本信息</h3><div class="analysis-event-info-grid"><div class="analysis-event-info-item"><span>事件编号</span><b>${esc(event.id || '-')}</b></div><div class="analysis-event-info-item"><span>触发时间</span><b>${fmtTime(event.time)}</b></div><div class="analysis-event-info-item"><span>事件类型</span><b>${esc(analysisTypeLabel(event.type))}</b></div><div class="analysis-event-info-item"><span>处理状态</span><b>${statusMarkup}</b></div><div class="analysis-event-info-item"><span>确认状态</span><b>${confirmation}</b></div><div class="analysis-event-info-item"><span>恢复时间</span><b>${event.recoveryTime ? fmtTime(event.recoveryTime) : '未恢复'}</b></div><div class="analysis-event-info-item"><span>相机设备</span><b>${esc(device?.name || event.deviceId || '-')}</b></div><div class="analysis-event-info-item"><span>布控方案</span><b>${esc(plan?.name || event.planId || '-')}</b></div></div></section><section class="analysis-event-section"><h3 class="analysis-event-section-title">检测与取证</h3><div class="analysis-event-summary"><b>事件内容：</b><span class="analysis-type">${esc(analysisTypeLabel(event.type))}</span> ${esc(event.description || '-')} · ${esc(event.level || '-')} · ${Number(event.confidence) || 0}%</div><div class="analysis-event-summary"><b>检测目标：</b>${boxes.length} 个 · ${targets}<br><b>算法参数：</b>${planParameters}<br><b>ROI / 取证：</b>${roiEvidence}</div></section><section class="analysis-event-section"><h3 class="analysis-event-section-title">事件图片记录</h3><div class="analysis-event-snapshots">${snapshots}</div></section><section class="analysis-event-section"><h3 class="analysis-event-section-title">视频记录</h3>${analysisEventVideoCard(videoUrl, event.id)}</section><section class="analysis-event-section"><h3 class="analysis-event-section-title">证据链</h3><div class="event-evidence"><div>当前：<span class="evidence-hash" title="${attr(event.chainHash || '')}">${esc(event.chainHash || '-')}</span></div><div>前序：<span class="evidence-hash" title="${attr(event.prevHash || '')}">${esc(event.prevHash || '链起点')}</span></div><div style="margin-top:7px;color:#70808e;font-size:12px">来源：${esc(event.source || '-')} · SHA-256 不可篡改链</div></div></section></div>`;
    }

    function analysisRecordTypeOptions() {
      const known = [
        ['', '全部事件'],
        ['person', '人员布控'],
        ['vehicle', '车辆布控'],
        ['intrusion', '周界布控'],
        ['line-crossing', '绊线计数'],
        ['parking', '违停检测'],
        ['smoke-fire', '烟火检测'],
        ['face', '人脸布控']
      ];
      const knownValues = new Set(known.map(item => item[0]));
      const extras = Array.from(new Set(state.intelligenceEvents.map(event => event.type).filter(type => type && !knownValues.has(type)))).sort();
      return known.concat(extras.map(type => [type, analysisTypeLabel(type)]));
    }

    function analysisEventRecordStatusOptions() {
      return [
        ['', '全部状态'],
        ['triggered', '触发中'],
        ['recovered', '已恢复']
      ];
    }

    function analysisEventRecordLevelOptions() {
      return [
        ['', '全部级别'],
        ['紧急', '紧急'],
        ['重要', '重要'],
        ['提示', '提示']
      ];
    }

    function normalizeIntelligence(value) {
      const raw = value && typeof value === 'object' ? value : {};
      const toBoolean = input => input === true || input === 1 || input === '1' || input === 'true';
      const bounded = (input, fallback, min, max) => Math.max(min, Math.min(max, Number(input) || fallback));
      const pipelineTypes = new Set(['person', 'vehicle', 'intrusion', 'line-crossing', 'parking', 'smoke-fire', 'face']);
      const pipelineKinds = new Set(['input', 'detector', 'tracker', 'rule', 'output']);
      const roi = input => Array.isArray(input) ? input.slice(0, 32).map(point => ({
        x: Math.round(bounded(point?.x ?? point?.[0], 0, 0, 1000)),
        y: Math.round(bounded(point?.y ?? point?.[1], 0, 0, 563))
      })) : [];
      const acknowledgements = raw.acknowledgements && typeof raw.acknowledgements === 'object'
        ? Object.fromEntries(Object.entries(raw.acknowledgements).slice(-500).map(([id, item]) => [String(id).slice(0, 96), {
          time: Math.max(0, Number(item?.time) || 0), user: String(item?.user || 'guest').slice(0, 64)
        }])) : {};
      const pipelines = Array.isArray(raw.pipelines) ? raw.pipelines.slice(0, 24).map((pipeline, pipelineIndex) => {
        const pipelineType = pipelineTypes.has(String(pipeline?.type || '')) ? String(pipeline.type) : 'person';
        const nodes = Array.isArray(pipeline?.nodes) ? pipeline.nodes.slice(0, 32).map((node, nodeIndex) => {
          const kind = pipelineKinds.has(String(node?.kind || '')) ? String(node.kind) : 'detector';
          const type = pipelineTypes.has(String(node?.type || '')) ? String(node.type) : pipelineType;
          return {
            id: String(node?.id || `node-${nodeIndex + 1}`).slice(0, 64),
            name: String(node?.name || `${kind} 节点 ${nodeIndex + 1}`).slice(0, 48),
            kind,
            type,
            modelDir: String(node?.modelDir || '').slice(0, 256),
            x: Math.round(bounded(node?.x, 8 + (nodeIndex % 4) * 20, 0, 82)),
            y: Math.round(bounded(node?.y, 12 + Math.floor(nodeIndex / 4) * 20, 0, 84))
          };
        }) : [];
        const nodeIds = new Set(nodes.map(node => node.id));
        const edges = Array.isArray(pipeline?.edges) ? pipeline.edges.slice(0, 64).map(edge => ({
          from: String(edge?.from || '').slice(0, 64), to: String(edge?.to || '').slice(0, 64)
        })).filter(edge => edge.from && edge.to && edge.from !== edge.to && nodeIds.has(edge.from) && nodeIds.has(edge.to)) : [];
        return {
          id: String(pipeline?.id || `pipeline-${pipelineIndex + 1}`).slice(0, 64),
          name: String(pipeline?.name || `智能 Pipeline ${pipelineIndex + 1}`).slice(0, 64),
          type: pipelineType,
          enabled: toBoolean(pipeline?.enabled),
          nodes,
          edges
        };
      }) : [];
      const plans = Array.isArray(raw.plans) ? raw.plans.slice(0, 64).map((plan, index) => ({
        id: String(plan?.id || `plan-${index + 1}`).slice(0, 64),
        name: String(plan?.name || `布控计划 ${index + 1}`).slice(0, 64),
        deviceId: String(plan?.deviceId || '').slice(0, 64),
        type: String(plan?.type || 'person').slice(0, 32),
        pipelineId: String(plan?.pipelineId || '').slice(0, 64),
        zone: String(plan?.zone || '').slice(0, 64),
        targetTypes: Array.isArray(plan?.targetTypes) ? plan.targetTypes.filter(item => ['person', 'vehicle'].includes(item)).slice(0, 2) : [plan?.type === 'vehicle' ? 'vehicle' : 'person'],
        confidence: bounded(plan?.confidence, 70, 1, 100),
        regionOverlap: bounded(plan?.regionOverlap, 20, 1, 100),
        trackingFrames: Math.round(bounded(plan?.trackingFrames, 15, 0, 300)),
        cooldownSeconds: Math.round(bounded(plan?.cooldownSeconds, 30, 0, 3600)),
        enableWhitelist: toBoolean(plan?.enableWhitelist),
        whitelistThreshold: bounded(plan?.whitelistThreshold, 85, 1, 100),
        roi: String(plan?.type || 'person') === 'intrusion' ? roi(plan?.roi) : [],
        tripwire: String(plan?.type || 'person') === 'line-crossing' ? roi(plan?.tripwire).slice(0, 2) : [],
        tripwireCount: Math.round(bounded(plan?.tripwireCount, 0, -1000000, 1000000)),
        referenceImages: Array.isArray(plan?.referenceImages) ? plan.referenceImages
          .filter(item => typeof item === 'string' && /^data:image\/(?:jpeg|png|webp);base64,/.test(item))
          .slice(0, 3).map(item => item.slice(0, 160000)) : [],
        recordEnabled: plan?.recordEnabled === undefined ? true : toBoolean(plan?.recordEnabled),
        maxRecordSeconds: Math.round(bounded(plan?.maxRecordSeconds, 60, 1, 1800)),
        preSeconds: Math.round(bounded(plan?.preSeconds, 0, 0, 300)),
        postSeconds: Math.round(bounded(plan?.postSeconds, 0, 0, 300)),
        armed: toBoolean(plan?.armed),
        running: toBoolean(plan?.running),
        updatedAt: Math.max(0, Number(plan?.updatedAt) || 0)
      })) : [];
      return {
        enabled: toBoolean(raw.enabled),
        runtimePath: String(raw.runtimePath || './build/vms-videopipe').slice(0, 256),
        modelRoot: String(raw.modelRoot || '').slice(0, 256),
        callbackToken: String(raw.callbackToken || '').slice(0, 128),
        pipelines,
        plans,
        acknowledgements
      };
    }

    const pipelineNodeKindLabels = {
      input: '视频输入', detector: '智能检测', tracker: '目标跟踪', rule: '规则引擎', output: '事件输出'
    };

    function pipelineTypeOptions(selected = '') {
      return ['person', 'vehicle', 'intrusion', 'line-crossing', 'parking', 'smoke-fire', 'face']
        .map(type => `<option value="${type}" ${type === selected ? 'selected' : ''}>${esc(analysisTypeLabel(type))}</option>`).join('');
    }

    function pipelineKindOptions(selected = '') {
      return Object.entries(pipelineNodeKindLabels)
        .map(([kind, label]) => `<option value="${kind}" ${kind === selected ? 'selected' : ''}>${esc(label)}</option>`).join('');
    }

    function currentPipeline() {
      return state.intelligence.pipelines.find(pipeline => pipeline.id === pipelineEditor.pipelineId) || null;
    }

    function currentPipelineNode(pipeline = currentPipeline()) {
      return pipeline?.nodes.find(node => node.id === pipelineEditor.nodeId) || null;
    }

    function openPipelineEditor(pipelineId) {
      const pipeline = state.intelligence.pipelines.find(item => item.id === pipelineId);
      if (!pipeline) return;
      pipelineEditor = { pipelineId: pipeline.id, nodeId: pipeline.nodes[0]?.id || '', dragging: null };
      renderPipelineConfiguration();
      $('pipelineEditorTitle').textContent = `· ${pipeline.name}`;
      $('pipelineEditorContent').classList.add('show');
      openModal('pipelineEditorModal');
    }

    function closePipelineEditor() {
      $('pipelineEditorContent').classList.remove('show');
      closeModal('pipelineEditorModal');
    }

    function createPipelineNode(kind, type, index) {
      const labels = { input: '视频输入', detector: `${analysisTypeLabel(type)}检测`, tracker: '目标跟踪', rule: '告警规则', output: '事件输出' };
      const columns = [5, 24, 43, 62, 78];
      return {
        id: `node-${Date.now()}-${Math.random().toString(36).slice(2, 7)}`,
        name: labels[kind] || '处理节点',
        kind,
        type,
        modelDir: kind === 'detector' ? `/opt/vp_data/models/${type}` : '',
        x: columns[Math.min(index, columns.length - 1)],
        y: 42
      };
    }

    function createPipeline(type = 'person') {
      const kinds = ['input', 'detector', 'tracker', 'rule', 'output'];
      const nodes = kinds.map((kind, index) => createPipelineNode(kind, type, index));
      return {
        id: `pipeline-${Date.now()}-${Math.random().toString(36).slice(2, 7)}`,
        name: `${analysisTypeLabel(type)} Pipeline`,
        type,
        enabled: true,
        nodes,
        edges: nodes.slice(1).map((node, index) => ({ from: nodes[index].id, to: node.id }))
      };
    }

    function removePipeline(pipelineId) {
      const pipeline = state.intelligence.pipelines.find(item => item.id === pipelineId);
      if (!pipeline) return;
      state.intelligence.pipelines = state.intelligence.pipelines.filter(item => item.id !== pipelineId);
      state.intelligence.plans = state.intelligence.plans.map(plan => plan.pipelineId === pipelineId ? { ...plan, pipelineId: '' } : plan);
      pipelineEditor = { pipelineId: '', nodeId: '', dragging: null };
      renderPipelineConfiguration();
    }

    function renderPipelineTable() {
      const pipelines = state.intelligence.pipelines;
      $('pipelineTotal').textContent = `${pipelines.length} 条`;
      if (!pipelines.length) {
        $('pipelineTable').innerHTML = '<div class="empty">暂无 Pipeline，请新建后配置节点和模型目录</div>';
        return;
      }
      $('pipelineTable').innerHTML = `<table><thead><tr><th>Pipeline 名称</th><th>适用算法</th><th>状态</th><th>节点数</th><th>模型节点</th><th>操作</th></tr></thead><tbody>${pipelines.map(pipeline => {
        const modelNodes = pipeline.nodes.filter(node => node.modelDir).length;
        return `<tr class="${pipeline.id === pipelineEditor.pipelineId ? 'active-row' : ''}"><td>${esc(pipeline.name)}</td><td><span class="analysis-type">${esc(analysisTypeLabel(pipeline.type))}</span></td><td><span class="analysis-status ${pipeline.enabled ? 'armed' : ''}">${pipeline.enabled ? '已启用' : '已停用'}</span></td><td>${pipeline.nodes.length}</td><td>${modelNodes}</td><td><div class="actions"><button class="btn" data-pipeline-manage="edit" data-id="${attr(pipeline.id)}" type="button">编辑</button><button class="btn red" data-pipeline-manage="delete" data-id="${attr(pipeline.id)}" type="button">删除</button></div></td></tr>`;
      }).join('')}</tbody></table>`;
    }

    function syncPipelineSettings() {
      const pipeline = currentPipeline();
      const node = currentPipelineNode(pipeline);
      $('pipelineState').textContent = pipeline ? (pipeline.enabled ? '已启用' : '已停用') : '未配置';
      $('pipelineState').className = `analysis-status ${pipeline?.enabled ? 'armed' : ''}`;
      $('pipelineName').disabled = !pipeline;
      $('pipelineType').disabled = !pipeline;
      $('pipelineEnabled').disabled = !pipeline;
      $('pipelineDelete').disabled = !pipeline;
      $('pipelineName').value = pipeline?.name || '';
      $('pipelineType').innerHTML = pipelineTypeOptions(pipeline?.type || 'person');
      $('pipelineEnabled').value = pipeline?.enabled ? '1' : '0';
      ['pipelineNodeName', 'pipelineNodeKind', 'pipelineNodeType', 'pipelineNodeModelDir', 'pipelineNodeDelete'].forEach(id => { $(id).disabled = !node; });
      $('pipelineNodeName').value = node?.name || '';
      $('pipelineNodeKind').innerHTML = pipelineKindOptions(node?.kind || 'detector');
      $('pipelineNodeType').innerHTML = pipelineTypeOptions(node?.type || pipeline?.type || 'person');
      $('pipelineNodeModelDir').value = node?.modelDir || '';
    }

    function pipelineFlowMarkup(pipeline) {
      const nodes = new Map(pipeline.nodes.map(node => [node.id, node]));
      const paths = pipeline.edges.map(edge => {
        const from = nodes.get(edge.from);
        const to = nodes.get(edge.to);
        if (!from || !to) return '';
        const x1 = Math.min(96, from.x + 16);
        const y1 = Math.min(96, from.y + 8);
        const x2 = to.x;
        const y2 = Math.min(96, to.y + 8);
        const bend = Math.max(4, Math.abs(x2 - x1) / 2);
        return `<path d="M ${x1} ${y1} C ${x1 + bend} ${y1}, ${x2 - bend} ${y2}, ${x2} ${y2}"></path>`;
      }).join('');
      return `<svg class="pipeline-flow" id="pipelineFlow" viewBox="0 0 100 100" preserveAspectRatio="none" aria-hidden="true"><defs><marker id="pipelineArrow" markerWidth="4" markerHeight="4" refX="3.5" refY="2" orient="auto"><path d="M0,0 L4,2 L0,4 z" fill="#79a9c3"></path></marker></defs>${paths}</svg>`;
    }

    function refreshPipelineFlow() {
      const pipeline = currentPipeline();
      const flow = $('pipelineFlow');
      if (pipeline && flow) flow.outerHTML = pipelineFlowMarkup(pipeline);
    }

    function renderPipelineCanvas() {
      const target = $('pipelineCanvas');
      const pipeline = currentPipeline();
      if (!pipeline) {
        target.innerHTML = '<div class="pipeline-empty">新建 Pipeline 后，可从上方添加或拖动节点配置数据流。</div>';
        return;
      }
      const nodes = pipeline.nodes.map(node => `<button class="pipeline-node ${node.id === pipelineEditor.nodeId ? 'selected' : ''}" data-pipeline-node-id="${attr(node.id)}" type="button" style="left:${node.x}%;top:${node.y}%"><span class="pipeline-node-kind">${esc(pipelineNodeKindLabels[node.kind] || node.kind)}</span><b>${esc(node.name)}</b><small>${esc(analysisTypeLabel(node.type))}${node.modelDir ? ` · ${esc(node.modelDir)}` : ''}</small></button>`).join('');
      target.innerHTML = `${pipelineFlowMarkup(pipeline)}${nodes || '<div class="pipeline-empty">请从上方添加节点。</div>'}`;
    }

    function renderPipelineConfiguration() {
      state.intelligence = normalizeIntelligence(state.intelligence);
      const pipelines = state.intelligence.pipelines;
      if (!pipelines.some(pipeline => pipeline.id === pipelineEditor.pipelineId)) {
        pipelineEditor.pipelineId = pipelines[0]?.id || '';
        pipelineEditor.nodeId = pipelines[0]?.nodes[0]?.id || '';
      }
      const select = $('pipelineSelect');
      select.innerHTML = pipelines.length ? pipelines.map(pipeline => `<option value="${attr(pipeline.id)}">${esc(pipeline.name)} · ${esc(analysisTypeLabel(pipeline.type))}${pipeline.enabled ? '' : ' · 已停用'}</option>`).join('') : '<option value="">暂无 Pipeline</option>';
      select.value = pipelineEditor.pipelineId;
      $('pipelineEditorTitle').textContent = currentPipeline() ? `· ${currentPipeline().name}` : '';
      syncPipelineSettings();
      renderPipelineTable();
      renderPipelineCanvas();
    }

    function analysisPlanPipeline(pipelineId) {
      return state.intelligence.pipelines.find(pipeline => pipeline.id === pipelineId) || null;
    }

    function planUsesActivePipeline(plan) {
      const pipeline = analysisPlanPipeline(plan?.pipelineId);
      return Boolean(pipeline && pipeline.enabled && pipeline.type === plan?.type);
    }

    function syncAnalysisPlanPipeline() {
      const pipeline = analysisPlanPipeline($('analysisPlanPipeline').value);
      $('analysisPlanType').value = pipeline?.type || 'person';
      syncAnalysisRuleFields();
    }

    function analysisRuleModeForType(type) {
      if (['person', 'face', 'vehicle'].includes(type)) return 'target';
      if (type === 'line-crossing') return 'tripwire';
      return 'perimeter';
    }

    function analysisRuleMode(type = $('analysisPlanType').value) {
      return analysisRuleModeForType(type);
    }

    function syncAnalysisRuleFields() {
      const mode = analysisRuleMode();
      document.querySelectorAll('.analysis-target-rule').forEach(item => item.classList.toggle('hidden', mode !== 'target'));
      document.querySelectorAll('.analysis-perimeter-rule').forEach(item => item.classList.toggle('hidden', mode !== 'perimeter'));
      document.querySelectorAll('.analysis-tripwire-rule').forEach(item => item.classList.toggle('hidden', mode !== 'tripwire'));
      document.querySelectorAll('.analysis-spatial-rule').forEach(item => item.classList.toggle('hidden', mode === 'target'));
      document.querySelectorAll('.analysis-evidence-video-rule').forEach(item => item.classList.toggle('hidden', mode === 'target'));
      if (mode === 'target') {
        $('analysisTargetPerson').checked = ['person', 'face'].includes($('analysisPlanType').value);
        $('analysisTargetVehicle').checked = $('analysisPlanType').value === 'vehicle';
      }
      renderAnalysisReferences();
      renderAnalysisRoi();
      renderAnalysisTripwire();
    }

    function renderAnalysisReferences() {
      const target = $('analysisReferenceGallery');
      if (!target) return;
      const images = analysisPlanEditor.referenceImages || [];
      target.innerHTML = images.length
        ? images.map((src, index) => `<figure class="analysis-reference-item"><img src="${attr(src)}" alt="目标图片 ${index + 1}"><button data-analysis-reference-remove="${index}" type="button" title="删除图片">×</button></figure>`).join('')
        : '<span class="notice">请添加 1-3 张目标图片</span>';
    }

    async function compressAnalysisReference(file) {
      const bitmap = await createImageBitmap(file);
      const scale = Math.min(1, 256 / Math.max(bitmap.width, bitmap.height));
      const canvas = document.createElement('canvas');
      canvas.width = Math.max(1, Math.round(bitmap.width * scale));
      canvas.height = Math.max(1, Math.round(bitmap.height * scale));
      canvas.getContext('2d').drawImage(bitmap, 0, 0, canvas.width, canvas.height);
      bitmap.close();
      return canvas.toDataURL('image/webp', .68);
    }

    function fillAnalysisPlanPipelines(selectedId = '') {
      const pipelines = state.intelligence.pipelines.filter(pipeline => pipeline.enabled);
      const select = $('analysisPlanPipeline');
      const selectedPipelineId = pipelines.some(pipeline => pipeline.id === selectedId)
        ? selectedId
        : (pipelines[0]?.id || '');
      select.disabled = !pipelines.length;
      select.innerHTML = pipelines.length
        ? pipelines.map(pipeline => `<option value="${attr(pipeline.id)}">${esc(pipeline.name)} · ${esc(analysisTypeLabel(pipeline.type))}</option>`).join('')
        : '<option value="">暂无已启用 Pipeline</option>';
      select.value = selectedPipelineId;
      syncAnalysisPlanPipeline();
      return Boolean(selectedPipelineId);
    }

    async function loadIntelligence(options = {}) {
      try {
        const [config, events] = await Promise.all([
          api('/api/intelligence/config'), api('/api/intelligence/events')
        ]);
        state.intelligence = normalizeIntelligence(config);
        state.intelligenceEvents = Array.isArray(events.events) ? events.events : [];
        saveJson('vmsLiteIntelligence', state.intelligence);
        if (state.currentView === 'intelligence') renderIntelligence();
        if (state.currentView === 'analysis') renderAnalysisLive();
        if (state.currentView === 'alarm-records') renderAlarmRecords();
        if (state.currentView === 'analysis-config') {
          fillIntelligenceForm();
        }
      } catch (err) {
        if (!options.silent) show(err.message);
      }
    }

    async function saveIntelligence(options = {}) {
      state.intelligence = normalizeIntelligence(state.intelligence);
      try {
        const saved = await api('/api/intelligence/config', {
          method: 'POST', headers: { 'Content-Type': 'application/json' }, body: JSON.stringify(state.intelligence)
        });
        state.intelligence = normalizeIntelligence(saved);
        saveJson('vmsLiteIntelligence', state.intelligence);
        if (!options.silent) show('VideoPipe 运行时配置已保存');
        if (state.currentView === 'intelligence') renderIntelligence();
        if (state.currentView === 'analysis') renderAnalysisLive();
        if (state.currentView === 'alarm-records') renderAlarmRecords();
        if (state.currentView === 'analysis-config') {
          fillIntelligenceForm();
        }
        return true;
      } catch (err) {
        if (!options.silent) show(err.message);
        return false;
      }
    }

    async function setAnalysisRuntimeEnabled(enabled) {
      const previous = normalizeIntelligence(state.intelligence);
      const plans = enabled
        ? state.intelligence.plans.map(plan => plan.armed && planUsesActivePipeline(plan) ? { ...plan, running: true, updatedAt: Date.now() } : { ...plan, running: false, updatedAt: Date.now() })
        : state.intelligence.plans.map(plan => ({ ...plan, running: false, updatedAt: Date.now() }));
      state.intelligence = normalizeIntelligence({ ...state.intelligence, enabled, plans });
      if (!await saveIntelligence({ silent: true })) return;
      try {
        await api('/api/intelligence/runtime', {
          method: 'POST', headers: { 'Content-Type': 'application/json' },
          body: JSON.stringify({ enabled })
        });
        addLog('INFO', enabled ? '启动智能分析' : '停止智能分析', 'VideoPipe 运行时');
        show(enabled ? '智能分析已启动' : '智能分析已停止');
      } catch (err) {
        state.intelligence = previous;
        await saveIntelligence({ silent: true });
        renderIntelligence();
        show(`VideoPipe 启动失败：${err.message}`);
      }
    }

    function analysisPlanRuntimeState(plan) {
      const transient = analysisPlanRuntimeStates.get(plan?.id);
      if (transient) return transient;
      return plan?.running && state.intelligence.enabled ? 'running' : 'idle';
    }

    function fillIntelligenceForm() {
      const config = normalizeIntelligence(state.intelligence);
      $('analysisEnabled').value = config.enabled ? '1' : '0';
      $('analysisRuntimePath').value = config.runtimePath;
      $('analysisModelRoot').value = config.modelRoot;
      $('analysisCallbackToken').value = config.callbackToken;
      $('analysisCallbackUrl').value = `${window.location.origin}/api/intelligence/videopipe/event`;
      renderPipelineConfiguration();
    }

    function fillAnalysisPlanDevices(selected = []) {
      const select = $('analysisPlanDevice');
      const selectedIds = new Set(selected);
      if (!state.devices.length) {
        select.innerHTML = '<option value="">暂无可用设备</option>';
        $('analysisBatchDevicePicker').innerHTML = '<span class="offline">暂无可用设备</span>';
        return false;
      }
      select.innerHTML = state.devices.map(device => `<option value="${attr(device.deviceId)}">${esc(device.name || device.deviceId)} · ${esc(device.deviceId)}</option>`).join('');
      if (selected[0]) select.value = selected[0];
      $('analysisBatchDevicePicker').innerHTML = state.devices.map(device => `<label><input data-analysis-batch-device="${attr(device.deviceId)}" type="checkbox" ${selectedIds.has(device.deviceId) ? 'checked' : ''}>${esc(device.name || device.deviceId)} <small>${esc(device.deviceId)}</small></label>`).join('');
      return true;
    }

    function analysisEditorDeviceId() {
      if (analysisPlanEditor.scope === 'batch') {
        return document.querySelector('[data-analysis-batch-device]:checked')?.dataset.analysisBatchDevice || '';
      }
      return $('analysisPlanDevice').value || '';
    }

    function updateAnalysisRoiCamera() {
      const deviceId = analysisEditorDeviceId();
      const device = state.devices.find(item => item.deviceId === deviceId);
      $('analysisRoiStage').dataset.camera = device ? (device.name || device.deviceId) : '请选择相机';
      $('analysisTripwireStage').dataset.camera = device ? (device.name || device.deviceId) : '请选择相机';
    }

    function clearAnalysisRoiPreview() {
      if (roiPreviewHls) { roiPreviewHls.destroy(); roiPreviewHls = null; }
      const video = $('analysisRoiVideo');
      video.pause();
      video.removeAttribute('src');
      video.load();
      const tripwireVideo = $('analysisTripwireVideo');
      tripwireVideo.pause();
      tripwireVideo.removeAttribute('src');
      tripwireVideo.load();
    }

    function stopAnalysisRoiPreview() {
      roiPreviewRequestId += 1;
      clearAnalysisRoiPreview();
    }

    async function waitForAnalysisRoiHls(hlsUrl, requestId) {
      for (let attempt = 0; attempt < 24; attempt += 1) {
        if (requestId !== roiPreviewRequestId) return false;
        try {
          const separator = hlsUrl.includes('?') ? '&' : '?';
          const response = await fetch(`${hlsUrl}${separator}roiReady=${Date.now()}`, { cache: 'no-store' });
          if (response.ok) return true;
        } catch (err) {}
        await new Promise(resolve => window.setTimeout(resolve, 500));
      }
      return false;
    }

    async function loadAnalysisRoiPreview(deviceId = analysisEditorDeviceId()) {
      const requestId = ++roiPreviewRequestId;
      clearAnalysisRoiPreview();
      if (analysisRuleMode() === 'target') return;
      const device = state.devices.find(item => item.deviceId === deviceId);
      if (!device) return;
      try {
        const stream = await api(`/api/devices/${encodeURIComponent(deviceId)}/play`, { method: 'POST' });
        const hlsUrl = outputUrls(stream).hls;
        if (!hlsUrl) { show('当前相机未提供 HLS 实况地址'); return; }
        if (!await waitForAnalysisRoiHls(hlsUrl, requestId) || requestId !== roiPreviewRequestId) {
          if (requestId === roiPreviewRequestId) show('实况流启动超时，请检查相机网络或取流地址');
          return;
        }
        const video = analysisRuleMode() === 'tripwire' ? $('analysisTripwireVideo') : $('analysisRoiVideo');
        await loadScript('https://cdn.jsdelivr.net/npm/hls.js@latest', 'Hls');
        if (window.Hls && window.Hls.isSupported()) {
          if (requestId !== roiPreviewRequestId) return;
          const Hls = window.Hls;
          roiPreviewHls = new Hls({ lowLatencyMode: true, liveSyncDurationCount: 3, enableWorker: true });
          roiPreviewHls.loadSource(hlsUrl);
          roiPreviewHls.attachMedia(video);
          roiPreviewHls.on(Hls.Events.MANIFEST_PARSED, () => video.play().catch(() => {}));
          roiPreviewHls.on(Hls.Events.ERROR, (_event, data) => {
            if (!data.fatal || requestId !== roiPreviewRequestId) return;
            if (data.type === Hls.ErrorTypes.NETWORK_ERROR) {
              roiPreviewHls.startLoad();
            } else if (data.type === Hls.ErrorTypes.MEDIA_ERROR) {
              roiPreviewHls.recoverMediaError();
            } else {
              show('实况播放器异常，请重新打开布控配置');
            }
          });
          return;
        }
        if (video.canPlayType('application/vnd.apple.mpegurl')) {
          video.src = hlsUrl;
          await video.play().catch(() => {});
          return;
        }
        show('当前浏览器不支持嵌入式 HLS 实况');
      } catch (err) { show(`实况加载失败：${err.message}`); }
    }

    function renderAnalysisRoi() {
      const points = analysisPlanEditor.roi || [];
      const list = points.map(point => `${point.x},${point.y}`).join(' ');
      const shape = points.length >= 3 && !analysisPlanEditor.drawing
        ? `<polygon class="roi-shape" points="${list}"></polygon>`
        : points.length ? `<polyline class="roi-draft" points="${list}"></polyline>` : '';
      const markers = points.map((point, index) => {
        const start = index === 0;
        return `${start ? `<circle class="roi-point-start-halo" cx="${point.x}" cy="${point.y}" r="18"></circle>` : ''}<circle class="roi-point${start ? ' roi-point-start' : ''}" cx="${point.x}" cy="${point.y}" r="10"></circle><text x="${point.x + 16}" y="${point.y - 14}" fill="#fff" font-size="28">${start ? '1 起点' : index + 1}</text>`;
      }).join('');
      $('analysisRoiSvg').innerHTML = shape + markers;
      $('analysisRoiHint').textContent = points.length < 3 ? `已绘制 ${points.length} 点，还需 ${3 - points.length} 点` : (analysisPlanEditor.drawing ? `绘制中 · 点击蓝色起点闭合` : `ROI 已闭合 · ${points.length} 点`);
      $('analysisRoiSummary').textContent = points.length < 3
        ? '至少绘制 3 个点；点击蓝色起点自动闭合。ROI 保存仅确认区域，保存方案后才下发至 VideoPipe。'
        : (analysisPlanEditor.drawing
          ? `已绘制 ${points.length} 个顶点，点击蓝色起点完成区域闭合。`
          : `ROI 已闭合，共 ${points.length} 个顶点。点击 ROI 保存确认区域，再点击保存方案下发配置。`);
      $('analysisRoiDraw').textContent = analysisPlanEditor.drawing ? '绘制中' : '绘制';
      updateAnalysisRoiCamera();
    }

    function renderAnalysisTripwire() {
      const points = analysisPlanEditor.tripwire || [];
      const line = points.length === 2
        ? `<defs><marker id="tripwireArrow" markerWidth="12" markerHeight="12" refX="9" refY="4" orient="auto" markerUnits="strokeWidth"><path class="tripwire-arrow" d="M0,0 L0,8 L10,4 z"></path></marker></defs><line class="tripwire-line" x1="${points[0].x}" y1="${points[0].y}" x2="${points[1].x}" y2="${points[1].y}" marker-end="url(#tripwireArrow)"></line>`
        : '';
      const markers = points.map((point, index) => `<circle class="roi-point${index === 0 ? ' roi-point-start' : ''}" cx="${point.x}" cy="${point.y}" r="10"></circle><text x="${point.x + 14}" y="${point.y - 12}" fill="#fff" font-size="28">${index + 1}</text>`).join('');
      $('analysisTripwireSvg').innerHTML = line + markers;
      $('analysisTripwireSummary').textContent = points.length === 2
        ? '绊线已配置：起点侧到终点侧经过 +1，反向经过 -1。'
        : `已绘制 ${points.length} 点，还需 ${2 - points.length} 点。`;
      $('analysisTripwireDraw').textContent = analysisPlanEditor.tripwireDrawing ? '绘制中' : '绘制';
      updateAnalysisRoiCamera();
    }

    function setAnalysisScope(scope) {
      const allowed = scope === 'batch' && analysisPlanEditor.mode !== 'edit' ? 'batch' : 'single';
      analysisPlanEditor.scope = allowed;
      document.querySelectorAll('[data-analysis-scope]').forEach(button => {
        button.classList.toggle('active', button.dataset.analysisScope === allowed);
        button.disabled = analysisPlanEditor.mode === 'edit' && button.dataset.analysisScope === 'batch';
      });
      $('analysisSingleDeviceLabel').classList.toggle('hidden', allowed === 'batch');
      $('analysisPlanDevice').classList.toggle('hidden', allowed === 'batch');
      $('analysisPlanDevice').required = allowed === 'single';
      $('analysisBatchDeviceLabel').classList.toggle('hidden', allowed !== 'batch');
      $('analysisBatchDeviceRow').classList.toggle('hidden', allowed !== 'batch');
      renderAnalysisRoi();
    }

    function openAnalysisPlanEditor(plan = null, preferredDeviceId = '') {
      if (!state.intelligence.pipelines.some(pipeline => pipeline.enabled)) {
        show('请先在智能配置中构建并启用 Pipeline，再进行智能布控');
        return false;
      }
      const editing = Boolean(plan);
      analysisPlanEditor = {
        mode: editing ? 'edit' : 'create',
        scope: 'single',
        planId: plan?.id || '',
        roi: (plan?.roi || []).map(point => ({ x: point.x, y: point.y })),
        tripwire: (plan?.tripwire || []).map(point => ({ x: point.x, y: point.y })),
        referenceImages: [...(plan?.referenceImages || [])],
        drawing: false,
        tripwireDrawing: false
      };
      $('analysisPlanModalTitle').textContent = editing ? '智能布控' : '新建智能布控';
      fillAnalysisPlanDevices(plan?.deviceId ? [plan.deviceId] : preferredDeviceId ? [preferredDeviceId] : []);
      $('analysisPlanName').value = plan?.name || '';
      $('analysisPlanType').value = plan?.type || 'intrusion';
      fillAnalysisPlanPipelines(plan?.pipelineId || '');
      $('analysisTargetPerson').checked = (plan?.targetTypes || ['person']).includes('person');
      $('analysisTargetVehicle').checked = (plan?.targetTypes || []).includes('vehicle');
      $('analysisPlanConfidence').value = plan?.confidence ?? 70;
      $('analysisPlanOverlap').value = plan?.regionOverlap ?? 20;
      $('analysisPlanTrackFrames').value = plan?.trackingFrames ?? 15;
      $('analysisPlanCooldown').value = plan?.cooldownSeconds ?? 30;
      $('analysisPlanWhitelist').checked = Boolean(plan?.enableWhitelist);
      $('analysisPlanWhitelistThreshold').value = plan?.whitelistThreshold ?? 85;
      $('analysisPlanZone').value = plan?.zone || '';
      $('analysisPlanRecordEnabled').checked = plan?.recordEnabled ?? true;
      $('analysisPlanRecordMax').value = plan?.maxRecordSeconds ?? 60;
      $('analysisPlanPre').value = plan?.preSeconds ?? 10;
      $('analysisPlanPost').value = plan?.postSeconds ?? 20;
      setAnalysisScope('single');
      syncAnalysisRuleFields();
      openModal('analysisPlanModal');
      loadAnalysisRoiPreview();
      return true;
    }

    function analysisPlanName(planId) {
      return state.intelligence.plans.find(plan => plan.id === planId)?.name || planId || '未关联方案';
    }

    function analysisEventAcknowledgement(event) {
      return state.intelligence.acknowledgements?.[event.id] || null;
    }

    function openAnalysisEvent(event) {
      if (!event) return;
      analysisSelectedEventId = event.id;
      const acknowledgement = analysisEventAcknowledgement(event);
      if (state.currentView === 'analysis') renderAnalysisLive();
      if (state.currentView === 'alarm-records') {
        alarmRecordSelectedId = event.id;
        renderAlarmRecords();
      }
      $('analysisEventDetail').innerHTML = analysisEventHtml(event);
      $('analysisEventModalTitle').textContent = `报警详情 · ${analysisAlarmCardId(event)}`;
      $('analysisEventAcknowledge').disabled = Boolean(acknowledgement);
      $('analysisEventAcknowledge').textContent = acknowledgement ? '已确认' : '确认报警';
      openModal('analysisEventModal');
    }

    async function acknowledgeAnalysisEvent(eventId) {
      const event = state.intelligenceEvents.find(item => item.id === eventId);
      if (!event || analysisEventAcknowledgement(event)) return;
      state.intelligence.acknowledgements = { ...state.intelligence.acknowledgements, [event.id]: { time: Math.floor(Date.now() / 1000), user: 'guest' } };
      if (await saveIntelligence({ silent: true })) {
        addLog('INFO', '确认智能报警', event.id);
        show('报警已确认，原始证据链未被修改');
        if (state.currentView === 'analysis') renderAnalysisLive();
        if (state.currentView === 'alarm-records') renderAlarmRecords();
        openAnalysisEvent(event);
      }
    }

    function renderIntelligence() {
      state.intelligence = normalizeIntelligence(state.intelligence);
      const config = state.intelligence;
      const plans = config.plans;
      const devices = state.devices;
      const plansByDevice = new Map(plans.filter(plan => plan.deviceId).map(plan => [plan.deviceId, plan]));
      $('analysisRuntimeStart').disabled = config.enabled;
      $('analysisRuntimeStop').disabled = !config.enabled;
      if (!devices.length) {
        $('analysisPlanTable').innerHTML = '<div class="empty">暂无接入相机，请先在国标设备中添加或接入相机</div>';
        return;
      }
      $('analysisPlanTable').innerHTML = `<table><thead><tr><th>接入相机</th><th>算法类型</th><th>状态</th><th>操作</th></tr></thead><tbody>${devices.map(device => {
        const plan = plansByDevice.get(device.deviceId);
        if (!plan) {
          return `<tr><td>${esc(device.name || device.deviceId)}<br><small>${esc(device.deviceId)}</small></td><td>-</td><td><span class="analysis-status">空闲</span></td><td><button class="btn blue" data-analysis-plan="create" data-device-id="${attr(device.deviceId)}" type="button">布控</button></td></tr>`;
        }
        const runtimeState = analysisPlanRuntimeState(plan);
        const status = runtimeState === 'starting' ? '启动中' : runtimeState === 'running' ? '分析中' : runtimeState === 'failed' ? '启动失败' : '空闲';
        const statusClass = runtimeState === 'running' ? 'armed' : runtimeState === 'failed' ? 'failed' : runtimeState === 'starting' ? 'pending' : '';
        const startLabel = runtimeState === 'starting' ? '启动中' : runtimeState === 'running' ? '已启动' : '启动';
        const pipelineReady = planUsesActivePipeline(plan);
        const startDisabled = runtimeState === 'starting' || runtimeState === 'running' || !pipelineReady;
        const stopDisabled = runtimeState === 'starting' || !plan.running;
        const startHint = pipelineReady ? '' : ' title="请先点击布控选择已启用的 Pipeline"';
        const controls = `<button class="btn blue" data-analysis-plan="deploy" data-id="${attr(plan.id)}" type="button">布控</button><button class="btn" data-analysis-plan="start" data-id="${attr(plan.id)}" type="button"${startHint} ${startDisabled ? 'disabled' : ''}>${startLabel}</button><button class="btn red" data-analysis-plan="stop" data-id="${attr(plan.id)}" type="button" ${stopDisabled ? 'disabled' : ''}>停止</button>`;
        return `<tr><td>${esc(device.name || device.deviceId)}<br><small>${esc(device.deviceId)}</small></td><td><span class="analysis-type">${esc(analysisTypeLabel(plan.type))}</span></td><td><span class="analysis-status ${statusClass}">${status}</span></td><td><div class="actions">${controls}</div></td></tr>`;
      }).join('')}</tbody></table>`;
    }

    function renderCloud() {
      const keyword = $('cloudKeyword').value.trim().toLowerCase();
      const status = $('cloudStatus').value;
      const rows = state.devices.map(device => ({ device, stream: streamForDevice(device.deviceId) })).filter(item => {
        const hay = `${item.device.deviceId} ${item.device.name || ''} ${item.stream?.streamId || ''}`.toLowerCase();
        if (keyword && !hay.includes(keyword)) return false;
        if (status === '1' && !item.stream) return false;
        if (status === '0' && item.stream) return false;
        return true;
      });
      $('cloudStreamCount').textContent = state.streams.length;
      $('cloudPlanCount').textContent = state.config.recordPlanEnabled === '1' ? '1' : '0';
      $('cloudPlaybackCount').textContent = rows.filter(item => item.stream).length;
      $('cloudTotal').textContent = `共 ${rows.length} 条`;
      if (!rows.length) {
        $('cloudTable').innerHTML = '<div class="empty">暂无录像/直播记录</div>';
        return;
      }
      $('cloudTable').innerHTML = `<table><thead><tr><th>设备</th><th>协议</th><th>直播状态</th><th>流 ID</th><th>HLS 地址</th><th>WebRTC 地址</th><th>FLV 地址</th><th>RTMP 地址</th><th>RTSP 地址</th><th>时长</th><th>操作</th></tr></thead><tbody>${rows.map(({ device, stream }) => {
        const urls = outputUrls(stream);
        return `
        <tr>
          <td>${esc(device.name || device.deviceId)}</td>
          <td>${esc(protocolOf(device).toUpperCase())}</td>
          <td>${stream ? '<span class="online">直播中</span>' : '<span class="offline">未直播</span>'}</td>
          <td title="${attr(stream?.streamId || '-')}">${esc(stream?.streamId || '-')}</td>
          <td title="${attr(urls.hls || '-')}">${urls.hls ? `<a class="link-text" href="${attr(urls.hls)}" target="_blank" rel="noreferrer">${esc(compact(urls.hls))}</a>` : '-'}</td>
          <td title="${attr(urls.webrtc || '-')}">${urls.webrtc ? `<a class="link-text" href="${attr(urls.webrtc)}" target="_blank" rel="noreferrer">${esc(compact(urls.webrtc))}</a>` : '-'}</td>
          <td title="${attr(urls.flv || '-')}">${urls.flv ? `<a class="link-text" href="${attr(urls.flv)}" target="_blank" rel="noreferrer">${esc(compact(urls.flv))}</a>` : '-'}</td>
          <td title="${attr(urls.rtmp || '-')}">${esc(compact(urls.rtmp || '-'))}</td>
          <td title="${attr(urls.rtsp || '-')}">${esc(compact(urls.rtsp || '-'))}</td>
          <td>${stream ? formatDuration((Date.now() / 1000) - stream.startTime) : '-'}</td>
          <td><div class="actions">
            ${stream ? `<button class="btn blue" data-action="preview" data-id="${attr(device.deviceId)}">预览</button><button class="btn" data-action="stop" data-id="${attr(device.deviceId)}">停止</button>` : `<button class="btn blue" data-action="play" data-id="${attr(device.deviceId)}" ${canPlayDevice(device) ? '' : 'disabled'}>启动</button>`}
            <button class="btn" data-action="record" data-id="${attr(device.deviceId)}">录像计划</button>
          </div></td>
        </tr>`;
      }).join('')}</tbody></table>`;
    }

    function monitorEventStatus(event) {
      return analysisEventStatus(event);
    }

    function evidenceLink(url, label) {
      return url ? `<a class="link-text" href="${attr(url)}" target="_blank" rel="noreferrer">${label}</a>` : '<span class="offline">-</span>';
    }

    function analysisRuntimeLabel(plan) {
      const stateName = analysisPlanRuntimeState(plan);
      if (stateName === 'starting') return '启动中';
      if (stateName === 'running') return '分析中';
      if (stateName === 'failed') return '启动失败';
      return '空闲';
    }

    function startAnalysisLivePolling() {
      if (!analysisLivePollingTimer) {
        const poll = async () => {
        if (state.currentView !== 'analysis' || document.hidden || analysisLivePollingInFlight) return;
        analysisLivePollingInFlight = true;
        try {
          const events = await api('/api/intelligence/events');
          const nextEvents = Array.isArray(events.events) ? events.events : [];
          const known = new Set(state.intelligenceEvents.map(event => event.id));
          const latest = nextEvents.find(event => !known.has(event.id) && monitorEventStatus(event) === 'triggered');
          state.intelligenceEvents = nextEvents;
          if (latest && latest.deviceId === state.analysisLiveDeviceId) {
            analysisSelectedEventId = latest.id;
          }
          renderAnalysisLive();
        } catch (err) {
          // The regular dashboard refresh will retry and surface persistent failures.
        } finally {
          analysisLivePollingInFlight = false;
        }
        };
        poll();
        analysisLivePollingTimer = window.setInterval(poll, 800);
      }
      if (!analysisDetectionPollingTimer) {
        const pollDetection = async () => {
          if (state.currentView !== 'analysis' || document.hidden || analysisDetectionPollingInFlight) return;
          analysisDetectionPollingInFlight = true;
          try {
            const payload = await api('/api/intelligence/detections');
            const detections = Array.isArray(payload.detections) ? payload.detections : [];
            const current = detections.find(item => item.deviceId === state.analysisLiveDeviceId);
            const fresh = current && Number(current.receivedAt) > 0 && Date.now() - Number(current.receivedAt) < 1000;
            if (fresh && Number(current.frameIndex) >= 0) {
              const frameIndex = Number(current.frameIndex);
              if (frameIndex > analysisRealtimeLastFrameIndex) {
                analysisRealtimeLastFrameIndex = frameIndex;
                analysisRealtimePendingFrames = [{
                  applyAt: Date.now() + analysisDetectionAlignmentDelayMs,
                  event: {
                    ...current,
                    boxes: Array.isArray(current.boxes) ? current.boxes : [],
                    frameWidth: Number(current.frameWidth || 0),
                    frameHeight: Number(current.frameHeight || 0),
                    frameIndex
                  }
                }];
              }
            }
            const now = Date.now();
            let due = null;
            while (analysisRealtimePendingFrames.length && analysisRealtimePendingFrames[0].applyAt <= now) due = analysisRealtimePendingFrames.shift().event;
            if (due) {
              analysisRealtimeDetection = due;
              analysisRealtimeAppliedAt = now;
              renderAnalysisLiveOverlay(analysisRealtimeDetection);
            } else if (analysisRealtimeDetection && analysisRealtimeAppliedAt > 0 && now - analysisRealtimeAppliedAt > 1000) {
              analysisRealtimeDetection = null;
              renderAnalysisLiveOverlay(null);
            }
          } catch (err) {
            // Event polling remains available when the realtime channel is unavailable.
          } finally {
            analysisDetectionPollingInFlight = false;
          }
        };
        pollDetection();
        analysisDetectionPollingTimer = window.setInterval(pollDetection, 50);
      }
    }

    function stopAnalysisLivePolling() {
      if (analysisLivePollingTimer) {
        window.clearInterval(analysisLivePollingTimer);
        analysisLivePollingTimer = null;
      }
      if (analysisDetectionPollingTimer) {
        window.clearInterval(analysisDetectionPollingTimer);
        analysisDetectionPollingTimer = null;
      }
      if (state.currentView !== 'analysis') stopAnalysisLivePreview();
    }

    function analysisDeployedDevices() {
      const planDeviceIds = new Set(state.intelligence.plans.filter(planUsesActivePipeline).map(plan => plan.deviceId).filter(Boolean));
      return state.devices.filter(device => planDeviceIds.has(device.deviceId));
    }

    function ensureAnalysisLiveDevice() {
      const devices = analysisDeployedDevices();
      if (devices.some(device => device.deviceId === state.analysisLiveDeviceId)) return state.analysisLiveDeviceId;
      const runningPlan = state.intelligence.plans.find(plan => plan.running && devices.some(device => device.deviceId === plan.deviceId));
      state.analysisLiveDeviceId = runningPlan?.deviceId || devices[0]?.deviceId || '';
      return state.analysisLiveDeviceId;
    }

    function renderAnalysisLiveOverlay(event) {
      const layer = $('analysisLiveOverlay');
      if (!layer) return;
      const plan = state.intelligence.plans.find(item => item.deviceId === state.analysisLiveDeviceId && planUsesActivePipeline(item));
      const roi = Array.isArray(plan?.roi) ? plan.roi : [];
      const roiMarkup = roi.length >= 3
        ? `<svg class="analysis-live-roi" viewBox="0 0 1000 563" preserveAspectRatio="none" aria-hidden="true"><polygon points="${roi.map(point => `${Number(point.x) || 0},${Number(point.y) || 0}`).join(' ')}"></polygon></svg>`
        : '';
      const boxes = state.analysisShowBoxes && event ? analysisEventBoxes(event) : [];
      layer.innerHTML = roiMarkup + boxes.map(box => `<div class="analysis-live-box ${event.level === '紧急' ? 'critical' : ''}" style="left:${box.left.toFixed(3)}%;top:${box.top.toFixed(3)}%;width:${box.width.toFixed(3)}%;height:${box.height.toFixed(3)}%"><span class="analysis-live-box-label">${esc(box.label)}${box.score ? ` ${box.score}%` : ''}</span></div>`).join('');
    }

    function drawAnalysisRecordingFrame(session) {
      if (analysisLiveRecording !== session) return;
      const { canvas, context, video, startedAt } = session;
      context.drawImage(video, 0, 0, canvas.width, canvas.height);
      const boxes = state.analysisShowBoxes && analysisRealtimeDetection ? analysisEventBoxes(analysisRealtimeDetection) : [];
      const lineWidth = Math.max(2, Math.round(canvas.width / 520));
      const fontSize = Math.max(14, Math.round(canvas.width / 72));
      context.lineWidth = lineWidth;
      context.font = `600 ${fontSize}px sans-serif`;
      boxes.forEach(box => {
        const x = box.left / 100 * canvas.width;
        const y = box.top / 100 * canvas.height;
        const width = box.width / 100 * canvas.width;
        const height = box.height / 100 * canvas.height;
        const label = `${box.label}${box.score ? ` ${box.score}%` : ''}`;
        context.strokeStyle = '#29c4ff';
        context.strokeRect(x, y, width, height);
        const labelWidth = context.measureText(label).width + 12;
        context.fillStyle = 'rgba(13, 25, 33, .88)';
        context.fillRect(x, Math.max(0, y - fontSize - 8), labelWidth, fontSize + 8);
        context.fillStyle = '#fff';
        context.fillText(label, x + 6, Math.max(fontSize, y - 6));
      });
      const seconds = Math.min(60, Math.floor((Date.now() - startedAt) / 1000));
      $('analysisRecordLive').textContent = `停止 ${String(seconds).padStart(2, '0')}s`;
      session.frameRequest = window.requestAnimationFrame(() => drawAnalysisRecordingFrame(session));
    }

    function stopAnalysisLiveRecording(download = true) {
      const session = analysisLiveRecording;
      if (!session) return;
      analysisLiveRecording = null;
      session.download = download;
      window.cancelAnimationFrame(session.frameRequest);
      window.clearTimeout(session.stopTimer);
      if (session.recorder.state !== 'inactive') session.recorder.stop();
      $('analysisRecordLive').classList.remove('recording');
      $('analysisRecordLive').textContent = '录制';
    }

    function startAnalysisLiveRecording() {
      const video = $('analysisLiveVideo');
      if (!video || video.readyState < 2 || !video.videoWidth || !video.videoHeight) {
        show('实况视频尚未就绪');
        return;
      }
      if (!window.MediaRecorder || !HTMLCanvasElement.prototype.captureStream) {
        show('当前浏览器不支持带检测框视频录制');
        return;
      }
      const mimeType = ['video/webm;codecs=vp9', 'video/webm;codecs=vp8', 'video/webm']
        .find(type => MediaRecorder.isTypeSupported(type)) || '';
      const canvas = document.createElement('canvas');
      canvas.width = video.videoWidth;
      canvas.height = video.videoHeight;
      const context = canvas.getContext('2d');
      const recorder = new MediaRecorder(canvas.captureStream(20), mimeType ? { mimeType } : undefined);
      const session = {
        canvas, context, recorder, video, chunks: [], frameRequest: 0, stopTimer: 0,
        startedAt: Date.now(), deviceId: state.analysisLiveDeviceId, download: true
      };
      recorder.ondataavailable = event => { if (event.data?.size) session.chunks.push(event.data); };
      recorder.onstop = () => {
        if (!session.download || !session.chunks.length) return;
        const blob = new Blob(session.chunks, { type: recorder.mimeType || 'video/webm' });
        const url = URL.createObjectURL(blob);
        const link = document.createElement('a');
        link.href = url;
        link.download = `analysis-${session.deviceId || 'camera'}-${new Date(session.startedAt).toISOString().replace(/[:.]/g, '-')}.webm`;
        link.click();
        window.setTimeout(() => URL.revokeObjectURL(url), 1000);
        show('实况与检测框录像已下载');
      };
      recorder.start(1000);
      analysisLiveRecording = session;
      $('analysisRecordLive').classList.add('recording');
      drawAnalysisRecordingFrame(session);
      session.stopTimer = window.setTimeout(() => stopAnalysisLiveRecording(true), 60000);
    }

    function resetAnalysisRealtimeFrames() {
      const video = $('analysisLiveVideo');
      if (analysisVideoFrameCallbackId && video?.cancelVideoFrameCallback) {
        video.cancelVideoFrameCallback(analysisVideoFrameCallbackId);
      }
      analysisVideoFrameCallbackId = 0;
      analysisRealtimeFrames = [];
      analysisRealtimePendingFrames = [];
      analysisRealtimeLastFrameIndex = -1;
      analysisRealtimeAppliedAt = 0;
      analysisRealtimeDetection = null;
    }

    function scheduleAnalysisFrameAlignment() {
      const video = $('analysisLiveVideo');
      if (!video?.requestVideoFrameCallback || analysisVideoFrameCallbackId) return;
      const renderFrame = (_now, metadata) => {
        analysisVideoFrameCallbackId = 0;
        const mediaTime = Number(metadata?.mediaTime);
        if (Number.isFinite(mediaTime)) {
          const tolerance = 0.12;
          while (analysisRealtimeFrames.length && analysisRealtimeFrames[0].mediaTime < mediaTime - tolerance) {
            analysisRealtimeFrames.shift();
          }
          const candidate = analysisRealtimeFrames[0];
          if (candidate && Math.abs(candidate.mediaTime - mediaTime) <= tolerance) {
            analysisRealtimeDetection = candidate.event;
            analysisRealtimeFrames.shift();
            renderAnalysisLiveOverlay(analysisRealtimeDetection);
          } else if (analysisRealtimeDetection && analysisRealtimeDetection.mediaTime < mediaTime - tolerance) {
            analysisRealtimeDetection = null;
            renderAnalysisLiveOverlay(null);
          }
        }
        if (state.currentView === 'analysis' && analysisLiveWebrtcSession) {
          analysisVideoFrameCallbackId = video.requestVideoFrameCallback(renderFrame);
        }
      };
      analysisVideoFrameCallbackId = video.requestVideoFrameCallback(renderFrame);
    }

    async function readAnalysisDataMessage(data) {
      if (typeof data === 'string') return data;
      if (data instanceof Blob) return data.text();
      if (data instanceof ArrayBuffer) return new TextDecoder().decode(data);
      if (ArrayBuffer.isView(data)) return new TextDecoder().decode(data);
      return '';
    }

    async function queueAnalysisRealtimeFrame(data) {
      const text = await readAnalysisDataMessage(data);
      const first = text.indexOf('{');
      const last = text.lastIndexOf('}');
      if (first < 0 || last <= first) return;
      let payload;
      try { payload = JSON.parse(text.slice(first, last + 1)); } catch (err) { return; }
      if (!payload || typeof payload !== 'object') return;
      if (payload.deviceId && payload.deviceId !== state.analysisLiveDeviceId) return;
      const mediaTime = Number(payload.mediaTime ?? payload.videoTime ?? payload.pts);
      if (!Number.isFinite(mediaTime)) return;
      const event = {
        ...payload,
        mediaTime,
        boxes: Array.isArray(payload.boxes) ? payload.boxes : (Array.isArray(payload.detections) ? payload.detections : payload.objects),
        frameWidth: Number(payload.frameWidth || payload.videoWidth || 0),
        frameHeight: Number(payload.frameHeight || payload.videoHeight || 0)
      };
      analysisRealtimeFrames.push({ mediaTime, event });
      analysisRealtimeFrames.sort((left, right) => left.mediaTime - right.mediaTime);
      if (analysisRealtimeFrames.length > 120) analysisRealtimeFrames.splice(0, analysisRealtimeFrames.length - 120);
      if (!$('analysisLiveVideo')?.requestVideoFrameCallback) {
        analysisRealtimeDetection = event;
        renderAnalysisLiveOverlay(event);
      }
    }

    function attachAnalysisDataChannel(channel) {
      channel.binaryType = 'arraybuffer';
      channel.onmessage = event => { queueAnalysisRealtimeFrame(event.data); };
    }

    function closeAnalysisLiveWebrtc() {
      if (!analysisLiveWebrtcSession) return;
      const session = analysisLiveWebrtcSession;
      analysisLiveWebrtcSession = null;
      if (session.resourceUrl) fetch(session.resourceUrl, { method: 'DELETE' }).catch(() => {});
      session.pc?.getSenders().forEach(sender => sender.track?.stop());
      session.pc?.close();
      const video = $('analysisLiveVideo');
      if (video?.srcObject) {
        video.srcObject.getTracks().forEach(track => track.stop());
        video.srcObject = null;
      }
    }

    async function startAnalysisWebrtcPreview(pageUrl, requestId) {
      if (!window.RTCPeerConnection) throw new Error('当前浏览器不支持 WebRTC');
      closeAnalysisLiveWebrtc();
      const whepUrl = toWhepUrl(pageUrl);
      const pc = new RTCPeerConnection();
      analysisLiveWebrtcSession = { pc, resourceUrl: '' };
      const metadataChannel = pc.createDataChannel('vms-analysis', { ordered: false, maxRetransmits: 0 });
      attachAnalysisDataChannel(metadataChannel);
      pc.addTransceiver('video', { direction: 'recvonly' });
      pc.addTransceiver('audio', { direction: 'recvonly' });
      pc.ondatachannel = event => attachAnalysisDataChannel(event.channel);
      let resolveTrack;
      let rejectTrack;
      const trackReady = new Promise((resolve, reject) => { resolveTrack = resolve; rejectTrack = reject; });
      const trackTimer = window.setTimeout(() => rejectTrack(new Error('WHEP 未收到视频轨')), 6000);
      pc.ontrack = event => {
        if (requestId !== analysisLivePreviewRequestId) return;
        const video = $('analysisLiveVideo');
        const stream = event.streams?.[0] || new MediaStream([event.track]);
        if (video.srcObject !== stream) video.srcObject = stream;
        video.play().catch(() => {});
        setAnalysisLiveMessage('');
        scheduleAnalysisFrameAlignment();
        window.clearTimeout(trackTimer);
        resolveTrack();
      };
      try {
        const offer = await pc.createOffer();
        await pc.setLocalDescription(offer);
        await waitIceGatheringComplete(pc);
        const response = await fetch(whepUrl, {
          method: 'POST',
          headers: { 'Content-Type': 'application/sdp', 'Accept': 'application/sdp' },
          body: pc.localDescription.sdp
        });
        if (!response.ok) throw new Error(`WHEP ${response.status} ${response.statusText}`);
        const location = response.headers.get('Location');
        if (analysisLiveWebrtcSession && location) {
          analysisLiveWebrtcSession.resourceUrl = new URL(location, whepUrl).href;
        }
        await pc.setRemoteDescription({ type: 'answer', sdp: await response.text() });
        await trackReady;
      } catch (err) {
        window.clearTimeout(trackTimer);
        throw err;
      }
    }

    function stopAnalysisLivePreview() {
      stopAnalysisLiveRecording(true);
      analysisLivePreviewRequestId += 1;
      analysisLivePreviewDeviceId = '';
      resetAnalysisRealtimeFrames();
      closeAnalysisLiveWebrtc();
      if (analysisLiveHls) { analysisLiveHls.destroy(); analysisLiveHls = null; }
      const video = $('analysisLiveVideo');
      if (!video) return;
      video.pause();
      video.removeAttribute('src');
      video.load();
    }

    function setAnalysisLiveMessage(message) {
      const empty = $('analysisLiveEmpty');
      if (!empty) return;
      empty.textContent = message || '';
      empty.classList.toggle('hidden', !message);
    }

    async function loadAnalysisLivePreview(deviceId = ensureAnalysisLiveDevice(), force = false) {
      if (state.currentView !== 'analysis') return;
      if (!deviceId) {
        stopAnalysisLivePreview();
        setAnalysisLiveMessage('暂无接入相机，请先添加设备');
        return;
      }
      if (!force && analysisLivePreviewDeviceId === deviceId) return;
      const requestId = ++analysisLivePreviewRequestId;
      resetAnalysisRealtimeFrames();
      closeAnalysisLiveWebrtc();
      if (analysisLiveHls) { analysisLiveHls.destroy(); analysisLiveHls = null; }
      const video = $('analysisLiveVideo');
      if (!video) return;
      video.pause();
      video.removeAttribute('src');
      video.load();
      analysisLivePreviewDeviceId = deviceId;
      setAnalysisLiveMessage('正在加载相机实况...');
      try {
        const stream = await api(`/api/devices/${encodeURIComponent(deviceId)}/play`, { method: 'POST' });
        const urls = outputUrls(stream);
        const hlsUrl = urls.hls;
        if (requestId !== analysisLivePreviewRequestId || state.currentView !== 'analysis') return;
        let webrtcError = '';
        if (urls.webrtc) {
          try {
            setAnalysisLiveMessage('正在建立 WebRTC 实况...');
            await startAnalysisWebrtcPreview(urls.webrtc, requestId);
            return;
          } catch (err) {
            closeAnalysisLiveWebrtc();
            webrtcError = err.message || 'WebRTC 建立失败';
          }
        }
        if (!hlsUrl) {
          analysisLivePreviewDeviceId = '';
          setAnalysisLiveMessage(webrtcError ? `WebRTC 实况失败：${webrtcError}` : '当前相机未提供 HLS 实况地址');
          return;
        }
        await loadScript('https://cdn.jsdelivr.net/npm/hls.js@latest', 'Hls');
        if (requestId !== analysisLivePreviewRequestId) return;
        if (window.Hls && window.Hls.isSupported()) {
          const Hls = window.Hls;
          analysisLiveHls = new Hls({
            lowLatencyMode: true,
            liveSyncDurationCount: 1,
            liveMaxLatencyDurationCount: 2,
            maxLiveSyncPlaybackRate: 1.05,
            enableWorker: true
          });
          analysisLiveHls.loadSource(hlsUrl);
          analysisLiveHls.attachMedia(video);
          analysisLiveHls.on(Hls.Events.MANIFEST_PARSED, () => {
            if (requestId === analysisLivePreviewRequestId) {
              video.play().catch(() => {});
              setAnalysisLiveMessage('');
            }
          });
          analysisLiveHls.on(Hls.Events.ERROR, (_event, data) => {
            if (!data.fatal || requestId !== analysisLivePreviewRequestId) return;
            if (data.type === Hls.ErrorTypes.NETWORK_ERROR) analysisLiveHls.startLoad();
            else if (data.type === Hls.ErrorTypes.MEDIA_ERROR) analysisLiveHls.recoverMediaError();
            else {
              analysisLivePreviewDeviceId = '';
              setAnalysisLiveMessage('实况流不可用，请检查相机或取流服务');
            }
          });
          return;
        }
        if (video.canPlayType('application/vnd.apple.mpegurl')) {
          video.src = hlsUrl;
          await video.play().catch(() => {});
          setAnalysisLiveMessage('');
          return;
        }
        setAnalysisLiveMessage('当前浏览器不支持嵌入式 HLS 实况');
      } catch (err) {
        if (requestId !== analysisLivePreviewRequestId) return;
        analysisLivePreviewDeviceId = '';
        setAnalysisLiveMessage(`实况加载失败：${err.message}`);
      }
    }

    function analysisAlarmCardId(event) {
      const time = new Date(Number(event?.time) * 1000);
      if (Number.isNaN(time.getTime())) return String(event?.id || '报警记录');
      const pad = value => String(value).padStart(2, '0');
      return `${time.getFullYear()}${pad(time.getMonth() + 1)}${pad(time.getDate())}${pad(time.getHours())}${pad(time.getMinutes())}${pad(time.getSeconds())}`;
    }

    function analysisAlarmCardImage(url, label, className) {
      const fallback = `<span class="analysis-alarm-card-empty ${url ? 'hidden' : ''}">未提供${esc(label)}</span>`;
      const image = url
        ? `<img src="${attr(url)}" alt="${attr(label)}" loading="lazy" onerror="this.classList.add('hidden');this.nextElementSibling.classList.remove('hidden')">`
        : '';
      return `<figure class="${className}">${image}${fallback}<figcaption>${esc(label)}</figcaption></figure>`;
    }

    function renderAnalysisLiveEvidence(cameraEvents, selectedEvent) {
      if (!cameraEvents.length) return '<div class="empty">当前设备暂无报警与证据链记录</div>';
      const orderedEvents = cameraEvents.slice().sort((left, right) => Number(right.time) - Number(left.time)).slice(0, 30);
      return `<div class="analysis-alarm-feed">${orderedEvents.map(event => {
        const lifecycle = monitorEventStatus(event);
        const triggerUrl = event.triggerSnapshotUrl || event.snapshotUrl || event.triggerCropUrl || '';
        const targetUrl = event.triggerCropUrl || triggerUrl;
        const recoveryUrl = event.recoverySnapshotUrl || event.recoveryCropUrl || '';
        const recoveryLabel = lifecycle === 'recovered' ? '已恢复' : '恢复图';
        const evidenceMode = analysisRuleModeForType(event.type);
        const imageAction = triggerUrl
          ? `<a class="analysis-alarm-card-action secondary" data-analysis-live-image href="${attr(triggerUrl)}" target="_blank" rel="noreferrer">查看大图</a>`
          : '<span class="analysis-alarm-card-action muted">暂无大图</span>';
        const media = evidenceMode === 'target' || evidenceMode === 'tripwire'
          ? analysisAlarmCardImage(targetUrl, evidenceMode === 'tripwire' ? '经过图片' : '目标缩略图', 'triggered')
          : `${analysisAlarmCardImage(triggerUrl, '触发时', 'triggered')}${analysisAlarmCardImage(recoveryUrl, recoveryLabel, lifecycle === 'recovered' ? 'recovered' : '')}`;
        return `<article class="analysis-alarm-card ${event.id === selectedEvent?.id ? 'active' : ''}" data-analysis-live-event="${attr(event.id)}" role="button" tabindex="0" aria-label="查看报警详情"><div class="analysis-alarm-card-head"><b>${esc(analysisAlarmCardId(event))}</b><span class="analysis-alarm-card-status ${lifecycle === 'recovered' ? 'recovered' : ''}">${lifecycle === 'recovered' ? '已恢复' : '触发中'}</span></div><div class="analysis-alarm-card-meta"><span>类型：${esc(analysisTypeLabel(event.type))}</span><span>时间：${fmtTime(event.time)}</span></div><div class="analysis-alarm-card-media">${media}</div><div class="analysis-alarm-card-actions"><button class="analysis-alarm-card-action" data-analysis-live-event="${attr(event.id)}" type="button">查看详情</button>${imageAction}</div></article>`;
      }).join('')}</div>`;
    }

    function renderAnalysisLive() {
      const selectedId = ensureAnalysisLiveDevice();
      const plansByDevice = new Map(state.intelligence.plans.filter(planUsesActivePipeline).map(plan => [plan.deviceId, plan]));
      const devices = analysisDeployedDevices();
      const allEvents = state.intelligenceEvents;
      const cameraEvents = allEvents.filter(event => event.deviceId === selectedId);
      const triggeredEvents = cameraEvents.filter(event => monitorEventStatus(event) === 'triggered');
      const selectedEvent = cameraEvents.find(event => event.id === analysisSelectedEventId) || triggeredEvents[0] || cameraEvents[0] || null;
      if (selectedEvent && analysisSelectedEventId !== selectedEvent.id) analysisSelectedEventId = selectedEvent.id;
      $('analysisCameraTotal').textContent = `${devices.length} 台`;
      $('analysisCameraTree').innerHTML = devices.length ? devices.map(device => {
        const plan = plansByDevice.get(device.deviceId);
        const status = analysisRuntimeLabel(plan);
        const statusClass = status === '分析中' ? 'armed' : status === '启动中' ? 'pending' : status === '启动失败' ? 'failed' : '';
        return `<button class="analysis-camera-item ${device.deviceId === selectedId ? 'active' : ''}" data-analysis-live-device="${attr(device.deviceId)}" type="button"><span class="analysis-camera-main"><b>${esc(device.name || device.deviceId)}</b><small>${esc(device.deviceId)}</small></span><span class="analysis-status ${statusClass}">${status}</span></button>`;
      }).join('') : '<div class="empty">暂无已关联 Pipeline 的布控设备</div>';
      const selectedDevice = devices.find(device => device.deviceId === selectedId);
      const selectedPlan = plansByDevice.get(selectedId);
      const selectedPipeline = analysisPlanPipeline(selectedPlan?.pipelineId);
      $('analysisLiveStage').dataset.camera = selectedDevice ? (selectedDevice.name || selectedDevice.deviceId) : '请选择相机';
      $('analysisLiveMedia').dataset.camera = selectedDevice ? (selectedDevice.name || selectedDevice.deviceId) : '请选择相机';
      $('analysisLiveTitle').textContent = selectedDevice
        ? `${selectedDevice.name || selectedDevice.deviceId} · ${selectedPipeline?.name || '实时分析'}`
        : '实况监测';
      const tripwireCount = selectedPlan?.type === 'line-crossing'
        ? Number(analysisRealtimeDetection?.tripwireCount ?? selectedPlan.tripwireCount ?? 0)
        : null;
      $('analysisLiveCount').textContent = tripwireCount === null ? '' : `绊线计数 ${tripwireCount >= 0 ? '+' : ''}${tripwireCount}`;
      $('analysisLiveCount').classList.toggle('hidden', tripwireCount === null);
      $('analysisShowBoxes').checked = state.analysisShowBoxes;
      $('analysisLiveEvidenceState').textContent = `${analysisRealtimeDetection ? '实时检测' : 'SHA-256'} · ${cameraEvents.length} 条`;
      renderAnalysisLiveOverlay(analysisRealtimeDetection);
      $('analysisLiveDetail').innerHTML = renderAnalysisLiveEvidence(cameraEvents, selectedEvent);
      if (!selectedDevice) setAnalysisLiveMessage('请选择相机开始实时监测');
      else if (!analysisLivePreviewDeviceId) loadAnalysisLivePreview(selectedId);
    }

    function fillAlarmRecordFilters() {
      const preserve = id => $(id).value;
      const previous = {
        device: preserve('alarmRecordDevice'), type: preserve('alarmRecordType'), status: preserve('alarmRecordStatus'), level: preserve('alarmRecordLevel')
      };
      const deviceIds = new Set([...state.devices.map(device => device.deviceId), ...state.intelligenceEvents.map(event => event.deviceId).filter(Boolean)]);
      const types = analysisRecordTypeOptions();
      $('alarmRecordDevice').innerHTML = `<option value="">全部相机</option>${[...deviceIds].map(id => {
        const device = state.devices.find(item => item.deviceId === id);
        return `<option value="${attr(id)}">${esc(device?.name || id)}</option>`;
      }).join('')}`;
      $('alarmRecordType').innerHTML = types.map(([value, label]) => `<option value="${attr(value)}">${esc(label)}</option>`).join('');
      $('alarmRecordStatus').innerHTML = analysisEventRecordStatusOptions().map(([value, label]) => `<option value="${attr(value)}">${esc(label)}</option>`).join('');
      $('alarmRecordLevel').innerHTML = analysisEventRecordLevelOptions().map(([value, label]) => `<option value="${attr(value)}">${esc(label)}</option>`).join('');
      $('alarmRecordDevice').value = deviceIds.has(previous.device) ? previous.device : '';
      $('alarmRecordType').value = types.some(([value]) => value === previous.type) ? previous.type : '';
      $('alarmRecordStatus').value = ['triggered', 'recovered'].includes(previous.status) ? previous.status : '';
      $('alarmRecordLevel').value = ['紧急', '重要', '提示'].includes(previous.level) ? previous.level : '';
    }

    function filteredAlarmRecordEvents() {
      const deviceId = $('alarmRecordDevice').value;
      const type = $('alarmRecordType').value;
      const status = $('alarmRecordStatus').value;
      const level = $('alarmRecordLevel').value;
      const start = $('alarmRecordStart').value ? new Date(`${$('alarmRecordStart').value}T00:00:00`).getTime() / 1000 : 0;
      const end = $('alarmRecordEnd').value ? new Date(`${$('alarmRecordEnd').value}T23:59:59`).getTime() / 1000 : 0;
      return state.intelligenceEvents.filter(event => (!deviceId || event.deviceId === deviceId) && (!type || event.type === type) && (!status || monitorEventStatus(event) === status) && (!level || event.level === level) && (!start || Number(event.time) >= start) && (!end || Number(event.time) <= end));
    }

    function renderAlarmRecords() {
      fillAlarmRecordFilters();
      const rows = filteredAlarmRecordEvents().slice().sort((left, right) => Number(right.time) - Number(left.time));
      $('alarmRecordTotal').textContent = `${rows.length} 条`;
      if (!rows.some(event => event.id === alarmRecordSelectedId)) alarmRecordSelectedId = rows[0]?.id || '';
      const totalPages = Math.max(1, Math.ceil(rows.length / alarmRecordPageSize));
      alarmRecordPage = Math.max(1, Math.min(alarmRecordPage, totalPages));
      if (!rows.length) {
        $('alarmRecordTable').innerHTML = '<div class="empty">没有符合条件的报警记录</div>';
        $('alarmRecordPager').innerHTML = '<span>共 0 条</span>';
        return;
      }
      const pageRows = rows.slice((alarmRecordPage - 1) * alarmRecordPageSize, alarmRecordPage * alarmRecordPageSize);
      $('alarmRecordTable').innerHTML = `<table><thead><tr><th>编号</th><th>时间</th><th>算法方案</th><th>算法类型</th><th>处理状态</th><th>操作</th></tr></thead><tbody>${pageRows.map(event => {
        const plan = state.intelligence.plans.find(item => item.id === event.planId);
        const status = monitorEventStatus(event);
        return `<tr class="${event.id === alarmRecordSelectedId ? 'active-row' : ''}"><td>${esc(analysisAlarmCardId(event))}</td><td>${fmtTime(event.time)}</td><td>${esc(plan?.name || event.planId || '-')}</td><td><span class="analysis-type">${esc(analysisTypeLabel(event.type))}</span></td><td><span class="analysis-status ${status === 'recovered' ? 'armed' : 'alert'}">${status === 'recovered' ? '已恢复' : '触发中'}</span></td><td><button class="btn blue" data-alarm-record-event="${attr(event.id)}" type="button">查看</button></td></tr>`;
      }).join('')}</tbody></table>`;
      $('alarmRecordPager').innerHTML = `<span>共 ${rows.length} 条</span><span>第 ${alarmRecordPage} / ${totalPages} 页</span><button class="btn ghost" data-alarm-record-page="prev" type="button" ${alarmRecordPage === 1 ? 'disabled' : ''}>上一页</button><button class="btn ghost" data-alarm-record-page="next" type="button" ${alarmRecordPage === totalPages ? 'disabled' : ''}>下一页</button>`;
    }

    function normalizeCascade(value) {
      const data = { ...defaultCascade, ...(value || {}) };
      data.enabled = String(data.enabled ?? '0') === '1' ? '1' : '0';
      data.running = Number(data.running || 0);
      data.status = data.status || (data.running ? 'registered' : data.enabled === '1' ? 'configured' : 'disabled');
      data.port = String(data.port || '5060');
      data.sharedDevices = Array.isArray(data.sharedDevices) ? data.sharedDevices : [];
      data.sharedCount = Number(data.sharedCount ?? data.sharedDevices.length) || 0;
      data.onlineSharedCount = Number(data.onlineSharedCount || 0);
      data.lastRegisterTime = Number(data.lastRegisterTime || 0);
      data.lastCatalogTime = Number(data.lastCatalogTime || 0);
      data.lastTestTime = Number(data.lastTestTime || 0);
      return data;
    }

    async function loadCascadeConfig() {
      try {
        state.cascade = normalizeCascade(await api('/api/cascade'));
        saveJson('vmsLiteCascade', state.cascade);
        fillCascadeForm();
        if (state.currentView === 'cascade') renderCascade();
      } catch (err) {
        state.cascade = normalizeCascade(state.cascade);
      }
    }

    function fillCascadeForm() {
      state.cascade = normalizeCascade(state.cascade);
      $('cascadeEnabled').value = state.cascade.enabled || '0';
      $('cascadeName').value = state.cascade.name || '';
      $('cascadeId').value = state.cascade.platformId || '';
      $('cascadeDomain').value = state.cascade.domain || '3402000000';
      $('cascadeHost').value = state.cascade.host || '';
      $('cascadePort').value = state.cascade.port || '5060';
      $('cascadeUsername').value = state.cascade.username || '';
      $('cascadePassword').value = state.cascade.password || '';
    }

    function cascadePayloadFromForm() {
      return {
        enabled: $('cascadeEnabled').value,
        name: $('cascadeName').value.trim(),
        platformId: $('cascadeId').value.trim(),
        domain: $('cascadeDomain').value.trim(),
        host: $('cascadeHost').value.trim(),
        port: $('cascadePort').value.trim() || '5060',
        username: $('cascadeUsername').value.trim(),
        password: $('cascadePassword').value,
        sharedDevices: state.cascade.sharedDevices || []
      };
    }

    async function saveCascadeForm(options = {}) {
      const payload = cascadePayloadFromForm();
      try {
        state.cascade = normalizeCascade(await api('/api/cascade', {
          method: 'POST',
          headers: { 'Content-Type': 'application/json' },
          body: JSON.stringify(payload)
        }));
      } catch (err) {
        state.cascade = normalizeCascade({ ...state.cascade, ...payload });
        show(err.message);
        return false;
      }
      saveJson('vmsLiteCascade', state.cascade);
      addLog('INFO', '保存级联配置', state.cascade.name || state.cascade.host || '未命名平台');
      if (!options.silent) show('级联配置已保存');
      renderCascade();
      return true;
    }

    async function saveCascadeShared(sharedDevices, options = {}) {
      try {
        state.cascade = normalizeCascade(await api('/api/cascade/share', {
          method: 'POST',
          headers: { 'Content-Type': 'application/json' },
          body: JSON.stringify({ sharedDevices })
        }));
      } catch (err) {
        state.cascade.sharedDevices = sharedDevices;
        show(err.message);
      }
      saveJson('vmsLiteCascade', state.cascade);
      if (!options.silent) show('级联共享设备已更新');
      renderCascade();
    }

    async function cascadeAction(path, actionName) {
      const saved = await saveCascadeForm({ silent: true });
      if (!saved) return;
      try {
        state.cascade = normalizeCascade(await api(path, { method: 'POST' }));
        saveJson('vmsLiteCascade', state.cascade);
        addLog('INFO', actionName, state.cascade.host || state.cascade.platformId || '-');
        show(state.cascade.lastResult || `${actionName}成功`);
        renderCascade();
      } catch (err) {
        addLog('ERROR', actionName, err.message);
        show(err.message);
      }
    }

    function renderCascade() {
      state.cascade = normalizeCascade(state.cascade);
      const shared = new Set(state.cascade.sharedDevices || []);
      const statusText = {
        registered: '已注册',
        configured: '已配置',
        disabled: '未启用'
      }[state.cascade.status] || (state.cascade.running ? '已注册' : '未启用');
      $('cascadeState').textContent = statusText;
      $('cascadeSharedCount').textContent = state.cascade.sharedCount || shared.size;
      $('cascadeOnlineShared').textContent = state.cascade.onlineSharedCount || state.devices.filter(device => shared.has(device.deviceId) && device.status).length;
      $('cascadeLastResult').textContent = compact(state.cascade.lastResult || '-');
      $('cascadeDeviceTotal').textContent = `${state.devices.length} 台`;
      $('cascadeCatalogXml').href = '/api/cascade/catalog.xml';
      const rows = state.devices.map(device => `<tr>
        <td><input type="checkbox" data-cascade-check="${attr(device.deviceId)}" ${shared.has(device.deviceId) ? 'checked' : ''}></td>
        <td>${esc(device.deviceId)}</td><td>${esc(device.name || '-')}</td><td>${esc(protocolOf(device).toUpperCase())}</td>
        <td>${device.status ? '<span class="online">在线</span>' : '<span class="offline">离线</span>'}</td>
        <td>${shared.has(device.deviceId) ? '<span class="status-pill ok">已共享</span>' : '<span class="status-pill off">未共享</span>'}</td>
      </tr>`).join('');
      $('cascadeTable').innerHTML = rows ? `<table><thead><tr><th>共享</th><th>设备编号</th><th>名称</th><th>协议</th><th>状态</th><th>级联状态</th></tr></thead><tbody>${rows}</tbody></table>` : '<div class="empty">暂无可共享设备</div>';
    }

    function renderUsers() {
      const rows = state.users.map(user => `<tr>
        <td>${esc(user.username)}</td><td>${esc(user.role)}</td><td>${esc(user.status)}</td><td>${esc(user.lastLogin || '-')}</td>
        <td><div class="actions"><button class="btn" data-user-toggle="${attr(user.username)}" type="button">${user.status === '启用' ? '停用' : '启用'}</button><button class="btn red" data-user-delete="${attr(user.username)}" type="button" ${user.username === 'admin' ? 'disabled' : ''}>删除</button></div></td>
      </tr>`).join('');
      $('userTable').innerHTML = `<table><thead><tr><th>用户名</th><th>角色</th><th>状态</th><th>最近登录</th><th>操作</th></tr></thead><tbody>${rows}</tbody></table>`;
    }

    function renderLogs() {
      const keyword = $('logKeyword').value.trim().toLowerCase();
      const level = $('logLevel').value;
      const logs = state.logs.filter(log => {
        const hay = `${log.action} ${log.detail}`.toLowerCase();
        if (keyword && !hay.includes(keyword)) return false;
        if (level && log.level !== level) return false;
        return true;
      });
      $('logTotal').textContent = `共 ${logs.length} 条`;
      if (!logs.length) {
        $('logTable').innerHTML = '<div class="empty">暂无操作日志</div>';
        return;
      }
      $('logTable').innerHTML = `<table><thead><tr><th>时间</th><th>级别</th><th>操作</th><th>内容</th></tr></thead><tbody>${logs.map(log => `
        <tr><td>${fmtDateTime(log.time)}</td><td>${esc(log.level)}</td><td>${esc(log.action)}</td><td>${esc(log.detail || '-')}</td></tr>
      `).join('')}</tbody></table>`;
    }

    function fillConfigForm() {
      const cfg = { ...defaultConfig, ...state.config };
      $('cfgTitle').value = cfg.title;
      $('cfgProtocol').value = cfg.defaultProtocol;
      $('cfgSipId').value = cfg.sipServerId;
      $('cfgSipDomain').value = cfg.sipDomain;
      $('cfgSipIp').value = cfg.sipIp;
      $('cfgSipPort').value = cfg.sipPort;
      $('cfgHlsBase').value = cfg.hlsBase;
      $('cfgRtspBase').value = cfg.rtspBase;
      $('cfgRtmpBase').value = cfg.rtmpBase;
      $('cfgWebrtcBase').value = cfg.webrtcBase;
      $('cfgFlvBase').value = cfg.flvBase;
      $('cfgKeepalive').value = cfg.keepalive;
      $('cfgMaxDevices').value = cfg.maxDevices;
    }

    function saveConfigForm() {
      state.config = {
        title: $('cfgTitle').value.trim() || 'VMS-lite',
        defaultProtocol: $('cfgProtocol').value,
        sipServerId: $('cfgSipId').value.trim(),
        sipDomain: $('cfgSipDomain').value.trim(),
        sipIp: $('cfgSipIp').value.trim(),
        sipPort: $('cfgSipPort').value.trim(),
        hlsBase: $('cfgHlsBase').value.trim(),
        rtspBase: $('cfgRtspBase').value.trim(),
        rtmpBase: $('cfgRtmpBase').value.trim(),
        webrtcBase: $('cfgWebrtcBase').value.trim(),
        flvBase: $('cfgFlvBase').value.trim(),
        keepalive: $('cfgKeepalive').value.trim(),
        maxDevices: $('cfgMaxDevices').value.trim()
      };
      saveJson('vmsLiteConfig', state.config);
      document.title = state.config.title;
      addLog('INFO', '保存基础配置', state.config.title);
      show('基础配置已保存');
    }

    function baseConfigTableHtml() {
      const cfg = { ...defaultConfig, ...state.config };
      return `<table><thead><tr><th>配置项</th><th>当前值</th><th>来源</th></tr></thead><tbody>
        <tr><td>HTTP 端口</td><td>8080</td><td>服务配置</td></tr>
        <tr><td>SIP 服务编号</td><td>${esc(cfg.sipServerId)}</td><td>本地配置</td></tr>
        <tr><td>SIP 监听</td><td>${esc(cfg.sipIp)}:${esc(cfg.sipPort)}</td><td>本地配置</td></tr>
        <tr><td>HLS 基地址</td><td>${esc(cfg.hlsBase)}</td><td>本地配置</td></tr>
        <tr><td>RTSP 基地址</td><td>${esc(cfg.rtspBase)}</td><td>本地配置</td></tr>
        <tr><td>RTMP 基地址</td><td>${esc(cfg.rtmpBase)}</td><td>本地配置</td></tr>
        <tr><td>WebRTC 基地址</td><td>${esc(cfg.webrtcBase)}</td><td>本地配置</td></tr>
        <tr><td>FLV 基地址</td><td>${esc(cfg.flvBase)}</td><td>本地配置</td></tr>
        <tr><td>心跳超时</td><td>${esc(cfg.keepalive)} 秒</td><td>本地配置</td></tr>
        <tr><td>最大设备数</td><td>${esc(cfg.maxDevices)}</td><td>本地配置</td></tr>
      </tbody></table>`;
    }

    function renderBaseConfig() {
      $('baseConfigTable').innerHTML = baseConfigTableHtml();
    }

    function renderVersion() {
      const status = state.status || {};
      $('versionNo').textContent = status.version || '1.0.0';
      $('versionUptime').textContent = formatDuration(status.uptime || 0);
      $('versionTable').innerHTML = `<table><thead><tr><th>项目</th><th>值</th></tr></thead><tbody>
        <tr><td>产品名称</td><td>VMS-lite</td></tr>
        <tr><td>运行版本</td><td>${esc(status.version || '1.0.0')}</td></tr>
        <tr><td>运行时长</td><td>${formatDuration(status.uptime || 0)}</td></tr>
        <tr><td>设备数量</td><td>${state.devices.length}</td></tr>
        <tr><td>在线设备</td><td>${state.devices.filter(d => d.status).length}</td></tr>
        <tr><td>活动流</td><td>${state.streams.length}</td></tr>
        <tr><td>前端模块</td><td>概览、设备、分屏、地图、录像、报警、级联、用户、日志、配置</td></tr>
      </tbody></table>`;
      $('featureTable').innerHTML = `<table><tbody>
        <tr><td>GB28181 设备接入</td><td><span class="online">支持</span></td></tr>
        <tr><td>RTSP 拉流接入</td><td><span class="online">支持</span></td></tr>
        <tr><td>HLS 实况预览</td><td><span class="online">支持</span></td></tr>
        <tr><td>云端录像</td><td><span class="offline">Lite 配置态</span></td></tr>
        <tr><td>国标级联</td><td><span class="online">支持</span></td></tr>
      </tbody></table>`;
    }

    $('deviceForm').addEventListener('submit', async event => {
      event.preventDefault();
      const protocol = $('deviceProtocol').value;
      const payload = {
        deviceId: $('deviceId').value.trim(),
        name: $('deviceName').value.trim(),
        protocol,
        ip: $('deviceIp').value.trim(),
        port: Number($('devicePort').value || ({ rtsp: 554, rtmp: 1935, flv: 80, webrtc: 8889 }[protocol] || 5060)),
        sourceUrl: $('deviceRtspUrl').value.trim(),
        rtspUrl: $('deviceRtspUrl').value.trim()
      };
      try {
        const saved = await api('/api/devices', { method: 'POST', headers: { 'Content-Type': 'application/json' }, body: JSON.stringify(payload) });
        upsertDeviceState(saved);
        state.deviceFocusId = saved.deviceId;
        $('deviceKeyword').value = '';
        $('typeFilter').value = '';
        $('statusFilter').value = '';
        renderDevices();
        show('设备已添加');
        addLog('INFO', '添加设备', `${payload.deviceId} ${protocol.toUpperCase()}`);
        event.target.reset();
        $('devicePort').value = 5060;
        syncProtocolFields();
        closeModal('addModal');
        setView('devices');
        refresh();
      } catch (err) { show(err.message); }
    });

    document.querySelectorAll('.nav-item').forEach(item => item.addEventListener('click', () => setView(item.dataset.view)));
    document.querySelectorAll('[data-close]').forEach(btn => btn.addEventListener('click', () => closeModal(btn.dataset.close)));
    document.querySelectorAll('[data-preview-protocol]').forEach(btn => {
      btn.addEventListener('click', () => selectPreviewProtocol(btn.dataset.previewProtocol));
    });
    $('openAdd').addEventListener('click', () => openModal('addModal'));
    $('deviceProtocol').addEventListener('change', syncProtocolFields);
    $('deviceKeyword').addEventListener('input', renderDevices);
    $('typeFilter').addEventListener('change', renderDevices);
    $('statusFilter').addEventListener('change', renderDevices);
    $('channelKeyword').addEventListener('input', () => { if (state.selectedDevice) renderChannels(state.selectedDevice); });
    $('clearSearch').addEventListener('click', () => { $('deviceKeyword').value = ''; renderDevices(); });
    $('backFromDevices').addEventListener('click', () => setView('overview'));
    $('backToDevices').addEventListener('click', () => setView('devices'));
    $('deviceDetailDelete').addEventListener('click', () => {
      if (state.detailDeviceId) deleteDevice(state.detailDeviceId);
    });
    $('deviceTable').addEventListener('click', event => {
      const btn = event.target.closest('[data-action]');
      if (!btn) return;
      const id = btn.dataset.id;
      if (btn.dataset.action === 'play') playDevice(id);
      if (btn.dataset.action === 'stop') stopDevice(id);
      if (btn.dataset.action === 'detail') showDetail(id);
      if (btn.dataset.action === 'delete') deleteDevice(id);
      if (btn.dataset.action === 'channels') {
        const device = state.devices.find(d => d.deviceId === id);
        if (device) { renderChannels(device); setView('channels'); }
      }
    });
    $('channelTable').addEventListener('click', event => {
      const btn = event.target.closest('[data-action]');
      if (!btn) return;
      if (btn.dataset.action === 'play') playDevice(btn.dataset.id);
      if (btn.dataset.action === 'stop') stopDevice(btn.dataset.id);
      if (btn.dataset.action === 'record') { show('轻量版展示录像计划状态，未启动云端录像服务'); addLog('WARN', '打开设备录像', btn.dataset.id); }
    });

    document.querySelectorAll('[data-split-layout]').forEach(btn => btn.addEventListener('click', () => {
      state.splitLayout = Number(btn.dataset.splitLayout);
      if (state.activeSplitCell >= state.splitLayout) state.activeSplitCell = 0;
      renderSplitBoard();
    }));
    $('splitDeviceList').addEventListener('click', event => {
      const item = event.target.closest('[data-split-device]');
      if (!item) return;
      const id = item.dataset.splitDevice;
      const device = state.devices.find(d => d.deviceId === id);
      if (!device || !canPlayDevice(device)) { show('设备当前不可播放'); return; }
      playDevice(id, { previewModal: false, cellIndex: state.activeSplitCell });
    });
    $('splitBoard').addEventListener('click', event => {
      const open = event.target.closest('[data-cell-open]');
      const stop = event.target.closest('[data-cell-stop]');
      if (open) {
        const cell = state.splitCells[Number(open.dataset.cellOpen)];
        const device = state.devices.find(d => d.deviceId === cell?.deviceId);
        if (cell?.hlsUrl) preview(cell, device);
        return;
      }
      if (stop) {
        const cell = state.splitCells[Number(stop.dataset.cellStop)];
        if (cell?.deviceId) stopDevice(cell.deviceId);
        return;
      }
      const cellEl = event.target.closest('.split-cell');
      if (cellEl) {
        state.activeSplitCell = Number(cellEl.dataset.cell);
        updateActiveSplitCell();
      }
    });
    $('splitRefresh').addEventListener('click', refresh);
    $('splitStopAll').addEventListener('click', async () => {
      const ids = [...new Set(state.splitCells.filter(Boolean).map(cell => cell.deviceId))];
      for (const id of ids) await api(`/api/devices/${encodeURIComponent(id)}/stop`, { method: 'POST' }).catch(() => {});
      state.splitCells = Array.from({ length: 9 }, () => null);
      destroyAllSplitVideos();
      addLog('INFO', '停止分屏', `${ids.length} 路`);
      renderSplitBoard();
      refresh();
    });

    $('mapKeyword').addEventListener('input', renderMap);
    $('mapStatus').addEventListener('change', () => {
      state.mapQuickFilter = 'all';
      renderMap();
    });
    $('mapStats').addEventListener('click', event => {
      const stat = event.target.closest('[data-map-filter]');
      if (!stat) return;
      state.mapQuickFilter = stat.dataset.mapFilter;
      $('mapStatus').value = '';
      renderMap();
    });
    $('mapLocateOnline').addEventListener('click', () => {
      const onlineDevices = state.devices.filter(device => device.status);
      const currentIndex = onlineDevices.findIndex(device => device.deviceId === state.mapFocus);
      const device = onlineDevices.length ? onlineDevices[(currentIndex + 1) % onlineDevices.length] : null;
      state.mapQuickFilter = 'all';
      $('mapStatus').value = '';
      state.mapFocus = device?.deviceId || '';
      renderMap();
      centerMapOnDevice(device);
      show(device ? `已定位 ${device.name || device.deviceId}` : '暂无在线设备');
    });
    $('mapClearFocus').addEventListener('click', () => { state.mapFocus = ''; renderMap(); });
    $('mapAutoLayout').addEventListener('click', () => {
      autoLayoutMap(filteredMapDevices().length ? filteredMapDevices() : state.devices);
      renderMap();
      show('地图点位已自动布局');
    });
    $('mapSettings').addEventListener('click', () => {
      fillMapSettingsForm();
      openModal('mapSettingsModal');
    });
    $('mapFullscreen').addEventListener('click', toggleMapFullscreen);
    $('mapImageOpacity').addEventListener('input', () => {
      $('mapImageOpacityValue').textContent = `${$('mapImageOpacity').value}%`;
    });
    $('mapSettingsReset').addEventListener('click', () => {
      $('mapTitleInput').value = defaultMapSettings.title;
      $('mapImageInput').value = '';
      $('mapImageOpacity').value = String(defaultMapSettings.imageOpacity);
      $('mapImageOpacityValue').textContent = `${defaultMapSettings.imageOpacity}%`;
      $('mapShowGrid').value = defaultMapSettings.showGrid ? '1' : '0';
    });
    $('mapSettingsApply').addEventListener('click', applyMapSettings);
    $('mapSave').addEventListener('click', async () => {
      const remoteSaved = await saveMapPositions();
      show(remoteSaved ? '地图点位已保存' : '地图点位已保存到本机浏览器，服务端暂不可写');
    });
    $('mapReset').addEventListener('click', () => {
      if (!confirm('清空所有地图点位？')) return;
      state.mapPositions = {};
      saveMapPositions();
      renderMap();
      show('地图点位已清空');
    });
    $('mapStage').addEventListener('pointerdown', event => {
      const point = event.target.closest('[data-map-device]');
      if (point) {
        state.mapFocus = point.dataset.mapDevice;
        mapDrag = { id: point.dataset.mapDevice, moved: false };
        point.classList.add('dragging');
        point.setPointerCapture?.(event.pointerId);
        event.preventDefault();
        return;
      }
      if (event.target.closest('[data-map-view], [data-map-action], .map-focus-panel')) return;
      const stage = $('mapStage');
      mapPan = {
        startX: event.clientX,
        startY: event.clientY,
        panX: state.mapSettings.panX,
        panY: state.mapSettings.panY,
        moved: false
      };
      stage.classList.add('panning');
      stage.setPointerCapture?.(event.pointerId);
      event.preventDefault();
    });
    $('mapStage').addEventListener('pointermove', event => {
      if (mapDrag) {
        mapDrag.moved = true;
        mapSuppressClick = true;
        moveMapPoint(mapDrag.id, event);
        return;
      }
      if (mapPan) {
        const dx = event.clientX - mapPan.startX;
        const dy = event.clientY - mapPan.startY;
        mapPan.moved = mapPan.moved || Math.abs(dx) > 2 || Math.abs(dy) > 2;
        state.mapSettings.panX = mapPan.panX + dx;
        state.mapSettings.panY = mapPan.panY + dy;
        updateMapCanvas();
      }
    });
    $('mapStage').addEventListener('pointerup', event => {
      if (mapDrag) {
        const point = [...$('mapStage').querySelectorAll('[data-map-device]')].find(item => item.dataset.mapDevice === mapDrag.id);
        point?.classList.remove('dragging');
        saveMapPositions();
        const wasMoved = mapDrag.moved;
        mapDrag = null;
        renderMap();
        if (wasMoved) window.setTimeout(() => { mapSuppressClick = false; }, 0);
        return;
      }
      if (mapPan) {
        const wasMoved = mapPan.moved;
        mapPan = null;
        $('mapStage').classList.remove('panning');
        saveMapSettingsLocal();
        if (wasMoved) {
          saveMapPositions();
          mapSuppressClick = true;
          window.setTimeout(() => { mapSuppressClick = false; }, 0);
        }
      }
    });
    $('mapStage').addEventListener('pointercancel', () => {
      mapDrag = null;
      mapPan = null;
      $('mapStage').classList.remove('panning');
    });
    $('mapStage').addEventListener('wheel', event => {
      if (event.target.closest('.map-focus-panel, .map-controls')) return;
      const rect = $('mapStage').getBoundingClientRect();
      setMapZoom(state.mapSettings.zoom + (event.deltaY < 0 ? .1 : -.1), event.clientX - rect.left, event.clientY - rect.top);
      event.preventDefault();
    }, { passive: false });
    $('mapStage').addEventListener('click', event => {
      if (mapSuppressClick) {
        mapSuppressClick = false;
        return;
      }
      const viewAction = event.target.closest('[data-map-view]');
      if (viewAction) {
        if (viewAction.dataset.mapView === 'zoom-in') setMapZoom(state.mapSettings.zoom + .2);
        if (viewAction.dataset.mapView === 'zoom-out') setMapZoom(state.mapSettings.zoom - .2);
        if (viewAction.dataset.mapView === 'reset-view') resetMapView();
        if (viewAction.dataset.mapView === 'fullscreen') toggleMapFullscreen();
        return;
      }
      const action = event.target.closest('[data-map-action]');
      if (action) {
        const id = action.dataset.id;
        const device = state.devices.find(d => d.deviceId === id);
        const stream = streamForDevice(id);
        if (action.dataset.mapAction === 'play') {
          stream ? preview(stream, device, (state.config.defaultProtocol || 'HLS').toLowerCase()) : playDevice(id);
        }
        if (action.dataset.mapAction === 'detail') showDetail(id);
        return;
      }
      const point = event.target.closest('[data-map-device]');
      if (!point) return;
      state.mapFocus = point.dataset.mapDevice;
      renderMap();
    });
    document.addEventListener('fullscreenchange', () => {
      if (state.currentView === 'map') window.setTimeout(updateMapCanvas, 0);
    });
    $('mapTable').addEventListener('click', event => {
      const btn = event.target.closest('[data-action]');
      if (!btn) return;
      const id = btn.dataset.id;
      if (btn.dataset.action === 'focus') {
        state.mapFocus = id;
        renderMap();
        centerMapOnDevice(state.devices.find(device => device.deviceId === id));
      }
      if (btn.dataset.action === 'play') {
        const device = state.devices.find(d => d.deviceId === id);
        const stream = streamForDevice(id);
        stream ? preview(stream, device, (state.config.defaultProtocol || 'HLS').toLowerCase()) : playDevice(id);
      }
    });

    $('analysisConfigSave').addEventListener('click', async () => {
      state.intelligence = normalizeIntelligence({
        ...state.intelligence,
        enabled: $('analysisEnabled').value === '1',
        runtimePath: $('analysisRuntimePath').value.trim(),
        modelRoot: $('analysisModelRoot').value.trim(),
        callbackToken: $('analysisCallbackToken').value.trim()
      });
      await saveIntelligence();
    });
    $('pipelineSelect').addEventListener('change', event => {
      pipelineEditor.pipelineId = event.target.value;
      pipelineEditor.nodeId = currentPipeline()?.nodes[0]?.id || '';
      renderPipelineConfiguration();
    });
    $('pipelineCreate').addEventListener('click', () => {
      const pipeline = createPipeline('person');
      state.intelligence.pipelines.push(pipeline);
      openPipelineEditor(pipeline.id);
    });
    $('pipelineDelete').addEventListener('click', () => {
      const pipeline = currentPipeline();
      if (!pipeline) return;
      removePipeline(pipeline.id);
    });
    $('pipelineTable').addEventListener('click', event => {
      const button = event.target.closest('[data-pipeline-manage]');
      if (!button) return;
      const pipeline = state.intelligence.pipelines.find(item => item.id === button.dataset.id);
      if (!pipeline) return;
      if (button.dataset.pipelineManage === 'edit') {
        openPipelineEditor(pipeline.id);
      }
      if (button.dataset.pipelineManage === 'delete') removePipeline(pipeline.id);
    });
    $('pipelineSave').addEventListener('click', async () => {
      if (!state.intelligence.pipelines.length) { show('请先新建至少一个 Pipeline'); return; }
      if (await saveIntelligence()) {
        addLog('INFO', '保存智能 Pipeline 配置', `${state.intelligence.pipelines.length} 条 Pipeline`);
        show('智能 Pipeline 配置已保存');
        closePipelineEditor();
      }
    });
    $('pipelineEditorClose').addEventListener('click', closePipelineEditor);
    $('pipelineName').addEventListener('change', event => {
      const pipeline = currentPipeline();
      if (!pipeline) return;
      pipeline.name = event.target.value.trim() || pipeline.name;
      renderPipelineConfiguration();
    });
    $('pipelineType').addEventListener('change', event => {
      const pipeline = currentPipeline();
      if (!pipeline) return;
      const previousType = pipeline.type;
      pipeline.type = event.target.value;
      pipeline.nodes.forEach(node => { if (node.type === previousType) node.type = pipeline.type; });
      renderPipelineConfiguration();
    });
    $('pipelineEnabled').addEventListener('change', event => {
      const pipeline = currentPipeline();
      if (!pipeline) return;
      pipeline.enabled = event.target.value === '1';
      renderPipelineConfiguration();
    });
    $('pipelineNodeName').addEventListener('change', event => {
      const node = currentPipelineNode();
      if (!node) return;
      node.name = event.target.value.trim() || node.name;
      renderPipelineCanvas();
    });
    $('pipelineNodeKind').addEventListener('change', event => {
      const node = currentPipelineNode();
      if (!node) return;
      node.kind = event.target.value;
      renderPipelineCanvas();
    });
    $('pipelineNodeType').addEventListener('change', event => {
      const node = currentPipelineNode();
      if (!node) return;
      node.type = event.target.value;
      renderPipelineCanvas();
    });
    $('pipelineNodeModelDir').addEventListener('change', event => {
      const node = currentPipelineNode();
      if (!node) return;
      node.modelDir = event.target.value.trim();
      renderPipelineCanvas();
    });
    $('pipelineNodeDelete').addEventListener('click', () => {
      const pipeline = currentPipeline();
      const node = currentPipelineNode(pipeline);
      if (!pipeline || !node) return;
      pipeline.nodes = pipeline.nodes.filter(item => item.id !== node.id);
      pipeline.edges = pipeline.edges.filter(edge => edge.from !== node.id && edge.to !== node.id);
      pipelineEditor.nodeId = pipeline.nodes[0]?.id || '';
      renderPipelineConfiguration();
    });
    document.querySelectorAll('[data-pipeline-node]').forEach(button => {
      button.addEventListener('click', () => {
        const pipeline = currentPipeline();
        if (!pipeline) { show('请先新建 Pipeline'); return; }
        const node = createPipelineNode(button.dataset.pipelineNode, pipeline.type, pipeline.nodes.length);
        node.x = Math.min(76, 7 + (pipeline.nodes.length % 4) * 21);
        node.y = Math.min(80, 12 + Math.floor(pipeline.nodes.length / 4) * 28);
        const previous = pipeline.nodes[pipeline.nodes.length - 1];
        pipeline.nodes.push(node);
        if (previous) pipeline.edges.push({ from: previous.id, to: node.id });
        pipelineEditor.nodeId = node.id;
        renderPipelineConfiguration();
      });
    });
    $('pipelineCanvas').addEventListener('pointerdown', event => {
      const element = event.target.closest('[data-pipeline-node-id]');
      if (!element) return;
      const pipeline = currentPipeline();
      const node = pipeline?.nodes.find(item => item.id === element.dataset.pipelineNodeId);
      if (!node) return;
      pipelineEditor.nodeId = node.id;
      pipelineEditor.dragging = { nodeId: node.id, pointerId: event.pointerId };
      element.setPointerCapture?.(event.pointerId);
      $('pipelineCanvas').querySelectorAll('.pipeline-node').forEach(item => item.classList.toggle('selected', item.dataset.pipelineNodeId === node.id));
      syncPipelineSettings();
      event.preventDefault();
    });
    $('pipelineCanvas').addEventListener('pointermove', event => {
      const dragging = pipelineEditor.dragging;
      if (!dragging || dragging.pointerId !== event.pointerId) return;
      const pipeline = currentPipeline();
      const node = pipeline?.nodes.find(item => item.id === dragging.nodeId);
      if (!node) return;
      const canvas = $('pipelineCanvas');
      const rect = canvas.getBoundingClientRect();
      node.x = Math.round(Math.max(0, Math.min(76, (event.clientX - rect.left) / rect.width * 100 - 8)));
      node.y = Math.round(Math.max(0, Math.min(80, (event.clientY - rect.top) / rect.height * 100 - 8)));
      const element = canvas.querySelector(`[data-pipeline-node-id="${CSS.escape(node.id)}"]`);
      if (element) { element.style.left = `${node.x}%`; element.style.top = `${node.y}%`; }
      refreshPipelineFlow();
    });
    $('pipelineCanvas').addEventListener('pointerup', event => {
      if (pipelineEditor.dragging?.pointerId === event.pointerId) pipelineEditor.dragging = null;
    });
    $('analysisRuntimeStart').addEventListener('click', () => setAnalysisRuntimeEnabled(true));
    $('analysisRuntimeStop').addEventListener('click', () => setAnalysisRuntimeEnabled(false));
    $('analysisPlanAdd').addEventListener('click', () => {
      if (!fillAnalysisPlanDevices()) {
        show('请先添加可用视频设备');
        return;
      }
      openAnalysisPlanEditor();
    });
    document.querySelectorAll('[data-analysis-scope]').forEach(button => {
      button.addEventListener('click', () => setAnalysisScope(button.dataset.analysisScope));
    });
    $('analysisPlanPipeline').addEventListener('change', syncAnalysisPlanPipeline);
    $('analysisReferenceInput').addEventListener('change', async event => {
      const files = [...event.target.files].slice(0, Math.max(0, 3 - (analysisPlanEditor.referenceImages || []).length));
      for (const file of files) {
        try { analysisPlanEditor.referenceImages.push(await compressAnalysisReference(file)); }
        catch (err) { show(`图片处理失败：${err.message}`); }
      }
      event.target.value = '';
      renderAnalysisReferences();
    });
    $('analysisReferenceGallery').addEventListener('click', event => {
      const button = event.target.closest('[data-analysis-reference-remove]');
      if (!button) return;
      analysisPlanEditor.referenceImages.splice(Number(button.dataset.analysisReferenceRemove), 1);
      renderAnalysisReferences();
    });
    $('analysisPlanDevice').addEventListener('change', () => { updateAnalysisRoiCamera(); loadAnalysisRoiPreview(); });
    $('analysisBatchDevicePicker').addEventListener('change', () => { updateAnalysisRoiCamera(); loadAnalysisRoiPreview(); });
    $('analysisRoiDraw').addEventListener('click', () => {
      analysisPlanEditor.drawing = true;
      renderAnalysisRoi();
      show('请在画面中依次点击 ROI 顶点，点击蓝色起点完成闭合');
    });
    $('analysisRoiClear').addEventListener('click', () => {
      analysisPlanEditor.roi = [];
      analysisPlanEditor.drawing = false;
      renderAnalysisRoi();
    });
    $('analysisRoiSave').addEventListener('click', () => {
      if (analysisPlanEditor.roi.length < 3) { show('请绘制至少 3 个顶点的 ROI 防护区'); return; }
      if (analysisPlanEditor.drawing) { show('请点击蓝色起点闭合 ROI 后保存'); return; }
      analysisPlanEditor.roi = analysisPlanEditor.roi.map(point => ({ x: point.x, y: point.y }));
      renderAnalysisRoi();
      show('ROI 区域已保存，请继续配置并点击保存方案');
    });
    $('analysisRoiStage').addEventListener('click', event => {
      if (!analysisPlanEditor.drawing) { show('请先点击“绘制”'); return; }
      const rect = $('analysisRoiStage').getBoundingClientRect();
      if (!rect.width || !rect.height) return;
      const point = {
        x: Math.max(0, Math.min(1000, Math.round((event.clientX - rect.left) / rect.width * 1000))),
        y: Math.max(0, Math.min(563, Math.round((event.clientY - rect.top) / rect.height * 563)))
      };
      const points = analysisPlanEditor.roi;
      const first = points[0];
      const closeDistance = 28;
      if (points.length >= 3 && first && Math.hypot(point.x - first.x, point.y - first.y) <= closeDistance) {
        analysisPlanEditor.drawing = false;
        renderAnalysisRoi();
        show('ROI 已闭合');
        return;
      }
      points.push(point);
      renderAnalysisRoi();
    });
    $('analysisTripwireDraw').addEventListener('click', () => {
      analysisPlanEditor.tripwire = [];
      analysisPlanEditor.tripwireDrawing = true;
      renderAnalysisTripwire();
      show('请依次点击绊线起点和终点');
    });
    $('analysisTripwireClear').addEventListener('click', () => {
      analysisPlanEditor.tripwire = [];
      analysisPlanEditor.tripwireDrawing = false;
      renderAnalysisTripwire();
    });
    $('analysisTripwireStage').addEventListener('click', event => {
      if (!analysisPlanEditor.tripwireDrawing) { show('请先点击“绘制”'); return; }
      const rect = $('analysisTripwireStage').getBoundingClientRect();
      if (!rect.width || !rect.height) return;
      analysisPlanEditor.tripwire.push({
        x: Math.max(0, Math.min(1000, Math.round((event.clientX - rect.left) / rect.width * 1000))),
        y: Math.max(0, Math.min(563, Math.round((event.clientY - rect.top) / rect.height * 563)))
      });
      if (analysisPlanEditor.tripwire.length >= 2) analysisPlanEditor.tripwireDrawing = false;
      renderAnalysisTripwire();
    });
    $('analysisPlanForm').addEventListener('submit', async event => {
      event.preventDefault();
      const wasEditing = analysisPlanEditor.mode === 'edit';
      const selectedIds = analysisPlanEditor.scope === 'batch'
        ? [...document.querySelectorAll('[data-analysis-batch-device]:checked')].map(input => input.dataset.analysisBatchDevice)
        : [$('analysisPlanDevice').value].filter(Boolean);
      if (!selectedIds.length) { show('请选择需要配置的相机'); return; }
      const ruleMode = analysisRuleMode();
      if (ruleMode === 'perimeter' && analysisPlanEditor.roi.length < 3) { show('请绘制至少 3 个顶点的 ROI 防护区'); return; }
      if (ruleMode === 'perimeter' && analysisPlanEditor.drawing) { show('请点击蓝色起点闭合 ROI 后保存'); return; }
      if (ruleMode === 'tripwire' && analysisPlanEditor.tripwire.length !== 2) { show('请绘制绊线起点和终点'); return; }
      if (ruleMode === 'target' && !analysisPlanEditor.referenceImages.length) { show('请至少添加一张目标图片'); return; }
      const planType = $('analysisPlanType').value;
      const targetTypes = ruleMode === 'target'
        ? [planType === 'vehicle' ? 'vehicle' : 'person']
        : [
            $('analysisTargetPerson').checked ? 'person' : '',
            $('analysisTargetVehicle').checked ? 'vehicle' : ''
          ].filter(Boolean);
      if (!targetTypes.length) { show('请至少选择一种检测对象'); return; }
      const baseName = $('analysisPlanName').value.trim();
      if (!baseName) { show('请输入方案名称'); return; }
      const pipeline = analysisPlanPipeline($('analysisPlanPipeline').value);
      if (!pipeline || !pipeline.enabled) {
        show('请选择已启用的 Pipeline 后再保存布控方案');
        return;
      }
      const basePlan = {
        type: pipeline.type,
        pipelineId: pipeline.id,
        zone: ruleMode === 'perimeter' ? $('analysisPlanZone').value.trim() : '',
        targetTypes,
        confidence: Number($('analysisPlanConfidence').value),
        regionOverlap: Number($('analysisPlanOverlap').value),
        trackingFrames: Number($('analysisPlanTrackFrames').value),
        cooldownSeconds: Number($('analysisPlanCooldown').value),
        enableWhitelist: ruleMode === 'target' && $('analysisPlanWhitelist').checked,
        whitelistThreshold: Number($('analysisPlanWhitelistThreshold').value),
        roi: ruleMode === 'perimeter' ? analysisPlanEditor.roi.map(point => ({ x: point.x, y: point.y })) : [],
        tripwire: ruleMode === 'tripwire' ? analysisPlanEditor.tripwire.map(point => ({ x: point.x, y: point.y })) : [],
        referenceImages: ruleMode === 'target' ? [...analysisPlanEditor.referenceImages] : [],
        recordEnabled: ruleMode !== 'target' && $('analysisPlanRecordEnabled').checked,
        maxRecordSeconds: Number($('analysisPlanRecordMax').value),
        preSeconds: Number($('analysisPlanPre').value),
        postSeconds: Number($('analysisPlanPost').value),
        updatedAt: Date.now()
      };
      if (wasEditing) {
        const index = state.intelligence.plans.findIndex(plan => plan.id === analysisPlanEditor.planId);
        if (index < 0) { show('方案不存在'); return; }
        const existing = state.intelligence.plans[index];
        state.intelligence.plans[index] = { ...existing, ...basePlan, name: baseName, deviceId: selectedIds[0], armed: existing.armed, running: existing.running };
      } else {
        const timestamp = Date.now();
        const newPlans = selectedIds.map((deviceId, index) => {
          const device = state.devices.find(item => item.deviceId === deviceId);
          return {
            ...basePlan,
            id: `plan-${timestamp}-${index}-${Math.random().toString(36).slice(2, 7)}`,
            name: selectedIds.length > 1 ? `${baseName} · ${device?.name || deviceId}`.slice(0, 64) : baseName,
            deviceId,
            armed: true,
            running: false
          };
        });
        newPlans.forEach(plan => {
          const existingIndex = state.intelligence.plans.findIndex(item => item.deviceId === plan.deviceId);
          if (existingIndex >= 0) {
            const existing = state.intelligence.plans[existingIndex];
            state.intelligence.plans[existingIndex] = { ...existing, ...plan, id: existing.id, armed: true, running: existing.running };
          } else {
            state.intelligence.plans.push(plan);
          }
        });
      }
      if (await saveIntelligence()) {
        addLog('INFO', wasEditing ? '更新算法方案' : '创建算法方案', baseName);
        if (!wasEditing && selectedIds.length === 1) {
          const saved = state.intelligence.plans.find(plan => plan.deviceId === selectedIds[0]);
          if (saved) analysisPlanEditor = { ...analysisPlanEditor, mode: 'edit', planId: saved.id };
        }
        show(`${wasEditing ? '布控方案已更新' : `已创建 ${selectedIds.length} 个相机方案`}，可关闭窗口后点击启动`);
      }
    });
    $('analysisPlanTable').addEventListener('click', async event => {
      const button = event.target.closest('[data-analysis-plan]');
      if (!button) return;
      if (button.dataset.analysisPlan === 'create') {
        openAnalysisPlanEditor(null, button.dataset.deviceId);
        return;
      }
      const plan = state.intelligence.plans.find(item => item.id === button.dataset.id);
      if (!plan) return;
      if (button.dataset.analysisPlan === 'deploy') {
        openAnalysisPlanEditor(plan);
        return;
      }
      if (button.dataset.analysisPlan === 'start') {
        if (!planUsesActivePipeline(plan)) {
          show('请先点击布控，为该相机关联已启用的 Pipeline');
          return;
        }
        const previous = normalizeIntelligence(state.intelligence);
        analysisPlanRuntimeStates.set(plan.id, 'starting');
        renderIntelligence();
        const startingPlan = state.intelligence.plans.find(item => item.id === plan.id);
        if (!startingPlan) return;
        startingPlan.running = true;
        startingPlan.updatedAt = Date.now();
        state.intelligence.enabled = true;
        if (await saveIntelligence({ silent: true })) {
          try {
            await api('/api/intelligence/runtime', {
              method: 'POST', headers: { 'Content-Type': 'application/json' }, body: JSON.stringify({ enabled: true })
            });
            analysisPlanRuntimeStates.delete(plan.id);
            renderIntelligence();
            addLog('INFO', '启动单相机智能分析', plan.name);
            show(`${plan.name} 智能分析已启动`);
          } catch (err) {
            state.intelligence = previous;
            await saveIntelligence({ silent: true });
            analysisPlanRuntimeStates.set(plan.id, 'failed');
            renderIntelligence();
            show(`${plan.name} 智能分析启动失败：${err.message}`);
          }
        } else {
          state.intelligence = previous;
          analysisPlanRuntimeStates.set(plan.id, 'failed');
          renderIntelligence();
          show(`${plan.name} 智能分析启动失败`);
        }
      }
      if (button.dataset.analysisPlan === 'stop') {
        const previous = normalizeIntelligence(state.intelligence);
        plan.running = false;
        plan.updatedAt = Date.now();
        analysisPlanRuntimeStates.delete(plan.id);
        if (await saveIntelligence({ silent: true })) {
          try {
            // The backend supervises all workers as one group. Stop the group
            // before restarting only the plans that remain runnable.
            await api('/api/intelligence/runtime', {
              method: 'POST', headers: { 'Content-Type': 'application/json' }, body: JSON.stringify({ enabled: false })
            });
            const hasRunningPlan = state.intelligence.plans.some(item => item.running && planUsesActivePipeline(item) && state.devices.some(device => device.deviceId === item.deviceId && device.rtspUrl));
            await api('/api/intelligence/runtime', {
              method: 'POST', headers: { 'Content-Type': 'application/json' }, body: JSON.stringify({ enabled: hasRunningPlan })
            });
            if (!hasRunningPlan) {
              state.intelligence.enabled = false;
              await saveIntelligence({ silent: true });
            }
          } catch (err) {
            state.intelligence = previous;
            await saveIntelligence({ silent: true });
            renderIntelligence();
            show(`${plan.name} 停止失败：${err.message}`);
            return;
          }
          addLog('INFO', '停止单相机智能分析', plan.name);
          show(`${plan.name} 智能分析已停止`);
        } else {
          const failedPlan = state.intelligence.plans.find(item => item.id === plan.id);
          if (failedPlan) failedPlan.running = true;
          renderIntelligence();
          show(`${plan.name} 智能分析停止失败`);
        }
      }
    });
    $('analysisRefresh').addEventListener('click', () => loadIntelligence());
    $('analysisEventAcknowledge').addEventListener('click', () => acknowledgeAnalysisEvent(analysisSelectedEventId));

    $('cloudKeyword').addEventListener('input', renderCloud);
    $('cloudStatus').addEventListener('change', renderCloud);
    $('cloudRefresh').addEventListener('click', refresh);
    $('cloudPlan').addEventListener('click', () => { show('轻量版暂未启动云端录像写盘服务'); addLog('WARN', '打开录像计划', 'Lite 配置态'); });
    $('cloudTable').addEventListener('click', event => {
      const btn = event.target.closest('[data-action]');
      if (!btn) return;
      const id = btn.dataset.id;
      if (btn.dataset.action === 'play') playDevice(id);
      if (btn.dataset.action === 'stop') stopDevice(id);
      if (btn.dataset.action === 'preview') {
        const stream = streamForDevice(id);
        const device = state.devices.find(d => d.deviceId === id);
        if (stream?.hlsUrl || stream?.webrtcUrl || stream?.flvUrl || stream?.rtmpUrl) preview(stream, device, (state.config.defaultProtocol || 'HLS').toLowerCase());
      }
      if (btn.dataset.action === 'record') { show('录像计划已记录为 Lite 配置态'); addLog('INFO', '查看录像计划', id); }
    });

    $('analysisCameraTree').addEventListener('click', event => {
      const camera = event.target.closest('[data-analysis-live-device]');
      if (!camera) return;
      state.analysisLiveDeviceId = camera.dataset.analysisLiveDevice;
      stopAnalysisLivePreview();
      renderAnalysisLive();
    });
    $('analysisShowBoxes').addEventListener('change', event => {
      state.analysisShowBoxes = event.target.checked;
      renderAnalysisLive();
    });
    $('analysisRecordLive').addEventListener('click', () => {
      if (analysisLiveRecording) stopAnalysisLiveRecording(true);
      else startAnalysisLiveRecording();
    });
    $('analysisLiveDetail').addEventListener('click', event => {
      if (event.target.closest('[data-analysis-live-image]')) return;
      const detail = event.target.closest('[data-analysis-live-event]');
      if (detail) openAnalysisEvent(state.intelligenceEvents.find(record => record.id === detail.dataset.analysisLiveEvent));
    });
    $('analysisLiveDetail').addEventListener('keydown', event => {
      if (event.key !== 'Enter' && event.key !== ' ') return;
      if (event.target.closest('[data-analysis-live-image]')) return;
      const detail = event.target.closest('[data-analysis-live-event]');
      if (!detail) return;
      event.preventDefault();
      openAnalysisEvent(state.intelligenceEvents.find(record => record.id === detail.dataset.analysisLiveEvent));
    });
    ['alarmRecordDevice', 'alarmRecordType', 'alarmRecordStatus', 'alarmRecordLevel', 'alarmRecordStart', 'alarmRecordEnd'].forEach(id => {
      $(id).addEventListener('change', () => { alarmRecordPage = 1; renderAlarmRecords(); });
    });
    $('alarmRecordRefresh').addEventListener('click', () => { alarmRecordPage = 1; loadIntelligence(); });
    $('alarmRecordTable').addEventListener('click', event => {
      const detail = event.target.closest('[data-alarm-record-event]');
      if (detail) openAnalysisEvent(state.intelligenceEvents.find(record => record.id === detail.dataset.alarmRecordEvent));
    });
    $('alarmRecordPager').addEventListener('click', event => {
      const button = event.target.closest('[data-alarm-record-page]');
      if (!button || button.disabled) return;
      alarmRecordPage += button.dataset.alarmRecordPage === 'next' ? 1 : -1;
      renderAlarmRecords();
    });

    $('cascadeSave').addEventListener('click', () => saveCascadeForm());
    $('cascadeTest').addEventListener('click', () => cascadeAction('/api/cascade/test', '级联连通测试'));
    $('cascadeStart').addEventListener('click', () => cascadeAction('/api/cascade/start', '注册上级平台'));
    $('cascadeStop').addEventListener('click', () => cascadeAction('/api/cascade/stop', '注销级联平台'));
    $('cascadePushCatalog').addEventListener('click', () => cascadeAction('/api/cascade/catalog', '推送级联目录'));
    $('cascadeSelectOnline').addEventListener('click', () => {
      saveCascadeShared(state.devices.filter(d => d.status).map(d => d.deviceId));
    });
    $('cascadeSelectAll').addEventListener('click', () => {
      saveCascadeShared(state.devices.map(d => d.deviceId));
    });
    $('cascadeClearSelection').addEventListener('click', () => {
      saveCascadeShared([]);
    });
    $('cascadeTable').addEventListener('change', async event => {
      const input = event.target.closest('[data-cascade-check]');
      if (!input) return;
      const shared = new Set(state.cascade.sharedDevices || []);
      input.checked ? shared.add(input.dataset.cascadeCheck) : shared.delete(input.dataset.cascadeCheck);
      await saveCascadeShared([...shared], { silent: true });
    });

    $('userAdd').addEventListener('click', () => {
      const username = $('userName').value.trim();
      if (!username) { show('请输入用户名'); return; }
      if (state.users.some(user => user.username === username)) { show('用户已存在'); return; }
      state.users.push({ username, role: $('userRole').value, status: $('userStatus').value, lastLogin: '-' });
      saveJson('vmsLiteUsers', state.users);
      $('userName').value = '';
      addLog('INFO', '添加用户', username);
      renderUsers();
    });
    $('userTable').addEventListener('click', event => {
      const toggle = event.target.closest('[data-user-toggle]');
      const del = event.target.closest('[data-user-delete]');
      if (toggle) {
        const user = state.users.find(item => item.username === toggle.dataset.userToggle);
        if (user) user.status = user.status === '启用' ? '停用' : '启用';
        saveJson('vmsLiteUsers', state.users);
        addLog('INFO', '切换用户状态', toggle.dataset.userToggle);
        renderUsers();
      }
      if (del) {
        state.users = state.users.filter(user => user.username !== del.dataset.userDelete);
        saveJson('vmsLiteUsers', state.users);
        addLog('WARN', '删除用户', del.dataset.userDelete);
        renderUsers();
      }
    });

    $('logKeyword').addEventListener('input', renderLogs);
    $('logLevel').addEventListener('change', renderLogs);
    $('logClear').addEventListener('click', () => {
      state.logs = [];
      saveJson('vmsLiteLogs', state.logs);
      renderLogs();
      show('操作日志已清空');
    });
    $('logExport').addEventListener('click', () => {
      const blob = new Blob([JSON.stringify(state.logs, null, 2)], { type: 'application/json' });
      const url = URL.createObjectURL(blob);
      const link = document.createElement('a');
      link.href = url;
      link.download = 'vms-lite-logs.json';
      link.click();
      URL.revokeObjectURL(url);
      addLog('INFO', '导出日志', `${state.logs.length} 条`);
    });

    fillCascadeForm();
    syncProtocolFields();
    renderSplit();
    renderUsers();
    renderLogs();
    renderAnalysisLive();
    renderAlarmRecords();
    renderBaseConfig();
    renderVersion();
    addLog('INFO', '打开控制台', 'VMS-lite');
    loadCascadeConfig();
    loadMapPositions();
    loadIntelligence({ silent: true });
    refresh();
    setInterval(refresh, 5000);
  </script>
</body>
</html>)HTML";
    return kHtml;
}

}  // namespace vms_lite
