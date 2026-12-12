#include <esp_camera.h>
#include <esp_http_server.h>
#include <Preferences.h>
#include <lwip/sockets.h>
#include <errno.h>
#include "config.h"
#include "camera.h"
#include "log.h"

namespace Cam {

static bool     camOk = false;
static volatile bool noFrames = false;   // sensor answers but no frames come
static int xclkHz = 0;                   // frequency at which the camera started working
static Settings cfg = { CAM_DEF_QUALITY, false, false };
static httpd_handle_t srv = nullptr;
static volatile int   nViewers = 0;
static volatile float curFps = 0;
static volatile float curKB  = 0;     // average frame size, KB
static volatile uint32_t slowSends = 0;   // frames that took > 300 ms to send

static void apply() {
  sensor_t* s = esp_camera_sensor_get();
  if (!s) return;
  s->set_framesize(s, FRAMESIZE_VGA);   // 640x480 (buffers are sized for UXGA)
  s->set_quality(s, cfg.quality);
  s->set_vflip(s, cfg.vflip);
  s->set_hmirror(s, cfg.hmirror);
}

static void load() {
  Preferences p;
  p.begin("rover", true);
  if (p.isKey("cam") && p.getBytesLength("cam") == sizeof(Settings)) p.getBytes("cam", &cfg, sizeof cfg);
  p.end();
  cfg.quality = constrain(cfg.quality, 10, 40);
}

// --------------------------------------------------------- MJPEG stream
#define BOUNDARY "roverframe"

// The port 81 server is single-threaded: while the handler waits for a frame,
// a new viewer can't connect. So if there are no frames and the client has
// already closed the connection, leave at once instead of waiting.
static bool clientGone(httpd_req_t* r) {
  int fd = httpd_req_to_sockfd(r);
  char c;
  int n = recv(fd, &c, 1, MSG_PEEK | MSG_DONTWAIT);
  if (n == 0) return true;                                    // FIN from the client
  return n < 0 && errno != EAGAIN && errno != EWOULDBLOCK;    // RST etc.
}

static esp_err_t hStream(httpd_req_t* r) {
  if (!camOk) {
    httpd_resp_send_err(r, HTTPD_500_INTERNAL_SERVER_ERROR, "camera not found");
    return ESP_OK;
  }
  httpd_resp_set_type(r, "multipart/x-mixed-replace;boundary=" BOUNDARY);
  httpd_resp_set_hdr(r, "Access-Control-Allow-Origin", "*");
  httpd_resp_set_hdr(r, "Cache-Control", "no-store");

  nViewers = nViewers + 1;
  logf("video: viewer connected\n");

  char part[80];
  esp_err_t e = ESP_OK;
  int misses = 0;
  uint32_t frames = 0, bytes = 0, t0 = millis();
  TickType_t last = xTaskGetTickCount();
  const TickType_t period = pdMS_TO_TICKS(1000 / CAM_MAX_FPS);

  while (e == ESP_OK && misses < 3) {
    camera_fb_t* fb = esp_camera_fb_get();    // waits up to ~4 s for a frame
    if (!fb) {
      misses++;
      if (!noFrames) logf("!! camera: no frame. Sensor %s answers, but no data comes "
                          "(ribbon cable / camera module)\n", sensorName());
      noFrames = true;
      if (clientGone(r)) break;               // viewer already left: free the server
      continue;
    }
    if (noFrames) logf("camera: frames are coming again\n");
    noFrames = false;
    misses = 0;

    int n = snprintf(part, sizeof part,
                     "\r\n--" BOUNDARY "\r\nContent-Type: image/jpeg\r\nContent-Length: %u\r\n\r\n",
                     (unsigned)fb->len);
    uint32_t ts = millis();
    size_t len = fb->len;
    e = httpd_resp_send_chunk(r, part, n);
    if (e == ESP_OK) e = httpd_resp_send_chunk(r, (const char*)fb->buf, len);
    esp_camera_fb_return(fb);
    // Sending a frame is limited by Wi-Fi: if the phone can't keep up
    // (weak signal), send blocks, and that shows up here.
    if (millis() - ts > 300) slowSends = slowSends + 1;

    frames++;
    bytes += len;
    uint32_t now = millis();
    if (now - t0 >= 2000) {
      curFps = frames * 1000.0f / (now - t0);
      curKB  = frames ? bytes / 1024.0f / frames : 0;
      frames = bytes = 0;
      t0 = now;
    }
    xTaskDelayUntil(&last, period);
    // fell behind (slow Wi-Fi): don't catch up with a burst of frames
    if (xTaskGetTickCount() - last > pdMS_TO_TICKS(500)) last = xTaskGetTickCount();
  }

  nViewers = nViewers - 1;
  if (nViewers <= 0) { nViewers = 0; curFps = 0; }
  logf("video: viewer disconnected\n");
  return ESP_OK;
}

static void startServer() {
  httpd_config_t c = HTTPD_DEFAULT_CONFIG();
  c.server_port       = CAM_STREAM_PORT;
  c.ctrl_port         = 32769;          // 32768 is taken by the main server
  c.max_open_sockets  = 3;
  c.lru_purge_enable  = true;
  c.send_wait_timeout = 3;              // phone vanished without closing: free it after 3 s
  c.stack_size        = 6144;
  if (httpd_start(&srv, &c) != ESP_OK) {
    logf("!! video server failed to start\n");
    return;
  }
  httpd_uri_t u = {};
  u.uri = "/stream";
  u.method = HTTP_GET;
  u.handler = hStream;
  httpd_register_uri_handler(srv, &u);
  logf("video: http://<ip>:%d/stream\n", CAM_STREAM_PORT);
}

// One init attempt at the given XCLK frequency.
static bool initAt(int hz) {
  camera_config_t c = {};
  c.pin_pwdn  = -1;
  c.pin_reset = -1;
  c.pin_xclk  = CAM_PIN_XCLK;
  c.pin_sccb_sda = CAM_PIN_SIOD;
  c.pin_sccb_scl = CAM_PIN_SIOC;
  c.pin_d7 = CAM_PIN_D7; c.pin_d6 = CAM_PIN_D6; c.pin_d5 = CAM_PIN_D5; c.pin_d4 = CAM_PIN_D4;
  c.pin_d3 = CAM_PIN_D3; c.pin_d2 = CAM_PIN_D2; c.pin_d1 = CAM_PIN_D1; c.pin_d0 = CAM_PIN_D0;
  c.pin_vsync = CAM_PIN_VSYNC;
  c.pin_href  = CAM_PIN_HREF;
  c.pin_pclk  = CAM_PIN_PCLK;
  c.xclk_freq_hz = hz;
  c.ledc_timer   = LEDC_TIMER_3;        // not 0: timer 0 belongs to the servos
  c.ledc_channel = LEDC_CHANNEL_7;      // servos use channels 0..5
  c.pixel_format = PIXFORMAT_JPEG;
  // As in the standard CameraWebServer example: init at the highest resolution
  // both sensors (OV2640/OV5640) support, so the JPEG buffers have headroom,
  // then switch to VGA in apply().
  c.frame_size   = FRAMESIZE_UXGA;
  c.jpeg_quality = cfg.quality;
  c.fb_count     = 2;
  c.fb_location  = CAMERA_FB_IN_PSRAM;
  c.grab_mode    = CAMERA_GRAB_LATEST;  // always the newest frame: lower latency

  esp_err_t err = esp_camera_init(&c);
  if (err != ESP_OK) {
    logf("!! camera: init 0x%x, check the ribbon cable (contacts down, latch closed)\n", err);
    return false;
  }
  camOk = true;
  apply();
  logf("camera: %s, 640x480, quality %d, XCLK %d MHz\n", sensorName(), cfg.quality, hz / 1000000);
  return true;
}

// Test frame: does the sensor really deliver an image, not just answer over I2C.
static bool probe() {
  for (int i = 0; i < 2; i++) {             // the first frame after set_framesize is sometimes broken
    uint32_t t0 = millis();
    camera_fb_t* fb = esp_camera_fb_get();
    if (!fb) {
      logf("!! camera: %s found, but no frame within %lu ms\n",
           sensorName(), (unsigned long)(millis() - t0));
      noFrames = true;
      return false;
    }
    logf("camera: test frame %u KB in %lu ms\n", (unsigned)(fb->len / 1024),
         (unsigned long)(millis() - t0));
    esp_camera_fb_return(fb);
  }
  noFrames = false;
  return true;
}

// ------------------------------------------------------------- start
bool begin() {
#if USE_CAMERA
  load();
  if (!psramFound()) logf("!! PSRAM not found, frames won't fit (check the board in platformio.ini)\n");

  // Try clock frequencies in turn: if the sensor gives no frames at the first
  // one (some OV2640 modules are unstable at 20 MHz), restart lower.
  static const int XCLKS[] = CAM_XCLK_LIST;
  const int nx = sizeof XCLKS / sizeof XCLKS[0];

  for (int k = 0; k < nx; k++) {
    if (camOk) { esp_camera_deinit(); camOk = false; delay(50); }
    if (initAt(XCLKS[k]) && probe()) {
      xclkHz = XCLKS[k];
      break;
    }
    if (!camOk) break;                      // no sensor at all: no point trying further
    if (k + 1 < nx) logf("camera: trying a lower frequency, %d MHz\n", XCLKS[k + 1] / 1000000);
    else xclkHz = XCLKS[k];
  }
  startServer();
  return camOk;
#else
  return false;
#endif
}

bool ok() { return camOk; }
bool stalled() { return camOk && noFrames; }
int  xclkMHz()  { return xclkHz / 1000000; }

const char* sensorName() {
  if (!camOk) return "none";
  sensor_t* s = esp_camera_sensor_get();
  switch (s ? s->id.PID : 0) {
    case OV2640_PID: return "OV2640";
    case OV3660_PID: return "OV3660";
    case OV5640_PID: return "OV5640";
    default:         return "unknown";
  }
}

float fps()     { return curFps; }
float frameKB() { return curKB; }
uint32_t slowFrames() { return slowSends; }
int   viewers() { return nViewers; }
Settings get()  { return cfg; }

void set(const Settings& s) {
  cfg = s;
  cfg.quality = constrain(cfg.quality, 10, 40);
  if (camOk) apply();
  Preferences p;
  p.begin("rover", false);
  p.putBytes("cam", &cfg, sizeof cfg);
  p.end();
}

}  // namespace Cam
