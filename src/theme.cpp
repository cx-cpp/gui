#include "cx/gui/style.h"

namespace cx::gui::theme {

// Both themes share the same rules and differ only in their variables, so a custom theme
// can be as small as a single ":root { --accent: ...; }" block appended after one of them.
static const char* kRules = R"css(
* { font-size: 14; color: var(--text); transition: 0.14; }

window { background: var(--bg); border: 1 var(--border); radius: 12; padding: 16 14; spacing: 9;
         shadow: 0 18 44 0 var(--shadow); }
title  { height: 40; padding: 16 0; color: var(--text); border: 1 var(--border); }

scrollbar { background: alpha(var(--text), 0.05); accent: alpha(var(--text), 0.26); size: 6; radius: 99; padding: 4 4; }
scrollbar:hover  { accent: alpha(var(--text), 0.42); }
scrollbar:active { accent: var(--accent); }
grip { mark: var(--border-strong); size: 14; }
grip:hover { mark: var(--accent); }

label { }
label.muted   { color: var(--muted); }
label.heading { font-size: 18; }
label.accent  { color: var(--accent); }

button { background: var(--btn-top) var(--btn-bot); border: 1 var(--border-hi); radius: var(--radius);
         padding: 16 7; shadow: 0 1 2 0 alpha(#000000, 0.28); }
button:hover  { background: var(--btn-hover-top) var(--btn-hover-bot); border-color: var(--border-strong); }
button:active { background: var(--btn-active) var(--btn-active); shadow: none; }
button:disabled { color: var(--muted); background: var(--btn-bot) var(--btn-bot); border-color: var(--border); shadow: none; }

button.primary { background: var(--accent-hi) var(--accent); border: 1 var(--accent-hi); color: var(--accent-text);
                 shadow: 0 3 12 0 alpha(var(--accent), 0.38); }
button.primary:hover  { background: var(--accent-hi2) var(--accent-hi); border-color: var(--accent-hi2); }
button.primary:active { background: var(--accent) var(--accent-lo); border-color: var(--accent); shadow: none; }

button.danger { background: var(--danger-hi) var(--danger); border: 1 var(--danger-hi); color: #ffffff;
                shadow: 0 3 12 0 alpha(var(--danger), 0.35); }
button.danger:hover  { background: var(--danger-hi2) var(--danger-hi); border-color: var(--danger-hi2); }
button.danger:active { background: var(--danger) var(--danger-lo); border-color: var(--danger); shadow: none; }

button.ghost { background: transparent; border: 1 transparent; shadow: none; }
button.ghost:hover  { background: alpha(var(--text), 0.08); border-color: transparent; }
button.ghost:active { background: alpha(var(--text), 0.14); }

checkbox { background: var(--input); border: 1 var(--border-strong); radius: 5; size: 18; mark: var(--accent-text); padding: 9 4; }
checkbox:hover   { border-color: var(--accent); }
checkbox:active  { background: var(--btn-active); }
checkbox:checked { background: var(--accent-hi) var(--accent); border-color: var(--accent); }
checkbox:checked:hover  { background: var(--accent-hi2) var(--accent-hi); }
checkbox:checked:active { background: var(--accent) var(--accent-lo); }
checkbox:disabled { color: var(--muted); border-color: var(--border); }

slider { background: var(--input); border: 1 var(--border); radius: var(--radius); accent: var(--accent);
         height: 28; padding: 10 4; }
slider:hover  { border-color: var(--border-strong); accent: var(--accent-hi); }
slider:active { accent: var(--accent-hi2); border-color: var(--accent); }
slider:disabled { accent: var(--border-strong); color: var(--muted); }

input { background: var(--input); border: 1 var(--border-strong); radius: var(--radius); accent: var(--accent);
        selection: alpha(var(--accent), 0.40); padding: 10 7; }
input:hover { border-color: var(--border-focus-hint); }
input:focus { border-color: var(--accent); shadow: 0 0 0 3 alpha(var(--accent), 0.30); }
input:disabled { color: var(--muted); }

child { background: transparent; border: 1 var(--border); radius: var(--radius); padding: 8 6; spacing: 6; }

list { background: var(--input); border: 1 var(--border-strong); radius: var(--radius); padding: 5 5; spacing: 2; }
list:hover { border-color: var(--border-focus-hint); }
list:focus { border-color: var(--accent); shadow: 0 0 0 3 alpha(var(--accent), 0.30); }

item { background: transparent; radius: 5; padding: 10 5; }
item:hover   { background: alpha(var(--text), 0.07); }
item:active  { background: alpha(var(--text), 0.12); }
item:checked { background: alpha(var(--accent), 0.28); }
item:checked:hover { background: alpha(var(--accent), 0.38); }
item:disabled { color: var(--muted); }

progress { background: var(--input); border: 1 var(--border); radius: 99; accent: var(--accent); height: 10; }

separator { background: var(--border); height: 1; }

window.popup { padding: 6 6; radius: 9; spacing: 2; }

tooltip { background: var(--btn-bot); border: 1 var(--border-strong); radius: 7; padding: 10 6;
          shadow: 0 6 18 0 var(--shadow); }

radio { background: var(--input); border: 1 var(--border-strong); size: 18; mark: var(--accent); padding: 9 4; }
radio:hover    { border-color: var(--accent); }
radio:checked  { border-color: var(--accent); }
radio:disabled { color: var(--muted); border-color: var(--border); }

combo { background: var(--input); border: 1 var(--border-strong); radius: var(--radius); padding: 10 7; mark: var(--muted); }
combo:hover    { border-color: var(--border-focus-hint); }
combo:checked  { border-color: var(--accent); shadow: 0 0 0 3 alpha(var(--accent), 0.30); }
combo:disabled { color: var(--muted); }

tab { background: transparent; radius: 7; padding: 14 8; color: var(--muted); accent: var(--accent); }
tab:hover   { background: alpha(var(--text), 0.06); color: var(--text); }
tab:checked { color: var(--text); }

tree { background: transparent; radius: 5; padding: 8 5; mark: var(--muted); size: 18; }
tree:hover  { background: alpha(var(--text), 0.07); mark: var(--text); }
tree:active { background: alpha(var(--text), 0.12); }

menubar { background: alpha(var(--text), 0.04); border: 1 var(--border); radius: var(--radius); padding: 4 3; }
menu { background: transparent; radius: 6; padding: 12 5; }
menu:hover   { background: alpha(var(--text), 0.08); }
menu:checked { background: alpha(var(--text), 0.14); }

colorbox { border: 1 var(--border-strong); radius: 6; size: 44; height: 24; }
colorbox:hover { border-color: var(--accent); }

header { background: var(--btn-top) var(--btn-bot); border: 1 var(--border-hi); radius: var(--radius);
         padding: 12 7; mark: var(--muted); }
header:hover  { background: var(--btn-hover-top) var(--btn-hover-bot); mark: var(--text); }
header:active { background: var(--btn-active) var(--btn-active); }
)css";

static const char* kDarkVars = R"css(
:root {
  --bg: #15171c;
  --input: #101216;
  --border: #2a2f39;
  --border-hi: #3a414f;
  --border-strong: #4b5365;
  --border-focus-hint: #5d667a;
  --text: #e8ebf0;
  --muted: #8d95a5;
  --shadow: alpha(#000000, 0.62);
  --btn-top: #2a2e38;
  --btn-bot: #21242c;
  --btn-hover-top: #343946;
  --btn-hover-bot: #2a2e38;
  --btn-active: #1a1d23;
  --accent: #5b8cff;
  --accent-hi: #7aa2ff;
  --accent-hi2: #93b4ff;
  --accent-lo: #4673e6;
  --accent-text: #ffffff;
  --danger: #ec5a6a;
  --danger-hi: #f2788a;
  --danger-hi2: #f68c9b;
  --danger-lo: #d54858;
  --radius: 7;
}
)css";

static const char* kLightVars = R"css(
:root {
  --bg: #f5f6f9;
  --input: #ffffff;
  --border: #e1e4ec;
  --border-hi: #cdd2de;
  --border-strong: #b6bdcc;
  --border-focus-hint: #9aa3b6;
  --text: #1c2230;
  --muted: #7b8498;
  --shadow: alpha(#1a233a, 0.20);
  --btn-top: #ffffff;
  --btn-bot: #f0f2f7;
  --btn-hover-top: #f8f9fc;
  --btn-hover-bot: #e5e8f0;
  --btn-active: #dce0ea;
  --accent: #3d74f5;
  --accent-hi: #5d8cf7;
  --accent-hi2: #7aa1f9;
  --accent-lo: #2f62dc;
  --accent-text: #ffffff;
  --danger: #e24b5d;
  --danger-hi: #ea6676;
  --danger-hi2: #ef7c8a;
  --danger-lo: #cb3c4e;
  --radius: 7;
}
)css";

const std::string& dark() {
    static const std::string s = std::string(kDarkVars) + kRules;
    return s;
}
const std::string& light() {
    static const std::string s = std::string(kLightVars) + kRules;
    return s;
}

}  // namespace cx::gui::theme
