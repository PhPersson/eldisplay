#include "webui.h"

const char index_html[] PROGMEM = R"rawliteral(
<!DOCTYPE html>
<html>
<head>
  <meta charset="UTF-8">
  <meta name="viewport" content="width=device-width, initial-scale=1">
  <title>Eldisplay</title>
  <style>
    :root {
      --bg: #f5f5f7;
      --card: rgba(255, 255, 255, 0.72);
      --card-border: rgba(255, 255, 255, 0.55);
      --text: #1d1d1f;
      --muted: #6e6e73;
      --accent: #0071e3;
      --accent-hover: #0077ed;
      --input-bg: rgba(255, 255, 255, 0.82);
      --shadow: 0 20px 60px rgba(0, 0, 0, 0.10);
      --radius: 24px;
    }

    * {
      box-sizing: border-box;
    }

    html, body {
      margin: 0;
      padding: 0;
      min-height: 100%;
      font-family: -apple-system, BlinkMacSystemFont, "SF Pro Text", "Helvetica Neue", Arial, sans-serif;
      background: radial-gradient(circle at top, #ffffff 0%, #f5f5f7 45%, #ececf0 100%);
      color: var(--text);
    }

    body {
      min-height: 100vh;
      display: flex;
      align-items: center;
      justify-content: center;
      padding: 24px;
    }

    .shell {
      width: 100%;
      max-width: 460px;
      margin: 0 auto;
    }

    .card {
      background: var(--card);
      backdrop-filter: blur(24px) saturate(180%);
      -webkit-backdrop-filter: blur(24px) saturate(180%);
      border: 1px solid var(--card-border);
      border-radius: var(--radius);
      box-shadow: var(--shadow);
      padding: 28px;
    }

    h2 {
      margin: 0 0 6px;
      font-size: 28px;
      font-weight: 700;
      letter-spacing: -0.03em;
    }

    .field {
      margin-top: 18px;
    }

    label {
      display: block;
      margin-bottom: 8px;
      color: var(--muted);
      font-size: 13px;
      font-weight: 600;
      letter-spacing: -0.01em;
    }

    select,
    input[type="number"] {
      width: 100%;
      border: 1px solid rgba(0, 0, 0, 0.08);
      background: var(--input-bg);
      color: var(--text);
      border-radius: 16px;
      padding: 14px 16px;
      font-size: 16px;
      outline: none;
      appearance: none;
      -webkit-appearance: none;
      box-shadow: inset 0 1px 0 rgba(255,255,255,0.65);
    }

    .toggle {
      margin-top: 18px;
      display: flex;
      align-items: center;
      justify-content: space-between;
      gap: 16px;
      padding: 14px 16px;
      border-radius: 18px;
      background: rgba(255,255,255,0.58);
      border: 1px solid rgba(0,0,0,0.06);
    }

    .toggle-text {
      display: flex;
      flex-direction: column;
      gap: 2px;
    }

    .toggle-text strong {
      font-size: 15px;
      font-weight: 600;
    }

    .toggle-text span {
      font-size: 13px;
      color: var(--muted);
    }

    input[type="checkbox"] {
      width: 44px;
      height: 28px;
      appearance: none;
      -webkit-appearance: none;
      background: #d2d2d7;
      border-radius: 999px;
      position: relative;
      cursor: pointer;
      flex: 0 0 auto;
    }

    input[type="checkbox"]::after {
      content: "";
      position: absolute;
      top: 3px;
      left: 3px;
      width: 22px;
      height: 22px;
      border-radius: 50%;
      background: white;
      box-shadow: 0 1px 4px rgba(0,0,0,0.18);
      transition: transform 180ms ease;
    }

    input[type="checkbox"]:checked {
      background: var(--accent);
    }

    input[type="checkbox"]:checked::after {
      transform: translateX(16px);
    }

    button {
      width: 100%;
      margin-top: 24px;
      border: 0;
      border-radius: 999px;
      padding: 14px 18px;
      background: var(--accent);
      color: white;
      font-size: 16px;
      font-weight: 600;
      cursor: pointer;
      box-shadow: 0 10px 24px rgba(0, 113, 227, 0.22);
    }

    @media (max-width: 480px) {
      .card {
        padding: 22px;
        border-radius: 22px;
      }

      h2 {
        font-size: 24px;
      }
    }
  </style>
</head>
<body>
  <div class="shell">
    <div class="card">
      <h2 id="title-heading">Elpris</h2>

      <form action="/save" method="get">
        <div class="field">
          <label id="lbl-lang" for="lang">Språk</label>
          <select id="lang" name="lang">
            <option value="sv">Svenska</option>
            <option value="en">English</option>
          </select>
        </div>

        <div class="field">
          <label id="lbl-area" for="area">Elprisområde</label>
          <select id="area" name="area">
            <option value="SE1">SE1</option>
            <option value="SE2">SE2</option>
            <option value="SE3">SE3</option>
            <option value="SE4">SE4</option>
          </select>
        </div>

        <div class="toggle">
          <div class="toggle-text">
            <strong id="lbl-tax-title">Lägg till skatt</strong>
            <span id="lbl-tax-desc">Räkna in moms och energiskatt i priset.</span>
          </div>
          <input type="checkbox" name="tax" value="1">
        </div>

        <div class="field">
          <label id="lbl-threshold" for="threshold">Prisgräns (SEK)</label>
          <input id="threshold" type="number" step="0.01" name="threshold">
        </div>

        <div class="field">
          <label id="lbl-mode" for="mode">Visningsläge</label>
          <select id="mode" name="mode">
            <option id="opt-default" value="default">Standard (nuvarande / kommande)</option>
            <option id="opt-avg4q" value="avg4q">Snittet de kommande 4 kvartarna</option>
            <option id="opt-button" value="button">Stor röd/grön knapp (högt/lågt)</option>
            <option id="opt-arrow" value="arrow">Pil upp/ner för kommande snitt</option>
          </select>
        </div>

        <div class="field">
          <label id="lbl-orientation" for="orientation">Skärmorientering</label>
          <select id="orientation" name="orientation">
            <option id="opt-rot0" value="0">0° (Standard)</option>
            <option id="opt-rot90" value="90">90°</option>
            <option id="opt-rot180" value="180">180°</option>
            <option id="opt-rot270" value="270">270°</option>
          </select>
        </div>

        <button id="btn-save" type="submit">Spara ändringar</button>
      </form>
    </div>
  </div>
  <script>
    (function () {
      var t = {
        sv: {
          "title-heading": "Elpris",
          "lbl-lang": "Språk",
          "lbl-area": "Elprisområde",
          "lbl-tax-title": "Lägg till skatt",
          "lbl-tax-desc": "Räkna in moms och energiskatt i priset.",
          "lbl-threshold": "Prisgräns (SEK)",
          "lbl-mode": "Visningsläge",
          "opt-default": "Standard (nuvarande / kommande)",
          "opt-avg4q": "Snittet de kommande 4 kvartarna",
          "opt-button": "Stor röd/grön knapp (högt/lågt)",
          "opt-arrow": "Pil upp/ner för kommande snitt",
          "lbl-orientation": "Skärmorientering",
          "opt-rot0": "0° (Standard)",
          "opt-rot90": "90°",
          "opt-rot180": "180°",
          "opt-rot270": "270°",
          "btn-save": "Spara ändringar"
        },
        en: {
          "title-heading": "Electricity Price",
          "lbl-lang": "Language",
          "lbl-area": "Price area",
          "lbl-tax-title": "Add tax",
          "lbl-tax-desc": "Include VAT and energy tax in the shown price.",
          "lbl-threshold": "Threshold (SEK)",
          "lbl-mode": "Display mode",
          "opt-default": "Default (current / upcoming)",
          "opt-avg4q": "Average of next 4 quarters",
          "opt-button": "Large red/green button (high/low)",
          "opt-arrow": "Up/down arrow for upcoming average",
          "lbl-orientation": "Screen orientation",
          "opt-rot0": "0° (Default)",
          "opt-rot90": "90°",
          "opt-rot180": "180°",
          "opt-rot270": "270°",
          "btn-save": "Save changes"
        }
      };
      var sel = document.getElementById("lang");
      function applyLang(code) {
        var map = t[code] || t.sv;
        for (var id in map) {
          var el = document.getElementById(id);
          if (el) el.textContent = map[id];
        }
      }
      sel.addEventListener("change", function () { applyLang(sel.value); });
      applyLang(sel.value);
    })();
  </script>
</body>
</html>
)rawliteral";