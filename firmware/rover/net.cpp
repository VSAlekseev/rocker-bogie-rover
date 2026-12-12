#include <WiFi.h>
#include <ESPmDNS.h>
#include <esp_http_server.h>
#include <esp_wifi.h>
#include <esp_system.h>
#include <nvs_flash.h>
#include <lwip/sockets.h>
#include "config.h"
#include "drive.h"
#include "battery.h"
#include "camera.h"
#include "webui.h"
#include "log.h"

namespace Net {

static httpd_handle_t srv = nullptr;
static volatile int driverFd = -1;     // who is driving now (WebSocket socket)
static bool apMode = false;
static bool netUp  = false;

// Boot counter in RTC memory: survives a reset but not a power cut.
// If it keeps growing by itself, the board is boot-looping (power sag).
RTC_DATA_ATTR static uint32_t rtcBootCount = 0;
static uint32_t bootCount = 0;
static esp_reset_reason_t resetReason = ESP_RST_UNKNOWN;

static const char* rrName(esp_reset_reason_t r) {
  switch (r) {
    case ESP_RST_POWERON:  return "poweron";
    case ESP_RST_EXT:      return "ext";
    case ESP_RST_SW:       return "sw";
    case ESP_RST_PANIC:    return "panic";
    case ESP_RST_INT_WDT:  return "int_wdt";
    case ESP_RST_TASK_WDT: return "task_wdt";
    case ESP_RST_WDT:      return "wdt";
    case ESP_RST_DEEPSLEEP:return "deepsleep";
    case ESP_RST_BROWNOUT: return "BROWNOUT";
    case ESP_RST_SDIO:     return "sdio";
    case ESP_RST_USB:      return "usb";
    case ESP_RST_JTAG:     return "jtag";
    default:               return "unknown";
  }
}

// ------------------------------------------------------------ helpers
static int qInt(const char* q, const char* key, int def) {
  char v[16];
  if (q && httpd_query_key_value(q, key, v, sizeof v) == ESP_OK) return atoi(v);
  return def;
}

static esp_err_t sendText(httpd_req_t* r, const char* type, const char* body) {
  httpd_resp_set_type(r, type);
  httpd_resp_set_hdr(r, "Cache-Control", "no-cache");
  return httpd_resp_send(r, body, HTTPD_RESP_USE_STRLEN);
}

static esp_err_t sendOk(httpd_req_t* r) { return sendText(r, "text/plain", "ok"); }

// Signal strength: in access point mode, the best of the connected phones
// (shows how well the rover hears the phone); in STA mode, to the router.
static int linkRssi() {
  if (!apMode) return WiFi.RSSI();
  wifi_sta_list_t l;
  if (esp_wifi_ap_get_sta_list(&l) != ESP_OK || l.num == 0) return 0;
  int best = -127;
  for (int i = 0; i < l.num; i++) if (l.sta[i].rssi > best) best = l.sta[i].rssi;
  return best;
}

// Current state, the same for /api/status and for WebSocket "?".
static int statusJson(char* buf, size_t n) {
  int rssi = linkRssi();
  int cli  = apMode ? WiFi.softAPgetStationNum() : 1;
  int len = snprintf(buf, n,
    "{\"st\":\"%s\",\"fs\":%s,\"cal\":%s,\"up\":%lu,\"heap\":%u,"
    "\"rssi\":%d,\"cli\":%d,\"boot\":%lu,\"rr\":\"%s\","
    "\"vb\":%.2f,\"vp\":%d,\"bs\":\"%s\",\"va\":%.3f,\"vk\":%.3f,\"lim\":%u,"
    "\"cam\":%s,\"cst\":%s,\"xclk\":%d,\"sen\":\"%s\",\"fps\":%.1f,\"vw\":%d,\"fkb\":%.1f,\"slow\":%lu,\"us\":[",
    Drive::stateName(), Drive::failsafe() ? "true" : "false",
    Drive::calMode() ? "true" : "false",
    (unsigned long)(millis() / 1000), (unsigned)ESP.getFreeHeap(),
    rssi, cli, (unsigned long)bootCount, rrName(resetReason),
    Bat::volts(), Bat::percent(), Bat::stateName(), Bat::adcVolts(), Bat::divider(),
    (unsigned)Drive::powerLimit(),
    Cam::ok() ? "true" : "false", Cam::stalled() ? "true" : "false", Cam::xclkMHz(), Cam::sensorName(), Cam::fps(), Cam::viewers(),
    Cam::frameKB(), (unsigned long)Cam::slowFrames());
  for (int i = 0; i < 6 && len < (int)n; i++)
    len += snprintf(buf + len, n - len, "%d%s", Drive::wheelUs(i), i < 5 ? "," : "],\"v\":[");
  for (int i = 0; i < 6 && len < (int)n; i++)
    len += snprintf(buf + len, n - len, "%d%s", (int)lroundf(Drive::wheelNow(i) * 100),
                    i < 5 ? "," : "]}");
  return len;
}

// ---------------------------------------------------------- handlers
static esp_err_t hIndex(httpd_req_t* r) {
  return sendText(r, "text/html; charset=utf-8", PAGE_INDEX);
}

static esp_err_t hStatus(httpd_req_t* r) {
  char buf[512];
  statusJson(buf, sizeof buf);
  return sendText(r, "application/json", buf);
}

static esp_err_t hCfg(httpd_req_t* r) {
  Drive::Tune t = Drive::getTune();
  Drive::Calib c = Drive::getCalib();
  Cam::Settings cs = Cam::get();
  char buf[480];
  int len = snprintf(buf, sizeof buf,
    "{\"max\":%u,\"turn\":%u,\"accel\":%u,\"span\":%u,\"db\":%u,\"idle\":%d,"
    "\"cq\":%u,\"vf\":%d,\"hm\":%d,\"sport\":%d,"
    "\"pins\":[%d,%d,%d,%d,%d,%d],\"trim\":[",
    t.maxPct, t.turnPct, t.accelMs, t.spanUs, t.deadbandUs, t.idleOff ? 1 : 0,
    cs.quality, cs.vflip ? 1 : 0, cs.hmirror ? 1 : 0, CAM_STREAM_PORT,
    WHEEL_PIN[0], WHEEL_PIN[1], WHEEL_PIN[2], WHEEL_PIN[3], WHEEL_PIN[4], WHEEL_PIN[5]);
  for (int i = 0; i < 6; i++)
    len += snprintf(buf + len, sizeof buf - len, "%d%s", c.trim[i], i < 5 ? "," : "],\"dir\":[");
  for (int i = 0; i < 6; i++)
    len += snprintf(buf + len, sizeof buf - len, "%d%s", c.dir[i], i < 5 ? "," : "]}");
  return sendText(r, "application/json", buf);
}

// /api/<cmd>?... : all small commands in one handler
static esp_err_t hApi(httpd_req_t* r) {
  char q[160] = {0};
  bool hasQ = httpd_req_get_url_query_str(r, q, sizeof q) == ESP_OK;
  const char* qq = hasQ ? q : nullptr;

  char path[32] = {0};
  const char* u = r->uri + 5;                       // after "/api/"
  size_t n = strcspn(u, "?");
  if (n >= sizeof path) n = sizeof path - 1;
  memcpy(path, u, n);

  if (!strcmp(path, "status")) return hStatus(r);
  if (!strcmp(path, "cfg"))    return hCfg(r);

  if (!strcmp(path, "tune")) {
    Drive::Tune t = Drive::getTune();
    t.maxPct     = qInt(qq, "max",   t.maxPct);
    t.turnPct    = qInt(qq, "turn",  t.turnPct);
    t.accelMs    = qInt(qq, "accel", t.accelMs);
    t.spanUs     = qInt(qq, "span",  t.spanUs);
    t.deadbandUs = qInt(qq, "db",    t.deadbandUs);
    t.idleOff    = qInt(qq, "idle",  t.idleOff) != 0;
    Drive::setTune(t);
    return sendOk(r);
  }
  if (!strcmp(path, "cal"))      { Drive::setCalMode(qInt(qq, "on", 1) != 0); return sendOk(r); }
  if (!strcmp(path, "hold"))     { Drive::setHoldNeutral(qInt(qq, "on", 1) != 0); return sendOk(r); }
  if (!strcmp(path, "test"))     { Drive::testRun(qInt(qq, "i", -1), qInt(qq, "v", 30)); return sendOk(r); }
  if (!strcmp(path, "calset"))   {
    Drive::Calib c = Drive::getCalib();
    int i = qInt(qq, "i", -1);
    if (i < 0 || i > 5) return httpd_resp_send_err(r, HTTPD_400_BAD_REQUEST, "bad wheel");
    Drive::setCalibOne(i, qInt(qq, "t", c.trim[i]), qInt(qq, "d", c.dir[i]));
    return sendOk(r);
  }
  if (!strcmp(path, "cam")) {                       // /api/cam?q=12&vf=1&hm=0
    Cam::Settings s = Cam::get();
    s.quality = qInt(qq, "q",  s.quality);
    s.vflip   = qInt(qq, "vf", s.vflip) != 0;
    s.hmirror = qInt(qq, "hm", s.hmirror) != 0;
    Cam::set(s);
    return sendOk(r);
  }
  if (!strcmp(path, "vcal")) {                      // /api/vcal?v=7.94 | ?reset=1
    if (qInt(qq, "reset", 0)) { Bat::resetCalibration(); return sendOk(r); }
    char v[16];
    if (!qq || httpd_query_key_value(qq, "v", v, sizeof v) != ESP_OK)
      return httpd_resp_send_err(r, HTTPD_400_BAD_REQUEST, "need v");
    for (char* p = v; *p; p++) if (*p == ',') *p = '.';   // "7,94" works too
    if (!Bat::calibrate(atof(v)))
      return httpd_resp_send_err(r, HTTPD_400_BAD_REQUEST, "bad value / no battery");
    return sendOk(r);
  }
  if (!strcmp(path, "calsave"))  { Drive::saveCalib();  return sendOk(r); }
  if (!strcmp(path, "calreset")) { Drive::resetCalib(); return sendOk(r); }
  if (!strcmp(path, "reboot"))   { sendOk(r); delay(200); ESP.restart(); }

  return httpd_resp_send_err(r, HTTPD_404_NOT_FOUND, "unknown api");
}

// WebSocket /ws: the control channel.
//   "d,<thr>,<steer>"  throttle and steering in -100..100 (sent ~20 times/s)
//   "?"                 replies with the status JSON
static esp_err_t hWs(httpd_req_t* r) {
  if (r->method == HTTP_GET) {
    logf("WS connected (fd %d)\n", httpd_req_to_sockfd(r));
    return ESP_OK;
  }
  httpd_ws_frame_t f = {};
  esp_err_t e = httpd_ws_recv_frame(r, &f, 0);       // length only first
  if (e != ESP_OK) return e;
  if (f.len == 0) return ESP_OK;
  if (f.len > 63) return ESP_FAIL;                    // garbage -> close the socket

  uint8_t buf[64];
  f.payload = buf;
  e = httpd_ws_recv_frame(r, &f, f.len);
  if (e != ESP_OK) return e;
  buf[f.len] = 0;
  if (f.type != HTTPD_WS_TYPE_TEXT) return ESP_OK;

  const char* s = (const char*)buf;
  if (s[0] == 'd') {
    int thr = 0, steer = 0;
    if (sscanf(s + 1, ",%d,%d", &thr, &steer) == 2) {
      driverFd = httpd_req_to_sockfd(r);
      Drive::command(thr / 100.0f, steer / 100.0f);
    }
  } else if (s[0] == '?') {
    char out[512];
    int len = statusJson(out, sizeof out);
    httpd_ws_frame_t o = {};
    o.type = HTTPD_WS_TYPE_TEXT;
    o.payload = (uint8_t*)out;
    o.len = len;
    return httpd_ws_send_frame(r, &o);
  }
  return ESP_OK;
}

// Socket closed (tab closed, phone went to sleep, Wi-Fi dropped).
// If it was the driver, stop at once instead of waiting for the watchdog.
static void onClose(httpd_handle_t, int fd) {
  if (fd == driverFd) {
    driverFd = -1;
    Drive::stop();
    logf("driver WS closed -> stop\n");
  }
  close(fd);
}

static bool startHttp() {
  httpd_config_t cfg = HTTPD_DEFAULT_CONFIG();
  cfg.server_port      = 80;
  cfg.ctrl_port        = 32768;
  cfg.max_uri_handlers = 8;
  cfg.stack_size       = 8192;
  cfg.lru_purge_enable = true;          // old sockets are evicted by new ones
  cfg.close_fn         = onClose;
  cfg.uri_match_fn     = httpd_uri_match_wildcard;

  if (httpd_start(&srv, &cfg) != ESP_OK) {
    logf("!! httpd_start failed\n");
    return false;
  }

  httpd_uri_t u = {};
  u.method = HTTP_GET;

  u.uri = "/";      u.handler = hIndex; httpd_register_uri_handler(srv, &u);
  u.uri = "/api/*"; u.handler = hApi;   httpd_register_uri_handler(srv, &u);

  httpd_uri_t ws = {};
  ws.uri = "/ws";
  ws.method = HTTP_GET;
  ws.handler = hWs;
  ws.is_websocket = true;
  httpd_register_uri_handler(srv, &ws);

  logf("HTTP :80, WebSocket /ws\n");
  return true;
}

// ------------------------------------------------------------- Wi-Fi
// A corrupted or full NVS breaks esp_wifi_init(): cheap insurance.
static void nvsEnsure() {
  esp_err_t e = nvs_flash_init();
  if (e == ESP_ERR_NVS_NO_FREE_PAGES || e == ESP_ERR_NVS_NEW_VERSION_FOUND) {
    logf("NVS: %d, erasing and reinitializing\n", (int)e);
    nvs_flash_erase();
    e = nvs_flash_init();
  }
  if (e != ESP_OK) logf("!! nvs_flash_init = %d\n", (int)e);
}

static void applyTxPower() {
#if WIFI_TX_POWER_DBM > 0
  const int d = WIFI_TX_POWER_DBM;
  wifi_power_t p;
  if      (d <= 2)  p = WIFI_POWER_2dBm;
  else if (d <= 5)  p = WIFI_POWER_5dBm;
  else if (d <= 7)  p = WIFI_POWER_7dBm;
  else if (d <= 8)  p = WIFI_POWER_8_5dBm;
  else if (d <= 11) p = WIFI_POWER_11dBm;
  else if (d <= 13) p = WIFI_POWER_13dBm;
  else if (d <= 15) p = WIFI_POWER_15dBm;
  else if (d <= 17) p = WIFI_POWER_17dBm;
  else if (d <= 18) p = WIFI_POWER_18_5dBm;
  else              p = WIFI_POWER_19_5dBm;
  WiFi.setTxPower(p);
#endif
}

// One attempt to bring up the access point. true only if the interface got an IP.
static bool apAttempt() {
  WiFi.persistent(false);
  WiFi.mode(WIFI_OFF);
  delay(100);
  WiFi.mode(WIFI_AP);
  delay(100);
  if (!WiFi.softAP(AP_SSID, AP_PASS, AP_CHANNEL)) return false;
  WiFi.setSleep(false);               // no power saving: lower command latency
  applyTxPower();
  delay(150);
  return WiFi.softAPIP() != IPAddress(0, 0, 0, 0);
}

static void startWiFi() {
  if (STA_SSID[0]) {
    WiFi.persistent(false);
    WiFi.mode(WIFI_STA);
    WiFi.setSleep(false);
    WiFi.begin(STA_SSID, STA_PASS);
    logf("WiFi -> %s\n", STA_SSID);
    uint32_t t0 = millis();
    while (WiFi.status() != WL_CONNECTED && millis() - t0 < STA_TIMEOUT_MS) delay(200);
    if (WiFi.status() == WL_CONNECTED) {
      apMode = false;
      netUp = true;
      applyTxPower();
      logf("STA OK, IP %s\n", WiFi.localIP().toString().c_str());
      return;
    }
    logf("STA failed, starting AP\n");
  }

  apMode = true;
  for (int i = 1; i <= 5 && !netUp; i++) {
    netUp = apAttempt();
    logf("softAP attempt %d -> %s\n", i, netUp ? "OK" : "failed");
    if (!netUp) delay(300 * i);
  }
  logf("AP \"%s\" / \"%s\"  http://%s\n", AP_SSID, AP_PASS,
       WiFi.softAPIP().toString().c_str());
}

bool begin() {
  resetReason = esp_reset_reason();
  if (resetReason == ESP_RST_POWERON) rtcBootCount = 0;
  bootCount = ++rtcBootCount;
  logf("boot #%lu, reset: %s%s\n", (unsigned long)bootCount, rrName(resetReason),
       resetReason == ESP_RST_BROWNOUT ? "  <-- POWER SAG (BROWNOUT)" : "");

  nvsEnsure();
  startWiFi();
  startHttp();

  if (MDNS.begin(MDNS_NAME)) {
    MDNS.addService("http", "tcp", 80);
    logf("http://%s.local\n", MDNS_NAME);
  }
  return netUp;
}

void loop() {
  // Watchdog: if the access point is down, restart it every 10 s.
  static uint32_t last = 0;
  if (apMode && millis() - last >= 10000) {
    last = millis();
    bool live = (WiFi.getMode() & WIFI_MODE_AP) && WiFi.softAPIP() != IPAddress(0, 0, 0, 0);
    if (!live) {
      logf("AP is down, restarting\n");
      netUp = apAttempt();
    }
  }
}

void report() {
  logf("[%lus] %-8s | %.2f V %s | video %.1f fps %.0f KB/frame, slow %lu | %s clients %d, RSSI %d | heap %u | us %d %d %d / %d %d %d\n",
       (unsigned long)(millis() / 1000), Drive::stateName(),
       Bat::volts(), Bat::stateName(), Cam::fps(), Cam::frameKB(),
       (unsigned long)Cam::slowFrames(),
       apMode ? "AP" : "STA",
       apMode ? WiFi.softAPgetStationNum() : 1, linkRssi(), (unsigned)ESP.getFreeHeap(),
       Drive::wheelUs(0), Drive::wheelUs(1), Drive::wheelUs(2),
       Drive::wheelUs(3), Drive::wheelUs(4), Drive::wheelUs(5));
}

}  // namespace Net
