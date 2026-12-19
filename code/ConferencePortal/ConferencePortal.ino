/*
 * ConferencePortal - Captive Portal & Linktree Hub for Banana Pi BPI-Leaf-S3
 * Copyright (C) 2026 Efstathios Iosifidis
 *
 * SPDX-License-Identifier: AGPL-3.0-or-later
 */

#include <WiFi.h>
#include <WebServer.h>
#include <DNSServer.h>
#include <Preferences.h>

// ============================================================
//  ΡΥΘΜΙΣΕΙΣ ΣΥΣΚΕΥΗΣ (BPI-Leaf-S3 / ESP32-S3)
// ============================================================
static const char* PORTAL_AP_SSID  = "Conference-Welcome"; // Το Wi-Fi που εκπέμπει το BPI-Leaf-S3
static const char* PORTAL_AP_PASS  = "";                   // Αφήστε κενό "" για ανοικτό δίκτυο, ή βάλτε κωδικό (>=8 χαρακτήρες)

static const char* ADMIN_PATH      = "/pinakas";           // Κρυφή διαδρομή διαχείρισης
static const char* ADMIN_USER      = "admin";              // Όνομα χρήστη για /pinakas
static const char* ADMIN_PASS      = "conf2026!";          // Κωδικός για /pinakas (ΑΛΛΑΞΤΕ ΤΟΝ!)

static const int   NEOPIXEL_PIN    = 48;                   // Ενσωματωμένο NeoPixel LED στο BPI-Leaf-S3
static const int   MAX_LINKS       = 6;

// ============================================================
//  ΠΡΟΕΠΙΛΟΓΕΣ (μπορούν να αλλάξουν live από το /pinakas)
// ============================================================
struct PortalConfig {
  String title;
  String titleEn;
  String subtitle;
  String subtitleEn;
  String offlineInfo;
  String offlineInfoEn;
  bool   bannerOn;
  String bannerType; // "info", "success", "warn", "alert"
  String bannerText;
  String bannerTextEn;
  String confWifiSsid;
  String confWifiPass;
  String linkLabel[MAX_LINKS];
  String linkLabelEn[MAX_LINKS];
  String linkUrl[MAX_LINKS];
};

struct PortalStats {
  uint32_t views;
  uint32_t wifiCopies;
  uint32_t linkClicks[MAX_LINKS];
};

PortalConfig cfg;
PortalStats  stats;

Preferences prefs;
DNSServer   dnsServer;
WebServer   server(80);
IPAddress   apIP(192, 168, 4, 1);

unsigned long ledFlashUntil = 0;

// ============================================================
//  ΒΟΗΘΗΤΙΚΕΣ ΣΥΝΑΡΤΗΣΕΙΣ
// ============================================================
void setLed(uint8_t r, uint8_t g, uint8_t b) {
  neopixelWrite(NEOPIXEL_PIN, r, g, b);
}

void flashLedBlue() {
  setLed(0, 0, 35);
  ledFlashUntil = millis() + 250;
}

String htmlEscape(const String& s) {
  String out;
  out.reserve(s.length() + 16);
  for (size_t i = 0; i < s.length(); i++) {
    char c = s[i];
    if (c == '&') out += "&amp;";
    else if (c == '<') out += "&lt;";
    else if (c == '>') out += "&gt;";
    else if (c == '"') out += "&quot;";
    else if (c == '\'') out += "&#39;";
    else out += c;
  }
  return out;
}

String jsonEscape(const String& s) {
  String out;
  out.reserve(s.length() + 8);
  for (size_t i = 0; i < s.length(); i++) {
    char c = s[i];
    if (c == '"') out += "\\\"";
    else if (c == '\\') out += "\\\\";
    else if (c == '\n') out += "\\n";
    else if (c == '\r') out += "\\r";
    else if (c == '\t') out += "\\t";
    else out += c;
  }
  return out;
}

String pickLang(bool isEn, const String& el, const String& en) {
  if (isEn && en.length() > 0) return en;
  return el;
}

void loadState() {
  prefs.begin("confportal", false);

  cfg.title         = prefs.getString("title", "Tech Conference 2026");
  cfg.titleEn       = prefs.getString("title_en", "Tech Conference 2026");
  cfg.subtitle      = prefs.getString("subtitle", "Καλώς ήρθατε! Συνδεθείτε στο Wi-Fi & δείτε το πρόγραμμα.");
  cfg.subtitleEn    = prefs.getString("sub_en", "Welcome! Connect to Wi-Fi & explore the schedule.");
  cfg.offlineInfo   = prefs.getString("info_text", "Γραμματεία: Ισόγειο • Πρώτες Βοήθειες: Αίθουσα B");
  cfg.offlineInfoEn = prefs.getString("info_en", "Registration Desk: Ground Floor • First Aid: Room B");
  cfg.bannerOn      = prefs.getBool("ban_on", true);
  cfg.bannerType    = prefs.getString("ban_type", "info");
  cfg.bannerText    = prefs.getString("ban_text", "☕ Coffee Break στις 11:30 στο φουαγιέ!");
  cfg.bannerTextEn  = prefs.getString("ban_en", "☕ Coffee Break at 11:30 in the lobby!");
  cfg.confWifiSsid  = prefs.getString("cw_ssid", "Conference-Main-5G");
  cfg.confWifiPass  = prefs.getString("cw_pass", "SuperSecretConf2026!");

  const char* defLabels[MAX_LINKS] = {
    "📅 Πρόγραμμα Συνεδρίου",
    "🎤 Ομιλητές",
    "🗺️ Χάρτης Αιθουσών",
    "📝 Φόρμα Αξιολόγησης",
    "🌐 Ιστοσελίδα Διοργάνωσης",
    ""
  };
  const char* defLabelsEn[MAX_LINKS] = {
    "📅 Conference Schedule",
    "🎤 Speakers",
    "🗺️ Venue Map",
    "📝 Feedback Form",
    "🌐 Event Website",
    ""
  };
  const char* defUrls[MAX_LINKS] = {
    "https://example.com/schedule",
    "https://example.com/speakers",
    "https://example.com/map",
    "https://example.com/feedback",
    "https://example.com",
    ""
  };

  for (int i = 0; i < MAX_LINKS; i++) {
    String kl  = "l" + String(i) + "_lbl";
    String kle = "l" + String(i) + "_l_en";
    String ku  = "l" + String(i) + "_url";
    cfg.linkLabel[i]   = prefs.getString(kl.c_str(), defLabels[i]);
    cfg.linkLabelEn[i] = prefs.getString(kle.c_str(), defLabelsEn[i]);
    cfg.linkUrl[i]     = prefs.getString(ku.c_str(), defUrls[i]);
  }

  stats.views      = prefs.getUInt("st_views", 0);
  stats.wifiCopies = prefs.getUInt("st_wcopy", 0);
  for (int i = 0; i < MAX_LINKS; i++) {
    String ks = "st_l" + String(i);
    stats.linkClicks[i] = prefs.getUInt(ks.c_str(), 0);
  }
}

void saveConfig() {
  prefs.putString("title", cfg.title);
  prefs.putString("title_en", cfg.titleEn);
  prefs.putString("subtitle", cfg.subtitle);
  prefs.putString("sub_en", cfg.subtitleEn);
  prefs.putString("info_text", cfg.offlineInfo);
  prefs.putString("info_en", cfg.offlineInfoEn);
  prefs.putBool("ban_on", cfg.bannerOn);
  prefs.putString("ban_type", cfg.bannerType);
  prefs.putString("ban_text", cfg.bannerText);
  prefs.putString("ban_en", cfg.bannerTextEn);
  prefs.putString("cw_ssid", cfg.confWifiSsid);
  prefs.putString("cw_pass", cfg.confWifiPass);

  for (int i = 0; i < MAX_LINKS; i++) {
    String kl  = "l" + String(i) + "_lbl";
    String kle = "l" + String(i) + "_l_en";
    String ku  = "l" + String(i) + "_url";
    prefs.putString(kl.c_str(), cfg.linkLabel[i]);
    prefs.putString(kle.c_str(), cfg.linkLabelEn[i]);
    prefs.putString(ku.c_str(), cfg.linkUrl[i]);
  }
}

bool checkAdminAuth() {
  if (!server.authenticate(ADMIN_USER, ADMIN_PASS)) {
    server.requestAuthentication();
    return false;
  }
  return true;
}

// ============================================================
//  ΔΗΜΟΣΙΑ ΣΕΛΙΔΑ ΥΠΟΔΟΧΗΣ (CAPTIVE PORTAL / LINKTREE)
// ============================================================
void handleRoot() {
  bool isEn = (server.arg("lang") == "en");

  stats.views++;
  prefs.putUInt("st_views", stats.views);
  flashLedBlue();

  String bannerClass = "ban-info";
  if (cfg.bannerType == "success") bannerClass = "ban-success";
  else if (cfg.bannerType == "warn") bannerClass = "ban-warn";
  else if (cfg.bannerType == "alert") bannerClass = "ban-alert";

  String html = "<!DOCTYPE html><html lang='" + String(isEn ? "en" : "el") + "'><head><meta charset='utf-8'>";
  html += F(
    "<meta name='viewport' content='width=device-width,initial-scale=1'>"
    "<title>Conference Portal</title><style>"
    ":root{--bg:#0f172a;--card:#1e293b;--text:#f8fafc;--muted:#94a3b8;--accent:#38bdf8;--btn:#2563eb;}"
    "*{box-sizing:border-box;margin:0;padding:0;font-family:system-ui,-apple-system,sans-serif;}"
    "body{background:var(--bg);color:var(--text);min-height:100vh;display:flex;justify-content:center;padding:20px 14px;}"
    ".wrap{width:100%;max-width:460px;}"
    ".lang-bar{display:flex;justify-content:flex-end;margin-bottom:10px;}"
    ".lang-btn{text-decoration:none;background:var(--card);color:var(--text);border:1px solid #334155;padding:6px 12px;border-radius:999px;font-size:.82rem;font-weight:700;transition:.15s;}"
    ".lang-btn:hover,.lang-btn:active{border-color:var(--accent);color:var(--accent);}"
    ".banner{padding:12px 14px;border-radius:12px;margin-bottom:16px;font-weight:600;font-size:.95rem;line-height:1.4;}"
    ".ban-info{background:#0369a1;color:#e0f2fe;border:1px solid #38bdf8;}"
    ".ban-success{background:#15803d;color:#dcfce7;border:1px solid #4ade80;}"
    ".ban-warn{background:#b45309;color:#fef3c7;border:1px solid #fbbf24;}"
    ".ban-alert{background:#b91c1c;color:#fee2e2;border:1px solid #f87171;}"
    ".hdr{text-align:center;margin-bottom:18px;}"
    ".hdr h1{font-size:1.5rem;margin-bottom:6px;}"
    ".hdr p{color:var(--muted);font-size:.95rem;line-height:1.4;}"
    ".card{background:var(--card);border-radius:16px;padding:16px;margin-bottom:16px;border:1px solid #334155;}"
    ".card-title{font-size:.82rem;text-transform:uppercase;letter-spacing:.06em;color:var(--accent);margin-bottom:8px;font-weight:700;}"
    ".wifi-row{display:flex;justify-content:space-between;align-items:center;gap:10px;margin-bottom:10px;}"
    ".wifi-val{font-family:monospace;font-size:1rem;background:#0f172a;padding:8px 10px;border-radius:8px;flex:1;overflow-x:auto;border:1px solid #334155;}"
    ".copy-btn{background:#10b981;color:#052e16;border:none;padding:10px 14px;border-radius:10px;font-weight:700;cursor:pointer;font-size:.9rem;white-space:nowrap;}"
    ".copy-btn:active{transform:scale(.97);}"
    ".hint{font-size:.8rem;color:var(--muted);margin-top:6px;line-height:1.35;}"
    ".links{display:flex;flex-direction:column;gap:10px;margin-bottom:16px;}"
    ".link-btn{display:block;text-decoration:none;background:var(--card);color:var(--text);padding:14px 16px;border-radius:14px;font-weight:600;text-align:center;border:1px solid #334155;transition:.15s;}"
    ".link-btn:hover,.link-btn:active{background:#334155;border-color:var(--accent);}"
    ".info-box{font-size:.88rem;color:var(--muted);text-align:center;line-height:1.5;padding:10px;}"
    "</style></head><body><div class='wrap'>"
  );

  html += isEn
    ? "<div class='lang-bar'><a class='lang-btn' href='/?lang=el'>🇬🇷 Ελληνικά</a></div>"
    : "<div class='lang-bar'><a class='lang-btn' href='/?lang=en'>🇬🇧 English</a></div>";

  String activeBanner = pickLang(isEn, cfg.bannerText, cfg.bannerTextEn);
  if (cfg.bannerOn && activeBanner.length() > 0) {
    html += "<div class='banner " + bannerClass + "'>" + htmlEscape(activeBanner) + "</div>";
  }

  String activeTitle = pickLang(isEn, cfg.title, cfg.titleEn);
  String activeSub   = pickLang(isEn, cfg.subtitle, cfg.subtitleEn);
  html += "<div class='hdr'><h1>" + htmlEscape(activeTitle) + "</h1><p>" + htmlEscape(activeSub) + "</p></div>";

  if (cfg.confWifiSsid.length() > 0) {
    html += isEn
      ? F("<div class='card'><div class='card-title'>📶 Main Conference Wi-Fi</div>")
      : F("<div class='card'><div class='card-title'>📶 Κύριο Δίκτυο Wi-Fi Συνεδρίου</div>");
    html += "<div class='wifi-row'><div class='wifi-val'>SSID: <b>" + htmlEscape(cfg.confWifiSsid) + "</b></div></div>";
    html += "<div class='wifi-row'><div class='wifi-val' id='wpass'>" + htmlEscape(cfg.confWifiPass) + "</div>";
    html += isEn
      ? F("<button class='copy-btn' id='cbtn' onclick='copyPass()'>Copy</button></div>")
      : F("<button class='copy-btn' id='cbtn' onclick='copyPass()'>Αντιγραφή</button></div>");
    html += isEn
      ? F("<div class='hint'>1. Tap <b>Copy</b> &nbsp;2. Switch Wi-Fi to the network above &nbsp;3. Paste the password.</div></div>")
      : F("<div class='hint'>1. Πατήστε <b>Αντιγραφή</b> &nbsp;2. Αλλάξτε Wi-Fi στο παραπάνω δίκτυο &nbsp;3. Κάντε επικόλληση του κωδικού.</div></div>");
  }

  html += "<div class='links'>";
  for (int i = 0; i < MAX_LINKS; i++) {
    String lbl = pickLang(isEn, cfg.linkLabel[i], cfg.linkLabelEn[i]);
    if (lbl.length() > 0 && cfg.linkUrl[i].length() > 0) {
      html += "<a class='link-btn' href='" + htmlEscape(cfg.linkUrl[i]) + "' target='_blank' rel='noopener' onclick='hitLink(" + String(i) + ")'>" + htmlEscape(lbl) + "</a>";
    }
  }
  html += "</div>";

  String activeInfo = pickLang(isEn, cfg.offlineInfo, cfg.offlineInfoEn);
  if (activeInfo.length() > 0) {
    html += "<div class='info-box'>" + htmlEscape(activeInfo) + "</div>";
  }

  String copyLabel   = isEn ? "Copy" : "Αντιγραφή";
  String copiedLabel = isEn ? "Copied ✓" : "Αντιγράφηκε ✓";

  html += F(
    "<script>"
    "function hit(q){try{if(navigator.sendBeacon){navigator.sendBeacon('/api/hit?'+q);}else{fetch('/api/hit?'+q,{method:'POST',keepalive:true});}}catch(e){}}"
    "function hitLink(i){hit('type=link&id='+i);}"
    "function copyPass(){"
      "var p=document.getElementById('wpass').innerText;"
      "var b=document.getElementById('cbtn');"
  );
  html += "var done=function(){b.innerText='" + copiedLabel + "';b.style.background='#38bdf8';hit('type=wifi_copy');setTimeout(function(){b.innerText='" + copyLabel + "';b.style.background='#10b981';},2500);};";
  html += F(
      "if(navigator.clipboard&&window.isSecureContext){navigator.clipboard.writeText(p).then(done).catch(function(){fallbackCopy(p,done);});}"
      "else{fallbackCopy(p,done);}"
    "}"
    "function fallbackCopy(t,cb){"
      "var ta=document.createElement('textarea');ta.value=t;ta.style.position='fixed';ta.style.opacity='0';document.body.appendChild(ta);ta.focus();ta.select();"
      "try{document.execCommand('copy');}catch(e){}document.body.removeChild(ta);cb();"
    "}"
    "</script></div></body></html>"
  );

  server.send(200, "text/html; charset=utf-8", html);
}

// ============================================================
//  ANALYTICS HIT ENDPOINT
// ============================================================
void handleHit() {
  String type = server.arg("type");
  if (type == "wifi_copy") {
    stats.wifiCopies++;
    prefs.putUInt("st_wcopy", stats.wifiCopies);
    flashLedBlue();
  } else if (type == "link") {
    int id = server.arg("id").toInt();
    if (id >= 0 && id < MAX_LINKS) {
      stats.linkClicks[id]++;
      String ks = "st_l" + String(id);
      prefs.putUInt(ks.c_str(), stats.linkClicks[id]);
      flashLedBlue();
    }
  }
  server.send(204, "text/plain", "");
}

// ============================================================
//  ΚΡΥΦΗ ΣΕΛΙΔΑ ΔΙΑΧΕΙΡΙΣΗΣ (/pinakas)
// ============================================================
void handleAdmin() {
  if (!checkAdminAuth()) return;

  bool isEn = (server.arg("lang") == "en");
  String langQuery = isEn ? "?lang=en" : "";

  String html = "<!DOCTYPE html><html lang='" + String(isEn ? "en" : "el") + "'><head><meta charset='utf-8'>";
  html += F(
    "<meta name='viewport' content='width=device-width,initial-scale=1'>"
    "<title>Portal Admin</title><style>"
    "*{box-sizing:border-box;font-family:system-ui,-apple-system,sans-serif;}"
    "body{background:#0f172a;color:#f8fafc;margin:0;padding:18px 14px;display:flex;justify-content:center;}"
    ".wrap{width:100%;max-width:640px;}"
    ".top-bar{display:flex;justify-content:space-between;align-items:center;gap:10px;flex-wrap:wrap;}"
    ".lang-btn{text-decoration:none;background:#1e293b;color:#f8fafc;border:1px solid #334155;padding:6px 12px;border-radius:999px;font-size:.82rem;font-weight:700;}"
    ".lang-btn:hover{border-color:#38bdf8;color:#38bdf8;}"
    "h1{font-size:1.4rem;margin-bottom:4px;}"
    ".sub{color:#94a3b8;font-size:.9rem;margin-bottom:18px;}"
    ".card{background:#1e293b;border:1px solid #334155;border-radius:14px;padding:16px;margin-bottom:16px;}"
    ".card h2{font-size:1rem;color:#38bdf8;margin:0 0 12px 0;}"
    ".grid{display:grid;grid-template-columns:repeat(3,1fr);gap:10px;margin-bottom:12px;}"
    ".stat{background:#0f172a;padding:12px;border-radius:10px;text-align:center;border:1px solid #334155;}"
    ".stat b{display:block;font-size:1.4rem;color:#38bdf8;}"
    ".stat span{font-size:.78rem;color:#94a3b8;}"
    "label{display:block;font-size:.85rem;color:#cbd5e1;margin:10px 0 4px;font-weight:600;}"
    "input[type=text],select,textarea{width:100%;padding:9px 10px;border-radius:8px;border:1px solid #475569;background:#0f172a;color:#f8fafc;font-size:.92rem;}"
    ".row{display:grid;grid-template-columns:1fr 1fr;gap:8px;}"
    ".row3{display:grid;grid-template-columns:1fr 1fr 1fr;gap:8px;}"
    "@media(max-width:560px){.row,.row3{grid-template-columns:1fr;}}"
    ".btn{display:inline-block;padding:10px 16px;border-radius:10px;border:none;font-weight:700;cursor:pointer;text-decoration:none;font-size:.9rem;}"
    ".btn-primary{background:#2563eb;color:#fff;width:100%;margin-top:14px;}"
    ".btn-sec{background:#334155;color:#f8fafc;margin-right:6px;}"
    ".btn-danger{background:#b91c1c;color:#fff;}"
    ".bar-wrap{margin:6px 0;font-size:.85rem;}"
    ".bar-bg{background:#0f172a;height:8px;border-radius:6px;overflow:hidden;margin-top:3px;}"
    ".bar-fill{background:#10b981;height:100%;}"
    ".actions{display:flex;flex-wrap:wrap;gap:8px;margin-top:10px;}"
    ".note{font-size:.8rem;color:#94a3b8;margin-top:4px;}"
    "</style></head><body><div class='wrap'>"
  );

  html += "<div class='top-bar'><h1>" + String(isEn ? "⚙️ Conference Control Panel" : "⚙️ Πίνακας Ελέγχου Συνεδρίου") + "</h1>";
  html += isEn
    ? "<a class='lang-btn' href='" + String(ADMIN_PATH) + "?lang=el'>🇬🇷 Ελληνικά</a></div>"
    : "<a class='lang-btn' href='" + String(ADMIN_PATH) + "?lang=en'>🇬🇧 English</a></div>";
  html += "<div class='sub'><a href='/" + langQuery + "' style='color:#38bdf8'>" + String(isEn ? "← View Public Portal" : "← Προβολή Δημόσιας Σελίδας") + "</a></div>";

  // Στατιστικά
  uint32_t maxClicks = 1;
  for (int i = 0; i < MAX_LINKS; i++) {
    if (stats.linkClicks[i] > maxClicks) maxClicks = stats.linkClicks[i];
  }

  html += "<div class='card'><h2>" + String(isEn ? "📊 Analytics & Stats" : "📊 Στατιστικά & Analytics") + "</h2><div class='grid'>";
  html += "<div class='stat'><b>" + String(stats.views) + "</b><span>" + String(isEn ? "Portal Views" : "Προβολές Portal") + "</span></div>";
  html += "<div class='stat'><b>" + String(stats.wifiCopies) + "</b><span>" + String(isEn ? "Wi-Fi Copies" : "Αντιγραφές Wi-Fi") + "</span></div>";
  html += "<div class='stat'><b>" + String(WiFi.softAPgetStationNum()) + "</b><span>" + String(isEn ? "Connected Now" : "Συνδεδεμένοι Τώρα") + "</span></div>";
  html += "</div>";

  for (int i = 0; i < MAX_LINKS; i++) {
    String lbl = pickLang(isEn, cfg.linkLabel[i], cfg.linkLabelEn[i]);
    if (lbl.length() > 0) {
      int pct = (stats.linkClicks[i] * 100) / maxClicks;
      html += "<div class='bar-wrap'><div>" + htmlEscape(lbl) + ": <b>" + String(stats.linkClicks[i]) + "</b></div>";
      html += "<div class='bar-bg'><div class='bar-fill' style='width:" + String(pct) + "%'></div></div></div>";
    }
  }

  html += "<div class='actions'>";
  html += "<a class='btn btn-sec' href='" + String(ADMIN_PATH) + "/export.csv'>⬇️ Export CSV</a>";
  html += "<a class='btn btn-sec' href='" + String(ADMIN_PATH) + "/export.json'>⬇️ Export JSON</a>";
  html += "<form method='POST' action='" + String(ADMIN_PATH) + "/reset-stats" + langQuery + "' onsubmit='return confirm(\"" + String(isEn ? "Reset all stats?" : "Μηδενισμός στατιστικών;") + "\")' style='display:inline'>";
  html += "<button class='btn btn-danger' type='submit'>🗑️ Reset Stats</button></form></div></div>";

  // Φόρμα Ρυθμίσεων
  html += "<form method='POST' action='" + String(ADMIN_PATH) + "/save" + langQuery + "'>";

  html += "<div class='card'><h2>" + String(isEn ? "📢 Live Announcement Banner" : "📢 Live Banner Ανακοινώσεων") + "</h2>";
  html += "<label><input type='checkbox' name='ban_on' value='1' " + String(cfg.bannerOn ? "checked" : "") + "> " + String(isEn ? "Show Banner on portal" : "Εμφάνιση Banner στη σελίδα") + "</label>";
  html += "<label>" + String(isEn ? "Type / Color" : "Τύπος / Χρώμα") + "</label><select name='ban_type'>";
  html += "<option value='info'" + String(cfg.bannerType == "info" ? " selected" : "") + ">" + String(isEn ? "Blue (Info)" : "Μπλε (Πληροφορία)") + "</option>";
  html += "<option value='success'" + String(cfg.bannerType == "success" ? " selected" : "") + ">" + String(isEn ? "Green (Update / OK)" : "Πράσινο (Ενημέρωση / OK)") + "</option>";
  html += "<option value='warn'" + String(cfg.bannerType == "warn" ? " selected" : "") + ">" + String(isEn ? "Orange (Reminder / Break)" : "Πορτοκαλί (Υπενθύμιση / Break)") + "</option>";
  html += "<option value='alert'" + String(cfg.bannerType == "alert" ? " selected" : "") + ">" + String(isEn ? "Red (Urgent / Room Change)" : "Κόκκινο (Επείγον / Αλλαγή Αίθουσας)") + "</option>";
  html += "</select>";
  html += "<div class='row'><div><label>" + String(isEn ? "Banner Text (EL)" : "Κείμενο Banner (EL)") + "</label><input type='text' name='ban_text' value='" + htmlEscape(cfg.bannerText) + "'></div>";
  html += "<div><label>" + String(isEn ? "Banner Text (EN)" : "Κείμενο Banner (EN)") + "</label><input type='text' name='ban_en' value='" + htmlEscape(cfg.bannerTextEn) + "'></div></div></div>";

  html += "<div class='card'><h2>" + String(isEn ? "📶 Main Conference Wi-Fi (1-Tap Copy)" : "📶 Κύριο Wi-Fi Συνεδρίου (1-Tap Copy)") + "</h2>";
  html += "<div class='row'><div><label>" + String(isEn ? "Network Name (SSID)" : "Όνομα Δικτύου (SSID)") + "</label><input type='text' name='cw_ssid' value='" + htmlEscape(cfg.confWifiSsid) + "'></div>";
  html += "<div><label>" + String(isEn ? "Wi-Fi Password" : "Κωδικός Wi-Fi") + "</label><input type='text' name='cw_pass' value='" + htmlEscape(cfg.confWifiPass) + "'></div></div></div>";

  html += "<div class='card'><h2>" + String(isEn ? "🔗 Text & Linktree Buttons (EL / EN)" : "🔗 Κείμενα & Κουμπιά Linktree (EL / EN)") + "</h2>";
  html += "<div class='note'>" + String(isEn ? "If an English field is left blank, the Greek text is shown as fallback." : "Αν κάποιο αγγλικό πεδίο μείνει κενό, εμφανίζεται αυτόματα το ελληνικό.") + "</div>";
  html += "<div class='row'><div><label>" + String(isEn ? "Conference Title (EL)" : "Τίτλος Συνεδρίου (EL)") + "</label><input type='text' name='title' value='" + htmlEscape(cfg.title) + "'></div>";
  html += "<div><label>" + String(isEn ? "Conference Title (EN)" : "Τίτλος Συνεδρίου (EN)") + "</label><input type='text' name='title_en' value='" + htmlEscape(cfg.titleEn) + "'></div></div>";
  html += "<div class='row'><div><label>" + String(isEn ? "Subtitle (EL)" : "Υπότιτλος (EL)") + "</label><input type='text' name='subtitle' value='" + htmlEscape(cfg.subtitle) + "'></div>";
  html += "<div><label>" + String(isEn ? "Subtitle (EN)" : "Υπότιτλος (EN)") + "</label><input type='text' name='sub_en' value='" + htmlEscape(cfg.subtitleEn) + "'></div></div>";
  html += "<div class='row'><div><label>" + String(isEn ? "Offline Info (EL)" : "Offline Πληροφορίες (EL)") + "</label><input type='text' name='info_text' value='" + htmlEscape(cfg.offlineInfo) + "'></div>";
  html += "<div><label>" + String(isEn ? "Offline Info (EN)" : "Offline Πληροφορίες (EN)") + "</label><input type='text' name='info_en' value='" + htmlEscape(cfg.offlineInfoEn) + "'></div></div>";

  for (int i = 0; i < MAX_LINKS; i++) {
    html += "<label>" + String(isEn ? "Button #" : "Κουμπί #") + String(i + 1) + String(isEn ? " (leave blank to hide)" : " (αφήστε κενό για απόκρυψη)") + "</label><div class='row3'>";
    html += "<input type='text' placeholder='EL Label' name='l" + String(i) + "_lbl' value='" + htmlEscape(cfg.linkLabel[i]) + "'>";
    html += "<input type='text' placeholder='EN Label' name='l" + String(i) + "_l_en' value='" + htmlEscape(cfg.linkLabelEn[i]) + "'>";
    html += "<input type='text' placeholder='https://...' name='l" + String(i) + "_url' value='" + htmlEscape(cfg.linkUrl[i]) + "'>";
    html += "</div>";
  }

  html += "<button class='btn btn-primary' type='submit'>" + String(isEn ? "💾 Save Changes" : "💾 Αποθήκευση Αλλαγών") + "</button></div></form></div></body></html>";
  server.send(200, "text/html; charset=utf-8", html);
}

void handleAdminSave() {
  if (!checkAdminAuth()) return;

  cfg.bannerOn      = server.hasArg("ban_on");
  cfg.bannerType    = server.arg("ban_type");
  cfg.bannerText    = server.arg("ban_text");
  cfg.bannerTextEn  = server.arg("ban_en");
  cfg.confWifiSsid  = server.arg("cw_ssid");
  cfg.confWifiPass  = server.arg("cw_pass");
  cfg.title         = server.arg("title");
  cfg.titleEn       = server.arg("title_en");
  cfg.subtitle      = server.arg("subtitle");
  cfg.subtitleEn    = server.arg("sub_en");
  cfg.offlineInfo   = server.arg("info_text");
  cfg.offlineInfoEn = server.arg("info_en");

  for (int i = 0; i < MAX_LINKS; i++) {
    cfg.linkLabel[i]   = server.arg("l" + String(i) + "_lbl");
    cfg.linkLabelEn[i] = server.arg("l" + String(i) + "_l_en");
    cfg.linkUrl[i]     = server.arg("l" + String(i) + "_url");
  }

  saveConfig();
  String redir = String(ADMIN_PATH) + (server.arg("lang") == "en" ? "?lang=en" : "");
  server.sendHeader("Location", redir);
  server.send(303, "text/plain", "Saved");
}

void handleResetStats() {
  if (!checkAdminAuth()) return;

  stats.views = 0;
  stats.wifiCopies = 0;
  prefs.putUInt("st_views", 0);
  prefs.putUInt("st_wcopy", 0);
  for (int i = 0; i < MAX_LINKS; i++) {
    stats.linkClicks[i] = 0;
    String ks = "st_l" + String(i);
    prefs.putUInt(ks.c_str(), 0);
  }

  String redir = String(ADMIN_PATH) + (server.arg("lang") == "en" ? "?lang=en" : "");
  server.sendHeader("Location", redir);
  server.send(303, "text/plain", "Reset");
}

void handleExportCsv() {
  if (!checkAdminAuth()) return;

  String csv = "metric,label,count\n";
  csv += "views,Portal Views," + String(stats.views) + "\n";
  csv += "wifi_copy,Wi-Fi Password Copies," + String(stats.wifiCopies) + "\n";
  for (int i = 0; i < MAX_LINKS; i++) {
    if (cfg.linkLabel[i].length() > 0) {
      String lbl = cfg.linkLabel[i];
      lbl.replace("\"", "\"\"");
      csv += "link_" + String(i) + ",\"" + lbl + "\"," + String(stats.linkClicks[i]) + "\n";
    }
  }
  server.sendHeader("Content-Disposition", "attachment; filename=conference-stats.csv");
  server.send(200, "text/csv; charset=utf-8", csv);
}

void handleExportJson() {
  if (!checkAdminAuth()) return;

  String j = "{";
  j += "\"views\":" + String(stats.views) + ",";
  j += "\"wifi_copies\":" + String(stats.wifiCopies) + ",";
  j += "\"connected_clients\":" + String(WiFi.softAPgetStationNum()) + ",";
  j += "\"links\":[";
  bool first = true;
  for (int i = 0; i < MAX_LINKS; i++) {
    if (cfg.linkLabel[i].length() > 0) {
      if (!first) j += ",";
      first = false;
      j += "{\"id\":" + String(i) + ",\"label\":\"" + jsonEscape(cfg.linkLabel[i]) + "\",\"clicks\":" + String(stats.linkClicks[i]) + "}";
    }
  }
  j += "]}";
  server.sendHeader("Content-Disposition", "attachment; filename=conference-stats.json");
  server.send(200, "application/json; charset=utf-8", j);
}

// ============================================================
//  CAPTIVE PORTAL REDIRECTS
// ============================================================
void handleCaptiveRedirect() {
  server.sendHeader("Cache-Control", "no-cache, no-store, must-revalidate");
  server.sendHeader("Location", "http://192.168.4.1/");
  server.send(302, "text/plain", "");
}

void handleNotFound() {
  handleCaptiveRedirect();
}

// ============================================================
//  SETUP & LOOP
// ============================================================
void setup() {
  Serial.begin(115200);
  setLed(15, 10, 0); // Πορτοκαλί κατά την εκκίνηση

  loadState();

  WiFi.mode(WIFI_AP);
  WiFi.softAPConfig(apIP, apIP, IPAddress(255, 255, 255, 0));
  if (strlen(PORTAL_AP_PASS) >= 8) {
    WiFi.softAP(PORTAL_AP_SSID, PORTAL_AP_PASS, 1, 0, 8);
  } else {
    WiFi.softAP(PORTAL_AP_SSID, nullptr, 1, 0, 8);
  }

  dnsServer.start(53, "*", apIP);

  // Δημόσια routes
  server.on("/", HTTP_GET, handleRoot);
  server.on("/api/hit", HTTP_POST, handleHit);

  // Captive portal OS detection endpoints
  server.on("/generate_204", HTTP_GET, handleCaptiveRedirect);
  server.on("/gen_204", HTTP_GET, handleCaptiveRedirect);
  server.on("/hotspot-detect.html", HTTP_GET, handleCaptiveRedirect);
  server.on("/library/test/success.html", HTTP_GET, handleCaptiveRedirect);
  server.on("/connecttest.txt", HTTP_GET, handleCaptiveRedirect);
  server.on("/ncsi.txt", HTTP_GET, handleCaptiveRedirect);
  server.on("/redirect", HTTP_GET, handleCaptiveRedirect);
  server.on("/success.txt", HTTP_GET, handleCaptiveRedirect);

  // Κρυφό Admin Panel (/pinakas)
  server.on(ADMIN_PATH, HTTP_GET, handleAdmin);
  server.on((String(ADMIN_PATH) + "/save").c_str(), HTTP_POST, handleAdminSave);
  server.on((String(ADMIN_PATH) + "/reset-stats").c_str(), HTTP_POST, handleResetStats);
  server.on((String(ADMIN_PATH) + "/export.csv").c_str(), HTTP_GET, handleExportCsv);
  server.on((String(ADMIN_PATH) + "/export.json").c_str(), HTTP_GET, handleExportJson);

  server.onNotFound(handleNotFound);
  server.begin();

  setLed(0, 15, 0); // Πράσινο = Έτοιμο
  Serial.println("Conference Portal started at http://192.168.4.1");
}

void loop() {
  dnsServer.processNextRequest();
  server.handleClient();

  if (ledFlashUntil > 0 && millis() > ledFlashUntil) {
    ledFlashUntil = 0;
    setLed(0, 15, 0);
  }
}
