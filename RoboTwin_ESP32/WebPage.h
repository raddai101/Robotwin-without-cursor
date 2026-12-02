// WebPage.h — GÉNÉRÉ par tools/build_web.py : TOUT le contenu de la page web (HTML + CSS + JS).
// Ne pas éditer à la main : modifiez la page source puis relancez le script.
#pragma once
#include <Arduino.h>
static const char kWebPage[] PROGMEM =
R"RTWIN(<!DOCTYPE html><html lang="fr" style="min-height: 100vh; width: 100%; max-width: 100%; overflow: hidden auto; box-sizing: border-box;"><head>
<meta charset="utf-8">
<meta content="width=device-width, initial-scale=1.0, maximum-scale=1.0, user-scalable=no" name="viewport">
<title>RoboTwin - Console de pilotage du Bras Robotique Biomécanique</title>
<script src="/three.min.js"></script>
<style>
  @font-face{font-family:'Geist';font-style:normal;font-weight:300 700;font-display:swap;src:url(/f/geist.woff2) format('woff2')}
  @font-face{font-family:'JetBrains Mono';font-style:normal;font-weight:400 600;font-display:swap;src:url(/f/jetbrains-mono.woff2) format('woff2')}
  @font-face{font-family:'Space Grotesk';font-style:normal;font-weight:500 700;font-display:swap;src:url(/f/space-grotesk.woff2) format('woff2')}
  .material-symbols-outlined{display:inline-block;width:1em;height:1em;flex:none;vertical-align:middle}
  .pulse-led.amber{background-color:#fbbf24;box-shadow:0 0 8px rgba(251,191,36,.6)}
  .pulse-led.sky{background-color:#38bdf8;box-shadow:0 0 8px rgba(56,189,248,.6);animation:none}
  :root {
    --bg-page: #0b0f17;
    --bg-header: rgba(15, 23, 42, 0.95);
    --bg-card: #0f172a;
    --bg-card-inner: rgba(2, 6, 23, 0.6);
    --border-color: #1e293b;
    --border-subtle: rgba(51, 65, 85, 0.6);
    --text-primary: #e2e8f0;
    --text-secondary: #94a3b8;
    --text-muted: #64748b;
    --cyan-accent: #38bdf8;
    --cyan-bright: #00f0ff;
    --emerald-accent: #34d399;
    --rose-accent: #f43f5e;
    --font-sans: 'Geist', -apple-system, BlinkMacSystemFont, "Segoe UI", Roboto, sans-serif;
    --font-mono: 'JetBrains Mono', monospace;
    --font-heading: 'Space Grotesk', sans-serif;
  }

  *, *::before, *::after {
    box-sizing: border-box;
    margin: 0;
    padding: 0;
  }

  html {
    width: 100%;
    max-width: 100vw;
    overflow-x: hidden;
    box-sizing: border-box;
  }

  body {
    width: 100%;
    max-width: 100vw;
    min-height: 100%;
    overflow-x: hidden;
    box-sizing: border-box;
    background-color: var(--bg-page);
    color: var(--text-primary);
    font-family: var(--font-sans);
    overscroll-behavior-y: none;
    -webkit-font-smoothing: antialiased;
    -moz-osx-font-smoothing: grayscale;
  }

  ::selection {
    background-color: rgba(56, 189, 248, 0.25);
    color: #7dd3fc;
  }

  ::-webkit-scrollbar {
    width: 5px;
    height: 5px;
  }
  ::-webkit-scrollbar-track {
    background: #0b0f17;
  }
  ::-webkit-scrollbar-thumb {
    background: #334155;
    border-radius: 3px;
  }
  ::-webkit-scrollbar-thumb:hover {
    background: #475569;
  }

  /* Header Bar - Fully fluid & responsive without overflow */
  header.app-header {
    position: fixed;
    top: 0;
    left: 0;
    right: 0;
    width: 100%;
    max-width: 100vw;
    z-index: 50;
    min-height: 54px;
    background: var(--bg-header);
    backdrop-filter: blur(12px);
    -webkit-backdrop-filter: blur(12px);
    border-bottom: 1px solid var(--border-color);
    padding: 6px 12px;
    display: flex;
    flex-wrap: nowrap;
    align-items: center;
    justify-content: space-between;
    gap: 8px;
    box-sizing: border-box;
  }

  .header-left, .header-right {
    display: flex;
    align-items: center;
    gap: 8px;
    min-width: 0;
  }

  .header-left {
    flex: 1 1 auto;
  }

  .header-right {
    flex: 0 0 auto;
    justify-content: flex-end;
  }

  .logo-box {
    width: 28px;
    height: 28px;
    flex-shrink: 0;
    border-radius: 4px;
    background: rgba(56, 189, 248, 0.1);
    border: 1px solid rgba(56, 189, 248, 0.3);
    display: flex;
    align-items: center;
    justify-content: center;
    color: var(--cyan-accent);
  }

  .brand-group {
    display: flex;
    align-items: center;
    gap: 6px;
    min-width: 0;
  }

  .brand-title {
    font-family: var(--font-heading);
    font-weight: 600;
    font-size: 14px;
    letter-spacing: -0.01em;
    color: #ffffff;
    white-space: nowrap;
  }

  .brand-badge {
    display: none;
    font-size: 11px;
    font-family: var(--font-mono);
    color: var(--text-secondary);
    background: #1e293b;
    padding: 1px 6px;
    border-radius: 3px;
    border: 1px solid rgba(51, 65, 85, 0.5);
    white-space: nowrap;
    overflow: hidden;
    text-overflow: ellipsis;
    max-width: 190px;
  }

  .v-separator {
    display: none;
    height: 16px;
    width: 1px;
    background-color: var(--border-color);
    margin: 0 2px;
    flex-shrink: 0;
  }

  .status-badge {
    display: inline-flex;
    align-items: center;
    gap: 6px;
    padding: 4px 8px;
    border-radius: 4px;
    background: rgba(2, 6, 23, 0.7);
    border: 1px solid rgba(30, 41, 59, 0.9);
    font-size: 11px;
    white-space: nowrap;
    flex-shrink: 0;
  }

  .status-badge .sub-label {
    display: none;
  }

  .pulse-led {
    width: 8px;
    height: 8px;
    border-radius: 50%;
    flex-shrink: 0;
    animation: ledPulse 1.6s infinite ease-in-out;
  }
  .pulse-led.rose {
    background-color: #f43f5e;
    box-shadow: 0 0 8px rgba(244, 63, 94, 0.6);
  }
  .pulse-led.emerald {
    background-color: #10b981;
    box-shadow: 0 0 8px rgba(16, 185, 129, 0.6);
  }

  @keyframes ledPulse {
    0%, 100% { opacity: 1; transform: scale(1); }
    50% { opacity: 0.35; transform: scale(0.9); }
  }

  .badge-tag-sync {
    display: none;
    align-items: center;
    gap: 6px;
    padding: 3px 8px;
    border-radius: 4px;
    background: rgba(56, 189, 248, 0.1);
    border: 1px solid rgba(56, 189, 248, 0.2);
    color: #7dd3fc;
    font-size: 11px;
    font-family: var(--font-mono);
    white-space: nowrap;
  }

  /* Actions buttons in header */
  .btn-neutral-home {
    display: inline-flex;
    align-items: center;
    justify-content: center;
    gap: 6px;
    padding: 5px 10px;
    border-radius: 4px;
    background: #1e293b;
    color: var(--text-primary);
    font-size: 12px;
    font-weight: 500;
    border: 1px solid #334155;
    cursor: pointer;
    white-space: nowrap;
    transition: background 0.15s, border-color 0.15s, color 0.15s;
    flex-shrink: 0;
  }
  .btn-neutral-home:hover {
    background: #334155;
    color: #ffffff;
    border-color: #475569;
  }

  .btn-emergency {
    display: inline-flex;
    align-items: center;
    justify-content: center;
    gap: 5px;
    padding: 5px 11px;
    border-radius: 4px;
    background: #e11d48;
    color: #ffffff;
    font-size: 12px;
    font-weight: 600;
    text-transform: uppercase;
    letter-spacing: 0.04em;
    border: 1px solid rgba(244, 63, 94, 0.5);
    cursor: pointer;
    box-shadow: 0 1px 3px rgba(0, 0, 0, 0.4);
    white-space: nowrap;
    transition: background 0.15s, transform 0.05s;
    flex-shrink: 0;
  }
  .btn-emergency:hover {
    background: #f43f5e;
  }
  .btn-emergency:active {
    transform: scale(0.96);
  }

  /* Layout container */
  .app-container {
    padding-top: 56px;
    width: 100%;
    max-width: 100vw;
    min-height: 100vh;
    box-sizing: border-box;
    overflow-x: hidden;
  }

  .main-content {
    max-width: 1700px;
    width: 100%;
    margin: 0 auto;
    padding: 10px;
    box-sizing: border-box;
    overflow-x: hidden;
  }

  .dashboard-grid {
    display: grid;
    grid-template-columns: 100%;
    gap: 12px;
    align-items: start;
    width: 100%;
    max-width: 100%;
    min-width: 0;
    box-sizing: border-box;
  }

  /* 3D Visualizer Card */
  .col-visualizer {
    display: flex;
    flex-direction: column;
    gap: 10px;
    width: 100%;
    max-width: 100%;
    min-width: 0;
    box-sizing: border-box;
  }

  .viewer-card {
    position: relative;
    width: 100%;
    max-width: 100%;
    background: var(--bg-card);
    border: 1px solid var(--border-color);
    border-radius: 8px;
    overflow: hidden;
    box-shadow: 0 10px 25px -5px rgba(0, 0, 0, 0.5);
    box-sizing: border-box;
  }

  .viewer-title-tag {
    position: absolute;
    top: 8px;
    left: 8px;
    max-width: calc(100% - 150px);
    z-index: 10;
    display: inline-flex;
    align-items: center;
    gap: 6px;
    padding: 4px 8px;
    border-radius: 4px;
    background: rgba(2, 6, 23, 0.85);
    backdrop-filter: blur(8px);
    border: 1px solid var(--border-color);
    font-size: 11px;
    font-weight: 500;
    color: #cbd5e1;
    pointer-events: none;
    overflow: hidden;
    text-overflow: ellipsis;
    white-space: nowrap;
  }

  .viewer-title-tag span:last-child {
    overflow: hidden;
    text-overflow: ellipsis;
    white-space: nowrap;
  }

  .cam-controls {
    position: absolute;
    top: 8px;
    right: 8px;
    z-index: 10;
    display: flex;
    align-items: center;
    gap: 3px;
    background: rgba(2, 6, 23, 0.85);
    backdrop-filter: blur(8px);
    padding: 3px;
    border-radius: 4px;
    border: 1px solid var(--border-color);
    max-width: calc(100% - 16px);
  }

  .cam-btn {
    background: transparent;
    border: none;
    color: var(--text-secondary);
    padding: 3px 6px;
    font-size: 11px;
    border-radius: 3px;
    cursor: pointer;
    transition: background 0.15s, color 0.15s;
    font-family: var(--font-sans);
    white-space: nowrap;
  }
  .cam-btn:hover {
    background: #1e293b;
    color: #ffffff;
  }

  #canvas-container {
    width: 100%;
    max-width: 100%;
    height: 250px;
    background-color: #070a10;
    cursor: grab;
    position: relative;
    overflow: hidden;
    display: flex;
    align-items: center;
    justify-content: center;
    user-select: none;
    box-sizing: border-box;
  }
  #canvas-container canvas {
    width: 100% !important;
    height: 100% !important;
    max-width: 100%;
    display: block;
  }
  #canvas-container:active {
    cursor: grabbing;
  }

  .viewer-footer {
    padding: 8px 12px;
    background: rgba(15, 23, 42, 0.95);
    border-top: 1px solid var(--border-color);
    display: flex;
    flex-wrap: wrap;
    align-items: center;
    justify-content: space-between;
    font-size: 11px;
    color: var(--text-muted);
    font-family: var(--font-mono);
    gap: 6px;
    width: 100%;
    box-sizing: border-box;
  }

  .viewer-footer-info {
    display: flex;
    flex-wrap: wrap;
    align-items: center;
    gap: 8px;
    width: 100%;
    min-width: 0;
  }

  /* Preset Postures Buttons Grid */
  .presets-grid {
    display: grid;
    grid-template-columns: repeat(2, minmax(0, 1fr));
    gap: 8px;
    width: 100%;
    max-width: 100%;
    box-sizing: border-box;
  }

  .preset-btn {
    display: flex;
    align-items: center;
    justify-content: center;
    gap: 6px;
    padding: 8px 10px;
    border-radius: 6px;
    background: #141b29;
    border: 1px solid rgba(51, 65, 85, 0.7);
    color: var(--text-primary);
    font-size: 12px;
    font-weight: 500;
    cursor: pointer;
    box-shadow: 0 1px 3px rgba(0, 0, 0, 0.3);
    transition: background 0.15s, border-color 0.15s, transform 0.1s;
    min-width: 0;
    width: 100%;
    box-sizing: border-box;
  }
  .preset-btn span.preset-label {
    overflow: hidden;
    text-overflow: ellipsis;
    white-space: nowrap;
    min-width: 0;
  }
  .preset-btn:hover {
    background: #1a2336;
    border-color: #64748b;
  }
  .preset-btn:active {
    background: #0f1522;
    transform: scale(0.98);
  }

  /* Axis Controls Panel */
  .col-controls {
    display: flex;
    flex-direction: column;
    gap: 10px;
    width: 100%;
    max-width: 100%;
    min-width: 0;
    box-sizing: border-box;
  }

  .control-card {
    background: var(--bg-card);
    border: 1px solid var(--border-color);
    border-radius: 8px;
    padding: 12px;
    display: flex;
    flex-direction: column;
    gap: 10px;
    box-shadow: 0 10px 25px -5px rgba(0, 0, 0, 0.5);
    width: 100%;
    max-width: 100%;
    min-width: 0;
    box-sizing: border-box;
  }

  .control-card-header {
    display: flex;
    align-items: center;
    justify-content: space-between;
    padding-bottom: 8px;
    border-bottom: 1px solid var(--border-color);
    min-width: 0;
  }

  .control-card-title {
    font-size: 13px;
    font-weight: 600;
    )RTWIN"
R"RTWIN(color: #f1f5f9;
    white-space: nowrap;
    overflow: hidden;
    text-overflow: ellipsis;
  }

  .axis-list {
    display: flex;
    flex-direction: column;
    gap: 8px;
    width: 100%;
    min-width: 0;
  }

  .servo-item {
    background: var(--bg-card-inner);
    padding: 8px 10px;
    border-radius: 4px;
    border: 1px solid var(--border-color);
    display: flex;
    flex-direction: column;
    gap: 6px;
    width: 100%;
    min-width: 0;
    box-sizing: border-box;
  }

  .servo-header {
    display: flex;
    align-items: center;
    justify-content: space-between;
    min-width: 0;
  }

  .axis-label-group {
    display: flex;
    align-items: center;
    gap: 6px;
    min-width: 0;
    overflow: hidden;
  }

  .axis-number-badge {
    width: 18px;
    height: 18px;
    border-radius: 3px;
    background: #1e293b;
    color: var(--cyan-accent);
    font-family: var(--font-mono);
    font-size: 10px;
    font-weight: 600;
    display: flex;
    align-items: center;
    justify-content: center;
    flex-shrink: 0;
  }

  .axis-number-badge.gripper {
    background: rgba(12, 74, 110, 0.5);
    color: #7dd3fc;
    border: 1px solid rgba(56, 189, 248, 0.3);
  }

  .axis-title {
    font-size: 12px;
    font-weight: 500;
    color: #e2e8f0;
    white-space: nowrap;
    overflow: hidden;
    text-overflow: ellipsis;
    min-width: 0;
  }

  .slider-row {
    display: flex;
    align-items: center;
    gap: 6px;
    width: 100%;
    min-width: 0;
    box-sizing: border-box;
  }

  .step-btn {
    width: 28px;
    height: 28px;
    border-radius: 4px;
    background: #141d2f;
    color: #7dd3fc;
    font-family: var(--font-mono);
    font-weight: 700;
    font-size: 13px;
    display: flex;
    align-items: center;
    justify-content: center;
    flex-shrink: 0;
    border: 1px solid #334155;
    cursor: pointer;
    box-shadow: 0 1px 3px rgba(0, 0, 0, 0.3);
    transition: background 0.15s, border-color 0.15s, color 0.15s, box-shadow 0.15s, transform 0.1s;
    user-select: none;
    -webkit-user-select: none;
  }
  .step-btn:hover {
    background: #1e293b;
    border-color: #38bdf8;
    color: #00f0ff;
    box-shadow: 0 0 8px rgba(56, 189, 248, 0.3);
  }
  .step-btn:active {
    transform: scale(0.95);
  }

  input[type=range].servo-range {
    -webkit-appearance: none;
    appearance: none;
    flex: 1 1 0%;
    min-width: 0;
    width: 100%;
    height: 6px;
    background: linear-gradient(90deg, #0f172a 0%, #1e293b 100%);
    border: 1px solid #334155;
    border-radius: 9999px;
    outline: none;
    cursor: pointer;
    transition: border-color 0.2s, box-shadow 0.2s;
  }
  input[type=range].servo-range:hover {
    border-color: #38bdf8;
    box-shadow: 0 0 8px rgba(56, 189, 248, 0.25);
  }
  input[type=range].servo-range::-webkit-slider-runnable-track {
    height: 6px;
    border-radius: 9999px;
    background: transparent;
  }
  input[type=range].servo-range::-moz-range-track {
    height: 6px;
    border-radius: 9999px;
    background: transparent;
    border: none;
  }
  input[type=range].servo-range::-webkit-slider-thumb {
    -webkit-appearance: none;
    appearance: none;
    height: 16px;
    width: 16px;
    border-radius: 5px;
    background: linear-gradient(135deg, #00f0ff 0%, #0284c7 100%);
    border: 1.5px solid #e0f2fe;
    box-shadow: 0 0 8px rgba(0, 240, 255, 0.5), 0 2px 4px rgba(0, 0, 0, 0.6);
    cursor: pointer;
    margin-top: -5px;
    transition: transform 0.15s ease, box-shadow 0.15s ease, background 0.15s ease;
  }
  input[type=range].servo-range::-webkit-slider-thumb:hover {
    transform: scale(1.15);
    background: linear-gradient(135deg, #7df4ff 0%, #00dbe9 100%);
    box-shadow: 0 0 14px rgba(0, 240, 255, 0.8), 0 2px 6px rgba(0, 0, 0, 0.7);
  }
  input[type=range].servo-range::-moz-range-thumb {
    height: 16px;
    width: 16px;
    border-radius: 5px;
    background: linear-gradient(135deg, #00f0ff 0%, #0284c7 100%);
    border: 1.5px solid #e0f2fe;
    box-shadow: 0 0 8px rgba(0, 240, 255, 0.5), 0 2px 4px rgba(0, 0, 0, 0.6);
    cursor: pointer;
    transition: transform 0.15s ease, box-shadow 0.15s ease, background 0.15s ease;
  }
  input[type=range].servo-range::-moz-range-thumb:hover {
    transform: scale(1.15);
    background: linear-gradient(135deg, #7df4ff 0%, #00dbe9 100%);
    box-shadow: 0 0 14px rgba(0, 240, 255, 0.8), 0 2px 6px rgba(0, 0, 0, 0.7);
  }

  .servo-number {
    width: 44px;
    height: 28px;
    padding: 2px 4px;
    border-radius: 4px;
    background: #0b1120;
    border: 1px solid #334155;
    text-align: center;
    font-family: var(--font-mono);
    font-size: 11px;
    color: #38bdf8;
    font-weight: 500;
    flex-shrink: 0;
    outline: none;
    transition: border-color 0.2s, box-shadow 0.2s, color 0.2s;
  }
  .servo-number:hover {
    border-color: #475569;
  }
  .servo-number:focus {
    border-color: #00f0ff;
    box-shadow: 0 0 8px rgba(0, 240, 255, 0.35);
    color: #e0f2fe;
  }

  /* Responsive Rules: Small devices, Tablets, Desktops */
  @media (min-width: 480px) {
    .brand-badge {
      display: inline-block;
    }
    .status-badge .sub-label {
      display: inline;
    }
  }

  @media (min-width: 640px) {
    header.app-header {
      padding: 0 16px;
      height: 56px;
    }
    .main-content {
      padding: 16px;
    }
    .brand-badge {
      display: inline-block;
      max-width: 260px;
    }
    .v-separator {
      display: block;
    }
    .presets-grid {
      grid-template-columns: repeat(4, minmax(0, 1fr));
      gap: 10px;
    }
    #canvas-container {
      height: 380px;
    }
    .step-btn {
      width: 32px;
      height: 32px;
      font-size: 14px;
    }
    .servo-number {
      width: 48px;
      height: 32px;
      font-size: 12px;
    }
    .control-card {
      padding: 16px;
      gap: 12px;
    }
    .control-card-title {
      font-size: 14px;
    }
    .servo-item {
      padding: 12px;
      gap: 10px;
    }
  }

  @media (min-width: 768px) {
    header.app-header {
      padding: 0 16px;
    }
    .badge-tag-sync {
      display: inline-flex;
    }
    #canvas-container {
      height: 440px;
    }
  }

  @media (min-width: 1024px) {
    .dashboard-grid {
      grid-template-columns: 7fr 5fr;
      gap: 18px;
    }
    #canvas-container {
      height: 580px;
    }
  }

  @media (min-width: 1280px) {
    #canvas-container {
      height: 620px;
    }
  }

    /* ===== Pilotage direct dans la zone 3D (plus de curseurs) ===== */
    .dashboard-grid { grid-template-columns: 100%; }
    #canvas-container { height: clamp(360px, calc(100vh - 230px), 820px); height: clamp(360px, calc(100dvh - 230px), 820px); touch-action: none; }
    .joint-hud { position: absolute; left: 8px; right: 8px; z-index: 10; display: flex; flex-direction: column; align-items: center; gap: 4px; pointer-events: none; }
    .joint-hint { font-size: 11px; color: #cbd5e1; background: rgba(2, 6, 23, 0.8); border: 1px solid var(--border-color); border-radius: 4px; padding: 2px 8px; }
    .joint-row { display: flex; flex-wrap: wrap; justify-content: center; gap: 4px; }
    .joint-chip { display: inline-flex; align-items: center; gap: 4px; padding: 3px 7px; border-radius: 4px; background: rgba(2, 6, 23, 0.85);
      border: 1px solid var(--border-color); font-family: var(--font-mono); font-size: 11px; color: #e2e8f0; white-space: nowrap; }
    .joint-chip b { color: var(--cyan-accent); font-weight: 600; }
    .joint-chip .nm { color: var(--text-muted); }
    .joint-chip.active { border-color: var(--cyan-bright); box-shadow: 0 0 8px rgba(0, 240, 255, 0.45); color: #ffffff; }
    @media (max-width: 639px), (max-height: 500px) and (pointer: coarse) {
      .btn-neutral-home .preset-label { display: none; }   /* en-tête étroit : icône seule pour laisser la place à l'état et à ARRÊT */
      .main-content { padding: 6px; }
      #canvas-container { height: clamp(220px, calc(100vh - 196px), 700px); height: clamp(220px, calc(100dvh - 196px), 700px); }
      .viewer-footer { padding: 4px 8px; }
      .presets-grid { grid-template-columns: repeat(4, minmax(0, 1fr)); gap: 5px; }
      .preset-btn { flex-direction: column; gap: 2px; padding: 5px 2px; font-size: 10px; }
      .joint-chip { padding: 2px 4px; font-size: 10px; gap: 3px; }
      .joint-chip .nm { display: none; }
      .joint-hint { font-size: 10px; }
    }
    @media (max-height: 500px) and (orientation: landscape) and (pointer: coarse) {
      #canvas-container { height: calc(100vh - 150px); min-height: 150px; }
    }
  </style>
</head>
<body style="min-height: 100vh; width: 100%; max-width: 100%; overflow: hidden auto; box-sizing: border-box; overscroll-behavior-y: auto;">
<!-- Barre Supérieure Épurée Sans Débordement -->
<header class="app-header">
<div class="header-left">
<div class="logo-box">
<svg class="material-symbols-outlined" style="font-size: 18px;" viewBox="0 0 24 24" fill="none" stroke="currentColor" stroke-width="1.8" stroke-linecap="round" stroke-linejoin="round" aria-hidden="true"><path d="M3 20h8M7 20v-5l5-6h4M16 9l4 4M12 9a2 2 0 1 0 4 0 2 2 0 0 0-4 0M18.5 14.5l2 2"/></svg>
</div>
<div class="brand-group">
<span class="brand-title">RoboTwin</span>
<span class="brand-badge">Bras Biomécanique 6-DoF</span>
</div>
<div class="v-separator"></div>
<div class="status-badge">
<span class="pulse-led amber" id="conn-led"></span>
<span id="conn-label" style="color: #cbd5e1; font-weight: 500;" class="">Hors ligne — simulation seule</span>
<span class="sub-label" style="color: #64748b; font-family: var(--font-mono); font-size: 10px;">(ESP32/PCA9685)</span>
</div>
<div class="badge-tag-sync">
<svg class="material-symbols-outlined" style="font-size: 14px;" viewBox="0 0 24 24" fill="none" stroke="currentColor" stroke-width="1.8" stroke-linecap="round" stroke-linejoin="round" aria-hidden="true"><circle cx="12" cy="12" r="2.2"/><circle cx="5" cy="6" r="1.6"/><circle cx="19" cy="6" r="1.6"/><circle cx="5" cy="18" r="1.6"/><circle cx="19" cy="18" r="1.6"/><path d="M6.3 7l4 3.6M17.7 7l-4 3.6M6.3 17l4-3.6M17.7 17l-4-3.6"/></svg>
<span class="">Cinématique Sagittale</span>
</div>
</div>
<div class="header-right">
<button class="btn-neutral-home" id="top-btn-home" title="Position neutre" type="button">
<svg class="material-symbols-outlined" style="font-size: 16px; color: var(--cyan-accent);" viewBox="0 0 24 24" fill="none" stroke="currentColor" stroke-width="1.8" stroke-linecap="round" stroke-linejoin="round" aria-hidden="true"><path d="M3 11l9-8 9 8M5 10v10h5v-6h4v6h5V10"/></svg>
<span class="preset-label">Neutre</span>
</button>
<button class="btn-emergency" id="top-btn-emergency" title="Arrêt d'urgence" type="button">
<svg class="material-symbols-outlined" style="font-size: 16px;" viewBox="0 0 24 24" fill="none" stroke="currentColor" stroke-width="1.8" stroke-linecap="round" stroke-linejoin="round" aria-hidden="true"><path d="M8 13V5a1.5 1.5 0 0 1 3 0v6M11 11V3.5a1.5 1.5 0 0 1 3 0V11M14 11V5a1.5 1.5 0 0 1 3 0v8M8 13l-1.6-2.2a1.5 1.5 0 0 0-2.4 1.8L8 19a5 5 0 0 0 4 2h2a5 5 0 0 0 5-5v-3"/></svg>
<span class="">ARRÊT</span>
</button>
</div>
</header>
<!-- Zone Principale Sécurisée Contre le Défilement Horizontal -->
<div class="app-container" id="content-container" style="width: 100%; max-width: 100%; overflow: hidden visible; padding-bottom: 2rem; box-sizing: border-box;">
<main class="main-content">
<div class="dashboard-grid">
<!-- COLONNE GAUCHE : Visualisation 3D Three.js + Postures -->
<div class="col-visualizer">
<div class="viewer-card">
<div class="viewer-title-tag">
<span class="pulse-led emerald"></span>
<span class="">Jumeau Numérique 3D — RoboTwin Biomécanique</span>
</div>
<div class="cam-controls">
<button class="cam-btn" id="cam-reset" title="Vue par défaut" type="button">Défaut</button>
<button class="cam-btn" id="cam-front" title="Vue de face" type="button">Face</button>
<button class="cam-btn" id="cam-top" title="Vue du dessus" type="button">Haut</button>
<button class="cam-btn" id="cam-side" title="Vue de profil" type="bu)RTWIN"
R"RTWIN(tton">Profil</button>
</div>
<div id="canvas-container"><canvas width="716" height="620" style="display: block; width: 716px; height: 620px;"></canvas></div>
<div class="viewer-footer">
<div class="viewer-footer-info">
<span class="">TCP : <strong id="tcp-coords" style="color: #f1f5f9;">X: 0mm | Y: 329mm | Z: 147mm</strong></span>
<span class="">Plan : <span style="color: #34d399;" class="">Sagittal pur</span></span>
</div>
</div>
</div>
<!-- 4 Boutons de Postures Pré-programmées -->
<div class="presets-grid">
<button class="preset-btn" id="preset-neutral" type="button">
<svg class="material-symbols-outlined" style="font-size: 18px; color: #34d399; flex-shrink: 0;" viewBox="0 0 24 24" fill="none" stroke="currentColor" stroke-width="1.8" stroke-linecap="round" stroke-linejoin="round" aria-hidden="true"><path d="M3 11l9-8 9 8M5 10v10h5v-6h4v6h5V10"/></svg>
<span class="preset-label">Référence</span>
</button>
<button class="preset-btn" id="preset-reach" type="button">
<svg class="material-symbols-outlined" style="font-size: 18px; color: #38bdf8; flex-shrink: 0;" viewBox="0 0 24 24" fill="none" stroke="currentColor" stroke-width="1.8" stroke-linecap="round" stroke-linejoin="round" aria-hidden="true"><path d="M8 13V5a1.5 1.5 0 0 1 3 0v6M11 11V3.5a1.5 1.5 0 0 1 3 0V11M14 11V5a1.5 1.5 0 0 1 3 0v8M8 13l-1.6-2.2a1.5 1.5 0 0 0-2.4 1.8L8 19a5 5 0 0 0 4 2h2a5 5 0 0 0 5-5v-3"/></svg>
<span class="preset-label">Portée Avant</span>
</button>
<button class="preset-btn" id="preset-pinch" type="button">
<svg class="material-symbols-outlined" style="font-size: 18px; color: #fbbf24; flex-shrink: 0;" viewBox="0 0 24 24" fill="none" stroke="currentColor" stroke-width="1.8" stroke-linecap="round" stroke-linejoin="round" aria-hidden="true"><path d="M4 4l6 6M20 4l-6 6M10 10l2 2 2-2M12 12v8M9 16l3 4 3-4"/></svg>
<span class="preset-label">Prise Délicate</span>
</button>
<button class="preset-btn" id="preset-rest" type="button">
<svg class="material-symbols-outlined" style="font-size: 18px; color: #c084fc; flex-shrink: 0;" viewBox="0 0 24 24" fill="none" stroke="currentColor" stroke-width="1.8" stroke-linecap="round" stroke-linejoin="round" aria-hidden="true"><path d="M20 14.5A8 8 0 0 1 9.5 4 8.5 8.5 0 1 0 20 14.5z"/></svg>
<span class="preset-label">Repos Replié</span>
</button>
</div>
</div>
</div>
</main>
</div>
<script>
  (function() {
    function initThreeJS() {
      const container = document.getElementById('canvas-container');
      if (!container) return;

      const width = container.clientWidth || 400;
      const height = container.clientHeight || 250;

      const scene = new THREE.Scene();
      scene.fog = new THREE.FogExp2(0x070a10, 0.025);

      const camera = new THREE.PerspectiveCamera(42, width / height, 0.1, 100);
      camera.position.set(4.8, 3.8, 6.2);
      camera.lookAt(0, 1.4, 0);

      const renderer = new THREE.WebGLRenderer({ alpha: true, antialias: true, powerPreference: "high-performance" });
      renderer.setSize(width, height);
      renderer.setPixelRatio(Math.min(window.devicePixelRatio || 1, 2));
      renderer.shadowMap.enabled = true;
      renderer.shadowMap.type = THREE.PCFSoftShadowMap;
      renderer.toneMapping = THREE.ACESFilmicToneMapping;
      renderer.toneMappingExposure = 1.1;

      container.innerHTML = '';
      container.appendChild(renderer.domElement);

      const ambientLight = new THREE.AmbientLight(0xffffff, 0.85);
      scene.add(ambientLight);

      const keyLight = new THREE.DirectionalLight(0xffffff, 1.4);
      keyLight.position.set(6, 9, 7);
      keyLight.castShadow = true;
      keyLight.shadow.mapSize.width = 1024;
      keyLight.shadow.mapSize.height = 1024;
      scene.add(keyLight);

      const blueRim = new THREE.DirectionalLight(0x00f0ff, 0.8);
      blueRim.position.set(-6, 4, -4);
      scene.add(blueRim);

      const warmFill = new THREE.DirectionalLight(0xf59e0b, 0.45);
      warmFill.position.set(2, -3, 4);
      scene.add(warmFill);

      const orangeMat = new THREE.MeshStandardMaterial({
        color: 0xdc2000,
        roughness: 0.32,
        metalness: 0.22
      });

      const aluGreyMat = new THREE.MeshStandardMaterial({
        color: 0x94a3b8,
        roughness: 0.35,
        metalness: 0.65
      });

      const darkCarbonMat = new THREE.MeshStandardMaterial({
        color: 0x1e293b,
        roughness: 0.55,
        metalness: 0.28
      });

      const chromeMat = new THREE.MeshStandardMaterial({
        color: 0xe2e8f0,
        roughness: 0.18,
        metalness: 0.92
      });

      const rubberGripMat = new THREE.MeshStandardMaterial({
        color: 0x0f172a,
        roughness: 0.85,
        metalness: 0.08
      });

      const cyanGlowMat = new THREE.MeshBasicMaterial({
        color: 0x00f0ff
      });

      const grid = new THREE.GridHelper(9, 18, 0x00f0ff, 0x1e293b);
      grid.position.y = 0;
      scene.add(grid);

      const robotRoot = new THREE.Group();
      robotRoot.position.set(0, 0, 0);
      scene.add(robotRoot);

      // Socle & Platine
      const baseFlange = new THREE.Mesh(new THREE.CylinderGeometry(1.65, 1.7, 0.06, 48), orangeMat);
      baseFlange.position.y = 0.03;
      baseFlange.receiveShadow = true;
      robotRoot.add(baseFlange);

      const baseBody = new THREE.Mesh(new THREE.CylinderGeometry(1.22, 1.4, 0.46, 48), orangeMat);
      baseBody.position.y = 0.29;
      baseBody.castShadow = true;
      robotRoot.add(baseBody);

      const baseRing = new THREE.Mesh(new THREE.CylinderGeometry(0.95, 0.95, 0.08, 36), darkCarbonMat);
      baseRing.position.y = 0.54;
      robotRoot.add(baseRing);

      // Axe 1 : Rotation base
      const baseRotGroup = new THREE.Group();
      baseRotGroup.position.set(0, 0.56, 0);
      robotRoot.add(baseRotGroup);

      const shoulderTurret = new THREE.Mesh(new THREE.BoxGeometry(0.48, 0.52, 0.48), aluGreyMat);
      shoulderTurret.position.y = 0.26;
      shoulderTurret.castShadow = true;
      baseRotGroup.add(shoulderTurret);

      // Axe 2 : Épaule
      const shoulderPitchGroup = new THREE.Group();
      shoulderPitchGroup.position.set(0, 0.48, 0);
      baseRotGroup.add(shoulderPitchGroup);

      const shoulderSphere = new THREE.Mesh(new THREE.SphereGeometry(0.38, 28, 28), chromeMat);
      shoulderPitchGroup.add(shoulderSphere);

      const shoulderCapR = new THREE.Mesh(new THREE.CylinderGeometry(0.34, 0.34, 0.12, 24), orangeMat);
      shoulderCapR.rotation.z = Math.PI / 2;
      shoulderCapR.position.x = 0.26;
      shoulderPitchGroup.add(shoulderCapR);

      const shoulderCapL = new THREE.Mesh(new THREE.CylinderGeometry(0.34, 0.34, 0.12, 24), orangeMat);
      shoulderCapL.rotation.z = Math.PI / 2;
      shoulderCapL.position.x = -0.26;
      shoulderPitchGroup.add(shoulderCapL);

      // Humérus
      const upperArmLen = 1.65;
      const upperArm = new THREE.Mesh(new THREE.BoxGeometry(0.34, upperArmLen, 0.38), orangeMat);
      upperArm.position.y = upperArmLen / 2;
      upperArm.castShadow = true;
      shoulderPitchGroup.add(upperArm);

      const humerusDetail = new THREE.Mesh(new THREE.BoxGeometry(0.24, upperArmLen * 0.7, 0.42), darkCarbonMat);
      humerusDetail.position.y = upperArmLen / 2;
      shoulderPitchGroup.add(humerusDetail);

      // Axe 3 : Coude
      const elbowGroup = new THREE.Group();
      elbowGroup.position.set(0, upperArmLen, 0);
      shoulderPitchGroup.add(elbowGroup);

      const elbowJoint = new THREE.Mesh(new THREE.CylinderGeometry(0.32, 0.32, 0.42, 28), aluGreyMat);
      elbowJoint.rotation.z = Math.PI / 2;
      elbowGroup.add(elbowJoint);

      const elbowPin = new THREE.Mesh(new THREE.CylinderGeometry(0.14, 0.14, 0.46, 24), chromeMat);
      elbowPin.rotation.z = Math.PI / 2;
      elbowGroup.add(elbowPin);

      // Radius / Ulna
      const forearmLen = 1.45;
      const forearm = new THREE.Mesh(new THREE.BoxGeometry(0.32, forearmLen, 0.34), aluGreyMat);
      forearm.position.y = forearmLen / 2;
      forearm.castShadow = true;
      elbowGroup.add(forearm);

      const forearmInlay = new THREE.Mesh(new THREE.BoxGeometry(0.34, forearmLen * 0.6, 0.22), darkCarbonMat);
      forearmInlay.position.y = forearmLen / 2;
      elbowGroup.add(forearmInlay);

      // Axe 4 : Prono-supination poignet
      const wristRollGroup = new THREE.Group();
      wristRollGroup.position.set(0, forearmLen, 0);
      elbowGroup.add(wristRollGroup);

      const wristBaseCollar = new THREE.Mesh(new THREE.CylinderGeometry(0.32, 0.32, 0.18, 28), orangeMat);
      wristBaseCollar.position.y = 0.09;
      wristRollGroup.add(wristBaseCollar);

      // Axe 6 : Poignet tangage
      const wristPitchGroup = new THREE.Group();
      wristPitchGroup.position.set(0, 0.2, 0);
      wristRollGroup.add(wristPitchGroup);

      const wristBall = new THREE.Mesh(new THREE.SphereGeometry(0.24, 24, 24), chromeMat);
      wristPitchGroup.add(wristBall);

      // Axe 5 : Effecteur terminal & Main
      const handPlatform = new THREE.Group();
      handPlatform.position.set(0, 0.16, 0);
      wristPitchGroup.add(handPlatform);

      const palmBase = new THREE.Mesh(new THREE.BoxGeometry(0.72, 0.26, 0.42), orangeMat);
      palmBase.position.y = 0.13;
      handPlatform.add(palmBase);

      const statusLed = new THREE.Mesh(new THREE.CylinderGeometry(0.04, 0.04, 0.02, 12), cyanGlowMat);
      statusLed.rotation.x = Math.PI / 2;
      statusLed.position.set(0, 0.14, 0.22);
      handPlatform.add(statusLed);

      const gearLeft = new THREE.Mesh(new THREE.CylinderGeometry(0.12, 0.12, 0.05, 18), darkCarbonMat);
      gearLeft.position.set(-0.16, 0.28, 0.03);
      handPlatform.add(gearLeft);

      const gearRight = new THREE.Mesh(new THREE.CylinderGeometry(0.12, 0.12, 0.05, 18), darkCarbonMat);
      gearRight.position.set(0.16, 0.28, 0.03);
      handPlatform.add(gearRight);

      const jawLeft = new THREE.Group();
      jawLeft.position.set(-0.25, 0.32, 0);
      handPlatform.add(jawLeft);

      const jawMeshLeft = new THREE.Mesh(new THREE.BoxGeometry(0.11, 0.68, 0.14), orangeMat);
      jawMeshLeft.position.y = 0.34;
      jawMeshLeft.castShadow = true;
      jawLeft.add(jawMeshLeft);

      const padLeft = new THREE.Mesh(new THREE.BoxGeometry(0.05, 0.52, 0.12), rubberGripMat);
      padLeft.position.set(0.04, 0.38, 0);
      jawLeft.add(padLeft);

      const jawRight = new THREE.Group();
      jawRight.position.set(0.25, 0.32, 0);
      handPlatform.add(jawRight);

      const jawMeshRight = new THREE.Mesh(new THREE.BoxGeometry(0.11, 0.68, 0.14), orangeMat);
      jawMeshRight.position.y = 0.34;
      jawMeshRight.castShadow = true;
      jawRight.add(jawMeshRight);

      const padRight = new THREE.Mesh(new THREE.BoxGeometry(0.05, 0.52, 0.12), rubberGripMat);
      padRight.position.set(-0.04, 0.38, 0);
      jawRight.add(padRight);

      // Contrôle Caméra Orbite
      let isDragging = false;
      let prevX = 0;
      let prevY = 0;
      let spherical = { radius: 11.0, theta: 0.45, phi: 1.25 };

      function updateCameraPos() {
        spherical.phi = Math.max(0.1, Math.min(Math.PI / 2 - 0.05, spherical.phi));
        camera.position.x = spherical.radius * Math.sin(spherical.phi) * Math.sin(spherical.theta);
        camera.position.y = spherical.radius * Math.cos(spherical.phi) + 1.2;
        camera.position.z = spherical.radius * Math.sin(spherical.phi) * Math.cos(spherical.theta);
        camera.lookAt(0, 2.2, 0);
      }
      updateCameraPos();

      renderer.domElement.addEventListener('pointerdown', (e) => {
        isDragging = true;
        prevX = e.clientX;
        prevY = e.clientY;
      });

      window.addEventListener('pointermove', (e) => {
        if (!isDragging) return;
        const deltaX = e.clientX - prevX;
        const deltaY = e.clientY - prevY;
        prevX = e.clientX;
        prevY = e.clientY;
        spherical.theta -= deltaX * 0.008;
        spherical.phi -= deltaY * 0.008;
        updateCameraPos();
      });

      window.addEventListener('pointerup', () )RTWIN"
R"RTWIN(=> { isDragging = false; });

      renderer.domElement.addEventListener('wheel', (e) => {
        e.preventDefault();
        spherical.radius = Math.max(2.8, Math.min(16.0, spherical.radius + e.deltaY * 0.008));
        updateCameraPos();
      }, { passive: false });

      window.HUMAN_ARM_API = {
        setAngles: function(s1, s2, s3, s4, s5, s6 = 0) {
          baseRotGroup.rotation.y = THREE.MathUtils.degToRad((s1 || 90) - 90);
          shoulderPitchGroup.rotation.x = THREE.MathUtils.degToRad(s2 || 0);
          elbowGroup.rotation.x = THREE.MathUtils.degToRad(s3 || 0);
          wristRollGroup.rotation.y = THREE.MathUtils.degToRad((s4 || 90) - 90);
          wristPitchGroup.rotation.x = THREE.MathUtils.degToRad(s6 || 0);

          const safeS5 = Math.min(Math.max(s5 || 0, 0), 82);
          const jawAngle = THREE.MathUtils.degToRad((safeS5 / 82) * 26);
          jawLeft.rotation.z = -jawAngle;
          jawRight.rotation.z = jawAngle;
          gearLeft.rotation.y = jawAngle * 1.8;
          gearRight.rotation.y = -jawAngle * 1.8;
        },

        setView: function(viewMode) {
          if (viewMode === 'face') {
            spherical = { radius: 11.0, theta: 0, phi: 1.35 };
          } else if (viewMode === 'top' || viewMode === 'haut') {
            spherical = { radius: 11.0, theta: 0, phi: 0.12 };
          } else if (viewMode === 'side' || viewMode === 'profil') {
            spherical = { radius: 11.0, theta: Math.PI / 2, phi: 1.3 };
          } else {
            spherical = { radius: 11.0, theta: 0.45, phi: 1.25 };
          }
          updateCameraPos();
        }
      };

      window.HUMAN_ARM_API.setAngles(90, 45, 55, 90, 40, 0);

      window.RoboTwin3D = {
          scene: scene, camera: camera, renderer: renderer, container: container,
          groups: { baseRot: baseRotGroup, shoulderPitch: shoulderPitchGroup, elbow: elbowGroup, wristRoll: wristRollGroup,
                    wristPitch: wristPitchGroup, jawLeft: jawLeft, jawRight: jawRight },
          parts: {
            a1: [baseFlange, baseBody, baseRing, shoulderTurret],
            a2: [shoulderSphere, shoulderCapR, shoulderCapL, upperArm, humerusDetail],
            a3: [elbowJoint, elbowPin, forearm, forearmInlay],
            a4: [wristBall, palmBase, gearLeft, gearRight, statusLed],
            a5: [wristBaseCollar],
            a6L: [jawMeshLeft, padLeft],
            a6R: [jawMeshRight, padRight]
          }
        };

        function handleResize() {
        const w = container.clientWidth;
        const h = container.clientHeight;
        if (w > 0 && h > 0) {
          camera.aspect = w / h;
          camera.updateProjectionMatrix();
          renderer.setSize(w, h);
        }
      }

      window.addEventListener('resize', handleResize);

      function animate() {
        requestAnimationFrame(animate);
        renderer.render(scene, camera);
      }
      animate();
    }

    if (document.readyState === 'loading') {
      document.addEventListener('DOMContentLoaded', initThreeJS);
    } else {
      initThreeJS();
    }

    const armState = {
      a1: 90,
      a2: 45,
      a3: 55,
      a4: 0,
      a5: 90,
      a6: 40
    };

    let isPaused = false;
    const tcpCoords = document.getElementById('tcp-coords');

    function updateArmTelemetry() {
      const rad2 = (armState.a2 * Math.PI) / 180;
      const rad3 = ((armState.a2 + armState.a3) * Math.PI) / 180;
      const rad1 = ((armState.a1 - 90) * Math.PI) / 180;

      const reachDist = 165 * Math.sin(rad2) + 145 * Math.sin(rad3) + 70;
      const xPos = Math.round(reachDist * Math.sin(rad1));
      const yPos = Math.round(reachDist * Math.cos(rad1));
      const zPos = Math.round(56 + 165 * Math.cos(rad2) + 145 * Math.cos(rad3));

      if (tcpCoords) {
        tcpCoords.textContent = `X: ${xPos}mm | Y: ${yPos}mm | Z: ${zPos}mm`;
      }
    }

    function updateUIControls() {
      ['a1', 'a2', 'a3', 'a4', 'a5', 'a6'].forEach(axis => {
        const item = document.querySelector(`.servo-item[data-axis="${axis}"]`);
        if (!item) return;
        const val = armState[axis];
        const range = item.querySelector('.servo-range');
        const num = item.querySelector('.servo-number');
        if (range) range.value = val;
        if (num) num.value = val;
      });

      if (window.HUMAN_ARM_API) {
        window.HUMAN_ARM_API.setAngles(
          armState.a1,
          armState.a2,
          armState.a3,
          armState.a4,
          armState.a5,
          armState.a6
        );
      }

      updateArmTelemetry();
    }

    function setAxisValue(axis, val) {
      if (isPaused) return;
      const item = document.querySelector(`.servo-item[data-axis="${axis}"]`);
      if (!item) return;
      const min = parseFloat(item.getAttribute('data-min')) || 0;
      const max = parseFloat(item.getAttribute('data-max')) || 180;
      const clamped = Math.min(Math.max(parseFloat(val) || 0, min), max);
      armState[axis] = clamped;
      updateUIControls();
    }

    document.querySelectorAll('.servo-item').forEach(item => {
      const axis = item.getAttribute('data-axis');
      const range = item.querySelector('.servo-range');
      const num = item.querySelector('.servo-number');
      const stepBtns = item.querySelectorAll('.step-btn');

      if (range) {
        range.addEventListener('input', (e) => setAxisValue(axis, e.target.value));
        range.addEventListener('change', (e) => setAxisValue(axis, e.target.value));
      }
      if (num) {
        num.addEventListener('input', (e) => setAxisValue(axis, e.target.value));
        num.addEventListener('change', (e) => setAxisValue(axis, e.target.value));
      }
      stepBtns.forEach(btn => {
        btn.addEventListener('click', () => {
          const step = parseInt(btn.getAttribute('data-step'), 10);
          const current = armState[axis] || 0;
          setAxisValue(axis, current + step);
        });
      });
    });

    const topHome = document.getElementById('top-btn-home');
    if (topHome) {
      topHome.addEventListener('click', () => {
        if (isPaused) return;
        Object.assign(armState, { a1: 90, a2: 0, a3: 0, a4: 0, a5: 90, a6: 0 });
        updateUIControls();
      });
    }

    const presetNeutral = document.getElementById('preset-neutral');
    if (presetNeutral) {
      presetNeutral.addEventListener('click', () => {
        if (isPaused) return;
        Object.assign(armState, { a1: 90, a2: 0, a3: 0, a4: 0, a5: 90, a6: 0 });
        updateUIControls();
      });
    }

    const presetReach = document.getElementById('preset-reach');
    if (presetReach) {
      presetReach.addEventListener('click', () => {
        if (isPaused) return;
        Object.assign(armState, { a1: 90, a2: 45, a3: 75, a4: 0, a5: 90, a6: 45 });
        updateUIControls();
      });
    }

    const presetPinch = document.getElementById('preset-pinch');
    if (presetPinch) {
      presetPinch.addEventListener('click', () => {
        if (isPaused) return;
        Object.assign(armState, { a1: 90, a2: 35, a3: 60, a4: 0, a5: 90, a6: 35 });
        updateUIControls();
      });
    }

    const presetRest = document.getElementById('preset-rest');
    if (presetRest) {
      presetRest.addEventListener('click', () => {
        if (isPaused) return;
        Object.assign(armState, { a1: 90, a2: 15, a3: 110, a4: 0, a5: 90, a6: 10 });
        updateUIControls();
      });
    }

    const camReset = document.getElementById('cam-reset');
    if (camReset) {
      camReset.addEventListener('click', () => {
        if (window.HUMAN_ARM_API) window.HUMAN_ARM_API.setView('default');
      });
    }
    const camFront = document.getElementById('cam-front');
    if (camFront) {
      camFront.addEventListener('click', () => {
        if (window.HUMAN_ARM_API) window.HUMAN_ARM_API.setView('face');
      });
    }
    const camTop = document.getElementById('cam-top');
    if (camTop) {
      camTop.addEventListener('click', () => {
        if (window.HUMAN_ARM_API) window.HUMAN_ARM_API.setView('top');
      });
    }
    const camSide = document.getElementById('cam-side');
    if (camSide) {
      camSide.addEventListener('click', () => {
        if (window.HUMAN_ARM_API) window.HUMAN_ARM_API.setView('side');
      });
    }

    function toggleEmergency() {
      isPaused = !isPaused;
      const connLed = document.getElementById('conn-led');
      const connLabel = document.getElementById('conn-label');

      if (isPaused) {
        if (connLed) {
          connLed.className = "pulse-led rose";
        }
        if (connLabel) connLabel.textContent = "Arrêt actif";
      } else {
        if (connLed) {
          connLed.className = "pulse-led emerald";
        }
        if (connLabel) connLabel.textContent = "Connecté";
      }
    }

    const topEmergency = document.getElementById('top-btn-emergency');
    if (topEmergency) topEmergency.addEventListener('click', toggleEmergency);

    window.RoboTwinUI = {
      getState: function () { return Object.assign({}, armState); },
      setState: function (v) { Object.assign(armState, v); updateUIControls(); },
      setPaused: function (p) { isPaused = !!p; },
      isPaused: function () { return isPaused; }
    };
    updateUIControls();
  })();
</script>


<script>
/* RoboTwin — liaison temps réel page <-> ESP32 (WebSocket). Ajoutée APRÈS le script de design, qu'elle ne réécrit pas.
   Principe : l'interface continue de piloter les curseurs ; ce module (1) envoie les consignes à l'ESP32,
   (2) pilote le jumeau 3D avec la position renvoyée par l'ESP32 (position COMMANDÉE, pas mesurée : pas de capteur),
   (3) reflète le mode de sécurité réel du firmware (désarmé / armé / arrêt / hors ligne). */
(function () {
  'use strict';
  var UI = window.RoboTwinUI;
  if (!UI) { console.error('RoboTwinUI absent : lien ESP32 inactif'); return; }
  var AX = ['a1', 'a2', 'a3', 'a4', 'a5', 'a6'];
  var MODE = { DISARMED: 0, ARMED: 1, SOFT_STOP: 2 };
  var host = location.hostname || '192.168.4.1';
  var url = 'ws://' + host + ':81/';

  var ws = null, connected = false, retry = 500, mode = MODE.DISARMED, flags = 0;
  var seq = 0, lastSent = 0, sendTimer = null, pending = null;
  var tel = null;                 // dernière télémétrie {pos[], tgt[]}
  var disp = null;                // position affichée (lissée) du jumeau 3D
  var rtt = null, prevMode = -1, adopted = false;
  var origSet = null, suppress = false;
  function z(v) { return v === 0 ? 1e-6 : v; }   // le design traite 0 comme « absent » pour la base et le roulis : 1e-6° est visuellement identique à 0°
  // Ordre de l'interface : 1 base, 2 épaule, 3 coude, 4 poignet TANGAGE, 5 poignet ROULIS, 6 PINCE.
  // API 3D du design (inchangée) : setAngles(base, épaule, coude, roulis, pince, tangage). Conversion à un seul endroit :
  function draw(a1, a2, a3, a4, a5, a6) { return origSet(z(a1), a2, a3, z(a5), a6, a4); }

  /* ---------- éléments d'interface (créés ici, sans toucher au design) ---------- */
  var led = document.getElementById('conn-led'), label = document.getElementById('conn-label');
  var rttEl = document.createElement('span');
  rttEl.id = 'link-rtt'; rttEl.style.cssText = 'color:#64748b;font-family:var(--font-mono);font-size:10px';
  if (label && label.parentNode) label.parentNode.insertBefore(rttEl, label.nextSibling);
  var toast = document.createElement('div');
  toast.style.cssText = 'position:fixed;left:50%;bottom:16px;transform:translateX(-50%);z-index:80;max-width:92vw;padding:8px 14px;border-radius:8px;background:#7f1d1d;color:#fff;font:12px/1.3 ui-monospace,monospace;display:none;box-shadow:0 4px 14px rgba(0,0,0,.5)';
  document.body.appendChild(toast);
  var toastT = null;
  function say(msg) { toast.textContent = msg; toast.style.display = 'block'; clearTimeout(toastT); toastT = setTimeout(function () { toast.style.display = 'none'; }, 4000); }

  var btnEm = document.getElementById('top-btn-emergency');
  var btnTxt = btnEm ? btnEm)RTWIN"
R"RTWIN(.querySelectorAll('span:not(.material-symbols-outlined)') : [];
  function setBtn(t) { for (var i = 0; i < btnTxt.length; i++) btnTxt[i].textContent = t; }

  var mq = window.matchMedia ? window.matchMedia('(max-width: 639px)') : { matches: false };
  function T(long, short) { return mq.matches ? short : long; }   // en-tête étroit (smartphone) : libellés courts
  function setStatus(color, text) {
    if (led) led.className = 'pulse-led ' + color;
    if (label) label.textContent = text;
  }
  function render() {
    if (!connected) {
      setStatus('amber', T('Hors ligne — simulation seule', 'Hors ligne'));
      rttEl.textContent = ''; setBtn('ARRÊT'); UI.setPaused(false); return;
    }
    if (mode === MODE.ARMED) {
      setStatus((flags & 2) ? 'amber' : 'emerald', (flags & 2) ? T('Lien perdu — bras figé', 'Lien perdu') : T('Connecté — servos armés', 'Armé'));
      setBtn('ARRÊT'); UI.setPaused(false);
    } else if (mode === MODE.SOFT_STOP) {
      setStatus('rose', T('ARRÊT actif — bras figé', 'ARRÊT')); setBtn('REPRISE'); UI.setPaused(true);
    } else {
      setStatus('sky', (flags & 8) ? T('Connecté — servos désarmés', 'Désarmé') : T('Connecté — PCA9685 non détecté', 'PCA absent')); setBtn('ARMER'); UI.setPaused(true);
    }
    rttEl.textContent = (rtt == null || mq.matches) ? '' : rtt + ' ms';
  }

  /* ---------- envoi ---------- */
  function raw(s) { if (ws && ws.readyState === 1) { ws.send(s); return true; } return false; }
  function flush() {
    sendTimer = null; if (!pending) return;
    var v = pending; pending = null; lastSent = performance.now();
    raw('S ' + (++seq) + ' ' + v.map(function (x) { return (+x).toFixed(2); }).join(' '));
  }
  function queueSet(v) {            // « le dernier gagne », 50 Hz maximum, la dernière valeur part toujours
    pending = v;
    var wait = 20 - (performance.now() - lastSent);
    if (wait <= 0) flush(); else if (!sendTimer) sendTimer = setTimeout(flush, wait);
  }

  /* ---------- jumeau 3D : enveloppe de setAngles ---------- */
  function install() {
    var api = window.HUMAN_ARM_API;
    if (!api || api.__rt) return false;
    origSet = api.setAngles.bind(api);
    api.setAngles = function (a1, a2, a3, a4, a5, a6) {
      if (suppress) return draw(a1, a2, a3, a4, a5, a6);
      if (!connected) return draw(a1, a2, a3, a4, a5, a6);          // hors ligne : simulation locale
      if (mode === MODE.ARMED) queueSet([a1, a2, a3, a4, a5, a6 === undefined ? 0 : a6]);
      // connecté : la 3D suit la télémétrie (boucle ci-dessous), pas la consigne
    };
    api.__rt = true; return true;
  }
  var tPrev = 0;
  function frame(t) {
    requestAnimationFrame(frame);
    if (!connected || !tel || !origSet) { tPrev = t; return; }
    var dt = Math.min(0.1, (t - tPrev) / 1000); tPrev = t;
    if (!disp) disp = tel.pos.slice();
    var k = Math.min(1, dt * 18);                                       // lissage 25 Hz -> 60 Hz
    for (var i = 0; i < 6; i++) disp[i] += (tel.pos[i] - disp[i]) * k;
    draw(disp[0], disp[1], disp[2], disp[3], disp[4], disp[5]);
  }

  /* Interaction : tant que l'utilisateur touche un curseur / un préréglage, le curseur montre SA consigne ;
     sinon il suit la position actuelle du bras renvoyée par l'ESP32 (curseurs synchrones avec le bras à l'instant T). */
  var lastUser = 0, holding = false;
  function touch() { lastUser = performance.now(); }
  ['pointerdown', 'input', 'change', 'click', 'keydown'].forEach(function (ev) {
    document.addEventListener(ev, function (e) {
      var t = e.target && e.target.closest ? e.target.closest('.presets-grid, #top-btn-home, .servo-item') : null;
      if (t) touch();
    }, true);
  });
    function interacting() {
    return holding || (performance.now() - lastUser < 400);
  }
  function r1(x) { return Math.round(x * 10) / 10; }
  function differs(vals) { var c = UI.getState(); for (var i = 0; i < 6; i++) if (Math.abs(c[AX[i]] - vals[i]) > 0.05) return true; return false; }

  function adopt(vals) {              // aligne curseurs et page sur l'état de l'ESP32 sans rien renvoyer
    var o = {}; for (var i = 0; i < 6; i++) o[AX[i]] = vals[i];
    suppress = true; try { UI.setState(o); } finally { suppress = false; }
  }

  /* ---------- réception ---------- */
  function onMsg(e) {
    var s = String(e.data), p = s.split(' ');
    switch (p[0]) {
      case 'H': {                                                        // H fw min1 max1 ... : vérifie la cohérence des limites
        var bad = [], LIM = (window.RoboTwinTouch && window.RoboTwinTouch.limits) || [];
        for (var i = 0; i < 6; i++) {
          var mn = parseFloat(p[2 + 2 * i]), mx = parseFloat(p[3 + 2 * i]);
          if (LIM[i] && (LIM[i][0] !== mn || LIM[i][1] !== mx)) bad.push(i + 1);
        }
        if (bad.length) say('Limites page ≠ firmware (axes ' + bad.join(', ') + ') — corrigez Config.h ou la page');
        break;
      }
      case 'F': {
        mode = +p[1]; flags = +p[2];
        var pos = [], tgt = [];
        for (var j = 0; j < 6; j++) { pos.push(+p[4 + j]); tgt.push(+p[10 + j]); }
        tel = { pos: pos, tgt: tgt };
        if (!adopted || !(mode === MODE.ARMED && interacting())) {      // sinon : la consigne de l'utilisateur reste affichée
          var cur = pos.map(r1);
          if (!adopted || differs(cur)) adopt(cur);
          adopted = true;
        }
        prevMode = mode;
        render(); break;
      }
      case 'PONG': rtt = Math.max(0, Math.round(performance.now()) - (+p[1])); rttEl.textContent = mq.matches ? '' : rtt + ' ms'; break;
      case 'E': say('ESP32 : ' + p[1] + (p[2] !== '-1' ? ' (axe ' + (+p[2] + 1) + ')' : '') + ' — ' + p.slice(3).join(' ')); break;
    }
  }

  /* ---------- connexion avec reprise automatique ---------- */
  function open() {
    try { ws = new WebSocket(url); } catch (e) { setTimeout(open, retry); return; }
    ws.onopen = function () { connected = true; retry = 500; adopted = false; prevMode = -1; disp = null; render(); };
    ws.onmessage = onMsg;
    ws.onclose = function () { connected = false; tel = null; render(); setTimeout(open, retry); retry = Math.min(2000, retry * 2); };
    ws.onerror = function () { try { ws.close(); } catch (e) {} };
  }
  setInterval(function () { raw('PING ' + Math.round(performance.now())); }, 500);   // maintient le lien vivant côté ESP32 + mesure la latence

  /* ---------- bouton ARRÊT / ARMER / REPRISE ---------- */
  if (btnEm) btnEm.addEventListener('click', function (ev) {
    if (!connected) return;                       // hors ligne : comportement d'origine de la page
    ev.stopImmediatePropagation();
    if (mode === MODE.ARMED) raw('STOP');
    else if (mode === MODE.SOFT_STOP) raw('RESUME');
    else {
      var t = tel ? tel.pos.map(function (x) { return Math.round(x); }).join(' / ') : '?';
      if (window.confirm('Armer les servos ?\nLe bras va rejoindre : ' + t + ' (axes 1→6).\nLa position réelle actuelle n’est pas mesurée : dégagez la zone.')) raw('ARM');
    }
  }, true);

  window.RoboTwinLink = { send: raw, say: say, hold: function (on) { holding = !!on; if (!on) touch(); },
    state: function () { return { connected: connected, mode: mode, flags: flags, rtt: rtt, tel: tel }; } };
  function start() { if (!install()) { setTimeout(start, 50); return; } render(); requestAnimationFrame(frame); open(); }
  start();
})();

</script>
<script>
/* RoboTwin — pilotage DIRECT dans la zone 3D : on touche une partie du bras et on la fait pivoter (plus de curseurs).
   - Base / tourelle ............ axe 1   - Humérus / épaule ........ axe 2   - Avant-bras / coude ...... axe 3
   - Boule + paume du poignet ... axe 4 (tangage)   - Collier du poignet ... axe 5 (roulis)   - Mâchoires ... axe 6 (pince)
   Aucun calcul d'IK : on tourne directement l'articulation (angle d'articulation). L'angle est déduit du mouvement du doigt
   par rapport à la tangente du mouvement de l'articulation à l'écran (valable quelle que soit la vue/orbite).
   Les angles passent ensuite par l'état de la page (RoboTwinUI) puis par link.js -> ESP32 (qui valide et borne par refus). */
(function () {
  'use strict';
  var UI = window.RoboTwinUI;
  if (!UI) { console.error('RoboTwinUI absent : pilotage 3D inactif'); return; }
  var SLOTS = ['a1', 'a2', 'a3', 'a4', 'a5', 'a6'];
  var NAMES = ['Base', 'Épaule', 'Coude', 'Tangage', 'Roulis', 'Pince'];
  var LIM = [[0, 180], [0, 90], [0, 140], [-45, 45], [0, 180], [0, 82]];   // doit rester identique à Config.h (le firmware le vérifie)
  var RAD2DEG = 180 / Math.PI;
  var G = null, T = null, dom = null, joints = [], allMeshes = [], meshJoint = new Map();
  var ring = null, drag = null, hover = null, shownSlot = -1, hudEl = null, chips = [], hintEl = null, usedOnce = false;

  function clamp(v, a, b) { return Math.min(Math.max(v, a), b); }
  function link() { return window.RoboTwinLink || {}; }

  /* ---------- articulations (définies à partir des objets exposés par le design) ---------- */
  function setup() {
    G = window.RoboTwin3D; if (!G) return false;
    T = window.THREE; dom = G.renderer.domElement;
    var p = G.parts, g = G.groups;
    joints = [
      { slot: 0, group: g.baseRot,       axis: [0, 1, 0], scale: 1,           meshes: p.a1,  ring: 1.7 },
      { slot: 1, group: g.shoulderPitch, axis: [1, 0, 0], scale: 1,           meshes: p.a2,  ring: 0.85 },
      { slot: 2, group: g.elbow,         axis: [1, 0, 0], scale: 1,           meshes: p.a3,  ring: 0.75 },
      { slot: 3, group: g.wristPitch,    axis: [1, 0, 0], scale: 1,           meshes: p.a4,  ring: 0.55 },
      { slot: 4, group: g.wristRoll,     axis: [0, 1, 0], scale: 1,           meshes: p.a5,  ring: 0.5 },
      { slot: 5, group: g.jawLeft,       axis: [0, 0, 1], scale: -82 / 26,    meshes: p.a6L, ring: 0.3, openDir: -1 },   // mâchoire gauche : rotation.z = -angle
      { slot: 5, group: g.jawRight,      axis: [0, 0, 1], scale: 82 / 26,     meshes: p.a6R, ring: 0.3, openDir: 1 }
    ];
    joints.forEach(function (j) { j.meshes.forEach(function (m) { allMeshes.push(m); meshJoint.set(m, j); }); });
    ring = new T.Mesh(new T.RingGeometry(0.5, 0.58, 56),
      new T.MeshBasicMaterial({ color: 0x00f0ff, transparent: true, opacity: 0.9, side: T.DoubleSide, depthTest: false }));
    ring.renderOrder = 999; ring.visible = false; G.scene.add(ring);
    return true;
  }

  /* ---------- géométrie écran ---------- */
  function toScreen(v) {
    var r = dom.getBoundingClientRect(), n = v.clone().project(G.camera);
    return { x: (n.x + 1) / 2 * r.width + r.left, y: (1 - n.y) / 2 * r.height + r.top };
  }
  function frame(j) {                       // pivot et axe de rotation en repère monde (à l'instant courant)
    var P = j.group.getWorldPosition(new T.Vector3());
    var A = new T.Vector3(j.axis[0], j.axis[1], j.axis[2]).transformDirection(j.group.parent.matrixWorld);
    return { P: P, A: A };
  }
  function tangentPx(j, X) {                // vitesse écran (px par radian) d'un point X lié à l'articulation
    var f = frame(j), t = new T.Vector3().crossVectors(f.A, X.clone().sub(f.P));
    var s0 = toScreen(X), s1 = toScreen(X.clone().addScaledVector(t, 0.02));
    return [(s1.x - s0.x) / 0.02, (s1.y - s0.y) / 0.02];
  }

  /* ---------- sélection d'une partie ---------- */
  var ray = null;
  function pick(cx, cy) {
    var r = dom.getBoundingClientRect();
    if (!ray) ray = new T.Raycaster();
    ray.setFromCamera(new T.Vector2((cx - r.left) / r.width * 2 - 1, -((cy - r.top) / r.height) * 2 + 1), G.camera);
    var hits = ray.intersectObjects(allMeshes, false);
    if (hits.length) {
      var h = hits[0], j = meshJoint.get(h.object);
      return { joint: j, mesh: h.object, local: h.object.worldToLocal(h.point.clone()) };
    }
    var best = null, bd = 34;               // tolérance au doigt : pièce la plus proche à moins de 34 px
    allMeshes.forEach(function (m) {
      var c = m.getWorldPosition(new T.Vector3()), s = toScreen(c), d = Math.hypot(s.x - cx, s.y - cy);
      if )RTWIN"
R"RTWIN((d < bd) { bd = d; best = { joint: meshJoint.get(m), mesh: m, local: new T.Vector3(0, 0, 0) }; }
    });
    return best;
  }

  /* ---------- glisser ---------- */
  function value(slot) { return UI.getState()[SLOTS[slot]]; }
  function onDown(e) {
    if (e.button !== undefined && e.button !== 0) return;
    var h = pick(e.clientX, e.clientY);
    if (!h) return;                                       // rien sous le doigt : l'orbite de la caméra (design) fonctionne comme avant
    if (UI.isPaused()) {
      var L = link(); if (L.say) L.say(L.state && L.state().connected ? 'Servos non armés : appuyez sur ARMER (ou REPRISE) pour piloter le bras' : 'Pilotage indisponible');
      return;
    }
    e.stopImmediatePropagation(); e.preventDefault();
    drag = { id: e.pointerId, x: e.clientX, y: e.clientY, joint: h.joint, mesh: h.mesh, local: h.local };
    try { G.container.setPointerCapture(e.pointerId); } catch (x) {}
    if (link().hold) link().hold(true);
    shownSlot = h.joint.slot; usedOnce = true; showRing(h.joint); render();
  }
  function onMove(e) {
    if (drag && e.pointerId === drag.id) {
      var dx = e.clientX - drag.x, dy = e.clientY - drag.y;
      drag.x = e.clientX; drag.y = e.clientY;
      if (dx || dy) apply(dx, dy);
      return;
    }
    if (!drag && e.pointerType === 'mouse') {             // survol (souris) : met en évidence l'articulation visée
      var h = pick(e.clientX, e.clientY);
      hover = h ? h.joint : null; shownSlot = hover ? hover.slot : -1;
      G.container.style.cursor = h ? 'pointer' : '';
      if (hover) showRing(hover); else if (ring) ring.visible = false;
      render();
    }
  }
  function onUp(e) {
    if (!drag || e.pointerId !== drag.id) return;
    try { G.container.releasePointerCapture(e.pointerId); } catch (x) {}
    drag = null; if (link().hold) link().hold(false);
    if (ring) ring.visible = false; shownSlot = -1; render();
  }
  function apply(dx, dy) {
    var j = drag.joint, X = drag.mesh.localToWorld(drag.local.clone());
    var d = tangentPx(j, X), m2 = d[0] * d[0] + d[1] * d[1], dth;
    if (m2 < 400 && j.openDir) {                          // mâchoires vues de face : tirer vers l'extérieur = ouvrir, vers l'intérieur = fermer
      var cur0 = value(5), nv0 = clamp(cur0 + j.openDir * dx * 0.5, LIM[5][0], LIM[5][1]);
      if (Math.abs(nv0 - cur0) > 1e-6) UI.setState({ a6: Math.round(nv0 * 100) / 100 });
      return;
    }
    if (m2 < 400) dth = -dy * 0.012;                      // articulation vue « de bout » : repli sur le glissement vertical
    else dth = (dx * d[0] + dy * d[1]) / m2;
    dth = clamp(dth, -0.35, 0.35);
    var cur = value(j.slot), lim = LIM[j.slot];
    var nv = clamp(cur + j.scale * dth * RAD2DEG, lim[0], lim[1]);
    if (Math.abs(nv - cur) > 1e-6) { var o = {}; o[SLOTS[j.slot]] = Math.round(nv * 100) / 100; UI.setState(o); }
  }
  function showRing(j) {
    var f = frame(j);
    ring.position.copy(f.P); ring.quaternion.setFromUnitVectors(new T.Vector3(0, 0, 1), f.A);
    ring.scale.setScalar(j.ring); ring.visible = true;
  }

  /* ---------- affichage des angles (remplace les curseurs) ---------- */
  function buildHud() {
    var card = document.querySelector('.viewer-card'); if (!card) return;
    hudEl = document.createElement('div'); hudEl.className = 'joint-hud';
    hintEl = document.createElement('div'); hintEl.className = 'joint-hint';
    hintEl.textContent = 'Touchez une partie du bras et faites-la pivoter';
    hudEl.appendChild(hintEl);
    var row = document.createElement('div'); row.className = 'joint-row'; hudEl.appendChild(row);
    for (var i = 0; i < 6; i++) {
      var c = document.createElement('span'); c.className = 'joint-chip'; c.setAttribute('data-slot', SLOTS[i]);
      c.innerHTML = '<b>' + (i + 1) + '</b><span class="nm">' + NAMES[i] + '</span><span class="val">–</span>';
      row.appendChild(c); chips.push(c);
    }
    card.appendChild(hudEl); placeHud();
    window.addEventListener('resize', placeHud);
  }
  function placeHud() {
    var f = document.querySelector('.viewer-footer');
    if (hudEl) hudEl.style.bottom = ((f ? f.offsetHeight : 0) + 6) + 'px';
  }
  var lastTxt = [];
  function render() {
    if (!hudEl) return;
    var st = UI.getState();
    for (var i = 0; i < 6; i++) {
      var t = (Math.round(st[SLOTS[i]] * 10) / 10) + '°';
      if (lastTxt[i] !== t) { lastTxt[i] = t; chips[i].querySelector('.val').textContent = t; }
      chips[i].classList.toggle('active', i === shownSlot);
    }
    hintEl.style.display = usedOnce ? 'none' : '';
  }
  function loop() {
    requestAnimationFrame(loop); render();
    if (ring && ring.visible) { var j = drag ? drag.joint : hover; if (j) showRing(j); }
  }

  /* ---------- API de test / diagnostic ---------- */
  function jointOf(i) { return joints[i]; }
  function center(i, k) { var m = joints[i].meshes[k || 0]; return new T.Box3().setFromObject(m).getCenter(new T.Vector3()); }
  window.RoboTwinTouch = {
    ready: function () { return !!G; },
    partScreenPos: function (i, k) { return toScreen(center(i, k)); },
    tangentPx: function (i, k) { return tangentPx(jointOf(i), center(i, k)); },
    // diagnostic/test : point d'écran où l'on saisit réellement l'articulation i (premier point visible de ses pièces)
    tangentAt: function (i, x, y) { var h = pick(x, y); return h ? tangentPx(h.joint, h.mesh.localToWorld(h.local.clone())) : [0, 0]; },
    findPick: function (i, k) {
      var j = jointOf(i), best = null;
      j.meshes.forEach(function (m, mi) {
        if (k !== undefined && k !== null && mi !== k) return;
        var b = new T.Box3().setFromObject(m), c = b.getCenter(new T.Vector3()), sz = b.getSize(new T.Vector3());
        for (var a = -0.5; a <= 0.5 && !best; a += 0.25) for (var bb = -0.5; bb <= 0.5 && !best; bb += 0.25) for (var cc = -0.5; cc <= 0.5 && !best; cc += 0.25) {
          var q = c.clone().add(new T.Vector3(sz.x * a, sz.y * bb, sz.z * cc)), s2 = toScreen(q), h = pick(s2.x, s2.y);
          if (h && h.joint === j && h.mesh === m) best = { x: s2.x, y: s2.y };
        }
      });
      return best;
    },
    limits: LIM
  };

  function start() {
    if (!window.RoboTwin3D) { setTimeout(start, 50); return; }
    if (!setup()) return;
    buildHud();
    var c = G.container;
    c.addEventListener('pointerdown', onDown, true);
    c.addEventListener('pointermove', onMove);
    c.addEventListener('pointerup', onUp);
    c.addEventListener('pointercancel', onUp);
    c.style.touchAction = 'none';
    requestAnimationFrame(loop);
  }
  start();
})();

</script>
</body></html>)RTWIN";
static const size_t kWebPageLen = sizeof(kWebPage) - 1;

// Ressources binaires (three.js gzip, polices) : définies dans WebPage.cpp
struct WebAsset { const char* path; const char* mime; const uint8_t* data; size_t len; bool gz; };
extern const WebAsset kWebAssets[];
extern const size_t kWebAssetCount;
