#include <WiFi.h>
#include <WiFiClientSecure.h>
#include <ArduinoWebsockets.h>
using namespace websockets;
#include <WiFiUdp.h>
#include <WebServer.h>
#include <HTTPClient.h>
#include <Update.h>
#include <time.h>
#include <Preferences.h>
#include <WiFiManager.h>
#include <ArduinoJson.h>
#include <SPI.h>
#include <SD.h>
#include <FS.h>
#include <Wire.h>
#include <mbedtls/md.h>
#include <HardwareSerial.h>
#include <DHT.h>
#include <esp_sntp.h>
#include <esp_random.h>
#include <esp_system.h>
#include <esp_wifi.h>
#include <esp_task_wdt.h>

#include <SinricPro.h>
#include <SinricProSwitch.h>
#include <Adafruit_NeoPixel.h>
#define RGB_PIN   48
#define RGB_COUNT 1
Adafruit_NeoPixel rgbLed(RGB_COUNT, RGB_PIN, NEO_GRB + NEO_KHZ800);

char system_tz_string[32] = "UTC0";
const char* DEF_NAS_IP  = "";
const int   DEF_NAS_PORT = 80;
const char* DEF_PC_IP   = "";
const int   DEF_PC_PORT  = 80;
const char* DEF_NAS_MAC = "00:00:00:00:00:00";
const char* DEF_PC_MAC  = "00:00:00:00:00:00";
const long  FIXED_GMT_OFFSET = 0;

const char* SINRIC_KEY    = "";
const char* SINRIC_SECRET = "";
const char* DEV_UPS_OFF   = "";
const char* DEV_UPS_ON    = "";


String str_nas_ip, str_nas_mac; int port_nas; bool en_nas_ping;
String str_pc_ip,  str_pc_mac;  int port_pc;  bool en_pc_ping;
String str_mob_ip;
String CF_WORKER_URL, CF_FINGERPRINT, CF_ESP_SECRET, NAS_API_KEY, PART_A_HASH;

unsigned long dly_mains_ups, dly_ups_wake; bool en_wol_auto;

int pin_br_tx, pin_br_rx, pin_dht;
int pin_i2c_sda, pin_i2c_scl, pin_spi_cs, pin_spi_sck, pin_spi_mosi, pin_spi_miso;
const int pin_setup_btn = 13;

float conf_net_fac, conf_ups_fac;
float net_float, conf_net_min, ups_float, conf_ups_min, hyst_buf;
unsigned long deb_mains, deb_ups;
float temp_off, hum_off; bool en_dht_alert; float max_temp, max_hum;
unsigned long pls_set, pls_rst;
unsigned long dly_arc; bool en_fail_la;
unsigned long btn_short, btn_long; bool en_btn_cut;




unsigned long btn2_short      = 300;
unsigned long btn2_long       = 2000;
unsigned long btn2_dbl_window = 400;
int           btn2_act_single = 0;
int           btn2_act_double = 0;
int           btn2_act_long   = 0;


float         conf_chg_max   = 14.4f;
float         conf_chg_min   = 13.3f;
unsigned long conf_chg_delay = 300000UL;
unsigned long ac_restore_time = 0;

bool btn_boot_pc  = false;
bool btn_boot_nas = false;
unsigned long btn_ups_wake = 3000;

String str_ssid, str_wifi_pass;
bool use_static; String ip_addr, ip_gw, ip_sub, ip_dns;
String str_bot_token, str_chat_id; unsigned long tele_poll, tele_to;
bool en_tele_pwr, en_tele_chem, en_tele_sum;
String sinric_key, sinric_sec, sinric_mains, sinric_ups;


String ntp_pri, ntp_sec; long gmt_off, dst_off;
unsigned long wdt_brain; bool en_wdt_reboot;
int uart_baud; unsigned long uart_to;
int log_max_sz;
String str_web_pass;
String ui_theme, ui_palette; int ui_ref, ui_graph;

bool  rgb_enabled   = true;
int   rgb_mode      = 0;
int rgb_mode_prev = -1;
uint8_t rgb_r=0, rgb_g=255, rgb_b=0;
uint8_t rgb_brightness = 50;
unsigned long rgb_last_update = 0;
float rgb_breath_phase = 0.0;

uint8_t  rgb_mc[4][3] = {{255,0,0},{0,255,0},{0,100,255},{255,165,0}};
int      rgb_mc_count = 2;
int      rgb_mc_idx   = 0;
float    rgb_mc_phase = 0.0;
float    rgb_rainbow_h = 0.0;
unsigned long rgb_police_t = 0;
bool     rgb_police_s = false;
float    rgb_hb_phase = 0.0;
uint8_t  rgb_auto_colors[6][3] = {
  {0, 160, 0},
  {255, 140, 0},
  {130, 0, 180},
  {255, 80, 0},
  {255, 0, 0},
  {255, 0, 0}
};

unsigned long conf_nas_delay    = 30000;
unsigned long conf_pc_delay     = 240000;
unsigned long conf_ups_buffer   = 60000;
int  conf_pc_action             = 1;
bool conf_cancel_on_restore     = true;

unsigned long dev_check_int  = 5000;
unsigned long tele_alert_min = 300000;

const char DASH_HEAD[] = R"EOF(
<!DOCTYPE html>
<html lang="en">
<head>
<meta charset='UTF-8'>
<meta name='viewport' content='width=device-width, initial-scale=1'>
<link rel='icon' href='data:image/svg+xml,%3Csvg xmlns="http://www.w3.org/2000/svg" viewBox="0 0 24 24"%3E%3Cpath fill="%2310b981" d="M13 3h-2v10h2V3zm4.83 2.17l-1.42 1.42C17.99 7.86 19 9.81 19 12c0 3.87-3.13 7-7 7s-7-3.13-7-7c0-2.19 1.01-4.14 2.58-5.42L6.17 5.17C4.23 6.82 3 9.26 3 12c0 4.97 4.03 9 9 9s9-4.03 9-9c0-2.74-1.23-5.18-3.17-6.83z"/%3E%3C/svg%3E'>
<title>UPS Supervisor</title>
<style>
)EOF";

const char DASH_STYLE1[] = R"EOF(
:root {
  --font-ui:"SF Pro Display","Segoe UI Variable Text","Segoe UI",system-ui,-apple-system,BlinkMacSystemFont,sans-serif;
  --font-mono:ui-monospace,SFMono-Regular,Consolas,monospace;
  --bg-color:#f6f8fc;
  --bg-mesh-1:rgba(24,119,242,0.07);
  --bg-mesh-2:rgba(16,185,129,0.05);
  --bg-mesh-3:rgba(255,255,255,0.96);
  --card-bg:#ffffff;
  --card-bg-soft:#f8fbff;
  --card-border:rgba(218,226,238,0.96);
  --head-bg:rgba(246,248,252,0.88);
  --text-main:#0f1728;
  --text-muted:#5d6b82;
  --text-soft:#94a0b3;
  --shadow-soft:none;
  --shadow-hover:none;
  --shadow-pressed:none;
  --shadow-pressed-soft:none;
  --shadow-chip:none;
  --shadow-tiny:none;
  --term-bg:#101722;
  --term-txt:#d8f3e6;
  --chart-grid:rgba(15,23,40,0.08);
  --c-act-base:20,115,230;
  --c-wrn-base:223,124,32;
  --c-dng-base:225,74,74;
  --c-inf-base:90,98,255;
  --grad-act:linear-gradient(180deg,#1473e6 0%,#1473e6 100%);
  --grad-wrn:linear-gradient(180deg,#df7c20 0%,#df7c20 100%);
  --grad-dng:linear-gradient(180deg,#e14a4a 0%,#e14a4a 100%);
  --grad-inf:linear-gradient(180deg,#5a62ff 0%,#5a62ff 100%);
  --line-soft:rgba(218,226,238,0.92);
  --toggle-off:#d7dfea;
}
[data-theme='dark'] {
  --bg-color:#10151d;
  --bg-mesh-1:transparent;
  --bg-mesh-2:transparent;
  --bg-mesh-3:transparent;
  --card-bg:#171d27;
  --card-bg-soft:#1d2430;
  --card-border:rgba(255,255,255,0.10);
  --head-bg:#111823;
  --text-main:#f4f7fb;
  --text-muted:#a9b4c6;
  --text-soft:#7d899d;
  --shadow-soft:none;
  --shadow-hover:none;
  --shadow-pressed:none;
  --shadow-pressed-soft:none;
  --shadow-chip:none;
  --shadow-tiny:none;
  --term-bg:#121922;
  --term-txt:#d3f0df;
  --chart-grid:rgba(255,255,255,0.09);
  --line-soft:rgba(255,255,255,0.12);
  --toggle-off:#424d5f;
}
[data-palette='matte']{
  --c-act-base:17,137,108;
  --c-wrn-base:214,132,32;
  --c-dng-base:217,87,87;
  --c-inf-base:82,116,255;
  --grad-act:linear-gradient(180deg,#11896c 0%,#11896c 100%);
  --grad-wrn:linear-gradient(180deg,#d68420 0%,#d68420 100%);
  --grad-dng:linear-gradient(180deg,#d95757 0%,#d95757 100%);
  --grad-inf:linear-gradient(180deg,#5274ff 0%,#5274ff 100%);
}
[data-palette='bright']{
  --bg-mesh-1:rgba(59,130,246,0.10);
  --bg-mesh-2:rgba(6,182,212,0.07);
  --bg-mesh-3:rgba(255,255,255,0.94);
  --c-act-base:37,99,235;
  --c-wrn-base:249,115,22;
  --c-dng-base:225,29,72;
  --c-inf-base:6,182,212;
  --grad-act:linear-gradient(180deg,#2563eb 0%,#2563eb 100%);
  --grad-wrn:linear-gradient(180deg,#f97316 0%,#f97316 100%);
  --grad-dng:linear-gradient(180deg,#e11d48 0%,#e11d48 100%);
  --grad-inf:linear-gradient(180deg,#06b6d4 0%,#06b6d4 100%);
}
[data-palette='ocean']{
  --bg-mesh-1:rgba(14,165,233,0.10);
  --bg-mesh-2:rgba(6,182,212,0.06);
  --c-act-base:8,145,178;
  --c-wrn-base:245,158,11;
  --c-dng-base:239,68,68;
  --c-inf-base:59,130,246;
  --grad-act:linear-gradient(180deg,#0891b2 0%,#0891b2 100%);
  --grad-wrn:linear-gradient(180deg,#f59e0b 0%,#f59e0b 100%);
  --grad-dng:linear-gradient(180deg,#ef4444 0%,#ef4444 100%);
  --grad-inf:linear-gradient(180deg,#3b82f6 0%,#3b82f6 100%);
}
[data-palette='sage']{
  --bg-mesh-1:rgba(132,204,22,0.09);
  --bg-mesh-2:rgba(34,197,94,0.06);
  --c-act-base:22,163,74;
  --c-wrn-base:202,138,4;
  --c-dng-base:220,38,38;
  --c-inf-base:56,189,248;
  --grad-act:linear-gradient(180deg,#16a34a 0%,#16a34a 100%);
  --grad-wrn:linear-gradient(180deg,#ca8a04 0%,#ca8a04 100%);
  --grad-dng:linear-gradient(180deg,#dc2626 0%,#dc2626 100%);
  --grad-inf:linear-gradient(180deg,#38bdf8 0%,#38bdf8 100%);
}
[data-palette='sunset']{
  --bg-mesh-1:rgba(251,146,60,0.10);
  --bg-mesh-2:rgba(244,114,182,0.06);
  --c-act-base:234,88,12;
  --c-wrn-base:217,119,6;
  --c-dng-base:225,29,72;
  --c-inf-base:236,72,153;
  --grad-act:linear-gradient(180deg,#ea580c 0%,#ea580c 100%);
  --grad-wrn:linear-gradient(180deg,#d97706 0%,#d97706 100%);
  --grad-dng:linear-gradient(180deg,#e11d48 0%,#e11d48 100%);
  --grad-inf:linear-gradient(180deg,#ec4899 0%,#ec4899 100%);
}
[data-palette='rose']{
  --bg-mesh-1:rgba(244,114,182,0.10);
  --bg-mesh-2:rgba(251,113,133,0.06);
  --c-act-base:225,29,72;
  --c-wrn-base:245,158,11;
  --c-dng-base:190,24,93;
  --c-inf-base:168,85,247;
  --grad-act:linear-gradient(180deg,#e11d48 0%,#e11d48 100%);
  --grad-wrn:linear-gradient(180deg,#f59e0b 0%,#f59e0b 100%);
  --grad-dng:linear-gradient(180deg,#be185d 0%,#be185d 100%);
  --grad-inf:linear-gradient(180deg,#a855f7 0%,#a855f7 100%);
}
[data-palette='mono']{
  --bg-mesh-1:rgba(100,116,139,0.08);
  --bg-mesh-2:rgba(148,163,184,0.06);
  --c-act-base:51,65,85;
  --c-wrn-base:113,113,122;
  --c-dng-base:127,29,29;
  --c-inf-base:100,116,139;
  --grad-act:linear-gradient(180deg,#334155 0%,#334155 100%);
  --grad-wrn:linear-gradient(180deg,#71717a 0%,#71717a 100%);
  --grad-dng:linear-gradient(180deg,#7f1d1d 0%,#7f1d1d 100%);
  --grad-inf:linear-gradient(180deg,#64748b 0%,#64748b 100%);
}
[data-palette='midnight']{
  --bg-mesh-1:rgba(99,102,241,0.10);
  --bg-mesh-2:rgba(139,92,246,0.06);
  --c-act-base:99,102,241;
  --c-wrn-base:245,158,11;
  --c-dng-base:244,63,94;
  --c-inf-base:59,130,246;
  --grad-act:linear-gradient(180deg,#6366f1 0%,#6366f1 100%);
  --grad-wrn:linear-gradient(180deg,#f59e0b 0%,#f59e0b 100%);
  --grad-dng:linear-gradient(180deg,#f43f5e 0%,#f43f5e 100%);
  --grad-inf:linear-gradient(180deg,#3b82f6 0%,#3b82f6 100%);
}
)EOF";

const char DASH_STYLE2[] = R"EOF(
*{box-sizing:border-box;margin:0;padding:0}
html{scroll-behavior:smooth}
body{
  font-family:var(--font-ui);
  background-color:var(--bg-color);
  background-image:
    radial-gradient(circle at 8% 0%,var(--bg-mesh-1),transparent 38%),
    radial-gradient(circle at 100% 0%,var(--bg-mesh-3),transparent 30%),
    radial-gradient(circle at 100% 100%,var(--bg-mesh-2),transparent 34%),
    linear-gradient(180deg,rgba(255,255,255,0.50),rgba(255,255,255,0));
  background-attachment:fixed;
  color:var(--text-main);
  transition:background-color .25s ease,color .25s ease;
  min-height:100vh
}
[data-theme='dark'] body{
  background-image:none;
  background-color:var(--bg-color);
}
header{
  position:fixed;top:0;left:0;width:100%;z-index:1000;
  background:var(--head-bg);
  border-bottom:1px solid var(--card-border);
  padding:12px 18px 10px;
  backdrop-filter:saturate(180%) blur(8px)
}
.nav-bar{display:flex;justify-content:space-between;align-items:center;max-width:1240px;margin:0 auto}
.nav-left{display:flex;align-items:center;gap:16px}
.brand{font-weight:900;font-size:15px;letter-spacing:.10em;color:var(--text-main);text-transform:uppercase}
.brand span{color:rgb(var(--c-act-base));letter-spacing:.06em}
.menu-icon{display:none;font-size:20px;cursor:pointer;color:var(--text-main);background:var(--card-bg);border:1px solid var(--card-border);line-height:1;border-radius:14px;padding:8px 10px}
.nav-links{display:flex;gap:6px;align-items:center;padding:6px;background:rgba(255,255,255,0.78);border:1px solid var(--card-border);border-radius:18px}
[data-theme='dark'] .nav-links{background:var(--card-bg)}
.nav-links a{color:var(--text-muted);text-decoration:none;font-weight:800;transition:.18s;font-size:11px;text-transform:uppercase;letter-spacing:.09em;cursor:pointer;padding:10px 13px;border-radius:12px}
.nav-links a:hover,.nav-links a.active{color:var(--text-main);background:rgba(var(--c-act-base),0.08)}
[data-theme='dark'] .nav-links a:hover,[data-theme='dark'] .nav-links a.active{background:rgba(var(--c-act-base),0.14)}
.nav-links a.active{color:rgb(var(--c-act-base))}
.header-right{display:flex;gap:8px;align-items:center}
.icon-btn{width:40px;height:40px;border-radius:14px;border:1px solid var(--card-border);background:var(--card-bg);color:var(--text-main);cursor:pointer;display:flex;align-items:center;justify-content:center;transition:.18s ease}
.icon-btn svg{width:18px;height:18px;fill:currentColor}
.icon-btn:hover{color:rgb(var(--c-act-base));background:rgba(var(--c-act-base),0.08);border-color:rgba(var(--c-act-base),0.20)}
.icon-btn:active{opacity:.88}
)EOF";

const char DASH_STYLE3[] = R"EOF(
/* Status bar */
.status-bar{display:flex;justify-content:center;gap:7px;flex-wrap:wrap;margin-top:12px}
.stat-pill{background:var(--card-bg);border:1px solid var(--card-border);padding:8px 12px;border-radius:14px;font-size:11px;font-weight:800;color:var(--text-muted);display:flex;align-items:center;gap:7px;white-space:nowrap;transition:.18s ease}
[data-theme='dark'] .stat-pill{background:var(--card-bg)}
.stat-val{color:var(--text-main);font-variant-numeric:tabular-nums}
/* Indicators */
.indicator{width:8px;height:8px;border-radius:50%;display:inline-block;flex-shrink:0}
@keyframes pulse-ring{0%{box-shadow:0 0 0 0 rgba(16,185,129,0.6)}70%{box-shadow:0 0 0 7px rgba(16,185,129,0)}100%{box-shadow:0 0 0 0 rgba(16,185,129,0)}}
@keyframes pulse-ring-r{0%{box-shadow:0 0 0 0 rgba(239,68,68,0.6)}70%{box-shadow:0 0 0 7px rgba(239,68,68,0)}100%{box-shadow:0 0 0 0 rgba(239,68,68,0)}}
.ind-on{background:#10b981;animation:pulse-ring 2s infinite}
.ind-off{background:#ef4444}
.ind-wrn{background:#f59e0b}
.s-on{color:#10b981;font-weight:800}
.s-off{color:#ef4444;font-weight:800}
/* Layout */
.container{padding:26px 18px 64px;max-width:1240px;margin:calc(var(--header-h,154px) + 16px) auto 0}
/* Cards */
.card{background:var(--card-bg);padding:16px;border-radius:22px;border:1px solid var(--card-border);transition:.18s ease;display:flex;flex-direction:column;overflow:hidden}
[data-theme='dark'] .card{background:var(--card-bg)}
.card:hover{border-color:rgba(var(--c-act-base),0.22)}
/* Grids */
.grid-container{display:grid;grid-template-columns:repeat(auto-fit,minmax(290px,1fr));gap:16px}
.split-container{display:grid;grid-template-columns:1fr 2fr;gap:16px;margin-top:16px}
.full-width{grid-column:1/-1}
/* Section headers */
.section-header{margin:24px 0 12px;padding:0 0 10px;border-radius:0;background:transparent;border:none;border-bottom:1px solid var(--line-soft);color:var(--text-main);font-size:11px;font-weight:900;text-transform:uppercase;letter-spacing:.16em}
[data-theme='dark'] .section-header{background:transparent}
/* Card headings */
h3{font-size:10px;text-transform:uppercase;letter-spacing:.18em;color:var(--text-muted);margin:0 0 14px;font-weight:900;display:flex;align-items:center;gap:10px}
h3::after{content:'';flex:1;height:1px;background:var(--line-soft)}
/* UPS live banner */
.ups-banner{display:flex;align-items:center;gap:14px;padding:14px 18px;border-radius:18px;margin-bottom:16px;border:1px solid var(--card-border);font-weight:800;font-size:13px;transition:.25s ease}
.ups-banner.on-grid{background:rgba(var(--c-act-base),0.08);border-color:rgba(var(--c-act-base),0.20);color:rgb(var(--c-act-base))}
.ups-banner.on-bat{background:rgba(var(--c-wrn-base),0.10);border-color:rgba(var(--c-wrn-base),0.20);color:rgb(var(--c-wrn-base))}
.ups-banner.unknown{background:var(--card-bg);color:var(--text-muted)}
.ups-dot{width:12px;height:12px;border-radius:50%;flex-shrink:0}
.ups-banner.on-grid .ups-dot{background:rgb(var(--c-act-base));animation:pulse-ring 2s infinite}
.ups-banner.on-bat .ups-dot{background:rgb(var(--c-wrn-base));animation:pulse-ring-r 1.2s infinite}
.ups-banner.unknown .ups-dot{background:var(--text-muted)}
.ups-banner-right{margin-left:auto;font-size:11px;font-weight:700;opacity:0.76}
/* Battery cells */
.bat-cell{background:var(--card-bg);border:1px solid var(--card-border);border-radius:18px;padding:14px 15px;transition:.18s ease}
[data-theme='dark'] .bat-cell{background:var(--card-bg)}
.bat-cell.active-src{background:rgba(var(--c-act-base),0.08);border-color:rgba(var(--c-act-base),0.22)}
.bat-header{display:flex;justify-content:space-between;align-items:center;margin-bottom:6px}
.bat-lbl{font-size:10px;font-weight:900;text-transform:uppercase;letter-spacing:.16em;color:var(--text-muted)}
.bat-val{font-size:24px;font-weight:900;color:var(--text-main);letter-spacing:-.06em;line-height:1}
.bat-cell.active-src .bat-val{color:rgb(var(--c-act-base))}
.progress-bar-bg{height:8px;background:rgba(15,23,40,0.08);border-radius:999px;overflow:hidden;margin-top:8px}
[data-theme='dark'] .progress-bar-bg{background:var(--card-bg-soft)}
.progress-bar-fill{height:100%;border-radius:999px;transition:width .5s ease}
/* Speaker pill */
.spk-row{display:flex;align-items:center;gap:10px;padding:10px 13px;background:var(--card-bg);border:1px solid var(--card-border);border-radius:16px;margin-top:12px}
[data-theme='dark'] .spk-row{background:var(--card-bg)}
.spk-badge{font-size:11px;font-weight:900;padding:5px 11px;border-radius:999px;transition:background .18s ease,color .18s ease;border:1px solid transparent}
.spk-on{background:rgba(var(--c-act-base),0.12);color:rgb(var(--c-act-base))}
.spk-off{background:rgba(var(--c-dng-base),0.12);color:rgb(var(--c-dng-base))}
.spk-btns{display:flex;gap:6px;margin-left:auto}
/* Stat boxes */
.stat-box{background:var(--card-bg);border:1px solid var(--card-border);border-radius:18px;padding:13px 14px;display:flex;flex-direction:column;gap:4px;transition:.18s ease}
[data-theme='dark'] .stat-box{background:var(--card-bg)}
.stat-box:hover{border-color:rgba(var(--c-act-base),0.22)}
.sh-lbl{font-size:9px;font-weight:900;text-transform:uppercase;letter-spacing:.12em;color:var(--text-muted)}
.sh-val{font-size:13px;font-weight:800;color:var(--text-main)}
.stat-num{font-size:24px;font-weight:900;color:rgb(var(--c-act-base));display:block;margin-bottom:4px;letter-spacing:-.06em}
.stat-label{font-size:9px;text-transform:uppercase;color:var(--text-muted);font-weight:800;letter-spacing:.12em}
.stats-grid{display:grid;grid-template-columns:repeat(3,1fr);gap:10px;text-align:center}
)EOF";

const char DASH_STYLE4[] = R"EOF(
button.action-btn,a.action-btn{padding:10px 14px;margin:0;border-radius:14px;font-weight:900;font-family:var(--font-ui);font-size:11px;display:flex;align-items:center;justify-content:center;gap:7px;border:1px solid var(--card-border);cursor:pointer;transition:background .18s ease,color .18s ease,border-color .18s ease,opacity .18s ease;letter-spacing:.08em;white-space:nowrap;text-decoration:none;min-height:40px;width:100%;text-transform:uppercase}
button.action-btn:active,a.action-btn:active{opacity:.9!important}
.icon{width:16px;height:16px;fill:currentColor;flex-shrink:0}
.btn-grid-2{display:grid;grid-template-columns:repeat(2,1fr);gap:10px}
.btn-grid-3{display:grid;grid-template-columns:repeat(3,1fr);gap:10px}
.btn-solid-act{background:var(--grad-act);color:#fff;border-color:transparent}
.btn-solid-act:hover{filter:brightness(1.03)}
.btn-solid-wrn{background:var(--grad-wrn);color:#fff;border-color:transparent}
.btn-solid-wrn:hover{filter:brightness(1.03)}
.btn-solid-dng{background:var(--grad-dng);color:#fff;border-color:transparent}
.btn-solid-dng:hover{filter:brightness(1.03)}
.btn-soft-act{background:rgba(var(--c-act-base),0.10);color:rgb(var(--c-act-base));border-color:rgba(var(--c-act-base),0.20)}
.btn-soft-act:hover{background:rgba(var(--c-act-base),0.14)}
.btn-soft-wrn{background:rgba(var(--c-wrn-base),0.11);color:rgb(var(--c-wrn-base));border-color:rgba(var(--c-wrn-base),0.20)}
.btn-soft-wrn:hover{background:rgba(var(--c-wrn-base),0.15)}
.btn-soft-dng{background:rgba(var(--c-dng-base),0.11);color:rgb(var(--c-dng-base));border-color:rgba(var(--c-dng-base),0.20)}
.btn-soft-dng:hover{background:rgba(var(--c-dng-base),0.15)}
.btn-soft-inf{background:rgba(var(--c-inf-base),0.11);color:rgb(var(--c-inf-base));border-color:rgba(var(--c-inf-base),0.20)}
.btn-soft-inf:hover{background:rgba(var(--c-inf-base),0.15)}
[data-theme='dark'] .btn-soft-act{color:#8dd6ff}
[data-theme='dark'] .btn-soft-wrn{color:#f6bf69}
[data-theme='dark'] .btn-soft-dng{color:#f08d8d}
[data-theme='dark'] .btn-soft-inf{color:#9bc4df}
)EOF";

const char DASH_STYLE5[] = R"EOF(
.bat-card{display:flex;flex-direction:column;gap:6px;border:1px solid var(--card-border);padding:13px;border-radius:18px;background:var(--card-bg);transition:.18s ease}
[data-theme='dark'] .bat-card{background:var(--card-bg)}
table{width:100%;border-collapse:collapse}
th{text-align:left;padding:12px;border-bottom:1px solid var(--line-soft);font-size:11px;text-transform:uppercase;color:var(--text-muted);letter-spacing:.12em;white-space:nowrap}
td{padding:12px;border-bottom:1px solid var(--line-soft);font-size:13px;vertical-align:middle;font-weight:600;white-space:nowrap}
tr:last-child td{border-bottom:none}
.table-wrapper{overflow-x:auto;-webkit-overflow-scrolling:touch}.ds-list{max-height:220px;overflow-y:auto;scrollbar-width:thin;scrollbar-color:rgba(var(--c-act-base),0.4) transparent}.ds-list::-webkit-scrollbar{width:5px}.ds-list::-webkit-scrollbar-track{background:transparent}.ds-list::-webkit-scrollbar-thumb{background:rgba(var(--c-act-base),0.4);border-radius:99px}.ds-list::-webkit-scrollbar-thumb:hover{background:rgba(var(--c-act-base),0.7)}
.del-btn{display:inline-flex;align-items:center;justify-content:center;width:32px;height:32px;border-radius:12px;background:var(--card-bg);color:rgb(var(--c-dng-base));text-decoration:none;transition:.18s ease;border:1px solid var(--card-border)}
.del-btn:hover{background:rgba(var(--c-dng-base),0.10);border-color:rgba(var(--c-dng-base),0.20)}
.del-btn svg{width:14px;height:14px;fill:currentColor}
label{font-size:11px;font-weight:900;color:var(--text-muted);text-transform:uppercase;letter-spacing:.12em;display:block;margin-bottom:7px}
input,select,textarea{width:100%;padding:11px 13px;margin:0 0 12px;border-radius:14px;border:1px solid var(--card-border);background:var(--card-bg);color:var(--text-main);font-family:var(--font-ui);font-size:13px;font-weight:700;outline:none;transition:.18s ease}
[data-theme='dark'] input,[data-theme='dark'] select,[data-theme='dark'] textarea{background:var(--card-bg);color:#fff}
input::placeholder,textarea::placeholder{color:var(--text-soft)}
input:focus,select:focus,textarea:focus{border-color:rgba(var(--c-act-base),0.36);box-shadow:0 0 0 3px rgba(var(--c-act-base),0.12)}
input[type="checkbox"]{appearance:none;-webkit-appearance:none;width:42px;height:24px;display:inline-block;margin:0 10px 0 0;border-radius:999px;border:1px solid var(--line-soft);background:var(--toggle-off);position:relative;cursor:pointer;vertical-align:middle;transition:background .18s ease,border-color .18s ease}
input[type="checkbox"]::after{content:'';position:absolute;top:2px;left:2px;width:18px;height:18px;border-radius:50%;background:#fff;transition:transform .18s ease}
input[type="checkbox"]:checked{background:rgb(var(--c-act-base));border-color:rgb(var(--c-act-base))}
input[type="checkbox"]:checked::after{transform:translateX(18px)}
.check-row{display:flex;align-items:center;gap:8px;margin-bottom:12px;font-size:13px;font-weight:700;color:var(--text-main);cursor:pointer;text-transform:none;letter-spacing:0;line-height:1.45;padding:2px 0}
.input-pair{display:grid;grid-template-columns:1fr 1fr;gap:12px;margin-bottom:12px}
.input-pair input,.input-pair select{margin-bottom:0}
.terminal{background:var(--term-bg);color:var(--term-txt);padding:16px;border-radius:18px;font-family:var(--font-mono);font-size:12px;overflow-y:auto;border:1px solid rgba(255,255,255,0.06);white-space:pre-wrap;line-height:1.55;flex-grow:1}
.terminal::-webkit-scrollbar{width:6px}
.terminal::-webkit-scrollbar-track{background:rgba(0,0,0,0.1);border-radius:6px}
.terminal::-webkit-scrollbar-thumb{background:rgba(var(--c-act-base),0.5);border-radius:6px}
.service-tag{font-size:10px;padding:4px 9px;border-radius:999px;background:rgba(var(--c-act-base),0.1);color:rgb(var(--c-act-base));border:1px solid rgba(var(--c-act-base),0.18);font-weight:800;letter-spacing:.08em;white-space:nowrap;display:inline-block}
.service-tag.offline{background:rgba(var(--c-dng-base),0.1);color:rgb(var(--c-dng-base));border-color:rgba(var(--c-dng-base),0.2)}
.file-item{display:flex;justify-content:space-between;align-items:center;padding:12px;border:1px solid var(--card-border);border-radius:16px;margin-bottom:10px;background:var(--card-bg)}
[data-theme='dark'] .file-item{background:var(--card-bg)}
.file-name{font-weight:800;font-size:14px;color:var(--text-main)}
.file-meta{font-size:11px;color:var(--text-muted);margin-top:2px}
/* [R4-03] Relay control zone styling */
.relay-zone{background:var(--card-bg);padding:15px 16px;border-radius:18px;border:1px solid var(--card-border)}
.relay-zone-title{font-size:11px;font-weight:900;text-transform:uppercase;letter-spacing:.14em;color:var(--text-muted);margin-bottom:12px}
.relay-zone-sub{font-size:10px;color:var(--text-muted);margin-top:8px;font-style:italic}
.hero-grid{display:grid;grid-template-columns:1.3fr .92fr;gap:12px}
.micro-grid{display:grid;grid-template-columns:repeat(2,1fr);gap:10px}
.micro-card{background:var(--card-bg);border:1px solid var(--card-border);border-radius:18px;padding:12px 13px;min-height:88px}
[data-theme='dark'] .micro-card{background:var(--card-bg)}
.micro-k{font-size:10px;font-weight:900;text-transform:uppercase;letter-spacing:.12em;color:var(--text-muted);margin-bottom:6px}
.micro-v{font-size:16px;font-weight:900;color:var(--text-main);letter-spacing:-.03em;line-height:1.28}
.helper-note{font-size:12px;color:var(--text-muted);line-height:1.55}
.hero-shell{display:flex;flex-direction:column;gap:16px}
.hero-chipbar{display:flex;flex-wrap:wrap;gap:8px}
.hero-tag{display:inline-flex;align-items:center;gap:8px;padding:8px 12px;border-radius:999px;background:var(--card-bg-soft);border:1px solid var(--line-soft);font-size:10px;font-weight:900;text-transform:uppercase;letter-spacing:.18em;color:var(--text-muted)}
.hero-tag.live{color:rgb(var(--c-inf-base));border-color:rgba(var(--c-inf-base),0.18);background:rgba(var(--c-inf-base),0.08)}
.hero-main-title{font-size:30px;font-weight:900;letter-spacing:-.065em;color:var(--text-main);line-height:1.04;max-width:680px}
.hero-status-line{font-size:16px;font-weight:900;color:var(--text-main)}
.hero-note-grid{display:grid;grid-template-columns:repeat(2,1fr);gap:10px}
.hero-note-card{padding:13px 14px;border-radius:18px;background:var(--card-bg);border:1px solid var(--card-border);display:flex;flex-direction:column;gap:5px}
.hero-note-k{font-size:10px;font-weight:900;text-transform:uppercase;letter-spacing:.12em;color:var(--text-muted)}
.hero-note-v{font-size:15px;font-weight:900;color:var(--text-main);letter-spacing:-.03em;line-height:1.3}
.chain-strip{display:grid;grid-template-columns:repeat(4,1fr);gap:10px}
.chain-node{padding:11px 12px;border-radius:16px;border:1px solid var(--card-border);background:var(--card-bg);display:flex;align-items:center;justify-content:center;font-size:11px;font-weight:900;text-transform:uppercase;letter-spacing:.12em;color:var(--text-muted);transition:.18s ease}
.chain-node.on{border-color:rgba(var(--c-act-base),0.24);background:rgba(var(--c-act-base),0.09);color:rgb(var(--c-act-base))}
.chain-node.warn{border-color:rgba(var(--c-wrn-base),0.24);background:rgba(var(--c-wrn-base),0.10);color:rgb(var(--c-wrn-base))}
.chain-node.off{border-color:rgba(var(--c-dng-base),0.16);background:rgba(var(--c-dng-base),0.05);color:rgb(var(--c-dng-base))}
.hero-side-grid{display:grid;grid-template-columns:repeat(2,1fr);gap:10px}
.hero-side-grid .micro-card{min-height:92px}
.hero-side-grid .micro-card.wide{grid-column:1/-1}
.page-hero{display:flex;flex-direction:column;gap:14px;padding:18px 20px 20px}
.page-kicker{font-size:11px;font-weight:900;text-transform:uppercase;letter-spacing:.16em;color:rgb(var(--c-act-base))}
.page-title{font-size:28px;font-weight:900;letter-spacing:-.05em;color:var(--text-main);line-height:1.08}
.page-sub{font-size:13px;color:var(--text-muted);line-height:1.65;max-width:900px}
.link-grid{display:grid;grid-template-columns:repeat(auto-fit,minmax(160px,1fr));gap:10px}
.jump-link{display:flex;flex-direction:column;gap:4px;padding:12px 14px;border-radius:16px;background:var(--card-bg);color:var(--text-main);text-decoration:none;transition:.18s ease;border:1px solid var(--card-border)}
.jump-link:hover{border-color:rgba(var(--c-act-base),0.22);background:rgba(var(--c-act-base),0.04)}
.jump-link strong{font-size:11px;font-weight:900;letter-spacing:.11em;text-transform:uppercase}
.jump-link span{font-size:11px;color:var(--text-muted);line-height:1.45}
.overview-grid{display:grid;grid-template-columns:repeat(auto-fit,minmax(150px,1fr));gap:10px}
.overview-card{padding:14px 15px;border-radius:18px;background:var(--card-bg);border:1px solid var(--card-border)}
.overview-label{font-size:10px;font-weight:900;text-transform:uppercase;letter-spacing:.12em;color:var(--text-muted);margin-bottom:8px}
.overview-value{font-size:18px;font-weight:900;letter-spacing:-.03em;color:var(--text-main);line-height:1.2}
.overview-meta{font-size:11px;color:var(--text-muted);margin-top:5px;line-height:1.45}
.subcard-grid{display:grid;grid-template-columns:repeat(auto-fit,minmax(220px,1fr));gap:12px}
.subcard{padding:14px 15px;border-radius:18px;background:var(--card-bg);border:1px solid var(--card-border)}
.subcard-title{font-size:10px;font-weight:900;text-transform:uppercase;letter-spacing:.12em;color:var(--text-muted);margin-bottom:8px}
.subcard-copy{font-size:12px;color:var(--text-muted);line-height:1.55}
.section-header[id]{scroll-margin-top:160px}
.scene-card-grid{display:grid;gap:12px}
.scene-head{display:flex;justify-content:space-between;align-items:flex-start;gap:12px;margin-bottom:14px}
.scene-title-wrap{display:flex;flex-direction:column;gap:6px}
.scene-index{display:inline-flex;align-items:center;justify-content:center;min-width:34px;height:34px;padding:0 10px;border-radius:999px;background:rgba(var(--c-act-base),0.12);color:rgb(var(--c-act-base));font-size:11px;font-weight:900;letter-spacing:.12em;text-transform:uppercase}
.scene-summary{display:flex;flex-wrap:wrap;gap:8px}
.scene-summary-text{font-size:12px;color:var(--text-muted);line-height:1.55}
.scene-step-grid{display:grid;grid-template-columns:repeat(auto-fit,minmax(280px,1fr));gap:10px}
.scene-step{padding:13px 14px;border-radius:18px;background:var(--card-bg);border:1px solid var(--card-border);display:flex;flex-direction:column;gap:12px}
.scene-step-head{display:flex;align-items:center;gap:10px;margin-bottom:10px}
.scene-step-badge{display:inline-flex;align-items:center;justify-content:center;width:28px;height:28px;border-radius:999px;background:rgba(var(--c-act-base),0.11);color:rgb(var(--c-act-base));font-size:11px;font-weight:900}
.scene-step-copy{font-size:11px;color:var(--text-muted);line-height:1.45}
.scene-step .input-pair{margin-bottom:0;grid-template-columns:minmax(0,1fr) 124px;align-items:end}
.scene-step .input-pair>div{display:flex;flex-direction:column;min-width:0}
.scene-step .input-pair label{min-height:30px;display:flex;align-items:flex-end}
.scene-step select,.scene-step input{margin-bottom:0;min-height:44px}
.tip-text{font-size:11px;color:var(--text-muted);line-height:1.55}
.stack-actions{display:flex;flex-wrap:wrap;gap:10px}
.stack-actions .action-btn{width:auto;padding-left:16px;padding-right:16px}
.inline-note{margin-top:6px;font-size:11px;color:var(--text-muted);line-height:1.5}
.palette-grid{display:grid;grid-template-columns:repeat(auto-fit,minmax(150px,1fr));gap:10px;margin-top:14px}
.palette-option{display:flex;flex-direction:column;gap:10px;padding:12px 13px;border:1px solid var(--card-border);border-radius:16px;background:var(--card-bg);cursor:pointer;transition:.18s ease;text-align:left}
.palette-option:hover{border-color:rgba(var(--c-act-base),0.22);background:rgba(var(--c-act-base),0.04)}
.palette-option.active{border-color:rgba(var(--c-act-base),0.36);box-shadow:0 0 0 1px rgba(var(--c-act-base),0.14)}
.palette-label{font-size:11px;font-weight:900;letter-spacing:.12em;text-transform:uppercase;color:var(--text-main)}
.palette-strip{display:flex;gap:6px}
.palette-dot{width:18px;height:18px;border-radius:999px;border:1px solid rgba(20,34,42,0.08)}
.palette-meta{font-size:11px;color:var(--text-muted);line-height:1.45}
)EOF";

const char DASH_STYLE6[] = R"EOF(
#modal-backdrop{display:none;position:fixed;top:0;left:0;width:100%;height:100%;background:rgba(8,12,14,0.46);z-index:9999;align-items:center;justify-content:center}
.modal-box{background:var(--card-bg);padding:28px;border-radius:22px;width:90%;max-width:420px;text-align:center;border:1px solid var(--card-border)}
[data-theme='dark'] .modal-box{background:var(--card-bg)}
.modal-title{font-size:20px;font-weight:900;margin-bottom:12px;color:var(--text-main);letter-spacing:-.03em}
.modal-desc{font-size:14px;color:var(--text-muted);margin-bottom:28px;line-height:1.5}
.modal-btns{display:flex;gap:12px}
.modal-btn{flex:1;padding:13px;border-radius:14px;border:1px solid var(--card-border);font-weight:800;font-family:var(--font-ui);cursor:pointer;transition:.18s ease;font-size:14px}
.m-confirm{background:var(--grad-act);color:#fff;border-color:transparent}
.m-cancel{background:var(--card-bg);color:var(--text-main)}
[data-theme='dark'] .m-cancel{background:var(--card-bg)}
.rules-list{display:flex;flex-direction:column}
.rule-item{display:flex;justify-content:space-between;align-items:center;padding:14px 0;border-bottom:1px dashed var(--line-soft)}
.rule-item:last-child{border-bottom:none}
.rule-label{font-size:13px;font-weight:700;color:var(--text-muted)}
.rule-value{font-family:var(--font-mono);font-size:12px;font-weight:800;color:rgb(var(--c-act-base));background:rgba(var(--c-act-base),0.09);padding:5px 10px;border-radius:12px}
.form-group{margin-bottom:14px}
.h2-section{font-size:14px;color:rgb(var(--c-act-base));border-bottom:1px solid var(--line-soft);padding-bottom:10px;margin:32px 0 20px;font-weight:900;text-transform:uppercase;letter-spacing:.14em}
.dropzone{border:1px dashed rgba(var(--c-act-base),0.24);border-radius:18px;padding:34px 20px;text-align:center;background:var(--card-bg);cursor:pointer;transition:.18s ease;margin-bottom:16px}
.dropzone:hover{background:rgba(var(--c-act-base),0.04)}
.dz-icon{width:40px;height:40px;fill:rgb(var(--c-act-base));margin-bottom:8px}
/* Floating save bar */
.float-save-bar{
  position:fixed;bottom:0;left:0;right:0;z-index:998;
  background:var(--card-bg);
  border-top:1px solid var(--card-border);
  padding:12px 24px;
  display:flex;align-items:center;justify-content:space-between;gap:16px;
  transform:translateY(100%);
  transition:transform .25s ease;
  min-height:64px;
}
.float-save-bar.visible{transform:translateY(0)}
.float-save-bar .fsb-label{font-size:12px;color:var(--text-muted);font-weight:700;text-transform:uppercase;letter-spacing:.08em;white-space:nowrap;overflow:hidden;text-overflow:ellipsis;max-width:200px}
.float-save-bar .fsb-label span{color:rgb(var(--c-act-base))}
.fsb-btn{padding:10px 24px;border-radius:14px;border:1px solid var(--card-border);font-weight:800;font-family:var(--font-ui);cursor:pointer;font-size:13px;transition:.18s ease;white-space:nowrap}
.fsb-save{background:var(--grad-act);color:#fff;border-color:transparent}
.fsb-cancel{background:var(--card-bg);color:rgb(var(--c-dng-base))}
.toast-wrap{position:fixed;right:18px;bottom:22px;display:flex;flex-direction:column;gap:10px;z-index:10001}
.toast{min-width:220px;max-width:320px;padding:12px 14px;border-radius:14px;border:1px solid var(--card-border);background:var(--card-bg);color:var(--text-main);font-size:12px;font-weight:700;line-height:1.45;opacity:0;transform:translateY(8px);transition:.18s ease}
.toast.show{opacity:1;transform:translateY(0)}
.toast.ok{border-color:rgba(var(--c-act-base),0.22)}
.toast.warn{border-color:rgba(var(--c-wrn-base),0.24)}
.toast.err{border-color:rgba(var(--c-dng-base),0.24)}
/* Extra bottom padding so last card is never hidden behind the float bar */
.has-float-bar{padding-bottom:90px}
@media(max-width:600px){
  .float-save-bar{padding:10px 14px;gap:8px;flex-wrap:nowrap}
  .float-save-bar .fsb-label{font-size:10px;max-width:120px}
  .fsb-btn{padding:10px 16px;font-size:12px}
  .has-float-bar{padding-bottom:80px}
  .toast-wrap{right:12px;left:12px;bottom:16px}
  .toast{min-width:0;max-width:none}
}
/* [R4-05] Mobile: smaller header buttons and brand, tighter status bar */
@media(max-width:800px){
  .nav-links{display:none;flex-direction:column;position:fixed;top:70px;left:14px;right:14px;width:auto;background:var(--card-bg);padding:14px;border:1px solid var(--card-border);z-index:9999;border-radius:18px}
  .nav-links.active{display:flex}
  .menu-icon{display:block}
  .hero-grid{grid-template-columns:1fr}
  .hero-note-grid,.chain-strip,.hero-side-grid{grid-template-columns:1fr 1fr}
  .split-container{grid-template-columns:1fr!important}
  .input-pair{grid-template-columns:1fr}
  .btn-grid-3{grid-template-columns:repeat(2,1fr)}
  .icon-btn{width:34px;height:34px;border-radius:10px}
  .icon-btn svg{width:15px;height:15px}
  .brand{font-size:13px;letter-spacing:.12em}
  .header-right{gap:6px}
  .nav-left{gap:14px}
  .nav-bar{align-items:flex-start}
  .page-title{font-size:24px}
  .page-hero{padding:16px}
  .scene-head{flex-direction:column;align-items:flex-start}
  .scene-step-grid,.overview-grid,.link-grid,.subcard-grid{grid-template-columns:1fr}
  .stat-pill{padding:6px 10px;font-size:10px;gap:5px}
  .status-bar{gap:5px;margin-top:10px}
  .container{margin-top:calc(var(--header-h,170px) + 12px);padding:22px 14px 58px}
  .card{padding:16px;border-radius:18px}
  .micro-card{min-height:78px}
  .btn-grid-2,.btn-grid-3,.micro-grid{gap:8px}
}
@media(max-width:600px){
  .hero-main-title{font-size:26px}
  .hero-note-grid,.chain-strip,.hero-side-grid{grid-template-columns:1fr}
}
/* Card-footer Cancel / Save buttons */
.card-footer{
  display:flex;
  gap:10px;
  margin-top:auto;
  padding-top:14px;
  border-top:1px solid var(--line-soft);
}
.cf-cancel,.cf-save{
  flex:1;
  padding:11px 16px;
  border-radius:14px;
  border:1px solid var(--card-border);
  font-family:var(--font-ui);
  font-weight:800;
  font-size:13px;
  cursor:pointer;
  transition:.18s ease;
  letter-spacing:.02em;
  opacity:0.38;
  pointer-events:none;
}
.cf-cancel{
  background:var(--card-bg);
  color:rgb(var(--c-dng-base));
  border-color:rgba(var(--c-dng-base),0.22);
}
.cf-save{
  background:var(--card-bg);
  color:rgb(var(--c-act-base));
  border-color:rgba(var(--c-act-base),0.22);
}
.cf-cancel.cf-active,.cf-save.cf-active{
  opacity:1;
  pointer-events:auto;
}
.cf-cancel.cf-active{
  background:rgba(var(--c-dng-base),0.07);
}
.cf-save.cf-active{
  background:var(--grad-act);
  color:#fff;
  border-color:transparent;
}
[data-theme='dark'] .cf-cancel{background:var(--card-bg)}
[data-theme='dark'] .cf-cancel.cf-active{background:rgba(var(--c-dng-base),0.12)}
</style>
)EOF";

const char DASH_SCRIPT[] = R"EOF(
<script>
let currentAct='';
const icons={
  shield:'<path d="M12 1L3 5v6c0 5.55 3.84 10.74 9 12 5.16-1.26 9-6.45 9-12V5l-9-4z"/>',
  manual:'<path d="M22.7 19l-9.1-9.1c.9-2.3.4-5-1.5-6.9-2-2-5-2.4-7.4-1.3L9 6 6 9 1.6 4.7C.4 7.1.9 10.1 2.9 12.1c1.9 1.9 4.6 2.4 6.9 1.5l9.1 9.1c.4.4 1 .4 1.4 0l2.3-2.3c.5-.4.5-1.1.1-1.4z"/>',
  sun:'<path d="M12 4V2m0 20v-2m8-8h2M2 12h2m13.657-5.657L19.07 4.93M4.93 19.07l1.414-1.414m0-11.314L4.93 4.93m14.142 14.142l-1.414-1.414M12 17a5 5 0 100-10 5 5 0 000 10z" fill="none" stroke="currentColor" stroke-width="2" stroke-linecap="round" stroke-linejoin="round"/>',
  moon:'<path d="M21 12.79A9 9 0 1 1 11.21 3 7 7 0 0 0 21 12.79z" fill="none" stroke="currentColor" stroke-width="2" stroke-linecap="round" stroke-linejoin="round"/>',
  auto:'<circle cx="12" cy="12" r="9" fill="none" stroke="currentColor" stroke-width="2"/><path d="M12 3v18" stroke="currentColor" stroke-width="2" stroke-linecap="round"/>'
};
function renderUtilityScreen(title,sub){
  return '<div id="utility-overlay" style="position:fixed;top:0;left:0;width:100%;height:100%;background:linear-gradient(180deg,#f6f8fc,#edf3fb);background-image:radial-gradient(circle at 8% 0%,rgba(24,119,242,0.07),transparent 38%),radial-gradient(circle at 100% 0%,rgba(255,255,255,0.96),transparent 30%),radial-gradient(circle at 100% 100%,rgba(16,185,129,0.05),transparent 34%);display:flex;align-items:center;justify-content:center;color:#0f1728;font-family:\'SF Pro Display\',\'Segoe UI Variable Text\',\'Segoe UI\',system-ui,sans-serif;text-align:center;padding:20px;z-index:10005"><div style="background:#ffffff;border:1px solid rgba(218,226,238,0.96);border-radius:22px;padding:34px 30px;max-width:410px;width:100%"><div style="width:56px;height:56px;border-radius:16px;background:#1473e6;display:flex;align-items:center;justify-content:center;color:#fff;font-size:26px;margin:0 auto">&#9889;</div><div style="margin-top:16px;font-size:24px;font-weight:900;letter-spacing:-.05em;color:#0f1728">'+title+'</div><div style="font-size:13px;color:#5d6b82;margin-top:10px;line-height:1.6">'+sub+'</div><div style="width:100%;height:8px;background:rgba(15,23,40,0.08);border-radius:999px;overflow:hidden;margin-top:18px"><div style="height:100%;width:100%;background:#1473e6;border-radius:999px"></div></div></div></div>';
}
function showUtilityOverlay(title,sub){
  var old=document.getElementById('utility-overlay');
  if(old) old.remove();
  document.body.insertAdjacentHTML('beforeend',renderUtilityScreen(title,sub));
  return true;
}
function runCmd(act,name){
  currentAct=act;
  document.getElementById('m-title').innerText='Confirm Action';
  document.getElementById('m-desc').innerText='Execute: '+name+'?';
  document.getElementById('modal-backdrop').style.display='flex';
}
function showToast(msg,kind){
  const wrap=document.getElementById('toastWrap')||function(){
    const el=document.createElement('div');
    el.id='toastWrap';
    el.className='toast-wrap';
    document.body.appendChild(el);
    return el;
  }();
  const t=document.createElement('div');
  t.className='toast '+(kind||'ok');
  t.textContent=msg;
  wrap.appendChild(t);
  requestAnimationFrame(()=>t.classList.add('show'));
  setTimeout(()=>{t.classList.remove('show');setTimeout(()=>t.remove(),220);},2200);
}
function postCmd(act){
  return fetch('/cmd',{
    method:'POST',
    headers:{'Content-Type':'application/x-www-form-urlencoded;charset=UTF-8','X-CSRF-Token':CSRF_TOKEN},
    body:'do='+encodeURIComponent(act)+'&csrf='+encodeURIComponent(CSRF_TOKEN)
  }).then(r=>{
    if(!r.ok) throw new Error('Command failed');
    return r.text();
  });
}
function confirmAction(){
  document.getElementById('modal-backdrop').style.display='none';
  if(currentAct==='reboot'){
document.body.innerHTML=renderUtilityScreen('Rebooting ESP32...','Redirecting in 6 seconds');
    postCmd('reboot').catch(()=>{});
    setTimeout(()=>{location.href='/';},6000);
    return;
  }
  postCmd(currentAct)
    .then(()=>{ showToast((currentAct||'Action')+' sent', 'ok'); setTimeout(()=>loadStatus(),700); })
    .catch(()=>{ showToast('Action failed', 'err'); loadStatus(); });
}
function closeModal(){document.getElementById('modal-backdrop').style.display='none'}
function openUnlockModal(){
  document.getElementById('unlock-pass-input').value='';
  document.getElementById('unlock-err').style.display='none';
  document.getElementById('unlock-err').textContent='';
  document.getElementById('unlock-modal').style.display='flex';
  setTimeout(function(){document.getElementById('unlock-pass-input').focus();},80);
}
function closeUnlockModal(){document.getElementById('unlock-modal').style.display='none'}
function submitUnlock(){
  var pass=document.getElementById('unlock-pass-input').value;
  if(!pass){document.getElementById('unlock-err').textContent='Password required.';document.getElementById('unlock-err').style.display='block';return;}
  fetch('/cmd_unlock_auth',{
    method:'POST',
    headers:{'Content-Type':'application/x-www-form-urlencoded;charset=UTF-8','X-CSRF-Token':CSRF_TOKEN},
    body:'password='+encodeURIComponent(pass)+'&csrf='+encodeURIComponent(CSRF_TOKEN)
  }).then(function(r){
    if(r.ok) return r.text();
    throw new Error(r.status);
  }).then(function(t){
    closeUnlockModal();
    showToast('Unlock triggered','ok');
    setTimeout(function(){loadStatus();},700);
  }).catch(function(e){
    var err=document.getElementById('unlock-err');
    err.textContent=(String(e).indexOf('401')>=0)?'Wrong password.':'Request failed.';
    err.style.display='block';
    document.getElementById('unlock-pass-input').value='';
    document.getElementById('unlock-pass-input').focus();
  });
}
document.addEventListener('keydown',function(e){
  if(e.key==='Enter'&&document.getElementById('unlock-modal').style.display==='flex') submitUnlock();
  if(e.key==='Escape'&&document.getElementById('unlock-modal').style.display==='flex') closeUnlockModal();
});
function toggleMenu(){document.getElementById('navLinks').classList.toggle('active')}

(function(){
  var p=location.pathname;
  document.querySelectorAll('.nav-links a').forEach(function(a){
    var h=a.getAttribute('href');
    if(h==='/'&&p==='/'){a.classList.add('active');}
    else if(h!=='/'&&p.startsWith(h)){a.classList.add('active');}
  });
})();

function fmtTime(s){
  let h=Math.floor(s/3600), m=Math.floor((s%3600)/60);
  return (h<10?'0':'')+h+':'+(m<10?'0':'')+m;
}
function setText(id,val){
  const el=document.getElementById(id);
  if(el) el.innerText=val;
}
function setHTML(id,val){
  const el=document.getElementById(id);
  if(el) el.innerHTML=val;
}
function getSignalInfo(rssi){
  if(rssi>=-55) return {label:'Excellent', tone:'rgb(var(--c-act-base))'};
  if(rssi>=-67) return {label:'Strong', tone:'rgb(var(--c-act-base))'};
  if(rssi>=-75) return {label:'Fair', tone:'rgb(var(--c-wrn-base))'};
  return {label:'Weak', tone:'rgb(var(--c-dng-base))'};
}
function updateGuidance(d){
  const title=document.getElementById('guide_title');
  const sub=document.getElementById('guide_sub');
  if(!title||!sub) return;
  const acOk=d.ac===true||d.ac==='true'||d.ac==='OK';
  const upsOn=d.ups===true||d.ups==='true'||d.ups==='ON';
  if(!acOk && upsOn){
    title.innerText='Battery mode active';
    sub.innerText='Grid is down. Keep an eye on shutdown delays and reserve power.';
  } else if(!upsOn && acOk){
    title.innerText='Chain idle';
    sub.innerText='AC is present but UPS output is off. Devices will stay unpowered until UPS is enabled.';
  } else if((d.b_age||999) > 10){
    title.innerText='Brain/Brawn link delayed';
    sub.innerText='Telemetry is stale. Check UART wiring or reboot Brawn if the status stops updating.';
  } else if(d.chg && d.v_net >= d.chg_max){
    title.innerText='Charge cutoff threshold reached';
    sub.innerText='Net Pack is at or above the stop voltage. Charger logic is forcing the relay off.';
  } else if(d.mode){
    title.innerText='Maintenance mode enabled';
    sub.innerText='Automation cutoffs are relaxed. Use this only while you are actively supervising the system.';
  } else {
    title.innerText='System healthy';
    sub.innerText='Power path, telemetry, and device supervision all look normal right now.';
  }
}
function loadStatus(){
  fetch('/status_json').then(r=>{
    if(!r.ok && r.status===401){ window.location.reload(); return Promise.reject(); }
    return r.json();
  }).then(d=>{
    lastStatusTs=Date.now();
    document.getElementById('t').innerText=d.time;
    document.getElementById('u').innerText=d.uptime;
    const si=s=>s?'<span class="indicator ind-on"></span>':'<span class="indicator ind-off"></span>';
    document.getElementById('ac').innerHTML=si(d.ac);
    document.getElementById('ups').innerHTML=si(d.ups);
    document.getElementById('nas').innerHTML=si(d.nas);
    document.getElementById('pc').innerHTML=si(d.pc);
    document.getElementById('sd').innerHTML=d.sd?'<span class="s-on">OK</span>':'<span class="s-off">FAIL</span>';
    const p110Pill=document.getElementById('p110_pill');
    if(p110Pill){
      p110Pill.innerHTML=d.p110
        ?'<span class="indicator ind-on"></span>'
        :'<span class="indicator ind-off"></span>';
    }
    const tmpPill=document.getElementById('pill-tmp');
    const humPill=document.getElementById('pill-hum');
    if(d.temp===-1){if(tmpPill)tmpPill.style.display='none';}
    else{if(tmpPill)tmpPill.style.display='';if(document.getElementById('tmp'))document.getElementById('tmp').innerText=d.temp.toFixed(1);}
    if(d.hum===-1){if(humPill)humPill.style.display='none';}
    else{if(humPill)humPill.style.display='';if(document.getElementById('hum'))document.getElementById('hum').innerText=d.hum.toFixed(1);}
    const modeBtn=document.getElementById('mode-btn');
    const modeIcon=document.getElementById('mode-icon');
    if(d.mode){modeBtn.style.color='rgb(var(--c-wrn-base))';modeIcon.innerHTML=icons.manual;}
    else{modeBtn.style.color='';modeIcon.innerHTML=icons.shield;}
    const sig=getSignalInfo(d.rssi||-100);
    setText('diag_ip', d.ip||'--');
    setText('diag_rssi', (d.rssi||-100)+' dBm');
    setText('diag_signal', sig.label);
    setText('diag_brawn_age', (d.b_age||0)+'s');
    setText('diag_uart_err', String(d.uart_err||0));
    setText('diag_heap', (d.heap||0)+' KB');
    setText('diag_psram', d.psram && d.psram>0 ? (d.psram+' KB') : 'N/A');
    setText('diag_charge_fb', d.chg_fb?'Relay ON':'Relay OFF');
    setText('diag_charge_cmd', (d.chg?'Command ON':'Command OFF') + (d.chg_manual?'  [MANUAL]':''));

        const upsOn=d.ups===true||d.ups==='true'||d.ups==='ON';
        const acOk=d.ac===true||d.ac==='true'||d.ac==='OK';
        setText('diag_ac_state', acOk?'Present':'Missing');
        setText('diag_ups_state', upsOn?'On':'Off');
        setText('diag_p110_state', d.p110?'Present':'Missing');

        const laV=d.v_net,  liV=d.v_ups, pla=d.p_net,  pli=d.p_ups;
        const laNC = laV < 1.0, liNC = liV < 1.0;
        setText('diag_net_v', laNC ? 'N/C' : laV.toFixed(2)+' V');
        setText('diag_main_v', liNC ? 'N/C' : liV.toFixed(2)+' V');
        setText('diag_reason', d.reason);
        setText('diag_src', d.src==='NET'?'Network Pack':'Main UPS');


        if(document.getElementById('v_la')){
          document.getElementById('v_la').innerText = laNC ? 'N/C' : laV.toFixed(1)+'V';
          document.getElementById('v_li').innerText = liNC ? 'N/C' : liV.toFixed(1)+'V';
          document.getElementById('v_la').style.color = laNC ? 'rgb(var(--text-muted))' : '';
          document.getElementById('v_li').style.color = liNC ? 'rgb(var(--text-muted))' : '';
          const laBar=document.getElementById('bar_la'),liBar=document.getElementById('bar_li');
          if(laBar)laBar.style.width=(laNC?0:pla)+'%';
          if(liBar)liBar.style.width=(liNC?0:pli)+'%';
          document.getElementById('pct_la').innerText = laNC ? 'N/C' : pla+'%';
          document.getElementById('pct_li').innerText = liNC ? 'N/C' : pli+'%';
          const laBox=document.getElementById('box_net'),liBox=document.getElementById('box_ups');
          if(d.src==='NET'){laBox.classList.add('active-src');liBox.classList.remove('active-src');}
          else{liBox.classList.add('active-src');laBox.classList.remove('active-src');}
          document.getElementById('src_lbl').innerText=d.src==='NET'?'NETWORK PACK':'MAIN UPS';
          document.getElementById('reason').innerText=d.reason;
        }

    const spkLbl=document.getElementById('spk_lbl');
    if(spkLbl){
      spkLbl.innerText=d.spk?'ON':'OFF';
      spkLbl.className='spk-badge '+(d.spk?'spk-on':'spk-off');
    }

    const chgLbl=document.getElementById('chg_lbl');
    if(chgLbl){
      chgLbl.innerText=d.chg?'ON':'OFF';
      chgLbl.className='spk-badge '+(d.chg?'spk-on':'spk-off');
    }
    const chgOvrBadge=document.getElementById('chg_ovr_badge');
    const chgAutoBtn=document.getElementById('chg_auto_btn');
    const chgModeLbl=document.getElementById('chg_mode_lbl');
    const isManual=d.chg_manual===true||d.chg_manual==='true';
    if(chgOvrBadge) chgOvrBadge.style.display=isManual?'inline-flex':'none';
    if(chgAutoBtn)  chgAutoBtn.style.display=isManual?'block':'none';
    if(chgModeLbl)  chgModeLbl.innerText=isManual?'Manual override active':'Auto-managed by hysteresis';

    const pcDot=document.getElementById('pc_dot');
    const pcLbl=document.getElementById('pc_status_lbl');
    const nasDot=document.getElementById('nas_dot');
    const nasLbl=document.getElementById('nas_status_lbl');
    if(pcDot&&pcLbl){
      const pcOn=d.pc===true||d.pc==='true'||d.pc==='ONLINE';
      pcDot.className='indicator '+(pcOn?'ind-on':'ind-off');
      pcLbl.innerText=pcOn?'ONLINE':'OFFLINE';
      pcLbl.style.color=pcOn?'rgb(var(--c-act-base))':'rgb(var(--c-dng-base))';
    }
    if(nasDot&&nasLbl){
      const nasOn=d.nas===true||d.nas==='true'||d.nas==='ONLINE';
      nasDot.className='indicator '+(nasOn?'ind-on':'ind-off');
      nasLbl.innerText=nasOn?'ONLINE':'OFFLINE';
      nasLbl.style.color=nasOn?'rgb(var(--c-act-base))':'rgb(var(--c-dng-base))';
    }

    const banner=document.getElementById('upsBanner');
    const bannerTxt=document.getElementById('upsBannerTxt');
    const bannerSub=document.getElementById('upsBannerSub');
    if(banner&&bannerTxt){
      const upsOn=d.ups===true||d.ups==='true'||d.ups==='ON';
      const acOk=d.ac===true||d.ac==='true'||d.ac==='OK';
      if(acOk && upsOn){
        banner.className='ups-banner on-grid';
        bannerTxt.innerHTML='&#9889; AC Mains &mdash; UPS on grid power';
        if(bannerSub)bannerSub.innerText='Battery standby';
      } else if(acOk && !upsOn){
        banner.className='ups-banner on-bat';
        bannerTxt.innerHTML='&#9888; AC OK &mdash; UPS RELAY IS OFF';
        if(bannerSub)bannerSub.innerText='No power output to devices';
      } else if(!acOk && upsOn){
        banner.className='ups-banner on-bat';
        bannerTxt.innerHTML='&#9889; UPS ON BATTERY &mdash; AC mains lost!';
        if(bannerSub)bannerSub.innerText='Running on battery';
      } else {
        banner.className='ups-banner on-bat';
        bannerTxt.innerHTML='&#9889; UPS OFF &mdash; AC mains lost, relay cut';
        if(bannerSub)bannerSub.innerText='No power output';
      }
    }
    if(document.getElementById('logs')){
      const logText=(d.logs||'').trim();
      const lines=logText.length?logText.split('\n').filter(Boolean).reverse():[];
      document.getElementById('logs').textContent=lines.join('\n');
      document.getElementById('logs').scrollTop=document.getElementById('logs').scrollHeight;
      document.getElementById('out_cnt').innerText=d.stats.count;
      document.getElementById('out_dur').innerText=fmtTime(d.stats.last);
      document.getElementById('out_tot').innerText=fmtTime(d.stats.total);
      if(document.getElementById('stat_pc'))document.getElementById('stat_pc').innerText=fmtTime(d.stats.pc);
      if(document.getElementById('stat_nas'))document.getElementById('stat_nas').innerText=fmtTime(d.stats.nas);
      if(document.getElementById('stat_ups'))document.getElementById('stat_ups').innerText=fmtTime(d.stats.ups);
    }
  }).catch(e=>console.log('Poll skipped'));
}
function attachPostFormCsrf(){
  document.querySelectorAll('form[method="POST"],form[method="post"]').forEach(function(form){
    if(!form.querySelector('input[name="csrf"]')){
      const hid=document.createElement('input');
      hid.type='hidden';
      hid.name='csrf';
      hid.value=CSRF_TOKEN;
      form.appendChild(hid);
    }
    const action=form.getAttribute('action')||location.pathname;
    if(action.indexOf('csrf=')===-1){
      const sep=action.indexOf('?')===-1?'?':'&';
      form.setAttribute('action', action + sep + 'csrf=' + encodeURIComponent(CSRF_TOKEN));
    }
  });
}
function updateLayoutOffsets(){
  const header=document.querySelector('header');
  if(header){
    document.documentElement.style.setProperty('--header-h', header.offsetHeight+'px');
  }
}
function toggleTheme(){
  let m=localStorage.getItem('theme')||'system';
  if(m==='system')m='light';else if(m==='light')m='dark';else m='system';
  applyTheme(m,true);
}
function applyTheme(mode,persist){
  const root=document.documentElement,icon=document.getElementById('theme-icon');
  let actual=mode;
  if(mode==='system'){actual=window.matchMedia('(prefers-color-scheme: dark)').matches?'dark':'light';icon.innerHTML=icons.auto;}
  else if(mode==='dark'){icon.innerHTML=icons.moon;}
  else{icon.innerHTML=icons.sun;}
  root.setAttribute('data-theme',actual);
  if(persist!==false) localStorage.setItem('theme',mode);
}
function applyPalette(name,persist){
  const root=document.documentElement;
  const palette=name||'matte';
  root.setAttribute('data-palette',palette);
  if(persist!==false) localStorage.setItem('palette',palette);
  refreshPaletteCards(palette);
}
function refreshPaletteCards(name){
  document.querySelectorAll('[data-pal]').forEach(function(el){
    el.classList.toggle('active', el.getAttribute('data-pal')===name);
  });
}
function previewThemeMode(mode){ applyTheme(mode,false); }
function previewPalette(name){ applyPalette(name,false); }
function pickPalette(name){
  const sel=document.getElementById('ui_pal');
  if(sel) sel.value=name;
  previewPalette(name);
}
window.onload=function(){
  applyTheme(localStorage.getItem('theme')||DEFAULT_THEME,false);
  applyPalette(localStorage.getItem('palette')||DEFAULT_PALETTE,false);
  attachPostFormCsrf();
  updateLayoutOffsets();
  window.addEventListener('resize',updateLayoutOffsets);
  var g=document.getElementById('main-grid');
  if(g) requestAnimationFrame(function(){ requestAnimationFrame(function(){ g.style.opacity='1'; }); });
  loadStatus();
  setInterval(loadStatus,DEFAULT_REFRESH||5000);
};
</script>
</head>
<body>
<div id='modal-backdrop'>
  <div class='modal-box'>
    <div class='modal-title' id='m-title'>Confirm Action</div>
    <div class='modal-desc' id='m-desc'>Are you sure?</div>
    <div class='modal-btns'>
      <button class='modal-btn m-cancel' onclick='closeModal()'>Cancel</button>
      <button class='modal-btn m-confirm' onclick='confirmAction()'>Confirm</button>
    </div>
</div>
</div>
<div id='unlock-modal' style='display:none;position:fixed;top:0;left:0;width:100%;height:100%;background:rgba(8,12,14,0.46);z-index:10000;align-items:center;justify-content:center'>
  <div class='modal-box'>
    <div class='modal-title'>&#128274; Unlock TrueNAS Datasets</div>
    <div class='modal-desc'>Enter your dashboard password to authorise this action.</div>
    <input id='unlock-pass-input' class='utility-input' type='password' placeholder='Password' autocomplete='current-password'
      style='width:100%;padding:12px 14px;border-radius:14px;border:1px solid var(--card-border);background:var(--card-bg);color:var(--text-main);font:700 14px var(--font-ui);outline:none;margin:14px 0 4px'>
    <div id='unlock-err' style='display:none;color:rgb(var(--c-dng-base));font-size:12px;font-weight:800;margin-bottom:10px'></div>
    <div class='modal-btns' style='margin-top:10px'>
      <button class='modal-btn m-cancel' onclick='closeUnlockModal()'>Cancel</button>
      <button class='modal-btn m-confirm' onclick='submitUnlock()'>Unlock</button>
    </div>
  </div>
</div>
<div id='toastWrap' class='toast-wrap'></div>
)EOF";

const char DASH_NAV[] = R"EOF(
<header>
  <div class='nav-bar'>
    <div class='nav-left'>
      <button class='menu-icon' onclick='toggleMenu()'>&#9776;</button>
      <a href='/' style='text-decoration:none'><div class='brand'>UPS <span>SUPERVISOR</span></div></a>
      <nav class='nav-links' id='navLinks'>
        <a href='/'>Home</a>
        <a href='/quick'>Quick</a>
        <a href='/scenes'>Scenes</a>
        <a href='/logic'>Logic</a>
        <a href='/schedule'>Schedule</a>
        <a href='/history'>History</a>
        <a href='/diag'>Diag</a>
        <a href='/settings'>System</a>
      </nav>
    </div>
    <div class='header-right'>
      <button id='mode-btn' class='icon-btn' onclick="runCmd('toggle_mode','Toggle Maintenance Mode')" aria-label='Mode'>
        <svg id='mode-icon' viewBox='0 0 24 24'></svg>
      </button>
      <button class='icon-btn' id='btn-theme' onclick='toggleTheme()' aria-label='Theme'>
        <svg id='theme-icon' viewBox='0 0 24 24'></svg>
      </button>
      <button class='icon-btn' onclick='window.location.reload()' aria-label='Refresh'>
        <svg viewBox='0 0 24 24'><path d='M17.65 6.35C16.2 4.9 14.21 4 12 4c-4.42 0-7.99 3.58-7.99 8s3.57 8 7.99 8c3.73 0 6.84-2.55 7.73-6h-2.08c-.82 2.33-3.04 4-5.65 4-3.31 0-6-2.69-6-6s2.69-6 6-6c1.66 0 3.14.69 4.22 1.78L13 11h7V4l-2.35 2.35z'/></svg>
      </button>
      <button class='icon-btn' onclick="runCmd('reboot','Reboot System')" aria-label='Reboot'>
        <svg viewBox='0 0 24 24'><path d='M13 3h-2v10h2V3zm4.83 2.17l-1.42 1.42C17.99 7.86 19 9.81 19 12c0 3.87-3.13 7-7 7s-7-3.13-7-7c0-2.19 1.01-4.14 2.58-5.42L6.17 5.17C4.23 6.82 3 9.26 3 12c0 4.97 4.03 9 9 9s9-4.03 9-9c0-2.74-1.23-5.18-3.17-6.83z'/></svg>
      </button>
      <button class='icon-btn' onclick="location.href='/logout'" aria-label='Log Out'>
        <svg viewBox='0 0 24 24'><path d='M17 7l-1.41 1.41L18.17 11H8v2h10.17l-2.58 2.58L17 17l5-5zM4 5h8V3H4c-1.1 0-2 .9-2 2v14c0 1.1.9 2 2 2h8v-2H4V5z'/></svg>
      </button>
    </div>
  </div>
  <div class='status-bar'>
    <div class='stat-pill'><span id='t' class='stat-val'>--:--</span></div>
    <div class='stat-pill'>AC <span id='ac' class='stat-val'>--</span></div>
    <div class='stat-pill'>UPS <span id='ups' class='stat-val'>--</span></div>
    <div class='stat-pill'>P110 <span id='p110_pill' class='stat-val'>--</span></div>
    <div class='stat-pill'>NAS <span id='nas' class='stat-val'>--</span></div>
    <div class='stat-pill'>PC <span id='pc' class='stat-val'>--</span></div>
    <div class='stat-pill'>SD <span id='sd' class='stat-val'>--</span></div>
    <div class='stat-pill' id='pill-tmp'>TEMP <span id='tmp' class='stat-val'>--</span>&deg;C</div>
    <div class='stat-pill' id='pill-hum'>HUM <span id='hum' class='stat-val'>--</span>%</div>
    <div class='stat-pill'>UP <span id='u' class='stat-val'>--</span></div>
  </div>
</header>
<div class='container'>
)EOF";

const char DASH_FOOT[] = "</div></body></html>";

const char* ICON_POWER   = "<svg class='icon' viewBox='0 0 24 24'><path d='M13 3h-2v10h2V3zm4.83 2.17l-1.42 1.42C17.99 7.86 19 9.81 19 12c0 3.87-3.13 7-7 7s-7-3.13-7-7c0-2.19 1.01-4.14 2.58-5.42L6.17 5.17C4.23 6.82 3 9.26 3 12c0 4.97 4.03 9 9 9s9-4.03 9-9c0-2.74-1.23-5.18-3.17-6.83z'/></svg>";
const char* ICON_REFRESH = "<svg class='icon' viewBox='0 0 24 24'><path d='M17.65 6.35C16.2 4.9 14.21 4 12 4c-4.42 0-7.99 3.58-7.99 8s3.57 8 7.99 8c3.73 0 6.84-2.55 7.73-6h-2.08c-.82 2.33-3.04 4-5.65 4-3.31 0-6-2.69-6-6s2.69-6 6-6c1.66 0 3.14.69 4.22 1.78L13 11h7V4l-2.35 2.35z'/></svg>";
const char* ICON_MOON    = "<svg class='icon' viewBox='0 0 24 24'><path d='M10 2c-1.82 0-3.53.5-5 1.35C7.99 5.08 10 8.3 10 12s-2.01 6.92-5 8.65C6.47 21.5 8.18 22 10 22c5.52 0 10-4.48 10-10S15.52 2 10 2z'/></svg>";
const char* ICON_SNOW    = "<svg class='icon' viewBox='0 0 24 24'><path d='M13 12.5l4.9 2.83-.82 1.42L13 14.47V20h-2v-5.53l-4.08 2.36-.82-1.42 4.9-2.83L6.1 9.68l.82-1.42L11 10.62V5.09h2v5.53l4.08-2.36.82 1.42z'/></svg>";
const char* ICON_TRASH   = "<svg viewBox='0 0 24 24'><path d='M6 19c0 1.1.9 2 2 2h8c1.1 0 2-.9 2-2V7H6v12zM19 4h-3.5l-1-1h-5l-1 1H5v2h14V4z'/></svg>";

HardwareSerial BrawnSerial(1);

#define PCF8563_ADDR 0x51
#define DHTTYPE DHT22

volatile bool forceUnlock = false;
String secureDatasets[10];

int loginFailures = 0;
unsigned long lockoutStartTime = 0;
bool isLockedOut = false;
String csrfToken = "";
unsigned long lockoutUntilEpoch = 0;
const int MAX_SESSION_TOKENS = 4;
String sessionTokens[MAX_SESSION_TOKENS];
uint8_t sessionTokenWriteIdx = 0;

bool isTimeSynced = false;
unsigned long lastTelegramAttempt = 0;
float current_temp = 0.0;
float current_hum  = 0.0;
bool dht_enabled   = false;

TaskHandle_t TaskCore0;
QueueHandle_t teleQueue;
QueueHandle_t btnQueue;
QueueHandle_t btn2Queue;
SemaphoreHandle_t logMutex;
SemaphoreHandle_t i2cMutex;
SemaphoreHandle_t wifiMutex;
SemaphoreHandle_t brawnMutex;
SemaphoreHandle_t tlsMutex;
DHT* dht_sensor = nullptr;

struct TeleMsg { char text[2048]; };

byte NAS_MAC[6];
byte PC_MAC[6];

WiFiUDP udp;
WebServer server(80);
Preferences preferences;

volatile bool brawn_ac_mains  = true;
volatile bool brawn_ups_mains = true;
volatile bool brawn_speaker   = false;
volatile bool brawn_p110      = false;
volatile bool brawn_charger   = false;
bool speakerState    = false;
bool chargerState    = false;
bool chargerManualOverride = false;
bool pendingSpeakerSync = false;
bool pendingSpeakerDesired = false;
uint8_t pendingSpeakerAttempts = 0;
unsigned long pendingSpeakerNextMs = 0;
bool pendingChargerSync = false;
bool pendingChargerDesired = false;
uint8_t pendingChargerAttempts = 0;
unsigned long pendingChargerNextMs = 0;
volatile bool brawnOtaInProgress = false;
bool brawnOtaUploadOk = false;
String brawnOtaError = "";
float voltNetPack = 0.0;
float voltUpsPack  = 0.0;
int   pctNetPack  = 0;
int   pctUpsPack   = 0;


static float emaNetPack = -1.0f;
static float emaUpsPack = -1.0f;
const  float EMA_ALPHA  = 0.25f;

volatile bool powerLost     = false;
volatile bool emergencyActive = false;
bool nasDone       = false;
bool pcDone        = false;
unsigned long powerLostTime        = 0;
unsigned long allDevicesOfflineStart = 0;
bool waitingForUpsCutoff = false;
bool signalUnstable      = false;
unsigned long signalLossTime   = 0;
unsigned long lastTelegramCheck = 0;
long lastUpdateId  = 0;
bool upsCutoffDone = false;
bool sdStatus        = false;
bool activeBatIsUps   = false;
bool lastSentBatIsUps = false;
int  sourceOverride  = -1;
String switchReason  = "System Start";
volatile bool sceneAbortRequested = false;
bool sceneRunning = false;
unsigned long sceneStartedAt = 0;

volatile bool cached_nas_online = false;
volatile bool cached_pc_online  = false;
uint8_t pcOnlineFailCount = 0;
uint8_t nasOnlineFailCount = 0;
uint8_t pcOnlinePassCount = 0;
uint8_t nasOnlinePassCount = 0;
unsigned long lastTcpRetryCheck = 0;
bool pcRetrySent = false;
bool nasRetrySent = false;
bool pcOfflineConfirmed = false;
bool nasOfflineConfirmed = false;
unsigned long pcShutdownSentAt = 0;
unsigned long nasShutdownSentAt = 0;

unsigned long outageStartEpoch = 0;
float outageMinVoltageNet = 99.0f;
float outageMinVoltageUps = 99.0f;
bool outageNasShutdownSent = false;
bool outagePcShutdownSent = false;
bool outageCutoffTriggered = false;
float lastHealthDeltaNet = 0.0f;
float lastHealthDeltaUps = 0.0f;
unsigned long lastOutageSummaryAt = 0;
bool uartMismatchWarned = false;
unsigned long lastBrawnErrSnapshot = 0;
unsigned long lastBrawnErrCheckMs = 0;

bool maintenanceWindowEnabled = false;
bool maintenanceWindowDaily = true;
uint8_t maintenanceWindowDays = 0x7F;
int maintenanceWindowStartMin = 120;
int maintenanceWindowDurationMin = 60;
bool maintenanceWindowActive = false;
volatile bool brainOtaRestartPending = false;
unsigned long brainOtaRestartAt = 0;

size_t brawnOtaUploadedBytes = 0;
size_t brawnOtaUploadTotal = 0;
int brawnOtaProgress = 0;

unsigned long tmr_online_check = 0;
unsigned long tmr_batt_log     = 0;
unsigned long tmr_stat_update  = 0;
unsigned long tmr_uart_ping    = 0;

unsigned long brawn_last_rx    = 0;
unsigned long brawn_uart_errors = 0;
unsigned long tele_last_alert  = 0;

bool maintenanceMode = false;
bool upsDepleted      = false;

char eventLog[30][160];
int  logIndex = 0;

unsigned long stat_outageCount       = 0;
unsigned long stat_lastOutageDuration = 0;
unsigned long stat_totalBatteryTime  = 0;
unsigned long stat_pcOnTime          = 0;
unsigned long stat_nasOnTime         = 0;
unsigned long stat_upsOnTime         = 0;
int stat_month = -1;

unsigned long day_outageCount = 0;
unsigned long day_batteryTime = 0;
unsigned long day_pcOnTime    = 0;
unsigned long day_nasOnTime   = 0;
unsigned long day_upsOnTime   = 0;
int stat_day = -1;

struct SchedEvent {
  int id; int type; int action;
  int wday; int day; int month; int year; int hour; int minute;
  bool active; bool enabled; bool req_ac; bool chain;

  int  cond_ac;
  int  cond_pc;
  int  cond_nas;
  int  cond_ups;
  int  cond_p110;
  int  repeat_count;
  int  fired_count;
  int  chain_to;
  unsigned long last_fired_epoch;
  char label[24];
};
SchedEvent events[20];

#define QUICK_SCENE_COUNT 3
#define QUICK_SCENE_STEPS 5
struct QuickSceneDef {
  char name[28];
  int steps[QUICK_SCENE_STEPS];
  unsigned long delays[QUICK_SCENE_STEPS];
};
QuickSceneDef quickScenes[QUICK_SCENE_COUNT];


struct SDWriteMsg {
  char path[24];
  char data[192];
};
QueueHandle_t sdWriteQueue = NULL;


#define VOLT_BUF_MAX 4096
static char   voltBuf[VOLT_BUF_MAX];
static size_t voltBufLen = 0;
static unsigned long voltBufLastFlush = 0;

volatile uint8_t sinric_pending_mains_on  = 0;
volatile uint8_t sinric_pending_mains_off = 0;
volatile uint8_t sinric_pending_ups_on    = 0;
volatile uint8_t sinric_pending_ups_off   = 0;
unsigned long sinric_mains_on_reset_at = 0;
unsigned long sinric_mains_off_reset_at = 0;

void sendCommonHeader();
String getTimeStr();
String tmToStr(struct tm t);
void addLog(const char* msg);
void addLog(String msg);
void logBattery();
String getSHA256(String payload);
byte bcdToDec(byte val);
byte decToBcd(byte val);
bool syncRtc();
bool readRtc(struct tm *t);
bool loadRtc();
void saveLogicToSD();
void saveStatsSD();
void loadStatsSD();
void saveSchedSD();
void loadSchedSD();
void appendToHistory(struct tm *t, int save_day, int save_month, int save_year);
void appendOutageRecord(unsigned long startEpoch, unsigned long endEpoch, unsigned long durationSec,
                        bool nasShutdown, bool pcShutdown, bool cutoffTriggered,
                        float minVoltageNet, float minVoltageUps, bool upsWasOn);
bool checkAuth();
bool checkCsrf(bool sendResponse = true);
String csrfHiddenInput();
void resetLockoutState();
void persistLockoutState();
void loadLockoutState();
void refreshLockoutState();
String makeSessionToken();
void handleLogin();
void handleLogout();
void parseBytes(String str, char sep, byte* bytes, int maxBytes, int base);
String getUptime();
String buildTelegramHelpMessage();
String buildTelegramMiniStatusMessage();
String buildTelegramStatusMessage();
void sendTelegram(const String& msg);
void sendTelegramAlert(const String& msg);
void processTelegramQueue();
bool isDeviceOnline(const char* ip, int port);
void checkDevicesOnline();
void sendWOL(byte* mac);
void sendTCPOneShot(const char* ip, int port, const char* msg);
void rebootBrawn();
void shutdownNAS();
void shutdownPC();
void hibernatePC();
void restartPC();
void sleepPC();
void restartNAS();
void sendBrawnCmd(const char* cmd, const char* tgt, int val);
void sendBrawnCmd(const char* cmd, const char* tgt, int val, unsigned long dur);
void parseBrawnData();
void processBrawnLine(const char* line, size_t lineLen);
void controlUpsRelay(bool state);
void controlUpsRelayForce(bool state);
void setBatteryRelay(bool selectMainUps);
void setSpeaker(bool on);
void setCharger(bool on);
static inline bool brawnTelemetryFresh(unsigned long maxAgeMs = 5000UL);
static inline bool speakerRelayIsOn();
static inline bool chargerRelayIsOn();
static inline bool sinricMainsConfigured();
static inline bool sinricMainsOffConfigured();
static inline bool shouldQueueSinricMainsOn();
static inline bool shouldQueueSinricMainsOff();
static inline bool deviceCanBlockUpsCutoff(bool pingEnabled, bool cachedOnline);
void serviceBrawnOutputSync();
bool beginBrawnOtaSession(const String& filename);
bool pushBrawnOtaChunk(const uint8_t* data, size_t len);
bool finishBrawnOtaSession();
void abortBrawnOtaSession();
bool ensureUpsReadyForBoot(bool* upsJustEnabled = nullptr);
void executeAction(int action);
void executeBtn2Action(int action);
void checkTelegramUpdates();
bool scheduleConditionsPass(const SchedEvent& ev, bool logSkips);
void saveScheduler();
void loadScheduler();
void loadQuickScenes();
void saveQuickScenes();
void runQuickScene(int idx);
String quickSceneLabel(int idx, const char* fallback = nullptr);
String quickSceneSummary(int idx);
String makeSceneActionOptions(int cur);
void saveDatasets();
String fetchPartB();
void unlockDatasets(String finalHashPassphrase);
void NetworkLoop(void * pvParameters);
void sendPasswordPage(String targetUrl, String title);
bool checkInternet(bool forceProbe = false);
void loadPreferences();
void startBootSequence(String seqType);
void startMultiBootSequence(bool bootPC, bool bootNAS, const String& reason);
void startSetupPortal();
String formatBytes(size_t bytes);
String formatMsToHm(String msStr);
String clayShell(const String& pageTitle, const String& bodyHtml, const String& extraScript = "");
void streamSdFilesHtml();
void streamHistoryTableHtml();
void streamOutageTimelineHtml();
void streamBatteryHealthHtml();
void smartWait(unsigned long waitMilliseconds);
bool isMaintenanceWindowActive(const struct tm& t);
float getTempCompensatedChargeMax();

static void onNtpSync(struct timeval *tv) {
  isTimeSynced = true;
  syncRtc();
}


void sendBrawnCmd(const char* cmd, const char* tgt, int val) {
  if (brawnOtaInProgress) return;
  for (uint8_t attempt = 0; attempt < 3; attempt++) {
    if (brawnMutex != NULL && xSemaphoreTakeRecursive(brawnMutex, pdMS_TO_TICKS(40)) == pdTRUE) {
      JsonDocument doc;
      doc["cmd"] = cmd; doc["tgt"] = tgt; doc["val"] = val;
      serializeJson(doc, BrawnSerial);
      BrawnSerial.println();
      xSemaphoreGiveRecursive(brawnMutex);
      return;
    }
    vTaskDelay(pdMS_TO_TICKS(1));
  }
  brawn_uart_errors++;
}
void sendBrawnCmd(const char* cmd, const char* tgt, int val, unsigned long dur) {
  if (brawnOtaInProgress) return;
  for (uint8_t attempt = 0; attempt < 3; attempt++) {
    if (brawnMutex != NULL && xSemaphoreTakeRecursive(brawnMutex, pdMS_TO_TICKS(40)) == pdTRUE) {
      JsonDocument doc;
      doc["cmd"] = cmd; doc["tgt"] = tgt; doc["val"] = val; doc["dur"] = dur;
      serializeJson(doc, BrawnSerial);
      BrawnSerial.println();
      xSemaphoreGiveRecursive(brawnMutex);
      return;
    }
    vTaskDelay(pdMS_TO_TICKS(1));
  }
  brawn_uart_errors++;
}

void rebootBrawn() {
  if (brawnOtaInProgress) {
    addLog("⚠️ Brawn: Reboot skipped because OTA is in progress.");
    return;
  }
  sendBrawnCmd("SYSTEM", "REBOOT", 1);
  addLog("📡 Brawn: Reboot command sent over UART.");
}

static bool readBrawnOtaAckLocked(uint8_t& ack, unsigned long timeoutMs) {
  unsigned long start = millis();
  while ((millis() - start) < timeoutMs) {
    while (BrawnSerial.available()) {
      int c = BrawnSerial.read();
      if (c < 0) break;
      if (c == 0x06 || c == 0x15) {
        ack = (uint8_t)c;
        return true;
      }
    }
    delay(1);
  }
  return false;
}

static bool sendBrawnOtaPacketLocked(uint8_t type, const uint8_t* data, uint16_t len, unsigned long timeoutMs) {
  uint8_t checksum = (uint8_t)(type + (len & 0xFF) + ((len >> 8) & 0xFF));
  BrawnSerial.write(type);
  BrawnSerial.write((uint8_t)(len & 0xFF));
  BrawnSerial.write((uint8_t)((len >> 8) & 0xFF));
  for (uint16_t i = 0; i < len; i++) checksum = (uint8_t)(checksum + data[i]);
  if (len > 0) BrawnSerial.write(data, len);
  BrawnSerial.write(checksum);
  BrawnSerial.flush();

  uint8_t ack = 0;
  if (!readBrawnOtaAckLocked(ack, timeoutMs)) return false;
  return ack == 0x06;
}

static void writeBrawnOtaPacketNoAckLocked(uint8_t type, const uint8_t* data, uint16_t len) {
  uint8_t checksum = (uint8_t)(type + (len & 0xFF) + ((len >> 8) & 0xFF));
  BrawnSerial.write(type);
  BrawnSerial.write((uint8_t)(len & 0xFF));
  BrawnSerial.write((uint8_t)((len >> 8) & 0xFF));
  for (uint16_t i = 0; i < len; i++) checksum = (uint8_t)(checksum + data[i]);
  if (len > 0) BrawnSerial.write(data, len);
  BrawnSerial.write(checksum);
  BrawnSerial.flush();
}

bool beginBrawnOtaSession(const String& filename) {
  if (brawnOtaInProgress) {
    brawnOtaError = "Brawn OTA already in progress";
    return false;
  }
  if (brawnMutex == NULL || xSemaphoreTakeRecursive(brawnMutex, pdMS_TO_TICKS(2000)) != pdTRUE) {
    brawnOtaError = "Brawn UART busy";
    return false;
  }

  while (BrawnSerial.available()) BrawnSerial.read();

  JsonDocument doc;
  doc["cmd"] = "OTA";
  doc["tgt"] = "BEGIN";
  doc["val"] = 0;
  doc["name"] = filename;
  serializeJson(doc, BrawnSerial);
  BrawnSerial.println();
  BrawnSerial.flush();

  uint8_t ack = 0;
  bool ok = readBrawnOtaAckLocked(ack, 3000UL) && ack == 0x06;
  xSemaphoreGiveRecursive(brawnMutex);

  if (!ok) {
    brawn_uart_errors++;
    brawnOtaError = "Brawn did not enter OTA mode";
    return false;
  }

  brawnOtaInProgress = true;
  brawnOtaUploadOk = false;
  brawnOtaUploadedBytes = 0;
  brawnOtaUploadTotal = 0;
  brawnOtaProgress = 1;
  pendingSpeakerSync = false;
  pendingChargerSync = false;
  addLog("📡 Brawn OTA: Session started via Brain UART bridge.");
  return true;
}

bool pushBrawnOtaChunk(const uint8_t* data, size_t len) {
  if (!brawnOtaInProgress) {
    brawnOtaError = "Brawn OTA not active";
    return false;
  }

  const size_t packetSize = 192;
  size_t offset = 0;
  while (offset < len) {
    uint16_t part = (uint16_t)((len - offset) > packetSize ? packetSize : (len - offset));
    if (brawnMutex == NULL || xSemaphoreTakeRecursive(brawnMutex, pdMS_TO_TICKS(4000)) != pdTRUE) {
      brawnOtaError = "Brawn UART timeout while sending firmware";
      brawn_uart_errors++;
      return false;
    }
    bool ok = sendBrawnOtaPacketLocked(0xA5, data + offset, part, 4000UL);
    xSemaphoreGiveRecursive(brawnMutex);
    if (!ok) {
      brawnOtaError = "Brawn rejected a firmware chunk";
      brawn_uart_errors++;
      return false;
    }
    offset += part;
    brawnOtaUploadedBytes += part;
    if (brawnOtaUploadTotal > 0) {
      brawnOtaProgress = constrain((int)((brawnOtaUploadedBytes * 100UL) / brawnOtaUploadTotal), 1, 99);
    }
  }

  return true;
}

bool finishBrawnOtaSession() {
  if (!brawnOtaInProgress) {
    brawnOtaError = "Brawn OTA was not active";
    return false;
  }
  if (brawnMutex == NULL || xSemaphoreTakeRecursive(brawnMutex, pdMS_TO_TICKS(4000)) != pdTRUE) {
    brawnOtaError = "Brawn UART timeout while finishing OTA";
    brawn_uart_errors++;
    return false;
  }
  writeBrawnOtaPacketNoAckLocked(0xA6, nullptr, 0);
  xSemaphoreGiveRecursive(brawnMutex);
  uint8_t ack = 0;
  bool ok = readBrawnOtaAckLocked(ack, 8000UL) && ack == 0x06;
  brawnOtaInProgress = false;

  if (!ok) {
    brawnOtaError = "Brawn did not confirm firmware finalization";
    brawn_uart_errors++;
    brawnOtaProgress = 0;
    return false;
  }

  brawnOtaUploadOk = true;
  brawnOtaError = "";
  brawn_last_rx = 0;
  brawnOtaProgress = 100;
  addLog("✅ Brawn OTA: Firmware sent successfully. Waiting for Brawn reboot.");
  return true;
}

void abortBrawnOtaSession() {
  if (!brawnOtaInProgress) return;
  if (brawnMutex != NULL && xSemaphoreTakeRecursive(brawnMutex, pdMS_TO_TICKS(500)) == pdTRUE) {
    sendBrawnOtaPacketLocked(0xA7, nullptr, 0, 1000UL);
    xSemaphoreGiveRecursive(brawnMutex);
  }
  brawnOtaInProgress = false;
  brawnOtaUploadOk = false;
  brawnOtaProgress = 0;
  if (brawnOtaError.length() == 0) brawnOtaError = "Brawn OTA aborted";
  addLog("🛑 Brawn OTA: Session aborted.");
}

void processBrawnLine(const char* line, size_t lineLen) {
  JsonDocument doc;
  if (deserializeJson(doc, line, lineLen)) { brawn_uart_errors++; return; }

  if (doc.containsKey("v_net")) {
    brawn_last_rx = millis();

    float rawNet = (float)doc["v_net"] * conf_net_fac;
    float rawUps = (float)doc["v_ups"] * conf_ups_fac;



    if (rawNet < 0.0f || rawNet > 20.0f) rawNet = 0.0f;
    if (rawUps < 0.0f || rawUps > 20.0f) rawUps = 0.0f;


    if (emaNetPack < 0.0f) emaNetPack = rawNet;
    if (emaUpsPack < 0.0f) emaUpsPack = rawUps;


    if (rawNet > 0.0f) emaNetPack = EMA_ALPHA * rawNet + (1.0f - EMA_ALPHA) * emaNetPack;
    else               emaNetPack = 0.0f;
    if (rawUps > 0.0f) emaUpsPack = EMA_ALPHA * rawUps + (1.0f - EMA_ALPHA) * emaUpsPack;
    else               emaUpsPack = 0.0f;

    voltNetPack = emaNetPack;
    voltUpsPack  = emaUpsPack;
    if (doc.containsKey("ac_mains"))  brawn_ac_mains  = (bool)doc["ac_mains"];
    if (doc.containsKey("ups_mains")) brawn_ups_mains = (bool)doc["ups_mains"];
    if (doc.containsKey("spk"))  brawn_speaker  = (bool)doc["spk"];
    if (doc.containsKey("p110")) brawn_p110     = (bool)doc["p110"];
    if (doc.containsKey("chg"))  brawn_charger  = (bool)doc["chg"];

    if      (voltNetPack >= 14.4) pctNetPack = 100;
    else if (voltNetPack >= 14.0) pctNetPack = 90;
    else if (voltNetPack >= 13.6) pctNetPack = 80;
    else if (voltNetPack >= 13.4) pctNetPack = 70;
    else if (voltNetPack >= 13.3) pctNetPack = 60;
    else if (voltNetPack >= 13.2) pctNetPack = 50;
    else if (voltNetPack >= 13.1) pctNetPack = 40;
    else if (voltNetPack >= 13.0) pctNetPack = 30;
    else if (voltNetPack >= 12.8) pctNetPack = 20;
    else if (voltNetPack >= 12.5) pctNetPack = 10;
    else                            pctNetPack = 0;

    if      (voltUpsPack >= 14.4) pctUpsPack = 100;
    else if (voltUpsPack >= 14.0) pctUpsPack = 90;
    else if (voltUpsPack >= 13.6) pctUpsPack = 80;
    else if (voltUpsPack >= 13.4) pctUpsPack = 70;
    else if (voltUpsPack >= 13.3) pctUpsPack = 60;
    else if (voltUpsPack >= 13.2) pctUpsPack = 50;
    else if (voltUpsPack >= 13.1) pctUpsPack = 40;
    else if (voltUpsPack >= 13.0) pctUpsPack = 30;
    else if (voltUpsPack >= 12.8) pctUpsPack = 20;
    else if (voltUpsPack >= 12.5) pctUpsPack = 10;
    else                           pctUpsPack = 0;
  }

  if (doc.containsKey("btn_dur")) {
    unsigned long dur = (unsigned long)doc["btn_dur"];
    if (dur >= 50) xQueueSend(btnQueue, &dur, 0);
  }

  if (doc.containsKey("btn2_dur")) {
    unsigned long dur2 = (unsigned long)doc["btn2_dur"];
    if (dur2 >= 50) xQueueSend(btn2Queue, &dur2, 0);
  }
}

void parseBrawnData() {
  static char uartBuf[384];
  static size_t uartLen = 0;
  static bool uartOverflow = false;
  static unsigned long uartLineStart = 0;
  if (brawnMutex == NULL || xSemaphoreTakeRecursive(brawnMutex, pdMS_TO_TICKS(50)) != pdTRUE) return;
  if (uartLen > 0 && uartLineStart != 0 && (millis() - uartLineStart) > 500UL) {
    uartLen = 0;
    uartOverflow = false;
    uartLineStart = 0;
    brawn_uart_errors++;
  }
  while (BrawnSerial.available()) {
    int c = BrawnSerial.read();
    if (c < 0) break;
    if (c == '\r') continue;
    if (c == '\n') {
      if (!uartOverflow && uartLen > 0) {
        uartBuf[uartLen] = '\0';
        processBrawnLine(uartBuf, uartLen);
      } else if (uartOverflow) {
        brawn_uart_errors++;
      }
      uartLen = 0;
      uartOverflow = false;
      uartLineStart = 0;
      continue;
    }
    if (!uartOverflow) {
      if (uartLen == 0) uartLineStart = millis();
      if (uartLen < sizeof(uartBuf) - 1) uartBuf[uartLen++] = (char)c;
      else uartOverflow = true;
    }
  }
  xSemaphoreGiveRecursive(brawnMutex);
}




void ButtonTask(void* pvParameters) {
  esp_task_wdt_add(NULL);
  while (true) {
    unsigned long dur = 0;
    if (xQueueReceive(btnQueue, &dur, pdMS_TO_TICKS(100)) != pdTRUE) {
      esp_task_wdt_reset();
      continue;
    }
    esp_task_wdt_reset();

    if (dur < btn_short) {
      if (dur >= 50) addLog("🔘 Btn: ignored " + String(dur) + "ms (< " + String(btn_short) + "ms)");
      continue;
    }

    bool isLong = (dur >= btn_long);
    bool upsOn  = brawn_ups_mains;

    addLog("🔘 Btn: " + String(isLong ? "LONG" : "SHORT") + " " + String(dur) + "ms | UPS=" + String(upsOn ? "ON" : "OFF"));

    bool doTurnOn = !upsOn;

    if (isLong && en_btn_cut) {
      if (upsOn) {
        controlUpsRelayForce(false);
        addLog("🛑 Btn LONG: UPS force cut done.");
        sendTelegram("🚨 Button LONG PRESS: Emergency UPS force cut.");
        continue;
      } else {
        addLog("⚡ Btn LONG: UPS is OFF. Turning on.");
        doTurnOn = true;
      }
    }

    if (!upsOn || doTurnOn) {
      addLog("🔘 Btn: UPS OFF - starting power-on sequence.");


      if (!brawn_p110) {
        addLog("🔌 Btn: P110 is OFF - requesting Sinric P110 ON.");
        if (sinricMainsConfigured()) {
          sinric_pending_mains_on = 1;
          addLog("✅ Btn: Sinric P110 ON queued. controlUpsRelay will wait for sense.");
        } else {
          addLog("⚠️ Btn: P110 is OFF but Sinric mains device is not configured.");
        }
      } else {
        addLog("✅ Btn: P110 already ON.");
      }


      addLog("⚡ Btn: Firing UPS relay ON.");
      controlUpsRelay(true);


      esp_task_wdt_reset();
      vTaskDelay(pdMS_TO_TICKS(300));


      String booted = "";
      if (btn_boot_pc || btn_boot_nas) {
        startMultiBootSequence(btn_boot_pc, btn_boot_nas, "BUTTON");
        if (btn_boot_pc)  booted += "PC ";
        if (btn_boot_nas) booted += "NAS";
        booted.trim();
        if (booted.length() > 0) addLog("🚀 Btn: Auto-boot triggered: " + booted);
      } else {
        addLog("🔘 Btn: No auto-boot configured.");
      }


      if (booted.length() > 0) sendTelegram("⚡ UPS ON. Booting: " + booted);
      else                      sendTelegram("⚡ UPS ON via button.");

    } else {
      bool pcUp  = cached_pc_online;
      bool nasUp = cached_nas_online;
      if (pcUp || nasUp) {
        if (pcUp)  { hibernatePC();  addLog("💻 Btn: Hibernate PC sent."); }
        if (nasUp) { shutdownNAS();  addLog("🗄️ Btn: Shutdown NAS sent."); }
        emergencyActive        = true;
        powerLostTime          = millis();
        allDevicesOfflineStart = 0;
        waitingForUpsCutoff    = false;
        upsCutoffDone          = false;
        String devs = (pcUp && nasUp) ? "PC+NAS" : (pcUp ? "PC" : "NAS");
        addLog("🔘 Btn: " + devs + " shutdown sent. UPS cuts after buffer.");
        sendTelegram("🔘 Button: " + devs + " shutting down. UPS cuts after buffer.");
      } else {
        controlUpsRelayForce(false);
        addLog("🛑 Btn: All devices offline. UPS cut immediately.");
        sendTelegram("🛑 UPS cut (all devices offline).");
      }
    }
    esp_task_wdt_reset();
  }
}
















































void executeBtn2Action(int action) {
  if (action == 0) { addLog("🔘 Btn2: Action = Nothing."); return; }
  addLog("🔘 Btn2: Executing action " + String(action));

  switch (action) {
    case 1:  sendWOL(NAS_MAC);                 sendTelegram("🗄️ Btn2: NAS Wake (WOL)"); addLog("🗄️ Btn2: NAS WOL sent."); break;
    case 2:  shutdownNAS();                    sendTelegram("🗄️ Btn2: NAS Shutdown"); addLog("🗄️ Btn2: NAS Shutdown sent."); break;
    case 3:  restartNAS();                     sendTelegram("🗄️ Btn2: NAS Restart"); addLog("🗄️ Btn2: NAS Restart sent."); break;
    case 4:  startBootSequence("NAS_SOFT_ON"); sendTelegram("🗄️ Btn2: NAS Wake + Ensure UPS ON"); addLog("🗄️ Btn2: NAS Boot Sequence triggered."); break;
    case 6:  forceUnlock = true;               sendTelegram("🔓 Btn2: NAS Force Unlock"); addLog("🔓 Btn2: NAS Force Unlock queued."); break;

    case 10: sendWOL(PC_MAC);                  sendTelegram("💻 Btn2: PC Wake (WOL)"); addLog("💻 Btn2: PC WOL sent."); break;
    case 11: shutdownPC();                     sendTelegram("💻 Btn2: PC Shutdown"); addLog("💻 Btn2: PC Shutdown sent."); break;
    case 12: hibernatePC();                    sendTelegram("💻 Btn2: PC Hibernate"); addLog("💻 Btn2: PC Hibernate sent."); break;
    case 13: restartPC();                      sendTelegram("💻 Btn2: PC Restart"); addLog("💻 Btn2: PC Restart sent."); break;
    case 14: sleepPC();                        sendTelegram("💻 Btn2: PC Sleep"); addLog("💻 Btn2: PC Sleep sent."); break;

    case 20: controlUpsRelay(true);            sendTelegram("⚡ Btn2: UPS Relay ON (graceful)"); addLog("⚡ Btn2: UPS Relay ON (graceful)."); break;
    case 21: controlUpsRelay(false);           sendTelegram("🛑 Btn2: UPS Relay OFF (graceful)"); addLog("🛑 Btn2: UPS Relay OFF (graceful)."); break;
    case 22: controlUpsRelayForce(true);       sendTelegram("⚡ Btn2: UPS Relay Force ON"); addLog("⚡ Btn2: UPS Relay Force ON."); break;
    case 23: controlUpsRelayForce(false);      sendTelegram("🛑 Btn2: UPS Relay Force OFF"); addLog("🛑 Btn2: UPS Relay Force OFF."); break;

    case 30: sourceOverride = -1; upsDepleted = false; switchReason = "Auto (Btn2)"; sendTelegram("🔋 Btn2: Battery AUTO mode"); addLog("🔋 Btn2: Battery source AUTO."); break;
    case 31: sourceOverride = 0;  switchReason = "Manual: Network Pack (Btn2)"; sendTelegram("🔋 Btn2: Force Network Pack"); addLog("🔋 Btn2: Battery source forced -> Network Pack."); break;
    case 32: sourceOverride = 1;  upsDepleted = false;  switchReason = "Manual: Main UPS (Btn2)"; sendTelegram("🔋 Btn2: Force Main UPS"); addLog("🔋 Btn2: Battery source forced -> Main UPS."); break;
    case 33: upsDepleted = false;               sendTelegram("✅ Btn2: Depleted flag reset"); addLog("✅ Btn2: UPS Pack depleted flag cleared."); break;

    case 40: setSpeaker(true);                 sendTelegram("🔊 Btn2: Speaker ON"); addLog("🔊 Btn2: Speaker ON."); break;
    case 41: setSpeaker(false);                sendTelegram("🔇 Btn2: Speaker OFF"); addLog("🔇 Btn2: Speaker OFF."); break;
    case 42: { bool nextSpeakerState = !speakerRelayIsOn(); setSpeaker(nextSpeakerState); sendTelegram(String("Btn2: Speaker ") + (nextSpeakerState ? "ON" : "OFF")); addLog("🔊 Btn2: Speaker Toggle."); break; }

    case 60: chargerManualOverride = true;  setCharger(true);  sendTelegram("🔋 Btn2: Charger ON"); addLog("🔋 Btn2: Charger ON."); break;
    case 61: chargerManualOverride = true;  setCharger(false); sendTelegram("🛑 Btn2: Charger OFF"); addLog("🛑 Btn2: Charger OFF."); break;

    case 70:
      if (shouldQueueSinricMainsOn()) {
        sinric_pending_mains_on = 1;
        sendTelegram("🔌 P110 Btn2: Mains Plug ON (Sinric)");
        addLog("🔌 Btn2: Sinric Mains ON queued.");
      } else if (brawn_p110) {
        sendTelegram("✅ P110 Btn2: Mains Plug already ON");
        addLog("✅ Btn2: P110 already ON - skipping Sinric ON.");
      } else if (!brawn_ac_mains) {
        sendTelegram("⚠️ Btn2: AC mains is OFF - P110 ON skipped");
        addLog("⚠️ Btn2: Sinric Mains ON skipped - AC mains is OFF.");
      } else {
        sendTelegram("⚠️ Btn2: Sinric mains device not configured");
        addLog("⚠️ Btn2: Sinric Mains ON skipped - mains device not configured.");
      }
      break;
    case 71:
      if (shouldQueueSinricMainsOff()) {
        sinric_pending_mains_off = 1;
        sendTelegram("🔌 Btn2: Mains Plug OFF (Sinric)");
        addLog("🔌 Btn2: Sinric Mains OFF queued.");
      } else {
        sendTelegram("⚠️ Btn2: Sinric mains-off device not configured");
        addLog("⚠️ Btn2: Sinric Mains OFF skipped - power-off device not configured.");
      }
      break;
    case 90:
    case 91:
    case 92: executeAction(action); break;

    case 51: sendTelegram(buildTelegramMiniStatusMessage()); addLog("📡 Btn2: Status Telegram sent."); break;
    case 80: sendTelegram(buildTelegramHelpMessage()); addLog("📡 Btn2: Help Telegram sent."); break;

    case 50: sendTelegram("🔄 Btn2: ESP Reboot"); addLog("🔄 Btn2: Rebooting..."); smartWait(3000); ESP.restart(); break;
    case 52: emergencyActive = false;          sendTelegram("✅ Btn2: Emergency cleared"); addLog("✅ Btn2: Emergency flag cleared."); break;
    case 53: maintenanceMode = true;           sendTelegram("🛠️ Btn2: Maintenance ON"); addLog("🛠️ Btn2: Maintenance ON."); break;
    case 54: maintenanceMode = false;          sendTelegram("🛠️ Btn2: Maintenance OFF"); addLog("🛠️ Btn2: Maintenance OFF."); break;
    case 55: emergencyActive = true; powerLostTime = millis(); sendTelegram("🚨 Btn2: Emergency triggered"); addLog("🚨 Btn2: Emergency triggered."); break;
    case 56: maintenanceMode = !maintenanceMode; sendTelegram("🛠️ Btn2: Maintenance " + String(maintenanceMode ? "ON" : "OFF")); addLog("🛠️ Btn2: Maintenance Toggle -> " + String(maintenanceMode ? "ON" : "OFF")); break;

    default:
      addLog("⚠️ Btn2: Unknown action " + String(action));
      break;
  }
}







void Btn2Task(void* pvParameters) {
  esp_task_wdt_add(NULL);
  while (true) {
    unsigned long dur = 0;

    if (xQueueReceive(btn2Queue, &dur, pdMS_TO_TICKS(100)) != pdTRUE) {
      esp_task_wdt_reset();
      continue;
    }
    esp_task_wdt_reset();

    if (dur < btn2_short) {
      if (dur >= 50) addLog("🔘 Btn2: ignored " + String(dur) + "ms (< " + String(btn2_short) + "ms)");
      continue;
    }

    bool isLong = (dur >= btn2_long);

    if (isLong) {
      addLog("🔘 Btn2: LONG " + String(dur) + "ms -> action " + String(btn2_act_long));
      executeBtn2Action(btn2_act_long);
      esp_task_wdt_reset();
      continue;
    }


    addLog("🔘 Btn2: SHORT " + String(dur) + "ms - waiting " + String(btn2_dbl_window) + "ms for double...");
    unsigned long dur2 = 0;
    bool gotSecond = (xQueueReceive(btn2Queue, &dur2, pdMS_TO_TICKS(btn2_dbl_window)) == pdTRUE);

    if (gotSecond && dur2 >= btn2_short) {
      addLog("🔘 Btn2: DOUBLE (" + String(dur) + "ms + " + String(dur2) + "ms) -> action " + String(btn2_act_double));
      executeBtn2Action(btn2_act_double);
    } else {
      addLog("🔘 Btn2: SINGLE " + String(dur) + "ms -> action " + String(btn2_act_single));
      executeBtn2Action(btn2_act_single);
    }
    esp_task_wdt_reset();
  }
}

void controlUpsRelay(bool state) {
  if (state) {
    if (brawn_ups_mains) {
      addLog("⚡ Relay: UPS output already ON. No action needed.");
      return;
    }

    bool shouldWaitForP110 = !brawn_p110;
    if (shouldWaitForP110) {
      if (brawn_ac_mains) {
        if (shouldQueueSinricMainsOn()) {
          sinric_pending_mains_on = 1;
          addLog("🔌 Sinric: Queued P110 Mains ON state update.");
        } else if (!sinricMainsConfigured()) {
          addLog("⚠️ Relay: AC is ON but P110 is OFF and Sinric mains control is not configured. Aborting UPS ON.");
          return;
        }
      } else {
        shouldWaitForP110 = false;
        addLog("⚡ Relay: AC is OFF and P110 is OFF. Skipping Sinric and attempting emergency UPS start.");
      }
    }

    if (shouldWaitForP110) {
      addLog("🔌 Relay: Waiting for P110 mains sense (GPIO19)...");
      unsigned long t0 = millis();
      while (!brawn_p110) {
        vTaskDelay(pdMS_TO_TICKS(100));
        esp_task_wdt_reset();
        if (millis() - t0 > 60000UL) { addLog("⚠️ Relay: P110 wait timeout (60s) - aborting."); return; }
      }
      addLog("✅ Relay: P110 confirmed.");
    }

    sendBrawnCmd("RELAY", "UPS", 1, pls_set);
    addLog("📡 Command (UART): Instructing Brawn to ENABLE UPS Output.");
    addLog("⚡ Relay: Waiting for AC_UPS sense...");
    unsigned long t1 = millis();
    while (!brawn_ups_mains) {
      vTaskDelay(pdMS_TO_TICKS(100));
      esp_task_wdt_reset();
      if (millis() - t1 > 15000UL) { addLog("⚠️ Relay: AC_UPS sense timeout (15s) - relay may have failed."); return; }
    }
    addLog("✅ Relay: AC_UPS confirmed. UPS output is ON.");
  } else {
    if (deviceCanBlockUpsCutoff(en_pc_ping, cached_pc_online) || deviceCanBlockUpsCutoff(en_nas_ping, cached_nas_online)) {
      addLog("🛑 UPS OFF BLOCKED: NAS or PC still online. Use /force_off_ups to override.");
      sendTelegramAlert("🛑 UPS OFF BLOCKED: Devices still online. Shut down devices first, then try again. Use /force_off_ups to override.");
      return;
    }
    sendBrawnCmd("RELAY", "UPS", 0, pls_rst);
    addLog("🛑 Command (UART): Instructing Brawn to CUT UPS Output.");
  }
}

void controlUpsRelayForce(bool state) {
  if (state) {
    if (brawn_ups_mains) {
      addLog("⚡ Force Relay: UPS output already ON. No action needed.");
      return;
    }

    bool shouldWaitForP110 = !brawn_p110;
    if (shouldWaitForP110) {
      if (brawn_ac_mains) {
        if (shouldQueueSinricMainsOn()) {
          sinric_pending_mains_on = 1;
          addLog("🔌 Sinric: Queued P110 Mains ON state update (force).");
        } else if (!sinricMainsConfigured()) {
          addLog("⚠️ Force Relay: AC is ON but P110 is OFF and Sinric mains control is not configured. Aborting UPS ON.");
          return;
        }
      } else {
        shouldWaitForP110 = false;
        addLog("⚡ Force Relay: AC is OFF and P110 is OFF. Skipping Sinric and attempting emergency UPS start.");
      }
    }

    if (shouldWaitForP110) {
      addLog("🔌 Force Relay: Waiting for P110 mains sense (GPIO19)...");
      unsigned long t0 = millis();
      while (!brawn_p110) {
        vTaskDelay(pdMS_TO_TICKS(100));
        esp_task_wdt_reset();
        if (millis() - t0 > 60000UL) { addLog("⚠️ Force Relay: P110 wait timeout (60s) - aborting."); return; }
      }
      addLog("✅ Force Relay: P110 confirmed.");
    }

    sendBrawnCmd("RELAY", "UPS", 1, pls_set);
    addLog("📡 Command (UART): FORCE ENABLE UPS Output.");
    addLog("⚡ Force Relay: Waiting for AC_UPS sense...");
    unsigned long t1 = millis();
    while (!brawn_ups_mains) {
      vTaskDelay(pdMS_TO_TICKS(100));
      esp_task_wdt_reset();
      if (millis() - t1 > 15000UL) { addLog("⚠️ Force Relay: AC_UPS sense timeout (15s)."); return; }
    }
    addLog("✅ Force Relay: AC_UPS confirmed. UPS output is ON.");
  } else {
    sendBrawnCmd("RELAY", "UPS", 0, pls_rst);
    addLog("🛑 Command (UART): FORCE CUT UPS Output.");
  }
}

void setBatteryRelay(bool selectMainUps) {
  if (dly_arc > 0) vTaskDelay(pdMS_TO_TICKS(dly_arc));
  sendBrawnCmd("RELAY", "BAT", selectMainUps ? 0 : 1);
}

static inline bool brawnTelemetryFresh(unsigned long maxAgeMs) {
  return brawn_last_rx != 0 && (millis() - brawn_last_rx) <= maxAgeMs;
}

static inline bool sinricMainsConfigured() {
  return sinric_key.length() > 0 && sinric_mains.length() > 0;
}

static inline bool sinricMainsOffConfigured() {
  return sinric_key.length() > 0 && sinric_ups.length() > 0;
}

static inline bool shouldQueueSinricMainsOn() {
  return brawn_ac_mains && !brawn_p110 && sinricMainsConfigured();
}

static inline bool shouldQueueSinricMainsOff() {
  return sinricMainsOffConfigured();
}

static inline bool deviceCanBlockUpsCutoff(bool pingEnabled, bool cachedOnline) {
  return pingEnabled && cachedOnline;
}

bool ensureUpsReadyForBoot(bool* upsJustEnabled) {
  bool wasOn = brawn_ups_mains;
  if (upsJustEnabled) *upsJustEnabled = false;

  if (wasOn) {
    addLog("⚡ Sequence: UPS already ON - skipping mains and relay steps.");
    return true;
  }

  if (brawn_p110) {
    addLog("✅ Sequence: P110 already ON - enabling UPS relay only.");
  } else if (brawn_ac_mains) {
    addLog("🔌 Sequence: AC is ON but P110 is OFF - requesting mains path before UPS.");
  } else {
    addLog("⚡ Sequence: AC, P110, and UPS are all OFF - skipping Sinric and attempting emergency UPS start.");
  }

  controlUpsRelay(true);
  if (!brawn_ups_mains) {
    addLog("⚠️ Sequence: UPS did not come ON. Skipping downstream boot.");
    return false;
  }

  if (upsJustEnabled) *upsJustEnabled = !wasOn;
  return true;
}

static inline bool speakerRelayIsOn() {
  return brawnTelemetryFresh() ? brawn_speaker : speakerState;
}

static inline void armSpeakerSync(bool on) {
  pendingSpeakerSync = true;
  pendingSpeakerDesired = on;
  pendingSpeakerAttempts = 0;
  pendingSpeakerNextMs = millis() + 250UL;
}

static inline void armChargerSync(bool on) {
  pendingChargerSync = true;
  pendingChargerDesired = on;
  pendingChargerAttempts = 0;
  pendingChargerNextMs = millis() + 250UL;
}

void setSpeaker(bool on) {
  bool stateChanged = (speakerState != on);
  bool actualMismatch = !brawnTelemetryFresh() || (brawn_speaker != on);
  speakerState = on;
  sendBrawnCmd("RELAY", "SPK", on ? 1 : 0);
  sendBrawnCmd("TELEMETRY", "ALL", 0);
  if (stateChanged || (!pendingSpeakerSync && actualMismatch)) addLog(on ? "🔊 Speaker: ON" : "🔇 Speaker: OFF");
  armSpeakerSync(on);
}

void setCharger(bool on) {
  bool stateChanged = (chargerState != on);
  bool actualMismatch = !brawnTelemetryFresh() || (brawn_charger != on);
  chargerState = on;
  sendBrawnCmd("RELAY", "CHG", on ? 1 : 0);
  sendBrawnCmd("TELEMETRY", "ALL", 0);
  if (stateChanged || (!pendingChargerSync && actualMismatch)) addLog(on ? "🔋 Charger: ON (Network Pack charging)" : "🛑 Charger: OFF");
  armChargerSync(on);
}

static inline bool chargerRelayIsOn() {
  return brawnTelemetryFresh() ? brawn_charger : chargerState;
}

void serviceBrawnOutputSync() {
  unsigned long now = millis();

  if (pendingSpeakerSync) {
    if (brawnTelemetryFresh() && brawn_speaker == pendingSpeakerDesired) {
      pendingSpeakerSync = false;
    } else if ((long)(now - pendingSpeakerNextMs) >= 0) {
      sendBrawnCmd("RELAY", "SPK", pendingSpeakerDesired ? 1 : 0);
      sendBrawnCmd("TELEMETRY", "ALL", 0);
      pendingSpeakerAttempts++;
      pendingSpeakerNextMs = now + (pendingSpeakerAttempts < 5 ? 300UL : 2000UL);
    }
  }

  if (pendingChargerSync) {
    if (brawnTelemetryFresh() && brawn_charger == pendingChargerDesired) {
      pendingChargerSync = false;
    } else if ((long)(now - pendingChargerNextMs) >= 0) {
      sendBrawnCmd("RELAY", "CHG", pendingChargerDesired ? 1 : 0);
      sendBrawnCmd("TELEMETRY", "ALL", 0);
      pendingChargerAttempts++;
      pendingChargerNextMs = now + (pendingChargerAttempts < 5 ? 300UL : 2000UL);
    }
  }
}



void startBootSequence(String seqType) {
  addLog("🚀 Boot Sequence Initiated: " + seqType);
  bool upsJustEnabled = false;
  if (!ensureUpsReadyForBoot(&upsJustEnabled)) return;

  if (seqType != "UPS_ONLY" && upsJustEnabled) {
    addLog("⏳ Sequence: Waiting " + String(btn_ups_wake) + "ms for device NIC to be ready...");
    unsigned long wol_t0 = millis();
    while (millis() - wol_t0 < btn_ups_wake) {
      vTaskDelay(pdMS_TO_TICKS(100));
      esp_task_wdt_reset();
    }
  }

  if      (seqType == "PC_SOFT_ON")  { sendWOL(PC_MAC);  addLog("💻 Sequence: PC WOL triggered."); }
  else if (seqType == "PC_HARD_ON")  { sendWOL(PC_MAC);  addLog("💻 Sequence: PC WOL triggered (no PC opto)."); }
  else if (seqType == "NAS_SOFT_ON") { sendWOL(NAS_MAC); addLog("🗄️ Sequence: NAS WOL triggered."); }
  else if (seqType == "NAS_HARD_ON") { sendWOL(NAS_MAC); addLog("🗄️ Sequence: NAS WOL triggered (no opto)."); }
  else if (seqType == "UPS_ONLY")    { addLog("⚡ UPS Booted. No devices triggered."); }
}

void startMultiBootSequence(bool bootPC, bool bootNAS, const String& reason) {
  if (!bootPC && !bootNAS) return;

  addLog("🚀 Multi Boot Sequence: " + reason);
  bool upsJustEnabled = false;
  if (!ensureUpsReadyForBoot(&upsJustEnabled)) return;

  if (upsJustEnabled) {
    addLog("⏳ Sequence: Waiting " + String(btn_ups_wake) + "ms for device NIC to be ready...");
    unsigned long wol_t0 = millis();
    while (millis() - wol_t0 < btn_ups_wake) {
      vTaskDelay(pdMS_TO_TICKS(100));
      esp_task_wdt_reset();
    }
  }

  if (bootPC)  { sendWOL(PC_MAC);  addLog("💻 Sequence: PC WOL triggered."); }
  if (bootNAS) { sendWOL(NAS_MAC); addLog("🗄️ Sequence: NAS WOL triggered."); }
}

void sendCommonHeader() {
  server.sendContent(DASH_HEAD);
  server.sendContent(DASH_STYLE1);
  server.sendContent(DASH_STYLE2);
  server.sendContent(DASH_STYLE3);
  server.sendContent(DASH_STYLE4);
  server.sendContent(DASH_STYLE5);
  server.sendContent(DASH_STYLE6);
  server.sendContent("<script>window.DEFAULT_THEME='" + ui_theme + "';window.DEFAULT_PALETTE='" + ui_palette + "';window.DEFAULT_REFRESH=" + String(ui_ref > 999 ? ui_ref : 5000) + ";window.CSRF_TOKEN='" + csrfToken + "';const DEFAULT_THEME=window.DEFAULT_THEME;const DEFAULT_PALETTE=window.DEFAULT_PALETTE;const DEFAULT_REFRESH=window.DEFAULT_REFRESH;const CSRF_TOKEN=window.CSRF_TOKEN;</script>");
  server.sendContent(DASH_SCRIPT);
  server.sendContent(DASH_NAV);
}

String getTimeStr() {
  struct tm t;
  if (!getLocalTime(&t)) return "[--:-- -- --/--/----]";
  char buf[40]; char ampm[] = "AM"; int h = t.tm_hour;
  if (h >= 12) strcpy(ampm, "PM");
  if (h > 12) h -= 12;
  if (h == 0) h = 12;
  sprintf(buf, "[%02d:%02d %s %02d/%02d/%04d]", h, t.tm_min, ampm, t.tm_mday, t.tm_mon+1, t.tm_year+1900);
  return String(buf);
}

String tmToStr(struct tm t) {
  char buf[40]; char ampm[] = "AM"; int h = t.tm_hour;
  if (h >= 12) strcpy(ampm, "PM");
  if (h > 12) h -= 12;
  if (h == 0) h = 12;
  sprintf(buf, "%02d:%02d %s %02d/%02d/%04d", h, t.tm_min, ampm, t.tm_mday, t.tm_mon+1, t.tm_year+1900);
  return String(buf);
}



void addLog(const char* msg) {
  if (logMutex != NULL && xSemaphoreTake(logMutex, pdMS_TO_TICKS(100)) == pdTRUE) {
    String ts = getTimeStr();
    snprintf(eventLog[logIndex], sizeof(eventLog[0]), "%s %s", ts.c_str(), msg);
    logIndex = (logIndex + 1) % 30;

    if (sdStatus && sdWriteQueue != NULL) {
      SDWriteMsg wm;
      strncpy(wm.path, "/system.log", sizeof(wm.path));
      strncpy(wm.data, eventLog[(logIndex + 29) % 30], sizeof(wm.data) - 1);
      wm.data[sizeof(wm.data) - 1] = '\0';
      xQueueSend(sdWriteQueue, &wm, 0);
    }
    xSemaphoreGive(logMutex);
  }
}
void addLog(String msg) { addLog(msg.c_str()); }




void logBattery() {
  if (!sdStatus) return;
  struct tm t;
  unsigned long ts = 0;
  if (getLocalTime(&t)) { time_t now_t; time(&now_t); ts = (unsigned long)now_t; }
  else ts = millis() / 1000;

  char line[64];
  int len = snprintf(line, sizeof(line), "%lu,%.2f,%.2f,%d\n", ts, voltNetPack, voltUpsPack, chargerRelayIsOn() ? 1 : 0);
  if (len > 0 && voltBufLen + len < VOLT_BUF_MAX) {
    memcpy(voltBuf + voltBufLen, line, len);
    voltBufLen += len;
  }


  bool timeToFlush = (millis() - voltBufLastFlush >= 900000UL) || (voltBufLen >= 3800);
  if (timeToFlush && voltBufLen > 0 && sdWriteQueue != NULL) {
    size_t offset = 0;
    while (offset < voltBufLen) {
      SDWriteMsg wm;
      strncpy(wm.path, "/volt.csv", sizeof(wm.path));
      size_t chunk = voltBufLen - offset;
      if (chunk > 180) chunk = 180;
      memcpy(wm.data, voltBuf + offset, chunk);
      wm.data[chunk] = '\0';
      xQueueSend(sdWriteQueue, &wm, pdMS_TO_TICKS(200));
      offset += chunk;
    }
    voltBufLen = 0;
    voltBufLastFlush = millis();
  }
}

String getSHA256(String payload) {
  byte shaResult[32]; mbedtls_md_context_t ctx;
  mbedtls_md_type_t md_type = MBEDTLS_MD_SHA256;
  mbedtls_md_init(&ctx);
  mbedtls_md_setup(&ctx, mbedtls_md_info_from_type(md_type), 0);
  mbedtls_md_starts(&ctx);
  mbedtls_md_update(&ctx, (const unsigned char*)payload.c_str(), payload.length());
  mbedtls_md_finish(&ctx, shaResult);
  mbedtls_md_free(&ctx);
  char hexBuf[65];
  for (int i = 0; i < 32; i++) { sprintf(&hexBuf[i*2], "%02x", shaResult[i]); }
  return String(hexBuf);
}

byte bcdToDec(byte val) { return ((val / 16 * 10) + (val % 16)); }
byte decToBcd(byte val) { return ((val / 10 * 16) + (val % 10)); }

time_t timegm_portable(struct tm *tm) {
  time_t t = 0; int y = tm->tm_year + 1900; int m = tm->tm_mon; int d = tm->tm_mday;
  static const uint8_t daysInMonth[] = {31,28,31,30,31,30,31,31,30,31,30,31};
  for (int i = 1970; i < y; i++) {
    t += 365 * 86400;
    if ((i % 4 == 0 && i % 100 != 0) || (i % 400 == 0)) t += 86400;
  }
  bool isLeap = (y % 4 == 0 && y % 100 != 0) || (y % 400 == 0);
  for (int i = 0; i < m; i++) { t += daysInMonth[i] * 86400; if (i == 1 && isLeap) t += 86400; }
  t += (d-1)*86400; t += tm->tm_hour*3600; t += tm->tm_min*60; t += tm->tm_sec;
  return t;
}


bool syncRtc() {
  if (i2cMutex == NULL || xSemaphoreTake(i2cMutex, pdMS_TO_TICKS(20)) != pdTRUE) return false;
  time_t now; time(&now);
  struct tm t_utc; gmtime_r(&now, &t_utc);
  if (t_utc.tm_year < 120) { xSemaphoreGive(i2cMutex); return false; }

  Wire.beginTransmission(PCF8563_ADDR); Wire.write(0x02);
  Wire.write(decToBcd(t_utc.tm_sec) & 0x7F);
  Wire.write(decToBcd(t_utc.tm_min) & 0x7F);
  Wire.write(decToBcd(t_utc.tm_hour) & 0x3F);
  Wire.write(decToBcd(t_utc.tm_mday) & 0x3F);
  Wire.write(decToBcd(t_utc.tm_wday) & 0x07);
  Wire.write(decToBcd(t_utc.tm_mon+1) & 0x1F);
  Wire.write(decToBcd(t_utc.tm_year % 100));
  if (Wire.endTransmission() != 0) { xSemaphoreGive(i2cMutex); return false; }
  Wire.beginTransmission(PCF8563_ADDR); Wire.write(0x00); Wire.write(0x00);
  bool ok = (Wire.endTransmission() == 0);
  xSemaphoreGive(i2cMutex);
  return ok;
}

bool readRtc(struct tm *t) {
  if (i2cMutex == NULL || xSemaphoreTake(i2cMutex, pdMS_TO_TICKS(20)) != pdTRUE) return false;
  Wire.beginTransmission(PCF8563_ADDR); Wire.write(0x02);
  if (Wire.endTransmission() != 0) { xSemaphoreGive(i2cMutex); return false; }
  if (Wire.requestFrom(PCF8563_ADDR, 7) == 7) {
    byte rs = Wire.read(), rm = Wire.read(), rh = Wire.read();
    byte rd = Wire.read(), rw = Wire.read(), rmo = Wire.read(), ry = Wire.read();
    xSemaphoreGive(i2cMutex);
    if (rs == 0xFF && rm == 0xFF && ry == 0xFF) return false;
    t->tm_sec  = bcdToDec(rs  & 0x7F); t->tm_min  = bcdToDec(rm  & 0x7F); t->tm_hour = bcdToDec(rh  & 0x3F);
    t->tm_mday = bcdToDec(rd  & 0x3F); t->tm_wday = bcdToDec(rw  & 0x07); t->tm_mon  = bcdToDec(rmo & 0x1F) - 1;
    t->tm_year = bcdToDec(ry) + 100;
    if (t->tm_year < 120 || t->tm_year > 140) return false;
    if (t->tm_sec > 59 || t->tm_min > 59 || t->tm_hour > 23 || t->tm_mon > 11 || t->tm_mday > 31) return false;
    return true;
  }
  xSemaphoreGive(i2cMutex);
  return false;
}

bool loadRtc() {
  if (i2cMutex == NULL || xSemaphoreTake(i2cMutex, pdMS_TO_TICKS(20)) != pdTRUE) return false;
  Wire.beginTransmission(PCF8563_ADDR);
  if (Wire.endTransmission() != 0) { addLog("⚠️ RTC Error: I2C Device not found"); xSemaphoreGive(i2cMutex); return false; }
  xSemaphoreGive(i2cMutex);
  for (int i = 0; i < 3; i++) {
    struct tm t;
    if (readRtc(&t)) {
      if (t.tm_year >= 120) {

        time_t epoch = timegm_portable(&t);
        struct timeval tv = { .tv_sec = epoch }; settimeofday(&tv, NULL); return true;
      } else { addLog("⚠️ RTC Error: Invalid Date Read"); return false; }
    } else {
      if (i2cMutex != NULL && xSemaphoreTake(i2cMutex, pdMS_TO_TICKS(20)) == pdTRUE) {
        Wire.beginTransmission(PCF8563_ADDR); Wire.write(0x00); Wire.write(0x00); Wire.write(0x00); Wire.endTransmission();
        xSemaphoreGive(i2cMutex);
      }
      delay(50);
    }
    delay(50);
  }
  return false;
}

static bool safeWriteTextFileLocked(const char* path, const String& content) {
  if (!sdStatus) return false;
  char tmpPath[48];
  snprintf(tmpPath, sizeof(tmpPath), "%s.tmp", path);
  if (SD.exists(tmpPath)) SD.remove(tmpPath);
  File file = SD.open(tmpPath, FILE_WRITE);
  if (!file) return false;
  size_t written = file.print(content);
  file.flush();
  file.close();
  if (written != content.length()) {
    SD.remove(tmpPath);
    return false;
  }
  if (SD.exists(path)) SD.remove(path);
  if (!SD.rename(tmpPath, path)) {
    SD.remove(tmpPath);
    return false;
  }
  return true;
}

void saveLogicToSD() {
  if (!sdStatus) return;
  if (logMutex != NULL && xSemaphoreTake(logMutex, (TickType_t)100) == pdTRUE) {
    JsonDocument doc;
    doc["nas_delay"] = conf_nas_delay; doc["pc_delay"] = conf_pc_delay;
    doc["ups_buffer"] = conf_ups_buffer; doc["pc_action"] = conf_pc_action;
    doc["cancel_restore"] = conf_cancel_on_restore;
    doc["net_min"] = conf_net_min; doc["ups_min"] = conf_ups_min;
    doc["net_fac"] = conf_net_fac; doc["ups_fac"] = conf_ups_fac;
    doc["chg_max"] = conf_chg_max; doc["chg_min"] = conf_chg_min;
    doc["chg_delay"] = conf_chg_delay;
    String payload;
    serializeJson(doc, payload);
    safeWriteTextFileLocked("/logic_backup.json", payload);
    xSemaphoreGive(logMutex);
    addLog("✅ Logic config saved to SD.");
  }
}

void saveStatsSD() {
  if (!sdStatus) return;
  if (logMutex != NULL && xSemaphoreTake(logMutex, (TickType_t)100) == pdTRUE) {
    JsonDocument doc;
    doc["month"] = stat_month; doc["day"] = stat_day; doc["count"] = stat_outageCount;
    doc["batt"] = stat_totalBatteryTime; doc["pc"] = stat_pcOnTime;
    doc["nas"] = stat_nasOnTime; doc["ups"] = stat_upsOnTime;
    doc["d_count"] = day_outageCount; doc["d_batt"] = day_batteryTime;
    doc["d_pc"] = day_pcOnTime; doc["d_nas"] = day_nasOnTime; doc["d_ups"] = day_upsOnTime;
    String payload;
    serializeJson(doc, payload);
    safeWriteTextFileLocked("/stats.json", payload);
    xSemaphoreGive(logMutex);
  }
}

void loadStatsSD() {
  if (!sdStatus) return;
  if (logMutex != NULL && xSemaphoreTake(logMutex, (TickType_t)100) == pdTRUE) {
    if (SD.exists("/stats.json")) {
      File file = SD.open("/stats.json", FILE_READ);
      if (file) {
        JsonDocument doc;
        if (!deserializeJson(doc, file)) {
          stat_month = doc["month"] | -1; stat_day = doc["day"] | -1;
          stat_outageCount = doc["count"] | 0; stat_totalBatteryTime = doc["batt"] | 0;
          stat_pcOnTime  = doc["pc"]  | 0; stat_nasOnTime = doc["nas"] | 0; stat_upsOnTime = doc["ups"] | 0;
          day_outageCount = doc["d_count"] | 0; day_batteryTime = doc["d_batt"] | 0;
          day_pcOnTime = doc["d_pc"] | 0; day_nasOnTime = doc["d_nas"] | 0; day_upsOnTime = doc["d_ups"] | 0;
        }
        file.close();
      }
    }
    xSemaphoreGive(logMutex);
  }
}

void appendToHistory(struct tm *t, int save_day, int save_month, int save_year) {
  if (!sdStatus) return;
  if (logMutex != NULL && xSemaphoreTake(logMutex, (TickType_t)100) == pdTRUE) {
    File file = SD.open("/history.csv", FILE_APPEND);
    if (file) {
      char buf[160];
      sprintf(buf, "%02d/%02d/%04d,%lu,%lu,%lu,%lu,%lu",
        save_day, save_month + 1, save_year + 1900,
        day_outageCount,
        day_batteryTime * 1000UL,
        day_pcOnTime    * 1000UL,
        day_nasOnTime   * 1000UL,
        day_upsOnTime   * 1000UL);
      file.println(buf); file.close();
    }
    xSemaphoreGive(logMutex);
  }
}

void appendOutageRecord(unsigned long startEpoch, unsigned long endEpoch, unsigned long durationSec,
                        bool nasShutdown, bool pcShutdown, bool cutoffTriggered,
                        float minVoltageNet, float minVoltageUps, bool upsWasOn) {
  if (!sdStatus) return;
  if (logMutex != NULL && xSemaphoreTake(logMutex, pdMS_TO_TICKS(250)) == pdTRUE) {
    File file = SD.open("/outages.jsonl", FILE_APPEND);
    if (file) {
      JsonDocument doc;
      doc["start_epoch"] = startEpoch;
      doc["end_epoch"] = endEpoch;
      doc["duration_s"] = durationSec;
      doc["nas_shutdown_sent"] = nasShutdown;
      doc["pc_shutdown_sent"] = pcShutdown;
      doc["cutoff_triggered"] = cutoffTriggered;
      doc["min_voltage_net"] = minVoltageNet;
      doc["min_voltage_ups"] = minVoltageUps;
      doc["ups_was_on"] = upsWasOn;
      serializeJson(doc, file);
      file.println();
      file.close();
    }
    xSemaphoreGive(logMutex);
  }
}

void saveSchedSD() {
  if (!sdStatus) return;
  if (logMutex != NULL && xSemaphoreTake(logMutex, (TickType_t)100) == pdTRUE) {
    JsonDocument doc; doc.clear(); JsonArray arr = doc.createNestedArray("ev");
    for (int i = 0; i < 20; i++) {
      if (events[i].active) {
        JsonObject obj = arr.createNestedObject();
        obj["id"] = i; obj["type"] = events[i].type; obj["act"] = events[i].action;
        obj["wd"] = events[i].wday; obj["d"] = events[i].day; obj["m"] = events[i].month;
        obj["y"] = events[i].year; obj["h"] = events[i].hour; obj["mn"] = events[i].minute;
        obj["en"] = events[i].enabled; obj["rac"] = events[i].req_ac; obj["ch"] = events[i].chain;
        obj["cac"] = events[i].cond_ac; obj["cpc"] = events[i].cond_pc;
        obj["cnas"]= events[i].cond_nas; obj["cups"]= events[i].cond_ups;
        obj["cp110"]= events[i].cond_p110;
        obj["rc"]  = events[i].repeat_count; obj["fc"] = events[i].fired_count;
        obj["ct"]  = events[i].chain_to; obj["lf"] = events[i].last_fired_epoch; obj["lbl"] = String(events[i].label);
      }
    }
    String payload;
    serializeJson(doc, payload);
    safeWriteTextFileLocked("/schedule.json", payload);
    xSemaphoreGive(logMutex);
  }
}

void loadSchedSD() {
  if (!sdStatus) return;
  if (logMutex != NULL && xSemaphoreTake(logMutex, (TickType_t)100) == pdTRUE) {
    if (SD.exists("/schedule.json")) {
      File file = SD.open("/schedule.json", FILE_READ);
      if (file) {
        JsonDocument doc;
        if (!deserializeJson(doc, file)) {
          JsonArray arr = doc["ev"];
          for (int i = 0; i < 20; i++) { events[i].active = false; events[i].enabled = false; events[i].last_fired_epoch = 0; }
          for (JsonVariant v : arr) {
            int i = v["id"]; if (i >= 0 && i < 20) {
              events[i].active = true; events[i].type = v["type"]; events[i].action = v["act"];
              events[i].wday = v["wd"]; events[i].day = v["d"]; events[i].month = v["m"];
              events[i].year = v["y"]; events[i].hour = v["h"]; events[i].minute = v["mn"];
              events[i].enabled = v["en"] | true;
              events[i].req_ac = v["rac"] | false; events[i].chain = v["ch"] | false;

              events[i].cond_ac    = v["cac"]  | 0;
              events[i].cond_pc    = v["cpc"]  | 0;
              events[i].cond_nas   = v["cnas"] | 0;
              events[i].cond_ups   = v["cups"] | 0;
              events[i].cond_p110  = v["cp110"]| 0;
              events[i].repeat_count = v["rc"] | 0;
              events[i].fired_count  = v["fc"] | 0;
              events[i].chain_to   = v.containsKey("ct") ? (int)v["ct"] : -1;
              events[i].last_fired_epoch = v["lf"] | 0UL;
              String lbl_str = v["lbl"] | ""; lbl_str.toCharArray(events[i].label, 24);
            }
          }
          doc.clear();
        }
        file.close();
      }
    }
    xSemaphoreGive(logMutex);
  }
}

static String getSessionTokenFromCookie() {
  if (!server.hasHeader("Cookie")) return "";
  String cookie = server.header("Cookie");
  int pos = cookie.indexOf("ESPSESSIONID=");
  if (pos < 0) return "";
  pos += 13;
  int end = cookie.indexOf(';', pos);
  if (end < 0) end = cookie.length();
  return cookie.substring(pos, end);
}

static bool isKnownSessionToken(const String& token) {
  if (token.length() == 0) return false;
  for (int i = 0; i < MAX_SESSION_TOKENS; i++) {
    if (sessionTokens[i].length() > 0 && sessionTokens[i] == token) return true;
  }
  return false;
}

static String registerSessionToken() {
  String token = makeSessionToken();
  sessionTokens[sessionTokenWriteIdx] = token;
  sessionTokenWriteIdx = (sessionTokenWriteIdx + 1) % MAX_SESSION_TOKENS;
  return token;
}

bool checkAuth() {

  String clientIp = server.client().remoteIP().toString();
  if (str_pc_ip.length() > 0 && clientIp == str_pc_ip) return true;
  if (str_mob_ip.length() > 0 && clientIp == str_mob_ip) return true;
  return isKnownSessionToken(getSessionTokenFromCookie());
}

String makeSessionToken() {
  return String(esp_random(), HEX) + String(esp_random(), HEX) + String(esp_random(), HEX);
}

String csrfHiddenInput() {
  return "<input type='hidden' name='csrf' value='" + csrfToken + "'>";
}

void persistLockoutState() {
  preferences.begin("config", false);
  preferences.putInt("auth_fail", loginFailures);
  preferences.putBool("auth_lock", isLockedOut);
  preferences.putULong("auth_lock_epoch", lockoutUntilEpoch);
  preferences.end();
}

void resetLockoutState() {
  loginFailures = 0;
  isLockedOut = false;
  lockoutStartTime = 0;
  lockoutUntilEpoch = 0;
  persistLockoutState();
}

void loadLockoutState() {
  preferences.begin("config", false);
  loginFailures = preferences.getInt("auth_fail", 0);
  isLockedOut = preferences.getBool("auth_lock", false);
  lockoutUntilEpoch = preferences.getULong("auth_lock_epoch", 0);
  preferences.end();
  if (isLockedOut) {
    time_t nowTs;
    time(&nowTs);
    if (nowTs > 1700000000 && lockoutUntilEpoch > 0 && (unsigned long)nowTs >= lockoutUntilEpoch) {
      resetLockoutState();
    } else {
      lockoutStartTime = millis();
    }
  }
}

void refreshLockoutState() {
  if (!isLockedOut) return;
  time_t nowTs;
  time(&nowTs);
  if (nowTs > 1700000000 && lockoutUntilEpoch > 0) {
    if ((unsigned long)nowTs >= lockoutUntilEpoch) {
      resetLockoutState();
    }
    return;
  }
  if (millis() - lockoutStartTime >= 30000UL) {
    resetLockoutState();
  }
}

bool checkCsrf(bool sendResponse) {
  String token = server.arg("csrf");
  if (token.length() == 0 && server.hasHeader("X-CSRF-Token")) token = server.header("X-CSRF-Token");
  if (token.length() > 0 && token == csrfToken) return true;
  if (sendResponse) server.send(403, "text/plain", "CSRF validation failed");
  addLog("🛡️ Security: CSRF validation blocked request to " + server.uri());
  return false;
}

String clayShell(const String& pageTitle, const String& bodyHtml, const String& extraScript) {
  String html = "<!DOCTYPE html><html lang='en'><head><meta charset='UTF-8'><meta name='viewport' content='width=device-width, initial-scale=1'><title>" + pageTitle + "</title>";
  html += "<style>"
          ":root{--bg:#f6f8fc;--bg2:#edf3fb;--mesh1:rgba(24,119,242,0.07);--mesh2:rgba(255,255,255,0.96);--card:#ffffff;--card2:#f8fbff;--text:#0f1728;--muted:#5d6b82;--line:rgba(218,226,238,0.96);--act:#1473e6;--ok:#11896c;--wrn:#d68420;--dng:#cf4f4f;--ring:0 0 0 3px rgba(20,115,230,0.12)}"
          "*{box-sizing:border-box;margin:0;padding:0}"
          "body{min-height:100vh;padding:20px;display:flex;align-items:center;justify-content:center;background:linear-gradient(180deg,var(--bg),var(--bg2));background-image:radial-gradient(circle at 8% 0%,var(--mesh1),transparent 38%),radial-gradient(circle at 82% 0%,var(--mesh2),transparent 28%),radial-gradient(circle at 100% 100%,rgba(16,185,129,0.05),transparent 30%);font-family:'SF Pro Display','Segoe UI Variable Text','Segoe UI',system-ui,sans-serif;color:var(--text)}"
          ".utility-wrap{width:100%;display:flex;align-items:center;justify-content:center}"
          ".utility-card{width:min(460px,100%);padding:34px 30px;border-radius:22px;background:var(--card);border:1px solid var(--line);text-align:center}"
          ".utility-logo{width:60px;height:60px;border-radius:16px;margin:0 auto 18px;display:flex;align-items:center;justify-content:center;color:#fff;background:var(--act);font-size:28px}"
          ".utility-logo svg{width:28px;height:28px;fill:currentColor}"
          ".utility-kicker{font-size:11px;font-weight:900;letter-spacing:.16em;text-transform:uppercase;color:var(--ok);margin-bottom:8px}"
          ".utility-title{font-size:26px;font-weight:900;letter-spacing:-.05em;line-height:1.08;color:var(--text)}"
          ".utility-sub{font-size:13px;color:var(--muted);line-height:1.6;margin-top:10px}"
          ".utility-form{margin-top:22px}"
          ".utility-input{width:100%;padding:14px 16px;border-radius:14px;border:1px solid var(--line);background:var(--card);color:var(--text);font:700 14px 'SF Pro Display','Segoe UI Variable Text','Segoe UI',system-ui,sans-serif;outline:none;margin-bottom:14px}"
          ".utility-input:focus{border-color:rgba(20,115,230,0.36);box-shadow:var(--ring)}"
          ".utility-input::placeholder{color:var(--muted)}"
          ".utility-stack{display:flex;flex-direction:column;gap:10px;margin-top:18px}"
          ".utility-btn{display:flex;align-items:center;justify-content:center;width:100%;min-height:46px;padding:12px 16px;border-radius:14px;border:1px solid var(--line);background:var(--act);color:#fff;text-decoration:none;font:900 12px 'SF Pro Display','Segoe UI Variable Text','Segoe UI',system-ui,sans-serif;letter-spacing:.1em;text-transform:uppercase;cursor:pointer}"
          ".utility-btn.alt{background:var(--card);color:var(--text)}"
          ".utility-btn.warn{background:var(--wrn);color:#fff;border-color:transparent}"
          ".utility-btn.dng{background:var(--dng);color:#fff;border-color:transparent}"
          ".err-msg{margin-top:14px;padding:12px 14px;border-radius:14px;background:rgba(207,79,79,0.10);color:#b64747;font-size:13px;font-weight:800;line-height:1.5;border:1px solid rgba(207,79,79,0.14)}"
          ".progress-rail{height:8px;border-radius:999px;background:rgba(15,23,40,0.08);overflow:hidden;margin-top:18px}"
          ".progress-fill{height:100%;border-radius:999px;background:var(--act)}"
          ".utility-meta{font-size:11px;color:var(--muted);margin-top:14px;line-height:1.55}"
          "@media(max-width:520px){.utility-card{padding:28px 22px;border-radius:18px}.utility-title{font-size:22px}}"
          "</style></head><body><div class='utility-wrap'>" + bodyHtml + "</div>";
  if (extraScript.length() > 0) html += "<script>" + extraScript + "</script>";
  html += "</body></html>";
  return html;
}

void handleLogin() {
  String msg = "";
  refreshLockoutState();
  if (isLockedOut) msg = "<p class='err-msg'>LOCKED OUT. TRY AGAIN LATER.</p>";
  if (server.hasArg("password") && !isLockedOut) {
    if (getSHA256(server.arg("password")) == str_web_pass) {
      resetLockoutState();
      if (csrfToken.length() == 0) csrfToken = makeSessionToken();
      String newSessionToken = registerSessionToken();
      server.sendHeader("Location", "/"); server.sendHeader("Cache-Control", "no-cache");
      server.sendHeader("Set-Cookie", "ESPSESSIONID=" + newSessionToken + "; Path=/; HttpOnly");
      server.send(303); return;
    } else {
      loginFailures++;
      if (loginFailures >= 5) {
        isLockedOut = true;
        lockoutStartTime = millis();
        time_t nowTs; time(&nowTs);
        lockoutUntilEpoch = (nowTs > 1700000000) ? ((unsigned long)nowTs + 30UL) : 0UL;
        persistLockoutState();
        msg = "<p class='err-msg'>TOO MANY ATTEMPTS. LOCKED OUT.</p>";
      } else {
        persistLockoutState();
        msg = "<p class='err-msg'>ACCESS DENIED (" + String(5 - loginFailures) + " attempts left)</p>";
      }
    }
  }
  String content = clayShell("UPS Supervisor - Login",
    "<div class='utility-card'>"
      "<div class='utility-logo'><svg viewBox='0 0 24 24'><path d='M13 3h-2v10h2V3zm4.83 2.17l-1.42 1.42C17.99 7.86 19 9.81 19 12c0 3.87-3.13 7-7 7s-7-3.13-7-7c0-2.19 1.01-4.14 2.58-5.42L6.17 5.17C4.23 6.82 3 9.26 3 12c0 4.97 4.03 9 9 9s9-4.03 9-9c0-2.74-1.23-5.18-3.17-6.83z'/></svg></div>"
      "<div class='utility-kicker'>UPS Supervisor</div>"
      "<div class='utility-title'>Access Console</div>"
      "<div class='utility-sub'>Enter your dashboard password to continue.</div>"
      "<form class='utility-form' method='POST' action='/login'>"
        "<input class='utility-input' type='password' name='password' placeholder='Password' required autofocus>"
        "<button class='utility-btn' type='submit'>Access System</button>"
      "</form>" + msg +
    "</div>");
  server.send(200, "text/html", content);
}

void handleLogout() {
  String token = getSessionTokenFromCookie();
  if (token.length() > 0) {
    for (int i = 0; i < MAX_SESSION_TOKENS; i++) {
      if (sessionTokens[i] == token) {
        sessionTokens[i] = "";
        break;
      }
    }
  }
  server.sendHeader("Location", "/login"); server.sendHeader("Cache-Control", "no-cache");
  server.sendHeader("Set-Cookie", "ESPSESSIONID=0; Path=/; Max-Age=0");
  server.send(303);
}

void sendPasswordPage(String targetUrl, String title) {
  String content = clayShell(title,
    "<div class='utility-card'>"
      "<div class='utility-logo' style='background:linear-gradient(180deg,#e39a47,#d68420)'>!</div>"
      "<div class='utility-kicker'>Protected Action</div>"
      "<div class='utility-title'>" + title + "</div>"
      "<div class='utility-sub'>Confirm using your dashboard password before this action can continue.</div>"
      "<form class='utility-form' method='POST' action='" + targetUrl + "'>"
        + csrfHiddenInput() +
        "<input class='utility-input' type='password' name='password' placeholder='Password' required autofocus>"
        "<button class='utility-btn warn' type='submit'>Confirm Action</button>"
      "</form>"
      "<div class='utility-stack'><a class='utility-btn alt' href='/settings'>Cancel</a></div>"
    "</div>");

  server.send(200, "text/html", content);
}

void parseBytes(String str, char sep, byte* bytes, int maxBytes, int base) {
  int count = 0;
  int start = 0;
  str.trim();
  for (int i = 0; i <= str.length() && count < maxBytes; i++) {
    if (i == str.length() || str.charAt(i) == sep) {
      String part = str.substring(start, i);
      part.trim();
      bytes[count++] = (byte) strtoul(part.c_str(), nullptr, base);
      start = i + 1;
    }
  }
  for (int i = count; i < maxBytes; i++) bytes[i] = 0;
}

String getUptime() {

  uint64_t s = esp_timer_get_time() / 1000000ULL;
  unsigned long d = s / 86400; s %= 86400;
  unsigned long h = s / 3600; s %= 3600;
  unsigned long m = s / 60;
  char buf[32];
  if (d > 0) snprintf(buf, sizeof(buf), "%lud %luh %lum", d, h, m);
  else        snprintf(buf, sizeof(buf), "%luh %lum", h, m);
  return String(buf);
}

String buildTelegramHelpMessage() {
  String h;
  h.reserve(520);
  h  = "📋 UPS Supervisor Commands\n";
  h += "━━━━━━━━━━━━━━━━\n";
  h += "💻 PC: /pc_on /pc_off /pc_hibernate /pc_restart /pc_sleep\n";
  h += "🗄️ NAS: /nas_on /nas_off /nas_restart /nas_unlock\n";
  h += "🔋 UPS: /ups_on /ups_off /force_off_ups\n";
  h += "🔌 Mains: /mains_on /mains_off\n";
  h += "🔄 Battery: /bat_auto /bat_net /bat_ups\n";
  h += "🔊 Speaker: /speaker_on /speaker_off /speaker_toggle\n";
  h += "⚡ Charger: /chg_on /chg_off /chg_auto\n";
  h += "🎬 Scenes: /start_workspace /recover_chain /quiet_night\n";
  h += "🛠️ System: /toggle_mode /clear_emergency /reboot /emergency_shutdown /abort_scene\n";
  h += "📊 Info: /status /help";
  return h;
}

String buildTelegramMiniStatusMessage() {
  String s;
  s.reserve(220);
  s  = "📊 Quick Status\n";
  s += "━━━━━━━━━━━━\n";
  s += "🔌 AC: " + String(brawn_ac_mains ? "🟢 ON" : "🔴 OFF");
  s += "\n🔋 UPS: " + String(brawn_ups_mains ? "🟢 ON" : "⚪ OFF");
  s += "\n💻 PC: " + String(cached_pc_online ? "🟢 ONLINE" : "⚪ OFFLINE");
  s += "\n🗄️ NAS: " + String(cached_nas_online ? "🟢 ONLINE" : "⚪ OFFLINE");
  return s;
}

String buildTelegramStatusMessage() {
  String statMsg;
  statMsg.reserve(1100);
  statMsg = "⚡ UPS SUPERVISOR V2\n━━━━━━━━━━━━━━━━\n\n";
  if (brawn_ac_mains) {
    statMsg += "🔌 AC Mains: 🟢 ON\n";
  } else {
    unsigned long out_s = (millis() - powerLostTime) / 1000;
    statMsg += "🔌 AC Mains: 🔴 OUTAGE (" + String(out_s / 60) + "m " + String(out_s % 60) + "s)\n";
  }
  statMsg += "🔋 UPS Relay: " + String(brawn_ups_mains ? "🟢 ON" : "⚪ OFF  👉 /ups_on") + "\n";
  statMsg += "🔌 P110 Mains: " + String(brawn_p110 ? "🟢 PRESENT" : "⚪ MISSING  👉 /mains_on") + "\n";
  statMsg += "🔊 Speaker: " + String(speakerRelayIsOn() ? "🟢 ON  👉 /speaker_off" : "⚪ OFF  👉 /speaker_on") + "\n";
  statMsg += "⚡ Charger: " + String(chargerRelayIsOn() ? "🟢 ON" : "⚪ OFF") + String(chargerManualOverride ? " [MANUAL — /chg_auto to release]" : String(chargerRelayIsOn() ? "  👉 /chg_off" : "  👉 /chg_on")) + "\n\n";
  statMsg += "🔋 Battery Status\n";
  statMsg += "Active Source: " + String(activeBatIsUps ? "Main UPS" : "Network Pack") + (sourceOverride != -1 ? " (Manual)\n" : " (Auto)\n");
  statMsg += String(activeBatIsUps ? "⚪" : "🟢") + " Net Pack: " + String(voltNetPack, 1) + "V [" + String(pctNetPack) + "%]" + String(activeBatIsUps ? "" : " ACTIVE") + "\n";
  statMsg += String(activeBatIsUps ? "🟢" : "⚪") + " Main UPS: " + String(voltUpsPack, 1) + "V [" + String(pctUpsPack) + "%]" + String(activeBatIsUps ? " ACTIVE" : "") + "\n\n";
  statMsg += "🖥️ Servers\n";
  statMsg += "💻 PC: " + String(cached_pc_online ? "🟢 Online" : "⚪ Offline  👉 /pc_on") + "\n";
  statMsg += "💾 NAS: " + String(cached_nas_online ? "🟢 Online" : "⚪ Offline  👉 /nas_on") + "\n\n";
  statMsg += "⚙️ System Info\n";
  if (dht_enabled) {
    statMsg += "🌡️ Env: " + String(current_temp, 1) + " C | 💧 Hum: " + String(current_hum, 1) + "%\n";
  }
  statMsg += "🛠️ Maint Mode: " + String(maintenanceMode ? "🟠 ON" : "⚪ OFF") + "\n";
  statMsg += "🗂️ SD Card: " + String(sdStatus ? "🟢 OK" : "🔴 FAIL") + "\n";
  statMsg += "⏱️ Uptime: " + getUptime() + "\n";
  statMsg += "📡 IP: " + WiFi.localIP().toString() + "\n\n";
  statMsg += "━━━━━━━━━━━━━━━━\n";
  statMsg += "Send /help for the full command list.";
  return statMsg;
}

void sendTelegram(const String& msg) {
  if (str_bot_token == "" || str_chat_id == "") return;
  TeleMsg m;
  size_t maxLen = sizeof(m.text) - 1;
  strncpy(m.text, msg.c_str(), maxLen);
  m.text[maxLen] = 0;

  size_t len = strlen(m.text);
  while (len > 0 && (m.text[len-1] & 0xC0) == 0x80) { m.text[--len] = 0; }
  if (len > 0 && (unsigned char)m.text[len-1] >= 0xC0) { m.text[--len] = 0; }
  xQueueSend(teleQueue, &m, 0);
}

void sendTelegramAlert(const String& msg) {
  if (millis() - tele_last_alert < tele_alert_min && tele_last_alert != 0) return;
  tele_last_alert = millis();
  sendTelegram(msg);
}



void processTelegramQueue() {
  static unsigned long teleRetryAt = 0;
  if (millis() < teleRetryAt) return;
  TeleMsg m;
  if (xQueuePeek(teleQueue, &m, 0) != pdTRUE) return;
  if (!checkInternet()) { teleRetryAt = millis() + 2000; return; }

  if (tlsMutex == NULL || xSemaphoreTake(tlsMutex, pdMS_TO_TICKS(100)) != pdTRUE) {
    teleRetryAt = millis() + 500; return;
  }
  HTTPClient http; WiFiClientSecure client; client.setInsecure();
  http.begin(client, "https://api.telegram.org/bot" + str_bot_token + "/sendMessage");
  http.addHeader("Content-Type", "application/json");
  http.setConnectTimeout(4000); http.setTimeout(4000);


  char esc[2200]; size_t ei = 0;
  for (size_t ci = 0; ci < strlen(m.text) && ei < sizeof(esc) - 3; ci++) {
    char c = m.text[ci];
    if      (c == '"')  { esc[ei++] = '\\'; esc[ei++] = '"'; }
    else if (c == '\\') { esc[ei++] = '\\'; esc[ei++] = '\\'; }
    else if (c == '\n') { esc[ei++] = '\\'; esc[ei++] = 'n'; }
    else if (c == '\r') { esc[ei++] = '\\'; esc[ei++] = 'r'; }
    else if (c == '\t') { esc[ei++] = '\\'; esc[ei++] = 't'; }
    else                { esc[ei++] = c; }
  }
  esc[ei] = '\0';
  String payload = "{\"chat_id\":\"" + str_chat_id + "\",\"text\":\"" + String(esc) + "\"}";
  int httpCode = http.POST(payload);
  http.end();
  xSemaphoreGive(tlsMutex);
  if (httpCode == 200) {
    xQueueReceive(teleQueue, &m, 0);
    teleRetryAt = 0;
  } else {
    teleRetryAt = millis() + 2000;
  }
}

bool checkInternet(bool forceProbe) {
  if (WiFi.status() != WL_CONNECTED) return false;
  static bool          lastResult = false;
  static unsigned long lastProbe  = 0;
  unsigned long now = millis();
  if (forceProbe || lastProbe == 0 || (now - lastProbe >= 60000UL)) {
    lastProbe = now;
    esp_task_wdt_reset();
    WiFiClient client;
    lastResult = client.connect("8.8.8.8", 53, 800);
    if (lastResult) client.stop();
    esp_task_wdt_reset();
  }
  return lastResult;
}

bool isDeviceOnline(const char* ip, int port) {
  if (ip == nullptr || ip[0] == '\0' || strcmp(ip, "0.0.0.0") == 0) return false;
  if (wifiMutex == NULL || xSemaphoreTake(wifiMutex, pdMS_TO_TICKS(500)) != pdTRUE) return false;
  WiFiClient c; bool ok = c.connect(ip, port, 250); c.stop();
  xSemaphoreGive(wifiMutex);
  return ok;
}

void checkDevicesOnline() {
  if (millis() - tmr_online_check < dev_check_int) return;
  tmr_online_check = millis();
  bool pcProbe  = en_pc_ping  ? isDeviceOnline(str_pc_ip.c_str(),  port_pc)  : true;
  bool nasProbe = en_nas_ping ? isDeviceOnline(str_nas_ip.c_str(), port_nas) : true;

  if (pcProbe) {
    pcOnlineFailCount = 0;
    if (pcOnlinePassCount < 3) pcOnlinePassCount++;
    if (pcOnlinePassCount >= 1) cached_pc_online = true;
  } else {
    pcOnlinePassCount = 0;
    if (pcOnlineFailCount < 3) pcOnlineFailCount++;
    if (pcOnlineFailCount >= 2) cached_pc_online = false;
  }

  if (nasProbe) {
    nasOnlineFailCount = 0;
    if (nasOnlinePassCount < 3) nasOnlinePassCount++;
    if (nasOnlinePassCount >= 1) cached_nas_online = true;
  } else {
    nasOnlinePassCount = 0;
    if (nasOnlineFailCount < 3) nasOnlineFailCount++;
    if (nasOnlineFailCount >= 2) cached_nas_online = false;
  }

  unsigned long now = millis();
  if ((now - brawn_last_rx) > 15000UL) {
    if (lastBrawnErrCheckMs == 0) {
      lastBrawnErrCheckMs = now;
      lastBrawnErrSnapshot = brawn_uart_errors;
    } else if (!uartMismatchWarned && (now - lastBrawnErrCheckMs) > 10000UL) {
      if (brawn_uart_errors > (lastBrawnErrSnapshot + 20)) {
        uartMismatchWarned = true;
        addLog("⚠️ UART baud mismatch suspected - Brawn is stale while UART errors are rising.");
      }
      lastBrawnErrCheckMs = now;
      lastBrawnErrSnapshot = brawn_uart_errors;
    }
  } else {
    uartMismatchWarned = false;
    lastBrawnErrCheckMs = now;
    lastBrawnErrSnapshot = brawn_uart_errors;
  }
}

void sendWOL(byte* mac) {
  if (wifiMutex != NULL && xSemaphoreTake(wifiMutex, pdMS_TO_TICKS(500)) == pdTRUE) {
    byte p[102]; memset(p, 0xFF, 6);
    for (int i = 1; i <= 16; i++) memcpy(&p[i*6], mac, 6);
    udp.beginPacket("255.255.255.255", 9); udp.write(p, sizeof(p)); udp.endPacket();
    xSemaphoreGive(wifiMutex);
  }
}

void sendTCPOneShot(const char* ip, int port, const char* msg) {
  bool success = false;

  for (int i = 0; i < 5; i++) {
    if (wifiMutex != NULL && xSemaphoreTake(wifiMutex, pdMS_TO_TICKS(1500)) == pdTRUE) {
      WiFiClient c;
      if (c.connect(ip, port, 2000)) {
        c.println(msg);
        c.flush();
        c.stop();
        success = true;
      }
      xSemaphoreGive(wifiMutex);
    }

    if (success) {
      if (i > 0) addLog("✅ TCP Command succeeded on attempt " + String(i + 1));
      break;
    }

    vTaskDelay(pdMS_TO_TICKS(2500));
  }

  if (!success) {
    addLog("🚨 TCP FAILED: could not connect to " + String(ip) + ":" + String(port) + " after 5 attempts");
  }
}

struct TcpOneShotArgs {
  char ip[40];
  int port;
  char msg[16];
};

static void tcpOneShotTask(void* pvParameters) {
  TcpOneShotArgs* args = static_cast<TcpOneShotArgs*>(pvParameters);
  if (args != nullptr) {
    sendTCPOneShot(args->ip, args->port, args->msg);
    free(args);
  }
  vTaskDelete(NULL);
}

static void queueTCPOneShot(const String& ip, int port, const char* msg, const char* taskName) {
  TcpOneShotArgs* args = (TcpOneShotArgs*)malloc(sizeof(TcpOneShotArgs));
  if (args == nullptr) {
    addLog("⚠️ TCP queue failed: out of memory for " + String(msg));
    return;
  }
  strlcpy(args->ip, ip.c_str(), sizeof(args->ip));
  args->port = port;
  strlcpy(args->msg, msg, sizeof(args->msg));
  if (xTaskCreate(tcpOneShotTask, taskName, 4096, args, 1, NULL) != pdPASS) {
    addLog("⚠️ TCP queue failed: could not create task for " + String(msg));
    free(args);
  }
}

void shutdownNAS() { queueTCPOneShot(str_nas_ip, port_nas, "SHUTDOWN", "t_nas"); }
void shutdownPC()  { queueTCPOneShot(str_pc_ip,  port_pc,  "SHUTDOWN", "t_pc_s"); }
void hibernatePC() { queueTCPOneShot(str_pc_ip,  port_pc,  "HIBERNATE", "t_pc_h"); }
void restartPC()   { queueTCPOneShot(str_pc_ip,  port_pc,  "RESTART", "t_pc_r"); }
void sleepPC()     { queueTCPOneShot(str_pc_ip,  port_pc,  "SLEEP", "t_pc_sl"); }
void restartNAS()  { queueTCPOneShot(str_nas_ip, port_nas, "RESTART", "t_nas_r"); }

static void upsRelayTaskOn(void* pvParameters) { controlUpsRelay(true); vTaskDelete(NULL); }
static void upsRelayTaskOff(void* pvParameters) { controlUpsRelay(false); vTaskDelete(NULL); }
static void upsRelayForceOnTask(void* pvParameters) { controlUpsRelayForce(true); vTaskDelete(NULL); }
static void upsRelayForceOffTask(void* pvParameters) { controlUpsRelayForce(false); vTaskDelete(NULL); }

static bool queueUpsRelayAction(bool state, bool force) {
  TaskFunction_t fn = nullptr;
  const char* taskName = nullptr;
  if (force) {
    fn = state ? upsRelayForceOnTask : upsRelayForceOffTask;
    taskName = state ? "UPS_F_ON" : "UPS_F_OFF";
  } else {
    fn = state ? upsRelayTaskOn : upsRelayTaskOff;
    taskName = state ? "UPS_ON" : "UPS_OFF";
  }
  if (xTaskCreate(fn, taskName, 4096, NULL, 1, NULL) != pdPASS) {
    addLog(String("⚠️ UPS queue failed for ") + taskName);
    return false;
  }
  return true;
}

static void quickSceneTask(void* pvParameters) {
  int idx = pvParameters ? *((int*)pvParameters) : -1;
  if (pvParameters) free(pvParameters);
  if (idx >= 0) runQuickScene(idx);
  vTaskDelete(NULL);
}

static bool queueQuickSceneExecution(int idx, const char* taskName) {
  if (idx < 0 || idx >= QUICK_SCENE_COUNT) return false;
  if (sceneRunning) {
    addLog("⚠️ Quick Scene: Launch ignored because another scene is already running.");
    return false;
  }
  int* arg = (int*)malloc(sizeof(int));
  if (arg == nullptr) {
    addLog("⚠️ Quick Scene: Launch failed - out of memory.");
    return false;
  }
  *arg = idx;
  if (xTaskCreate(quickSceneTask, taskName, 6144, arg, 1, NULL) != pdPASS) {
    free(arg);
    addLog("⚠️ Quick Scene: Launch failed - task create error.");
    return false;
  }
  return true;
}

struct ActionTaskArg {
  int action;
};

static void executeActionTask(void* pvParameters) {
  ActionTaskArg* arg = static_cast<ActionTaskArg*>(pvParameters);
  int action = arg ? arg->action : 0;
  if (arg) free(arg);
  executeAction(action);
  vTaskDelete(NULL);
}

static bool queueExecuteAction(int action, const char* taskName) {
  ActionTaskArg* arg = (ActionTaskArg*)malloc(sizeof(ActionTaskArg));
  if (arg == nullptr) {
    addLog("⚠️ Schedule queue failed: out of memory for action " + String(action));
    return false;
  }
  arg->action = action;
  if (xTaskCreate(executeActionTask, taskName, 6144, arg, 1, NULL) != pdPASS) {
    free(arg);
    addLog("⚠️ Schedule queue failed: task create error for action " + String(action));
    return false;
  }
  return true;
}

bool scheduleConditionsPass(const SchedEvent& ev, bool logSkips) {
  if (ev.req_ac && powerLost) {
    if (logSkips) addLog("⚠️ Sched skip: req AC, but mains lost");
    return false;
  }
  if (ev.cond_ac == 1 && powerLost) {
    if (logSkips) addLog("⚠️ Sched skip: cond AC=ON, mains lost");
    return false;
  }
  if (ev.cond_ac == 2 && !powerLost) {
    if (logSkips) addLog("⚠️ Sched skip: cond AC=OFF, mains present");
    return false;
  }
  if (ev.cond_pc == 1 && !cached_pc_online) {
    if (logSkips) addLog("⚠️ Sched skip: cond PC=online, PC offline");
    return false;
  }
  if (ev.cond_pc == 2 && cached_pc_online) {
    if (logSkips) addLog("⚠️ Sched skip: cond PC=offline, PC online");
    return false;
  }
  if (ev.cond_nas == 1 && !cached_nas_online) {
    if (logSkips) addLog("⚠️ Sched skip: cond NAS=online, NAS offline");
    return false;
  }
  if (ev.cond_nas == 2 && cached_nas_online) {
    if (logSkips) addLog("⚠️ Sched skip: cond NAS=offline, NAS online");
    return false;
  }
  if (ev.cond_ups == 1 && !brawn_ups_mains) {
    if (logSkips) addLog("⚠️ Sched skip: cond UPS=ON, relay off");
    return false;
  }
  if (ev.cond_ups == 2 && brawn_ups_mains) {
    if (logSkips) addLog("⚠️ Sched skip: cond UPS=OFF, relay on");
    return false;
  }
  if (ev.cond_p110 == 1 && !brawn_p110) {
    if (logSkips) addLog("⚠️ Sched skip: cond P110=ON, no mains on plug");
    return false;
  }
  if (ev.cond_p110 == 2 && brawn_p110) {
    if (logSkips) addLog("⚠️ Sched skip: cond P110=OFF, mains present on plug");
    return false;
  }
  return true;
}

const char* actionName(int a) {
  switch(a) {
    case 1:  return "NAS: Wake (WOL)";
    case 2:  return "NAS: Shutdown";
    case 3:  return "NAS: Restart";
    case 4:  return "NAS: Wake + Ensure UPS ON";
    case 6:  return "NAS: Force Unlock";
    case 10: return "PC: Wake (WOL)";
    case 11: return "PC: Shutdown";
    case 12: return "PC: Hibernate";
    case 13: return "PC: Restart";
    case 14: return "PC: Sleep";
    case 20: return "UPS: Relay ON (Graceful)";
    case 21: return "UPS: Relay OFF (Graceful)";
    case 22: return "UPS: Relay Force ON";
    case 23: return "UPS: Relay Force OFF";
    case 30: return "Battery: AUTO Mode";
    case 31: return "Battery: Force Network Pack";
    case 32: return "Battery: Force Main UPS";
    case 33: return "Battery: Reset Li Depleted";
    case 40: return "Speaker: ON";
    case 41: return "Speaker: OFF";
    case 42: return "Speaker: Toggle";
    case 50: return "System: ESP Reboot";
    case 51: return "System: Telegram Status";
    case 52: return "System: Clear Emergency";
    case 53: return "System: Maintenance ON";
    case 54: return "System: Maintenance OFF";
    case 55: return "System: Trigger Emergency";
    case 56: return "System: Maintenance Toggle";
    case 60: return "Charger: ON";
    case 61: return "Charger: OFF";
    case 62: return "Charger: AUTO (release override)";
    case 70: return "Mains Plug: ON (Sinric)";
    case 71: return "Mains Plug: OFF (Sinric)";
    case 90: return "Macro: Start Workspace";
    case 91: return "Macro: Recover Chain";
    case 92: return "Macro: Quiet Night";
    default: return "UNKNOWN";
  }
}

void executeAction(int action) {
  switch(action) {


    case 1:  sendWOL(NAS_MAC);                 sendTelegram("🗄️ Sched: NAS Wake (WOL)");        addLog("🗄️ Schedule: NAS WOL"); break;
    case 2:  shutdownNAS();                    sendTelegram("🗄️ Sched: NAS Shutdown");           addLog("🗄️ Schedule: NAS Shutdown"); break;
    case 3:  restartNAS();                     sendTelegram("🗄️ Sched: NAS Restart");            addLog("🗄️ Schedule: NAS Restart"); break;
    case 4:  startBootSequence("NAS_SOFT_ON"); sendTelegram("🗄️ Sched: NAS Wake + Ensure UPS"); addLog("🗄️ Schedule: NAS Boot Seq (UPS ensured)"); break;
    case 6:  forceUnlock = true;               sendTelegram("🔓 Sched: NAS Force Unlock");       addLog("🔓 Schedule: NAS Force Unlock"); break;


    case 10: sendWOL(PC_MAC);                  sendTelegram("💻 Sched: PC Wake (WOL)");          addLog("💻 Schedule: PC WOL"); break;
    case 11: shutdownPC();                     sendTelegram("💻 Sched: PC Shutdown");            addLog("💻 Schedule: PC Shutdown"); break;
    case 12: hibernatePC();                    sendTelegram("💻 Sched: PC Hibernate");           addLog("💻 Schedule: PC Hibernate"); break;
    case 13: restartPC();                      sendTelegram("💻 Sched: PC Restart");             addLog("💻 Schedule: PC Restart"); break;
    case 14: sleepPC();                        sendTelegram("💻 Sched: PC Sleep");               addLog("💻 Schedule: PC Sleep"); break;


    case 20: queueUpsRelayAction(true, false);  sendTelegram("⚡ Sched: UPS Relay ON");           addLog("⚡ Schedule: UPS Relay ON"); break;
    case 21: queueUpsRelayAction(false, false); sendTelegram("🛑 Sched: UPS Relay OFF");          addLog("🛑 Schedule: UPS Relay OFF"); break;
    case 22: queueUpsRelayAction(true, true);   sendTelegram("⚡ Sched: UPS Force ON");           addLog("⚡ Schedule: UPS Relay Force ON"); break;
    case 23: queueUpsRelayAction(false, true);  sendTelegram("🛑 Sched: UPS Force OFF");          addLog("🛑 Schedule: UPS Relay Force OFF"); break;


    case 30: sourceOverride = -1; upsDepleted = false; switchReason = "Auto (Sched)"; sendTelegram("🔋 Sched: Battery AUTO");        addLog("🔋 Schedule: Battery AUTO"); break;
    case 31: sourceOverride = 0;  switchReason = "Manual: Network Pack (Sched)";     sendTelegram("🔋 Sched: Force Network Pack");   addLog("🔋 Schedule: Force Network Pack"); break;
    case 32: sourceOverride = 1;  upsDepleted = false;  switchReason = "Manual: Main UPS (Sched)";         sendTelegram("🔋 Sched: Force Main UPS");       addLog("🔋 Schedule: Force Main UPS"); break;
    case 33: upsDepleted = false;               sendTelegram("✅ Sched: Li Depleted reset");      addLog("✅ Schedule: Li Depleted Reset"); break;


    case 40: setSpeaker(true);                 sendTelegram("🔊 Sched: Speaker ON");             addLog("🔊 Schedule: Speaker ON"); break;
    case 41: setSpeaker(false);                sendTelegram("🔇 Sched: Speaker OFF");            addLog("🔇 Schedule: Speaker OFF"); break;
    case 42: setSpeaker(!speakerRelayIsOn());  sendTelegram("🔊 Sched: Speaker Toggle");         addLog("🔊 Schedule: Speaker Toggle"); break;


    case 60: chargerManualOverride = true;  setCharger(true);  sendTelegram("🔋 Sched: Charger ON");  addLog("🔋 Schedule: Charger ON"); break;
    case 61: chargerManualOverride = true;  setCharger(false); sendTelegram("🛑 Sched: Charger OFF"); addLog("🛑 Schedule: Charger OFF"); break;
    case 62: chargerManualOverride = false; sendTelegram("🔄 Sched: Charger AUTO"); addLog("🔄 Schedule: Charger returned to AUTO."); break;


    case 70: if (shouldQueueSinricMainsOn()) { sinric_pending_mains_on = 1; sendTelegram("🔌 P110 Sched: Mains Plug ON"); addLog("🔌 Schedule: Mains ON (Sinric Power On ID)"); } else if (brawn_p110) { sendTelegram("✅ P110 Sched: Mains Plug already ON"); addLog("✅ Schedule: Mains ON skipped - P110 already ON."); } else if (!brawn_ac_mains) { sendTelegram("⚠️ Sched: AC mains is OFF - P110 ON skipped"); addLog("⚠️ Schedule: Mains ON skipped - AC mains is OFF."); } else { sendTelegram("⚠️ Sched: Sinric mains device not configured"); addLog("⚠️ Schedule: Mains ON skipped - Sinric mains device not configured."); } break;
    case 71: if (shouldQueueSinricMainsOff()) { sinric_pending_mains_off = 1; sendTelegram("🔌 Sched: Mains Plug OFF"); addLog("🔌 Schedule: Mains OFF (Sinric Power Off ID)"); } else { sendTelegram("⚠️ Sched: Sinric mains-off device not configured"); addLog("⚠️ Schedule: Mains OFF skipped - Sinric power-off device not configured."); } break;


    case 90: startMultiBootSequence(true, true, "Macro: Workspace Start");
             sendTelegram("🚀 Quick Scene: Workspace start triggered"); addLog("🚀 Schedule: Macro Workspace Start"); break;
    case 91: if (shouldQueueSinricMainsOn()) sinric_pending_mains_on = 1;
             controlUpsRelay(true);
             sendTelegram("🔄 Quick Scene: Power chain recovery triggered"); addLog("🔄 Schedule: Macro Recover Chain"); break;
    case 92: setSpeaker(false);
             if (cached_pc_online) hibernatePC();
             if (cached_nas_online) shutdownNAS();
             sendTelegram("🌙 Quick Scene: Quiet night routine started"); addLog("🌙 Schedule: Macro Quiet Night"); break;


    case 50: sendTelegram("🔄 Sched: ESP Reboot"); addLog("🔄 Schedule: System Reboot"); smartWait(3000); ESP.restart(); break;
    case 51: { sendTelegram(buildTelegramMiniStatusMessage()); addLog("📡 Schedule: Status Telegram sent"); break; }
    case 52: emergencyActive = false;          addLog("✅ Schedule: Emergency cleared"); break;
    case 53: maintenanceMode = true;           addLog("🛠️ Schedule: Maintenance ON"); break;
    case 54: maintenanceMode = false;          addLog("🛠️ Schedule: Maintenance OFF"); break;
    case 55: emergencyActive = true; powerLostTime = millis();
             sendTelegram("🚨 Sched: Emergency triggered"); addLog("🚨 Schedule: Emergency triggered"); break;
    case 56: maintenanceMode = !maintenanceMode;
             sendTelegram("Sched: Maintenance " + String(maintenanceMode?"ON":"OFF")); addLog("🛠️ Schedule: Maintenance Toggle"); break;

    default: addLog("⚠️ Schedule: Unknown action " + String(action)); break;
  }
}

void checkTelegramUpdates() {
  if (millis() - lastTelegramCheck < tele_poll) return;
  lastTelegramCheck = millis();
  if (WiFi.status() != WL_CONNECTED) return;
  if (millis() - lastTelegramAttempt < 1500 && lastTelegramAttempt != 0) return;
  if (!checkInternet()) { lastTelegramAttempt = millis(); return; }

  if (tlsMutex == NULL || xSemaphoreTake(tlsMutex, pdMS_TO_TICKS(200)) != pdTRUE) {
    lastTelegramAttempt = millis(); return;
  }
  HTTPClient http; WiFiClientSecure client; client.setInsecure();


  String url;


  url.reserve(128);


  unsigned long longPollSec = tele_poll >= 8000 ? min(8UL, tele_poll / 1000UL) : 0UL;
  url = "https://api.telegram.org/bot" + str_bot_token + "/getUpdates?offset=" + String(lastUpdateId+1) + "&limit=3";
  if (longPollSec > 0) url += "&timeout=" + String(longPollSec);

  unsigned long httpTimeout = max(tele_to, (longPollSec > 0 ? (longPollSec * 1000UL + 2000UL) : tele_to));
  http.begin(client, url); http.setConnectTimeout(tele_to); http.setTimeout(httpTimeout);

  if (http.GET() == 200) {
      lastTelegramAttempt = 0;
      JsonDocument doc;

      if (!deserializeJson(doc, http.getStream())) {
      JsonArray result = doc["result"];
      for (JsonObject update : result) {
        lastUpdateId = update["update_id"] | lastUpdateId;
        if (update.containsKey("message")) {
          String chat_id = update["message"]["chat"]["id"].as<String>();
          String text    = update["message"]["text"].as<String>();
          if (chat_id == str_chat_id) {
            if (text == "/status") {
              sendTelegram(buildTelegramStatusMessage());
            }

            else if (text == "/pc_on")          { xTaskCreate([](void*){ startBootSequence("PC_SOFT_ON"); vTaskDelete(NULL); }, "TG_PC_ON", 6144, NULL, 1, NULL); sendTelegram("✅ PC boot triggered"); }
            else if (text == "/pc_off")         { shutdownPC();                      sendTelegram("🛑 PC soft shutdown sent"); }
            else if (text == "/pc_hibernate")   { hibernatePC();                     sendTelegram("🌙 PC hibernate command sent"); }
            else if (text == "/pc_restart")     { restartPC();                       sendTelegram("🔄 PC restart command sent"); }
            else if (text == "/pc_sleep")       { sleepPC();                         sendTelegram("💤 PC sleep command sent"); }

            else if (text == "/nas_on")         { xTaskCreate([](void*){ startBootSequence("NAS_SOFT_ON"); vTaskDelete(NULL); }, "TG_NAS_ON", 6144, NULL, 1, NULL); sendTelegram("✅ NAS boot triggered"); }
            else if (text == "/nas_off")        { shutdownNAS();                     sendTelegram("🛑 NAS soft shutdown sent"); }
            else if (text == "/nas_restart")    { restartNAS();                      sendTelegram("🔄 NAS restart command sent"); }
            else if (text == "/nas_unlock")     { forceUnlock = true;                sendTelegram("🔓 NAS unlock triggered"); }

            else if (text == "/ups_on")         { queueUpsRelayAction(true, false);  sendTelegram("⚡ UPS relay ON requested"); }
            else if (text == "/ups_off")        { queueUpsRelayAction(false, false); sendTelegram("⚡ UPS relay graceful OFF requested"); }
            else if (text == "/force_off_ups")  { queueUpsRelayAction(false, true);  sendTelegram("🚨 UPS force OFF requested"); }

            else if (text == "/mains_on")       { if (shouldQueueSinricMainsOn()) { sinric_pending_mains_on = 1; sendTelegram("🔌 P110 mains ON queued through Sinric"); addLog("Telegram: P110 Mains ON via Sinric"); } else if (brawn_p110) { sendTelegram("ℹ️ P110 mains already ON"); addLog("Telegram: P110 Mains ON skipped - already ON."); } else if (!brawn_ac_mains) { sendTelegram("⚠️ AC mains is OFF - P110 ON skipped"); addLog("Telegram: P110 Mains ON skipped - AC mains is OFF."); } else { sendTelegram("⚠️ P110 mains device is not configured"); addLog("Telegram: P110 Mains ON skipped - Sinric mains device not configured."); } }
            else if (text == "/mains_off")      { if (shouldQueueSinricMainsOff()) { sinric_pending_mains_off = 1; sendTelegram("🔌 P110 mains OFF queued through Sinric"); addLog("Telegram: P110 Mains OFF via Power Off ID"); } else { sendTelegram("⚠️ P110 mains-off device is not configured"); addLog("Telegram: P110 Mains OFF skipped - power-off device not configured."); } }

            else if (text == "/bat_auto")       { sourceOverride = -1; upsDepleted = false; switchReason = "Auto (Telegram)"; sendTelegram("🔄 Battery source set to AUTO"); }
            else if (text == "/bat_net")         { sourceOverride = 0;  switchReason = "Manual: Network Pack (Telegram)"; sendTelegram("🔋 Battery source forced to Network Pack"); }
            else if (text == "/bat_ups")         { sourceOverride = 1;  switchReason = "Manual: Main UPS (Telegram)";    sendTelegram("🔋 Battery source forced to Main UPS"); }

            else if (text == "/speaker_on")     { setSpeaker(true);                  sendTelegram("🔊 Speaker ON"); }
            else if (text == "/speaker_off")    { setSpeaker(false);                 sendTelegram("🔇 Speaker OFF"); }
            else if (text == "/speaker_toggle") { bool nextSpeakerState = !speakerRelayIsOn(); setSpeaker(nextSpeakerState); sendTelegram(nextSpeakerState ? "🔊 Speaker ON" : "🔇 Speaker OFF"); }

            else if (text == "/chg_on")         { chargerManualOverride = true;  setCharger(true);  sendTelegram("🔋 Charger ON (manual override)"); }
            else if (text == "/chg_off")        { chargerManualOverride = true;  setCharger(false); sendTelegram("🛑 Charger OFF (manual override)"); }
            else if (text == "/chg_auto")       { chargerManualOverride = false; addLog("🔄 Charger: returned to AUTO mode (Telegram)."); sendTelegram("Charger returned to AUTO mode"); }
            else if (text == "/start_workspace" || text == "/scene1") {
              if (queueQuickSceneExecution(0, "TG_SCN1")) sendTelegram("🎬 Start Workspace scene launched");
              else sendTelegram(sceneRunning ? "⏳ Another scene is already running" : "⚠️ Could not launch Start Workspace");
            }
            else if (text == "/recover_chain" || text == "/scene2") {
              if (queueQuickSceneExecution(1, "TG_SCN2")) sendTelegram("🎬 Recover Chain scene launched");
              else sendTelegram(sceneRunning ? "⏳ Another scene is already running" : "⚠️ Could not launch Recover Chain");
            }
            else if (text == "/quiet_night" || text == "/scene3") {
              if (queueQuickSceneExecution(2, "TG_SCN3")) sendTelegram("🎬 Quiet Night scene launched");
              else sendTelegram(sceneRunning ? "⏳ Another scene is already running" : "⚠️ Could not launch Quiet Night");
            }

            else if (text == "/toggle_mode")    { maintenanceMode = !maintenanceMode; sendTelegram("🛠️ Maintenance mode: " + String(maintenanceMode ? "ON" : "OFF")); }
            else if (text == "/clear_emergency"){ emergencyActive = false;           sendTelegram("✅ Emergency flag cleared"); }
            else if (text == "/reboot")         { sendTelegram("♻️ Rebooting ESP32..."); xTaskCreate([](void*){ vTaskDelay(pdMS_TO_TICKS(1000)); ESP.restart(); vTaskDelete(NULL); }, "TG_REBOOT", 2048, NULL, 1, NULL); }
            else if (text == "/abort_scene")    { sceneAbortRequested = true; sendTelegram("🛑 Scene abort requested"); }
            else if (text == "/emergency_shutdown") {
              shutdownPC(); shutdownNAS(); emergencyActive = true; powerLostTime = millis();
              allDevicesOfflineStart = 0; waitingForUpsCutoff = false; upsCutoffDone = false;
              sendTelegram("🚨 Emergency shutdown initiated - all devices signalled to shut down");
            }
            else if (text == "/help") {
              sendTelegram(buildTelegramHelpMessage());
            }
            else { sendTelegram("❓ Unknown command. Send /help for the full list."); }
          }
        }
      }
    }
  } else { lastTelegramAttempt = millis(); }
  http.end();
  xSemaphoreGive(tlsMutex);
}

void saveScheduler() { saveSchedSD(); }
void loadScheduler() { loadSchedSD(); }

void saveDatasets() {
  String dsString = "";
  for (int i = 0; i < 10; i++) { if (secureDatasets[i].length() > 0) { if (dsString.length() > 0) dsString += ","; dsString += secureDatasets[i]; } }
  preferences.begin("config", false); preferences.putString("datasets", dsString); preferences.end();
}

String fetchPartB() {
  if (WiFi.status() != WL_CONNECTED || !checkInternet(true)) {
    addLog("⚠️ Security: No internet for fetchPartB.");
    return "";
  }
  if (tlsMutex == NULL || xSemaphoreTake(tlsMutex, pdMS_TO_TICKS(5000)) != pdTRUE) {
    addLog("⚠️ Security: Could not acquire TLS mutex for CF fetch.");
    return "";
  }
  WiFiClientSecure client;
  client.setInsecure();
  HTTPClient http;
  http.begin(client, CF_WORKER_URL);
  http.addHeader("x-api-key", CF_ESP_SECRET);
  http.addHeader("Content-Type", "application/json");
  http.setConnectTimeout(3000);
  http.setTimeout(3000);

  int httpCode = http.POST("");

  String partB = "";
  if (httpCode == 200) {
    JsonDocument doc;
    if (!deserializeJson(doc, http.getStream()) && doc["authorized"] == true) {
      partB = doc["part_b"].as<String>();
    } else {
      addLog("🛡️ Security: CF denied - authorized=false or parse fail");
    }
  } else {
    addLog("⚠️ Security: CF HTTP Error " + String(httpCode));
  }
  http.end();
  xSemaphoreGive(tlsMutex);
  return partB;
}

void unlockDatasets(String finalHashPassphrase) {

  // ── Wait for NAS port 443 to become reachable (up to 3 min) ──────────────
  int retries = 0;
  while (retries < 36) {
    esp_task_wdt_reset();
    WiFiClient probe;
    bool reachable = probe.connect(str_nas_ip.c_str(), 443, 3000);
    probe.stop();
    if (reachable) {
      addLog("✅ Security: NAS API ready (" + String(retries * 5) + "s).");
      break;
    }
    vTaskDelay(pdMS_TO_TICKS(5000));
    retries++;
  }
  if (retries >= 36) {
    addLog("⚠️ Security: NAS API never became reachable. Aborting unlock.");
    sendTelegram("⚠️ Security: NAS unreachable after 3 min - unlock aborted.");
    return;
  }
  vTaskDelay(pdMS_TO_TICKS(3000));

  // ── Unlock each dataset via TrueNAS REST API v2.0 ────────────────────────
  // (Replaces ArduinoWebsockets approach — WSS upgrade unreliable on ESP-IDF)
  for (int i = 0; i < 10; i++) {
    esp_task_wdt_reset();
    if (secureDatasets[i].length() == 0) continue;

    vTaskDelay(pdMS_TO_TICKS(200));

    if (tlsMutex == NULL || xSemaphoreTake(tlsMutex, pdMS_TO_TICKS(8000)) != pdTRUE) {
      addLog("⚠️ Security: TLS mutex timeout for " + secureDatasets[i]);
      continue;
    }

    // Build JSON body: { "id": "<dataset>", "options": { "recursive": true,
    //   "toggle_attachments": true, "datasets": [{"name":"<ds>","passphrase":"<key>"}] } }
    JsonDocument rpcDoc;
    rpcDoc["id"] = secureDatasets[i];
    JsonObject opts    = rpcDoc["options"].to<JsonObject>();
    opts["recursive"]           = true;
    opts["toggle_attachments"]  = true;
    JsonArray  dsArr   = opts["datasets"].to<JsonArray>();
    JsonObject dsEntry = dsArr.add<JsonObject>();
    dsEntry["name"]       = secureDatasets[i];
    dsEntry["passphrase"] = finalHashPassphrase;
    String body;
    serializeJson(rpcDoc, body);

    WiFiClientSecure client;
    client.setInsecure();
    HTTPClient http;
    String url = "https://" + str_nas_ip + "/api/v2.0/pool/dataset/unlock";
    http.begin(client, url);
    http.addHeader("Authorization", "Bearer " + NAS_API_KEY);
    http.addHeader("Content-Type",  "application/json");
    http.setConnectTimeout(8000);
    http.setTimeout(20000);   // unlock can take a few seconds server-side

    int code = http.POST(body);
    String resp = http.getString();
    http.end();
    xSemaphoreGive(tlsMutex);

    if (code == 200 || code == 202) {
      // Response contains {"result": true/false, ...}
      JsonDocument resDoc;
      bool unlockOk = false;
      if (!deserializeJson(resDoc, resp)) {
        // SCALE returns a job object on 200; treat any non-error 200 as success
        unlockOk = (resDoc["error"].isNull());
      }
      if (unlockOk) {
        addLog("✅ Security: Unlock triggered for '" + secureDatasets[i] + "'");
      } else {
        String errSnip = resp.substring(0, 120);
        addLog("⚠️ Security: Unlock error for '" + secureDatasets[i] + "': " + errSnip);
      }
    } else if (code == 409) {
      // 409 = dataset already unlocked — treat as success
      addLog("✅ Security: '" + secureDatasets[i] + "' already unlocked (409).");
    } else {
      addLog("⚠️ Security: REST " + String(code) + " for '" + secureDatasets[i] + "': " + resp.substring(0, 100));
    }

    vTaskDelay(pdMS_TO_TICKS(2000));
  }

  sendTelegram("✅ Security: Dataset unlock sequence finished.");
}

void NetworkLoop(void * pvParameters) {



  vTaskDelay(pdMS_TO_TICKS(5000));
  esp_task_wdt_add(NULL);
  esp_task_wdt_reset();
  static unsigned long lastNtpCheck = 0;

  while (true) {
    esp_task_wdt_reset();
    if (WiFi.status() == WL_CONNECTED) {
      if (millis() - lastNtpCheck > 300000) {
        lastNtpCheck = millis();
        if (!isTimeSynced) {
          struct tm t;
          getLocalTime(&t, 200);
        }
      }
      esp_task_wdt_reset();
      if (forceUnlock) {
        forceUnlock = false;
        addLog("🛡️ Security: Retrieving split-key...");
        String partB = fetchPartB();
        esp_task_wdt_reset();
        if (partB.length() > 0) {
          partB.trim();
        String rawCombined = PART_A_HASH + partB;
        String masterKeyHash = getSHA256(rawCombined);
        masterKeyHash.trim();
        vTaskDelay(pdMS_TO_TICKS(500));
        esp_task_wdt_reset();
        unlockDatasets(masterKeyHash);
          esp_task_wdt_reset();
        } else {
          addLog("⚠️ Security: Could not retrieve Cloud Key.");
        }
      }
      esp_task_wdt_reset();
      processTelegramQueue();
      esp_task_wdt_reset();
      checkTelegramUpdates();
      esp_task_wdt_reset();
      checkDevicesOnline();
      esp_task_wdt_reset();
    } else { vTaskDelay(pdMS_TO_TICKS(1000)); }
    vTaskDelay(pdMS_TO_TICKS(5));
  }
}

String formatBytes(size_t bytes) {
  if (bytes < 1024)              return String(bytes) + " B";
  else if (bytes < 1024*1024)    return String(bytes/1024.0, 1) + " KB";
  else                           return String(bytes/(1024.0*1024.0), 2) + " MB";
}

String formatMsToHm(String msStr) {
  unsigned long ms = (unsigned long)msStr.toInt();
  unsigned long h = (ms / 1000) / 3600;
  unsigned long m = ((ms / 1000) % 3600) / 60;
  char b[16]; sprintf(b, "%luh %02lum", h, m); return String(b);
}

void streamSdFilesHtml() {

  if (logMutex != NULL && xSemaphoreTake(logMutex, pdMS_TO_TICKS(2000)) != pdTRUE) {
    server.sendContent("<p style='color:rgb(var(--c-wrn-base))'>System busy reading SD. Try again.</p>");
    return;
  }

  File root = SD.open("/");

  if (!root || !root.isDirectory()) {
    server.sendContent("<p style='color:rgb(var(--c-dng-base))'>Failed to open SD card.</p>");
    if (root) root.close();
    xSemaphoreGive(logMutex);
    return;
  }

  File file = root.openNextFile();
  bool found = false;

  while (file) {
    if (!file.isDirectory()) {
      found = true;
      String fName = String(file.name());
      if (fName.startsWith("/")) fName = fName.substring(1);

      char dateBuf[64]; strcpy(dateBuf, "Unknown");
      time_t lw = file.getLastWrite();
      if (lw > 0) {
        struct tm* tmstruct = localtime(&lw);
        if (tmstruct && tmstruct->tm_year > 100)
          sprintf(dateBuf, "%04d-%02d-%02d %02d:%02d", tmstruct->tm_year+1900, tmstruct->tm_mon+1, tmstruct->tm_mday, tmstruct->tm_hour, tmstruct->tm_min);
      }

      String row = "<div class='file-item'><div><div class='file-name'>" + fName + "</div><div class='file-meta'>" + formatBytes(file.size()) + " &bull; " + String(dateBuf) + "</div></div>";
      row += "<a href='/download?file=/" + fName + "' class='action-btn btn-soft-inf' style='width:auto;padding:8px 14px;min-height:0;font-size:11px'>DL</a></div>";
      server.sendContent(row);
    }
    file.close();
    file = root.openNextFile();
    esp_task_wdt_reset(); yield();
  }
  root.close();

  xSemaphoreGive(logMutex);

  if (!found) server.sendContent("<p style='color:var(--text-muted);text-align:center;padding:20px'>No files on SD card.</p>");
}

// ── helper: emit paginator JS (shared by all three tabs) ──────────────────
static void emitHistoryPagerScript() {
  server.sendContent(R"RAW(
<script>
(function(){
var PG=8;
var state={D:{pg:0,rows:[]},O:{pg:0,rows:[]},B:{pg:0,rows:[]}};
function renderTab(key){
  var s=state[key];
  var slice=s.rows.slice(s.pg*PG,(s.pg+1)*PG);
  var total=s.rows.length;
  var tbody=document.getElementById('hbody-'+key);
  if(!tbody)return;
  tbody.innerHTML=slice.join('');
  var info=document.getElementById('hpg-info-'+key);
  if(info) info.textContent='Showing '+(s.pg*PG+1)+'–'+Math.min((s.pg+1)*PG,total)+' of '+total;
  var pp=document.getElementById('hpg-prev-'+key);
  var pn=document.getElementById('hpg-next-'+key);
  if(pp){pp.disabled=(s.pg===0);}
  if(pn){pn.disabled=((s.pg+1)*PG>=total);}
}
function prevPage(key){if(state[key].pg>0){state[key].pg--;renderTab(key);}}
function nextPage(key){if((state[key].pg+1)*PG<state[key].rows.length){state[key].pg++;renderTab(key);}}
function switchHistTab(name,el){
  ['D','O','B'].forEach(function(t){
    var tab=document.getElementById('htab-'+t);
    if(tab) tab.style.display=(t===name?'':'none');
  });
  document.querySelectorAll('.hist-tab').forEach(function(t){t.classList.remove('active');});
  el.classList.add('active');
}
window.prevPage=prevPage; window.nextPage=nextPage; window.switchHistTab=switchHistTab;
// collect rows from hidden sources
['D','O','B'].forEach(function(key){
  var src=document.getElementById('hrows-'+key);
  if(!src)return;
  var rows=[];
  src.querySelectorAll('tr[data-row]').forEach(function(tr){rows.push(tr.outerHTML);});
  state[key].rows=rows;
  renderTab(key);
});
})();
</script>
)RAW");
}

void streamHistoryTableHtml() {
  // emit hidden source rows — JS will paginate them
  server.sendContent("<div id='hrows-D' style='display:none'><table>");
  if (logMutex != NULL && xSemaphoreTake(logMutex, pdMS_TO_TICKS(2000)) == pdTRUE) {
    if (SD.exists("/history.csv")) {
      File f = SD.open("/history.csv", FILE_READ);
      if (f) {
        while (f.available()) {
          String line = f.readStringUntil('\n'); line.trim();
          if (!line.length()) continue;
          int c1=line.indexOf(','),c2=line.indexOf(',',c1+1),c3=line.indexOf(',',c2+1);
          int c4=line.indexOf(',',c3+1),c5=line.indexOf(',',c4+1);
          if (c5 == -1) continue;
          String date  = line.substring(0,c1);
          String outs  = line.substring(c1+1,c2);
          String bat   = formatMsToHm(line.substring(c2+1,c3));
          String pcUp  = formatMsToHm(line.substring(c3+1,c4));
          String nasUp = formatMsToHm(line.substring(c4+1,c5));
          String upsUp = formatMsToHm(line.substring(c5+1));
          int outN = outs.toInt();
          String outCls = (outN > 1) ? "hist-tag hist-dng" : (outN == 1 ? "hist-tag hist-wrn" : "hist-tag hist-ok");
          server.sendContent(
            "<tr data-row='1'><td class='hist-dt'>" + date + "</td>"
            "<td><span class='" + outCls + "'>" + outs + "</span></td>"
            "<td>" + bat + "</td><td>" + pcUp + "</td><td>" + nasUp + "</td><td>" + upsUp + "</td></tr>"
          );
          yield(); esp_task_wdt_reset();
        }
        f.close();
      }
    }
    xSemaphoreGive(logMutex);
  }
  server.sendContent("</table></div>");
}

void streamOutageTimelineHtml() {
  server.sendContent("<div id='hrows-O' style='display:none'><table>");
  if (logMutex != NULL && xSemaphoreTake(logMutex, pdMS_TO_TICKS(2000)) == pdTRUE) {
    if (SD.exists("/outages.jsonl")) {
      File f = SD.open("/outages.jsonl", FILE_READ);
      if (f) {
        while (f.available()) {
          String line = f.readStringUntil('\n'); line.trim();
          if (!line.length()) continue;
          JsonDocument doc;
          if (deserializeJson(doc, line)) continue;
          time_t ts = (time_t)(unsigned long)(doc["start_epoch"] | 0UL);
          char tbuf[22] = "--";
          struct tm tmv;
          if (ts > 0 && localtime_r(&ts, &tmv))
            snprintf(tbuf, sizeof(tbuf), "%02d/%02d %02d:%02d", tmv.tm_mday, tmv.tm_mon+1, tmv.tm_hour, tmv.tm_min);
          unsigned long durS = (unsigned long)(doc["duration_s"] | 0UL);
          String durStr = (durS >= 3600)
            ? (String(durS/3600) + "h " + String((durS%3600)/60) + "m")
            : (String(durS/60) + "m");
          bool nas = (bool)(doc["nas_shutdown_sent"] | false);
          bool pc  = (bool)(doc["pc_shutdown_sent"]  | false);
          bool cut = (bool)(doc["cutoff_triggered"]  | false);
          float mNet = (float)(doc["min_voltage_net"] | 0.0f);
          float mUps = (float)(doc["min_voltage_ups"] | 0.0f);
          server.sendContent(
            "<tr data-row='1'>"
            "<td class='hist-dt'>" + String(tbuf) + "</td>"
            "<td><span class='hist-tag hist-inf'>" + durStr + "</span></td>"
            "<td><span class='hist-tag " + String(nas?"hist-wrn":"hist-ok") + "'>" + String(nas?"Sent":"-") + "</span></td>"
            "<td><span class='hist-tag " + String(pc?"hist-wrn":"hist-ok") + "'>" + String(pc?"Sent":"-") + "</span></td>"
            "<td><span class='hist-tag " + String(cut?"hist-dng":"hist-ok") + "'>" + String(cut?"Yes":"No") + "</span></td>"
            "<td class='hist-volt'>" + String(mNet,2) + "V</td>"
            "<td class='hist-volt'>" + String(mUps,2) + "V</td>"
            "</tr>"
          );
          yield(); esp_task_wdt_reset();
        }
        f.close();
      }
    }
    xSemaphoreGive(logMutex);
  }
  server.sendContent("</table></div>");
}

void streamBatteryHealthHtml() {
  const float NET_REF = 14.2f, UPS_REF = 13.7f, PACK_MIN = 12.2f;
  struct BHRow {
    unsigned long epoch, durS;
    float mNet, mUps;
    bool upsOn;
    char load[20];
  };
  const int MAX_BH = 200;
  static BHRow rows[MAX_BH];
  int count = 0;

  if (logMutex != NULL && xSemaphoreTake(logMutex, pdMS_TO_TICKS(3000)) == pdTRUE) {
    if (SD.exists("/outages.jsonl")) {
      File f = SD.open("/outages.jsonl", FILE_READ);
      if (f) {
        while (f.available() && count < MAX_BH) {
          String line = f.readStringUntil('\n'); line.trim();
          if (!line.length()) continue;
          JsonDocument doc;
          if (deserializeJson(doc, line)) continue;
          rows[count].epoch = (unsigned long)(doc["start_epoch"] | 0UL);
          rows[count].durS  = (unsigned long)(doc["duration_s"]  | 0UL);
          rows[count].mNet  = (float)(doc["min_voltage_net"] | 0.0f);
          rows[count].mUps  = (float)(doc["min_voltage_ups"] | 0.0f);
          rows[count].upsOn = (bool)(doc["ups_was_on"] | false);
          bool nasS = (bool)(doc["nas_shutdown_sent"] | false);
          bool pcS  = (bool)(doc["pc_shutdown_sent"]  | false);
          if (rows[count].upsOn) {
            if (pcS && nasS)      strncpy(rows[count].load, "PC + NAS",    19);
            else if (pcS)         strncpy(rows[count].load, "PC only",     19);
            else if (nasS)        strncpy(rows[count].load, "NAS only",    19);
            else                  strncpy(rows[count].load, "Router only", 19);
          } else { rows[count].load[0] = '\0'; }
          count++;
          yield(); esp_task_wdt_reset();
        }
        f.close();
      }
    }
    xSemaphoreGive(logMutex);
  }

  for (int i = count - 1; i >= 0; i--) {
    BHRow& r = rows[i];
    time_t ts = (time_t)r.epoch;
    char datebuf[12] = "--"; char tmbuf[8] = "--";
    struct tm tmv;
    if (ts > 0 && localtime_r(&ts, &tmv)) {
      snprintf(datebuf, sizeof(datebuf), "%02d/%02d/%02d", tmv.tm_mday, tmv.tm_mon+1, tmv.tm_year%100);
      snprintf(tmbuf,   sizeof(tmbuf),   "%02d:%02d",      tmv.tm_hour, tmv.tm_min);
    }
    String durStr = (r.durS >= 3600)
      ? (String(r.durS/3600)+"h "+String((r.durS%3600)/60)+"m")
      : (String(r.durS/60)+"m");

    int netPct = (int)(((r.mNet-PACK_MIN)/(NET_REF-PACK_MIN))*100.0f);
    if (netPct<0) netPct=0; if (netPct>100) netPct=100;
    const char* netCol  = (netPct>=65)?"#1D9E75":(netPct>=35?"rgb(var(--c-wrn-base))":"rgb(var(--c-dng-base))");
    const char* netVCls = (netPct>=65)?"hv-ok":(netPct>=35?"hv-wrn":"hv-dng");
    const char* netTrCls="", *netTrTxt="";
    if (i>0){ float d=r.mNet-rows[i-1].mNet; if(d>0.04f){netTrCls="hpack-trend-up";netTrTxt="&#8593; Improving";}else if(d<-0.04f){netTrCls="hpack-trend-dn";netTrTxt="&#8595; Declining";}else{netTrCls="hpack-trend-st";netTrTxt="&#8594; Stable";} }

    String netCell =
      String("<td style='padding:10px 10px;vertical-align:middle;overflow:hidden'>")
      +"<div class='hpack-inner'>"
      +"<div class='hpack-volt-row'><span class='hpack-volt "+netVCls+"'>"+String(r.mNet,2)+"V</span>"
      +"<div class='hpack-bar-bg'><div class='hpack-bar-fill' style='width:"+netPct+"%;background:"+netCol+"'></div></div></div>"
      +"<div class='hpack-meta'>"+(netTrTxt[0]?("<span class='"+String(netTrCls)+"'>"+String(netTrTxt)+"</span>"):"")+"</div>"
      +"</div></td>";

    String upsCell;
    if (r.upsOn && r.mUps > 1.0f) {
      int upsPct=(int)(((r.mUps-PACK_MIN)/(UPS_REF-PACK_MIN))*100.0f);
      if(upsPct<0)upsPct=0; if(upsPct>100)upsPct=100;
      const char* upsCol =(upsPct>=65)?"#1473e6":(upsPct>=35?"rgb(var(--c-wrn-base))":"rgb(var(--c-dng-base))");
      const char* upsVCls=(upsPct>=65)?"hv-ok":(upsPct>=35?"hv-wrn":"hv-dng");
      const char* upsTrCls="", *upsTrTxt="";
      for(int j=i-1;j>=0;j--){ if(rows[j].upsOn&&rows[j].mUps>1.0f){ float d=r.mUps-rows[j].mUps; if(d>0.04f){upsTrCls="hpack-trend-up";upsTrTxt="&#8593; Improving";}else if(d<-0.04f){upsTrCls="hpack-trend-dn";upsTrTxt="&#8595; Declining";}else{upsTrCls="hpack-trend-st";upsTrTxt="&#8594; Stable";} break; } }
      String meta="";
      if(upsTrTxt[0]) meta+="<span class='"+String(upsTrCls)+"'>"+String(upsTrTxt)+"</span>";
      if(upsTrTxt[0]&&r.load[0]) meta+="<span class='hpack-dot'>&#183;</span>";
      if(r.load[0]) meta+="<span class='hpack-note'>"+String(r.load)+"</span>";
      upsCell=String("<td style='padding:10px 10px;vertical-align:middle;overflow:hidden'>")
        +"<div class='hpack-inner'>"
        +"<div class='hpack-volt-row'><span class='hpack-volt "+upsVCls+"'>"+String(r.mUps,2)+"V</span>"
        +"<div class='hpack-bar-bg'><div class='hpack-bar-fill' style='width:"+upsPct+"%;background:"+upsCol+"'></div></div></div>"
        +"<div class='hpack-meta'>"+meta+"</div>"
        +"</div></td>";
    } else {
      upsCell="<td style='padding:10px 10px;vertical-align:middle'>"
        "<div class='hpack-inner'>"
        "<div class='hpack-volt-row'><span class='hpack-off'>Off &mdash; no load data</span></div>"
        "<div class='hpack-meta'></div>"
        "</div></td>";
    }

    server.sendContent(
      "<tr>"
      "<td style='padding:10px 10px;vertical-align:middle;white-space:nowrap'>"
        "<div class='hist-dt-main'>"+String(datebuf)+"</div>"
        "<div class='hist-dt-time'>"+String(tmbuf)+"</div>"
      "</td>"
      "<td style='padding:10px 10px;vertical-align:middle;white-space:nowrap'>"
        "<span class='hist-tag hist-inf'>"+durStr+"</span>"
      "</td>"
      +netCell+"<td class='hcol-div'></td>"+upsCell+
      "</tr>"
    );
    yield(); esp_task_wdt_reset();
  }
}

void loadPreferences() {
  preferences.begin("config", false);

  str_nas_ip  = preferences.getString("n_ip",   DEF_NAS_IP);
  port_nas    = preferences.getInt("n_port",     DEF_NAS_PORT);
  str_nas_mac = preferences.getString("n_mac",   DEF_NAS_MAC);
  en_nas_ping = preferences.getBool("en_nas_ping", true);
  str_pc_ip   = preferences.getString("p_ip",   DEF_PC_IP);
  port_pc     = preferences.getInt("p_port",     DEF_PC_PORT);
  str_pc_mac  = preferences.getString("p_mac",   DEF_PC_MAC);
  en_pc_ping  = preferences.getBool("en_pc_ping", true);
  str_mob_ip  = preferences.getString("mob_ip", "");
  CF_WORKER_URL   = preferences.getString("cf_url",  "https://your-worker.workers.dev");
  CF_FINGERPRINT  = preferences.getString("cf_fp",   "");
  CF_ESP_SECRET   = preferences.getString("cf_sec",  "");
  NAS_API_KEY     = preferences.getString("nas_key", "");
  PART_A_HASH     = preferences.getString("part_a",  "");

  dly_mains_ups = preferences.getULong("d_mains_ups", 1000);
  dly_ups_wake  = preferences.getULong("d_ups_wake",  2500);
  en_wol_auto   = preferences.getBool("e_wol_a", false);

  pin_br_tx  = preferences.getInt("p_tx",  17);
  pin_br_rx  = preferences.getInt("p_rx",  18);
  pin_dht    = preferences.getInt("p_dht", 4);
  pin_i2c_sda  = preferences.getInt("p_sda",  8);
  pin_i2c_scl  = preferences.getInt("p_scl",  9);
  pin_spi_cs   = preferences.getInt("p_cs",  10);
  pin_spi_sck  = preferences.getInt("p_sck", 12);
  pin_spi_mosi = preferences.getInt("p_mosi",11);

  pin_spi_miso = preferences.getInt("p_miso", 16);
  if (pin_spi_miso == 13 || pin_spi_miso == 3) {
    pin_spi_miso = 16;
    preferences.putInt("p_miso", 16);
    Serial.println("WARN: MISO was on conflicted pin, reset to GPIO16");
  }

  conf_net_fac = preferences.getFloat("net_fac", 1.0);
  conf_ups_fac = preferences.getFloat("ups_fac", 1.0);
  net_float    = preferences.getFloat("net_flt", 13.8);
  conf_net_min = preferences.getFloat("net_min", 11.5);
  ups_float    = preferences.getFloat("ups_flt", 14.2);
  conf_ups_min = preferences.getFloat("ups_min", 12.2);
  hyst_buf    = preferences.getFloat("hyst",   0.5);
  conf_chg_max   = preferences.getFloat("chg_max", 14.4f);
  conf_chg_min   = preferences.getFloat("chg_min", 13.3f);
  conf_chg_delay = preferences.getULong("chg_dly", 300000UL);
  deb_mains   = preferences.getULong("deb_m", 2000);
  deb_ups     = preferences.getULong("deb_u", 500);
  temp_off    = preferences.getFloat("t_off", -1.2);
  hum_off     = preferences.getFloat("h_off",  0.0);
  en_dht_alert = preferences.getBool("e_dht", false);
  max_temp    = preferences.getFloat("m_tmp", 45.0);
  max_hum     = preferences.getFloat("m_hum", 80.0);
  pls_set     = preferences.getULong("pls_s", 50);
  pls_rst     = preferences.getULong("pls_r", 50);
  dly_arc     = preferences.getULong("d_arc", 200);
  en_fail_la  = preferences.getBool("e_fail", true);
  btn_short   = preferences.getULong("b_srt", 300);
  btn_long    = preferences.getULong("b_lng", 2000);
  en_btn_cut  = preferences.getBool("e_bcut", true);
  btn_boot_pc  = preferences.getBool("b_bpc",  false);
  btn_boot_nas = preferences.getBool("b_bnas", false);
  btn_ups_wake = preferences.getULong("b_uwk", 3000);

  btn2_short      = preferences.getULong("b2_srt",  300);
  btn2_long       = preferences.getULong("b2_lng",  2000);
  btn2_dbl_window = preferences.getULong("b2_dbl",  400);
  btn2_act_single = preferences.getInt("b2_as",  0);
  btn2_act_double = preferences.getInt("b2_ad",  0);
  btn2_act_long   = preferences.getInt("b2_al",  0);

  str_ssid      = preferences.getString("ssid",   "");
  str_wifi_pass = preferences.getString("w_pass", "");
  use_static = preferences.getBool("stat_ip", false);
  ip_addr    = preferences.getString("ip_a",  "192.168.0.50");
  ip_gw      = preferences.getString("ip_g",  "192.168.0.1");
  ip_sub     = preferences.getString("ip_s",  "255.255.255.0");
  ip_dns     = preferences.getString("ip_d",  "8.8.8.8");
  str_bot_token = preferences.getString("bot",  "");
  str_chat_id   = preferences.getString("chat", "");
  tele_poll  = preferences.getULong("t_poll", 5000);
  tele_to    = preferences.getULong("t_to",   3000);
  en_tele_pwr  = preferences.getBool("e_t_pwr",  true);
  en_tele_chem = preferences.getBool("e_t_chem", true);
  en_tele_sum  = preferences.getBool("e_t_sum",  false);
  sinric_key    = preferences.getString("sin_k", SINRIC_KEY);
  sinric_sec    = preferences.getString("sin_s", SINRIC_SECRET);

  sinric_mains  = preferences.getString("sin_m", DEV_UPS_ON);
  sinric_ups    = preferences.getString("sin_u", DEV_UPS_OFF);


  ntp_pri = preferences.getString("ntp_p", "pool.ntp.org");
  ntp_sec = preferences.getString("ntp_s", "time.nist.gov");
  gmt_off = preferences.getLong("gmt_o", FIXED_GMT_OFFSET);
  dst_off = preferences.getLong("dst_o", 0);
  wdt_brain     = preferences.getULong("wdt_brn", 15);

  en_wdt_reboot = preferences.getBool("e_wdt_r", true);
  uart_baud  = preferences.getInt("ub",  115200);
  uart_to    = preferences.getULong("uto", 1000);
  log_max_sz = preferences.getInt("log_sz", 50);
  str_web_pass = preferences.getString("web_p", "8c6976e5b5410415bde908bd4dee15dfb167a9c873fc4bb8a81f6f2ab448a918");
  ui_theme   = preferences.getString("ui_th", "system");
  ui_palette = preferences.getString("ui_pal", "matte");
  ui_ref     = preferences.getInt("ui_ref", 5000);
  ui_graph   = preferences.getInt("ui_gr", 240);
  if (ui_ref < 1000) ui_ref = 5000;
  if (ui_graph < 60) ui_graph = 240;

  conf_nas_delay      = preferences.getULong("d_nas",  30000);
  conf_pc_delay       = preferences.getULong("d_pc",   240000);
  conf_ups_buffer     = preferences.getULong("d_ups",  60000);
  dev_check_int       = preferences.getULong("d_chk",  5000);
  if (dev_check_int == 0) dev_check_int = 5000;
  tele_alert_min      = preferences.getULong("t_almin",300000);
  conf_pc_action      = preferences.getInt("a_pc",     1);
  conf_cancel_on_restore = preferences.getBool("cancel", true);
  maintenanceWindowEnabled = preferences.getBool("mw_en", false);
  maintenanceWindowDaily = preferences.getBool("mw_day", true);
  maintenanceWindowDays = (uint8_t)preferences.getUChar("mw_days", 0x7F);
  maintenanceWindowStartMin = preferences.getInt("mw_start", 120);
  maintenanceWindowDurationMin = preferences.getInt("mw_dur", 60);

  String dsString = preferences.getString("datasets", "");
  int ds_idx = 0, ds_start = 0;
  int ds_commaIdx = dsString.indexOf(',');
  while (ds_commaIdx != -1 && ds_idx < 10) {
    secureDatasets[ds_idx++] = dsString.substring(ds_start, ds_commaIdx);
    ds_start = ds_commaIdx + 1; ds_commaIdx = dsString.indexOf(',', ds_start);
  }
  if (ds_start < (int)dsString.length() && ds_idx < 10) secureDatasets[ds_idx] = dsString.substring(ds_start);

  rgb_mode    = preferences.getInt("rgb_mode", 0);
  rgb_r       = preferences.getUChar("rgb_r", 0);
  rgb_g       = preferences.getUChar("rgb_g", 255);
  rgb_b       = preferences.getUChar("rgb_b", 0);
  rgb_brightness = preferences.getUChar("rgb_bri", 50);
  rgb_mc_count = preferences.getInt("rgb_mc_n", 2);
  for (int i = 0; i < 4; i++) {
    uint8_t dr[4] = {255,0,0,255}, dg[4] = {0,255,100,165}, db[4] = {0,0,255,0};

    char kR[6], kG[6], kB[6];
    sprintf(kR, "mc%dr", i); sprintf(kG, "mc%dg", i); sprintf(kB, "mc%db", i);
    rgb_mc[i][0] = preferences.getUChar(kR, dr[i]);
    rgb_mc[i][1] = preferences.getUChar(kG, dg[i]);
    rgb_mc[i][2] = preferences.getUChar(kB, db[i]);
  }
  {
    const uint8_t defAuto[6][3] = {
      {0, 160, 0},
      {255, 140, 0},
      {130, 0, 180},
      {255, 80, 0},
      {255, 0, 0},
      {255, 0, 0}
    };
    const char* autoKeys[6] = {"ac", "bat", "mnt", "wifi", "brn", "panic"};
    for (int i = 0; i < 6; i++) {
      char keyR[12], keyG[12], keyB[12];
      snprintf(keyR, sizeof(keyR), "ra_%sr", autoKeys[i]);
      snprintf(keyG, sizeof(keyG), "ra_%sg", autoKeys[i]);
      snprintf(keyB, sizeof(keyB), "ra_%sb", autoKeys[i]);
      rgb_auto_colors[i][0] = preferences.getUChar(keyR, defAuto[i][0]);
      rgb_auto_colors[i][1] = preferences.getUChar(keyG, defAuto[i][1]);
      rgb_auto_colors[i][2] = preferences.getUChar(keyB, defAuto[i][2]);
    }
  }

  loadQuickScenes();

  preferences.end();
  loadLockoutState();
}

static void setDefaultQuickScene(int idx) {
  memset(&quickScenes[idx], 0, sizeof(QuickSceneDef));
  if (idx == 0) {
    strncpy(quickScenes[idx].name, "Start Workspace", sizeof(quickScenes[idx].name) - 1);
    quickScenes[idx].steps[0] = 90;
  } else if (idx == 1) {
    strncpy(quickScenes[idx].name, "Recover Chain", sizeof(quickScenes[idx].name) - 1);
    quickScenes[idx].steps[0] = 91;
  } else {
    strncpy(quickScenes[idx].name, "Quiet Night", sizeof(quickScenes[idx].name) - 1);
    quickScenes[idx].steps[0] = 92;
  }
}

void loadQuickScenes() {
  for (int i = 0; i < QUICK_SCENE_COUNT; i++) {
    setDefaultQuickScene(i);
    char key[12];
    sprintf(key, "sc%d_nm", i);
    String nm = preferences.getString(key, quickScenes[i].name);
    nm.trim();
    if (nm.length() == 0) nm = quickScenes[i].name;
    nm.toCharArray(quickScenes[i].name, sizeof(quickScenes[i].name));
    for (int s = 0; s < QUICK_SCENE_STEPS; s++) {
      sprintf(key, "sc%d_a%d", i, s);
      quickScenes[i].steps[s] = preferences.getInt(key, quickScenes[i].steps[s]);
      sprintf(key, "sc%d_d%d", i, s);
      quickScenes[i].delays[s] = preferences.getULong(key, 0);
    }
  }
}

void saveQuickScenes() {
  for (int i = 0; i < QUICK_SCENE_COUNT; i++) {
    char key[12];
    preferences.putString((String("sc") + i + "_nm").c_str(), quickScenes[i].name);
    for (int s = 0; s < QUICK_SCENE_STEPS; s++) {
      preferences.putInt((String("sc") + i + "_a" + s).c_str(), quickScenes[i].steps[s]);
      preferences.putULong((String("sc") + i + "_d" + s).c_str(), quickScenes[i].delays[s]);
    }
  }
}

String quickSceneLabel(int idx, const char* fallback) {
  if (idx < 0 || idx >= QUICK_SCENE_COUNT) return fallback ? String(fallback) : String("Scene");
  String label = String(quickScenes[idx].name);
  label.trim();
  if (label.length() == 0 && fallback) label = fallback;
  if (label.length() == 0) label = "Scene";
  return label;
}

String makeSceneActionOptions(int cur) {
  const int sceneActs[] = {0,90,91,92,1,2,3,4,6,10,11,12,13,14,20,21,22,23,30,31,32,33,40,41,42,60,61,70,71,50,51,52,53,54,55,56};
  String s;
  for (unsigned int i = 0; i < sizeof(sceneActs)/sizeof(sceneActs[0]); i++) {
    int val = sceneActs[i];
    String lbl = (val == 0) ? String("None") : String(actionName(val));
    s += "<option value='" + String(val) + "'" + String(cur == val ? " selected" : "") + ">" + lbl + "</option>";
  }
  return s;
}

String quickSceneSummary(int idx) {
  if (idx < 0 || idx >= QUICK_SCENE_COUNT) return "No steps";
  String out;
  int added = 0;
  for (int s = 0; s < QUICK_SCENE_STEPS; s++) {
    int action = quickScenes[idx].steps[s];
    if (action == 0) continue;
    if (added > 0) out += " -> ";
    out += actionName(action);
    added++;
    if (added >= 3 && s + 1 < QUICK_SCENE_STEPS) {
      for (int t = s + 1; t < QUICK_SCENE_STEPS; t++) {
        if (quickScenes[idx].steps[t] != 0) { out += " -> ..."; }
      }
      break;
    }
  }
  if (out.length() == 0) out = "No steps";
  return out;
}

void runQuickScene(int idx) {
  if (idx < 0 || idx >= QUICK_SCENE_COUNT) return;
  sceneAbortRequested = false;
  sceneRunning = true;
  sceneStartedAt = millis();
  String sceneName = quickSceneLabel(idx, "Scene");
  addLog("🚀 Quick Scene: Starting " + sceneName);
  for (int s = 0; s < QUICK_SCENE_STEPS; s++) {
    if (sceneAbortRequested) {
      addLog("🛑 Quick Scene: Aborted " + sceneName + " at step " + String(s + 1));
      sceneRunning = false;
      return;
    }
    int action = quickScenes[idx].steps[s];
    if (action == 0) continue;
    addLog("🎬 Quick Scene [" + sceneName + "] Step " + String(s + 1) + ": " + actionName(action));
    executeAction(action);
    if (quickScenes[idx].delays[s] > 0 && s < QUICK_SCENE_STEPS - 1) {
      smartWait(quickScenes[idx].delays[s]);
    }
  }
  addLog("✅ Quick Scene: Finished " + sceneName);
  sceneRunning = false;
}

void startSetupPortal() {
  addLog("📡 System: Starting WiFi Setup Portal (AP Mode)...");
  server.stop(); delay(100); WiFi.disconnect(true); delay(200);


  esp_task_wdt_delete(NULL);

  WiFiManager wm; wm.setConfigPortalTimeout(300);
  WiFiManagerParameter custom_bot("bot",  "Telegram Bot Token", str_bot_token.c_str(), 50);
  WiFiManagerParameter custom_chat("chat","Telegram Chat ID",   str_chat_id.c_str(),   20);
  WiFiManagerParameter custom_web("web",  "Dashboard Password", "********", 64);
  wm.addParameter(&custom_bot); wm.addParameter(&custom_chat); wm.addParameter(&custom_web);
  char ap_secret[10] = {0x61,0x64,0x6D,0x69,0x6E,0x31,0x32,0x33,0x34,0x00};
  if (!wm.startConfigPortal("UPS-Supervisor-Brain", ap_secret)) {
    addLog("⚠️ System: Setup Portal Timeout. Resuming...");
    esp_task_wdt_add(NULL); esp_task_wdt_reset();
    smartWait(1000); ESP.restart();
  } else {
    str_bot_token = custom_bot.getValue(); str_chat_id = custom_chat.getValue();
    String portal_web_pass = custom_web.getValue();
    if (portal_web_pass.length() > 0 && portal_web_pass != "********") str_web_pass = getSHA256(portal_web_pass);
    str_ssid = WiFi.SSID(); str_wifi_pass = WiFi.psk();
    preferences.begin("config", false);
    preferences.putString("ssid",   str_ssid);
    preferences.putString("w_pass", str_wifi_pass);
    preferences.putString("bot",    str_bot_token);
    preferences.putString("chat",   str_chat_id);
    preferences.putString("web_p",  str_web_pass);
    preferences.end();
    addLog("🔄 System: New config saved. Restarting...");
    esp_task_wdt_add(NULL); esp_task_wdt_reset();
    smartWait(1000); ESP.restart();
  }
}


void applyTimezone() {
  long total_offset = -(gmt_off + dst_off);
  char sign = total_offset < 0 ? '-' : '+';
  long abs_total = abs(total_offset);
  int tz_h = abs_total / 3600;
  int tz_m = (abs_total % 3600) / 60;


  snprintf(system_tz_string, sizeof(system_tz_string), "UTC%c%d:%02d", sign, tz_h, tz_m);

  setenv("TZ", system_tz_string, 1);
  tzset();
}

void smartWait(unsigned long waitMilliseconds) {
  unsigned long start = millis();
  while (millis() - start < waitMilliseconds) {
    if (sceneAbortRequested) break;
    esp_task_wdt_reset();
    delay(10);
  }
}

bool isMaintenanceWindowActive(const struct tm& t) {
  if (!maintenanceWindowEnabled) return false;
  if (!maintenanceWindowDaily) {
    uint8_t dayMask = (1U << t.tm_wday);
    if ((maintenanceWindowDays & dayMask) == 0) return false;
  }
  int nowMin = t.tm_hour * 60 + t.tm_min;
  int startMin = constrain(maintenanceWindowStartMin, 0, 1439);
  int durMin = constrain(maintenanceWindowDurationMin, 1, 1440);
  int endMin = startMin + durMin;
  if (endMin < 1440) return nowMin >= startMin && nowMin < endMin;
  return nowMin >= startMin || nowMin < (endMin - 1440);
}

float getTempCompensatedChargeMax() {
  float maxV = conf_chg_max;
  if (dht_enabled && current_temp > 25.0f) {
    maxV -= 0.03f * (current_temp - 25.0f);
  }
  return maxV;
}

void setup() {

  setCpuFrequencyMhz(240);

  Serial.begin(115200);
  loadPreferences();

  rgbLed.begin();
  rgbLed.setBrightness(rgb_brightness);
  rgbLed.setPixelColor(0, rgbLed.Color(0, 0, 255));
  rgbLed.show();

  BrawnSerial.setRxBufferSize(512);
  BrawnSerial.begin(uart_baud, SERIAL_8N1, pin_br_rx, pin_br_tx);
  BrawnSerial.setTimeout(50);

  logMutex   = xSemaphoreCreateMutex();
  i2cMutex   = xSemaphoreCreateMutex();
  wifiMutex  = xSemaphoreCreateMutex();
  brawnMutex = xSemaphoreCreateRecursiveMutex();
  tlsMutex   = xSemaphoreCreateMutex();
  teleQueue    = xQueueCreate(10, sizeof(TeleMsg));
  btnQueue     = xQueueCreate(4,  sizeof(unsigned long));
  sdWriteQueue = xQueueCreate(32, sizeof(SDWriteMsg));


  {
    esp_task_wdt_config_t wdt_cfg = {
      .timeout_ms     = 60000,
      .idle_core_mask = 0,
      .trigger_panic  = true
    };


    esp_err_t err = esp_task_wdt_init(&wdt_cfg);
    if (err == ESP_ERR_INVALID_STATE) {
      esp_task_wdt_reconfigure(&wdt_cfg);
    }
  }
  esp_task_wdt_add(NULL);

  randomSeed(esp_random());
  csrfToken = makeSessionToken();


  Wire.begin(pin_i2c_sda, pin_i2c_scl); Wire.setClock(400000); Wire.setTimeOut(50); delay(50);

  Serial.printf("SPI config: SCK=%d MOSI=%d MISO=%d CS=%d\n",
                pin_spi_sck, pin_spi_mosi, pin_spi_miso, pin_spi_cs);
  SPI.begin(pin_spi_sck, pin_spi_miso, pin_spi_mosi, pin_spi_cs);

  const uint32_t sdSpeeds[] = {1000000, 4000000, 400000};
  for (int sdTry = 0; sdTry < 3; sdTry++) {
    if (SD.begin(pin_spi_cs, SPI, sdSpeeds[sdTry])) {
      sdStatus = true;
      Serial.printf("SD Card OK at %luHz, size=%lluMB\n", sdSpeeds[sdTry], SD.cardSize() / (1024*1024));
      break;
    }
    Serial.printf("SD attempt %d/3 failed at %luHz - SCK=%d MOSI=%d MISO=%d CS=%d\n",
                  sdTry+1, sdSpeeds[sdTry], pin_spi_sck, pin_spi_mosi, pin_spi_miso, pin_spi_cs);
    delay(500);
  }
  if (!sdStatus) {
    Serial.println("SD FAILED. Checklist:");
    Serial.println("  1) MISO wire -> GPIO" + String(pin_spi_miso) + " (add 10k pullup to 3.3V)");
    Serial.println("  2) VCC -> 3.3V pin (NOT 5V)");
    Serial.println("  3) SD card formatted FAT32 (not exFAT)");
    Serial.println("  4) CS -> GPIO" + String(pin_spi_cs));
    Serial.println("  5) Settings page to reconfigure pins if wired differently");
  }

  if (pin_dht >= 0) {
    dht_sensor = new DHT(pin_dht, DHTTYPE);
    dht_sensor->begin();
    dht_enabled = true;
  }

  parseBytes(str_nas_mac, ':', NAS_MAC, 6, 16);
  parseBytes(str_pc_mac,  ':', PC_MAC,  6, 16);

  pinMode(pin_setup_btn, INPUT_PULLUP);

  WiFi.mode(WIFI_STA); WiFi.setAutoReconnect(true);
  if (str_ssid.length() > 0) WiFi.begin(str_ssid.c_str(), str_wifi_pass.c_str());
  esp_wifi_set_ps(WIFI_PS_NONE);

  sntp_set_time_sync_notification_cb(onNtpSync);
  sntp_set_sync_mode(SNTP_SYNC_MODE_IMMED);



  configTzTime("UTC0", ntp_pri.c_str(), ntp_sec.c_str());


  if (loadRtc()) {
    isTimeSynced = true;
    applyTimezone();
  }

  udp.begin(9);
  loadScheduler(); loadStatsSD();

  const char* headerkeys[] = {"Cookie", "X-CSRF-Token"};
  size_t headerkeyssize = sizeof(headerkeys)/sizeof(char*);
  server.collectHeaders(headerkeys, headerkeyssize);
  server.on("/login",  HTTP_GET,  handleLogin);
  server.on("/login",  HTTP_POST, handleLogin);
  server.on("/logout", handleLogout);

  server.on("/", HTTP_GET, []() {
    if (!checkAuth()) { server.sendHeader("Location", "/login"); server.send(303); return; }
    esp_task_wdt_reset();
    server.setContentLength(CONTENT_LENGTH_UNKNOWN); server.send(200, "text/html", "");
    sendCommonHeader();

    server.sendContent(
      "<div class='ups-banner unknown' id='upsBanner'>"
        "<div class='ups-dot' id='upsDot'></div>"
        "<span id='upsBannerTxt'>Waiting for data&hellip;</span>"
        "<span class='ups-banner-right' id='upsBannerSub'></span>"
      "</div>"
    );

    server.sendContent("<div class='grid-container' id='main-grid' style='opacity:0;transition:opacity 0.18s ease'>");
    server.sendContent(
      "<div class='card full-width' style='padding:14px'>"
        "<h3>Quick Scenes</h3>"
        "<div class='helper-note' style='margin-bottom:10px'>Fast one-tap scene launchers.</div>"
        "<div class='btn-grid-3'>"
          "<button class='action-btn btn-solid-act' onclick=\"runCmd('scene_boot_all','" + quickSceneLabel(0, "Start Workspace") + "')\">" + quickSceneLabel(0, "Start Workspace") + "</button>"
          "<button class='action-btn btn-soft-inf' onclick=\"runCmd('scene_chain_on','" + quickSceneLabel(1, "Recover Chain") + "')\">" + quickSceneLabel(1, "Recover Chain") + "</button>"
          "<button class='action-btn btn-soft-wrn' onclick=\"runCmd('scene_quiet','" + quickSceneLabel(2, "Quiet Night") + "')\">" + quickSceneLabel(2, "Quiet Night") + "</button>"
        "</div>"
      "</div>"
    );


    server.sendContent("<div class='card'>");
    server.sendContent("<h3>");
    server.sendContent(ICON_POWER);
    server.sendContent(" PC Controls</h3>");
    server.sendContent(
      "<div style='display:flex;align-items:center;gap:8px;margin-bottom:12px'>"
        "<span class='indicator ind-off' id='pc_dot'></span>"
        "<span style='font-size:11px;font-weight:700;color:var(--text-muted)'>Status:</span>"
        "<span id='pc_status_lbl' style='font-size:11px;font-weight:800;color:rgb(var(--c-dng-base))'>--</span>"
      "</div>"
    );
    server.sendContent("<div class='btn-grid-2'>");
    server.sendContent(String("<button class='action-btn btn-solid-act' onclick=\"runCmd('pc_on','ON PC')\">") + ICON_POWER + " ON</button>");
server.sendContent(String("<button class='action-btn btn-soft-dng' onclick=\"runCmd('pc_off','OFF PC')\">") + ICON_POWER + " OFF</button>");
    server.sendContent("</div><div class='btn-grid-3' style='margin-top:14px'>");
    server.sendContent(String("<button class='action-btn btn-soft-wrn' onclick=\"runCmd('pc_restart','Restart PC')\">") + ICON_REFRESH + " RESTART</button>");
    server.sendContent(String("<button class='action-btn btn-soft-inf' onclick=\"runCmd('pc_hibernate','Hibernate PC')\">") + ICON_SNOW + " HIBERNATE</button>");
    server.sendContent(String("<button class='action-btn btn-soft-inf' onclick=\"runCmd('pc_sleep','Sleep PC')\">") + ICON_MOON + " SLEEP</button>");
    server.sendContent("</div></div>");


    server.sendContent("<div class='card'>");
    server.sendContent("<h3>");
    server.sendContent(ICON_POWER);
    server.sendContent(" TrueNAS Controls</h3>");
    server.sendContent(
      "<div style='display:flex;align-items:center;gap:8px;margin-bottom:12px'>"
        "<span class='indicator ind-off' id='nas_dot'></span>"
        "<span style='font-size:11px;font-weight:700;color:var(--text-muted)'>Status:</span>"
        "<span id='nas_status_lbl' style='font-size:11px;font-weight:800;color:rgb(var(--c-dng-base))'>--</span>"
      "</div>"
    );
    server.sendContent("<div class='btn-grid-2'>");
    server.sendContent(String("<button class='action-btn btn-solid-act' onclick=\"runCmd('nas_on','ON NAS')\">") + ICON_POWER + " ON</button>");
server.sendContent(String("<button class='action-btn btn-soft-dng' onclick=\"runCmd('nas_off','Soft OFF NAS')\">") + ICON_POWER + " OFF</button>");
    server.sendContent("</div><div class='btn-grid-2' style='margin-top:14px'>");
    server.sendContent(String("<button class='action-btn btn-soft-wrn' onclick=\"runCmd('nas_restart','Restart NAS')\">") + ICON_REFRESH + " RESTART</button>");
    server.sendContent(String("<button class='action-btn btn-soft-act' onclick=\"openUnlockModal()\">") + ICON_POWER + " UNLOCK</button>");
    server.sendContent("</div></div>");


    server.sendContent(
      "<div class='card' style='padding:14px'><h3>Battery &amp; Power</h3>"
      "<div class='bat-cell' id='box_net'>"
        "<div class='bat-header'>"
          "<span class='bat-lbl'>Network Pack</span>"
          "<span class='bat-val' id='v_la'>--</span>"
        "</div>"
        "<div class='progress-bar-bg'><div class='progress-bar-fill' id='bar_la' style='width:0%;background:var(--grad-act)'></div></div>"
        "<div style='font-size:10px;font-weight:700;color:var(--text-muted);text-align:right;margin-top:3px' id='pct_la'>--%</div>"
      "</div>"
      "<div class='bat-cell' id='box_ups' style='margin-top:8px'>"
        "<div class='bat-header'>"
          "<span class='bat-lbl'>Main UPS</span>"
          "<span class='bat-val' id='v_li'>--</span>"
        "</div>"
        "<div class='progress-bar-bg'><div class='progress-bar-fill' id='bar_li' style='width:0%;background:var(--grad-inf)'></div></div>"
        "<div style='font-size:10px;font-weight:700;color:var(--text-muted);text-align:right;margin-top:3px' id='pct_li'>--%</div>"
      "</div>"
      "<div style='display:flex;align-items:center;justify-content:space-between;margin-top:10px'>"
        "<span style='font-size:10px;font-weight:800;text-transform:uppercase;letter-spacing:1px;color:var(--text-muted)'>Active Source</span>"
        "<span id='src_lbl' style='font-weight:800;font-size:13px;color:rgb(var(--c-act-base))'>--</span>"
      "</div>"
      "<div style='font-size:10px;font-weight:600;color:var(--text-muted);margin-top:2px' id='reason'>&hellip;</div>"
      "<div class='btn-grid-3' style='margin-top:10px'>"
        "<button class='action-btn btn-soft-inf' style='min-height:34px;font-size:10px' onclick=\"runCmd('src_auto','Set AUTO source')\">AUTO</button>"
        "<button class='action-btn btn-soft-wrn' style='min-height:34px;font-size:10px' onclick=\"runCmd('src_net','Force Network Pack')\">NET PACK</button>"
        "<button class='action-btn btn-soft-act' style='min-height:34px;font-size:10px' onclick=\"runCmd('src_ups','Force Main UPS')\">MAIN UPS</button>"
      "</div>"
      "</div>"
    );


    server.sendContent(
      "<div class='card' style='padding:12px'>"
        "<div style='display:flex;align-items:center;gap:8px;margin-bottom:8px'>"
          "<span style='font-size:15px;line-height:1'>&#128266;</span>"
          "<h3 style='margin:0;font-size:10px'>Speaker</h3>"
          "<span id='spk_lbl' class='spk-badge spk-off' style='margin-left:auto'>--</span>"
        "</div>"
        "<div style='font-size:10px;color:var(--text-muted);margin-bottom:8px'>SSR / GPIO 23</div>"
        "<div class='btn-grid-3'>"
          "<button class='action-btn btn-solid-act' style='min-height:30px;font-size:10px' onclick=\"runCmd('spk_on','Speaker ON')\">ON</button>"
          "<button class='action-btn btn-soft-dng' style='min-height:30px;font-size:10px' onclick=\"runCmd('spk_off','Speaker OFF')\">OFF</button>"
          "<button class='action-btn btn-soft-inf'  style='min-height:30px;font-size:12px' onclick=\"runCmd('spk_toggle','Toggle Speaker')\">&#8646;</button>"
        "</div>"
      "</div>"
    );


    server.sendContent(
      "<div class='card' style='padding:12px'>"
        "<div style='display:flex;align-items:center;gap:8px;margin-bottom:8px'>"
          "<span style='font-size:15px;line-height:1'>&#9889;</span>"
          "<h3 style='margin:0;font-size:10px'>Net Pack Charger</h3>"
          "<span id='chg_lbl' class='spk-badge spk-off' style='margin-left:auto'>--</span>"
          "<span id='chg_ovr_badge' style='display:none;font-size:9px;font-weight:900;text-transform:uppercase;letter-spacing:.1em;padding:3px 8px;border-radius:999px;background:rgba(var(--c-wrn-base),0.13);color:rgb(var(--c-wrn-base));border:1px solid rgba(var(--c-wrn-base),0.28)'>MANUAL</span>"
        "</div>"
        "<div style='font-size:10px;color:var(--text-muted);margin-bottom:8px'>SSR / GPIO 25 &nbsp;&middot;&nbsp; <span id='chg_mode_lbl'>Auto-managed by hysteresis</span></div>"
        "<div class='btn-grid-2' style='margin-bottom:6px'>"
          "<button class='action-btn btn-solid-act' style='min-height:30px;font-size:10px' onclick=\"runCmd('chg_on','Charger ON')\">ON</button>"
          "<button class='action-btn btn-soft-dng' style='min-height:30px;font-size:10px' onclick=\"runCmd('chg_off','Charger OFF')\">OFF</button>"
        "</div>"
        "<button id='chg_auto_btn' class='action-btn btn-soft-inf' style='min-height:28px;font-size:10px;width:100%;display:none' onclick=\"runCmd('chg_auto','Charger AUTO')\">&#8635; RETURN TO AUTO</button>"
      "</div>"
    );
    server.sendContent("</div>");

    server.sendContent("<div class='split-container'>");

    server.sendContent(
      "<div class='card'><h3>Power Statistics</h3>"
      "<div style='display:grid;grid-template-columns:repeat(3,1fr);gap:8px'>"
        "<div class='stat-box'><span class='stat-num' id='out_cnt'>0</span><span class='stat-label'>Outages</span></div>"
        "<div class='stat-box'><span class='stat-num' id='out_dur' style='font-size:16px;letter-spacing:-0.5px'>00:00</span><span class='stat-label'>Last Dur.</span></div>"
        "<div class='stat-box'><span class='stat-num' id='out_tot' style='font-size:16px;letter-spacing:-0.5px'>00:00</span><span class='stat-label'>Total Bat.</span></div>"
        "<div class='stat-box'><span class='stat-num' id='stat_pc' style='font-size:16px;letter-spacing:-0.5px'>00:00</span><span class='stat-label'>PC Online</span></div>"
        "<div class='stat-box'><span class='stat-num' id='stat_nas' style='font-size:16px;letter-spacing:-0.5px'>00:00</span><span class='stat-label'>NAS Online</span></div>"
        "<div class='stat-box'><span class='stat-num' id='stat_ups' style='font-size:16px;letter-spacing:-0.5px'>00:00</span><span class='stat-label'>UPS On</span></div>"
      "</div>"
    );
    if (sdStatus) server.sendContent("<div style='margin-top:16px'><a href='/history' class='action-btn btn-soft-act'>" + String(ICON_REFRESH) + " VIEW FULL HISTORY</a></div>");
    else server.sendContent("<div style='margin-top:16px'><a href='/history' class='action-btn btn-soft-wrn'>" + String(ICON_REFRESH) + " SD EXPLORER (SD FAIL)</a></div>");
    server.sendContent("</div>");

    server.sendContent(
      "<div class='card' style='display:flex;flex-direction:column'>"
        "<h3>Live Console Stream</h3>"
        "<div class='terminal' id='logs' style='height:200px;flex-grow:1'>Loading...</div>"
        "<div class='btn-grid-2' style='margin-top:14px'>"
          "<button class='action-btn btn-soft-inf' id='copyLogBtn' onclick=\"(function(){"
          "var t=document.getElementById('logs');if(!t)return;"
          "var txt=t.innerText||t.textContent||'';"
          "if(navigator.clipboard&&window.isSecureContext){"
          "navigator.clipboard.writeText(txt).then(function(){"
          "var b=document.getElementById('copyLogBtn');var orig=b.innerText;"
          "b.innerText='COPIED!';setTimeout(function(){b.innerText=orig;},1500);"
          "});return;}"
          "var ta=document.createElement('textarea');"
          "ta.value=txt;ta.style.position='fixed';"
          "ta.style.top='-9999px';ta.style.left='-9999px';"
          "document.body.appendChild(ta);ta.focus();ta.select();"
          "var ok=false;try{ok=document.execCommand('copy');}catch(e){ok=false;}"
          "document.body.removeChild(ta);"
          "var b=document.getElementById('copyLogBtn');var orig=b.innerText;"
          "b.innerText=ok?'COPIED!':'FAILED';"
          "setTimeout(function(){b.innerText=orig;},1500);"
          "})()\">&#128203; COPY LOGS</button>"
"<button class='action-btn btn-soft-dng' onclick=\"fetch('/clear_log',{method:'POST',headers:{'Content-Type':'application/x-www-form-urlencoded;charset=UTF-8','X-CSRF-Token':CSRF_TOKEN},body:'csrf='+encodeURIComponent(CSRF_TOKEN)}).then(function(){loadStatus();}).catch(function(){})\">"
          "&#128465; CLEAR LOGS</button>"
        "</div>"
      "</div>"
    );
    server.sendContent("</div>");

    server.sendContent(
      "<div style='margin-top:16px'>"
      "<div class='card' style='border:1px solid rgba(239,68,68,0.2);padding:14px'>"

        "<div style='display:flex;align-items:center;gap:8px;margin-bottom:12px'>"
          "<svg class='icon' viewBox='0 0 24 24' style='fill:rgb(var(--c-dng-base));flex-shrink:0'><path d='M12 2L1 21h22L12 2zm1 14h-2v-2h2v2zm0-4h-2V8h2v4z'/></svg>"
          "<span style='font-size:11px;font-weight:800;text-transform:uppercase;letter-spacing:1px;color:rgb(var(--c-dng-base))'>Emergency &amp; Relay Control</span>"
        "</div>"

        "<div class='btn-grid-2' style='margin-bottom:12px'>"
          "<button class='action-btn btn-solid-dng' style='min-height:44px;font-size:11px;border-radius:16px' onclick=\"runCmd('emergency_off','EMERGENCY FULL SHUTDOWN')\">&#9888; SHUTDOWN NOW</button>"
          "<button class='action-btn btn-solid-wrn' style='min-height:44px;font-size:11px;border-radius:16px' onclick=\"runCmd('emergency_hib','EMERGENCY HIBERNATE')\">&#128164; HIBERNATE &amp; CUT</button>"
        "</div>"

        "<div style='display:grid;grid-template-columns:repeat(auto-fit,minmax(280px,1fr));gap:12px'>"
          "<div style='background:linear-gradient(180deg,rgba(var(--c-inf-base),0.05),rgba(var(--c-inf-base),0.02));border:1px solid var(--card-border);border-radius:18px;padding:14px 14px 12px'>"
            "<div style='display:flex;justify-content:space-between;align-items:center;gap:10px;margin-bottom:10px'>"
              "<div>"
                "<div style='font-size:10px;font-weight:900;text-transform:uppercase;letter-spacing:.14em;color:var(--text-muted);margin-bottom:4px'>UPS Output</div>"
                "<div style='font-size:13px;font-weight:800;color:var(--text-main)'>Direct relay control</div>"
              "</div>"
              "<span style='padding:5px 9px;border-radius:999px;background:rgba(var(--c-inf-base),0.10);color:rgb(var(--c-inf-base));font-size:10px;font-weight:900'>Relay</span>"
            "</div>"
            "<div style='display:grid;grid-template-columns:repeat(3,1fr);gap:8px'>"
              "<button class='action-btn btn-soft-act' onclick=\"runCmd('ups_on','UPS ON')\" style='min-height:34px;font-size:10px;border-radius:14px'>ENABLE</button>"
              "<button class='action-btn btn-soft-dng' onclick=\"runCmd('ups_off','UPS OFF')\" style='min-height:34px;font-size:10px;border-radius:14px'>GRACEFUL OFF</button>"
              "<button class='action-btn btn-soft-wrn' onclick=\"runCmd('force_ups_off','FORCE UPS OFF')\" style='min-height:34px;font-size:10px;border-radius:14px'>FORCE CUT</button>"
            "</div>"
            "<div style='display:flex;align-items:center;justify-content:space-between;gap:8px;margin-top:10px;font-size:10px;color:var(--text-muted)'>"
              "<span>Graceful OFF is blocked while devices are still online.</span>"
              "<span style='color:rgb(var(--c-inf-base));font-weight:800'>Smart-safe</span>"
            "</div>"
          "</div>"

          "<div style='background:linear-gradient(180deg,rgba(var(--c-act-base),0.06),rgba(var(--c-act-base),0.02));border:1px solid var(--card-border);border-radius:18px;padding:14px 14px 12px'>"
            "<div style='display:flex;justify-content:space-between;align-items:center;gap:10px;margin-bottom:10px'>"
              "<div>"
                "<div style='font-size:10px;font-weight:900;text-transform:uppercase;letter-spacing:.14em;color:var(--text-muted);margin-bottom:4px'>P110 Mains</div>"
                "<div style='font-size:13px;font-weight:800;color:var(--text-main)'>Cloud switch handoff</div>"
              "</div>"
              "<span style='padding:5px 9px;border-radius:999px;background:rgba(var(--c-act-base),0.10);color:rgb(var(--c-act-base));font-size:10px;font-weight:900'>Sinric</span>"
            "</div>"
            "<div style='display:grid;grid-template-columns:1fr 1fr;gap:8px'>"
              "<button class='action-btn btn-solid-act' onclick=\"runCmd('mains_on','Sinric: Mains Smart Plug ON')\" style='min-height:34px;font-size:10px;border-radius:14px'>MAINS ON</button>"
              "<button class='action-btn btn-soft-dng' onclick=\"runCmd('mains_off','Sinric: Mains Smart Plug OFF')\" style='min-height:34px;font-size:10px;border-radius:14px'>MAINS OFF</button>"
            "</div>"
            "<div style='display:flex;align-items:center;justify-content:space-between;gap:8px;margin-top:10px;font-size:10px;color:var(--text-muted)'>"
              "<span>Cloud-only path through Sinric.</span>"
              "<span style='color:rgb(var(--c-act-base));font-weight:800'>Remote</span>"
            "</div>"
          "</div>"
        "</div>"
      "</div></div>"
    );

    server.sendContent(DASH_FOOT); server.sendContent("");
  });

  server.on("/status_json", HTTP_GET, []() {
    if (!checkAuth()) { server.send(401, "application/json", "{}"); return; }
    server.setContentLength(CONTENT_LENGTH_UNKNOWN); server.send(200, "application/json", "");

    char buf[512];
    snprintf(buf, sizeof(buf),
      "{\"nas\":%s,\"pc\":%s,\"ups\":%s,\"ac\":%s,\"mode\":%s,"
      "\"v_net\":%.2f,\"p_net\":%d,\"v_ups\":%.2f,\"p_ups\":%d,"
      "\"sd\":%s,\"temp\":%.1f,\"hum\":%.1f,\"src\":\"%s\","
      "\"spk\":%s,\"chg\":%s,\"rssi\":%d,\"p110\":%s,",
      cached_nas_online ? "true":"false",
      cached_pc_online  ? "true":"false",
      brawn_ups_mains   ? "true":"false",
      !powerLost        ? "true":"false",
      maintenanceMode   ? "true":"false",
      voltNetPack, pctNetPack, voltUpsPack, pctUpsPack,
      sdStatus ? "true":"false",
      dht_enabled ? current_temp : -1.0f,
      dht_enabled ? current_hum  : -1.0f,
      activeBatIsUps ? "UPS":"NET",
      speakerRelayIsOn() ? "true":"false",
      chargerRelayIsOn() ? "true":"false",
      WiFi.RSSI(), brawn_p110 ? "true":"false"
    );
    server.sendContent(buf);

    String safeReason = switchReason; safeReason.replace("\"","\\\"");
    server.sendContent("\"reason\":\"" + safeReason + "\",");
    String ipStr = WiFi.isConnected() ? WiFi.localIP().toString() : String("0.0.0.0");
    uint32_t freeHeapKb = ESP.getFreeHeap() / 1024;
    uint32_t freePsramKb = ESP.getPsramSize() > 0 ? (ESP.getFreePsram() / 1024) : 0;
    unsigned long brawnAge = (brawn_last_rx > 0) ? ((millis() - brawn_last_rx) / 1000UL) : 9999UL;
    server.sendContent("\"ip\":\"" + ipStr + "\",");
    server.sendContent("\"chg_fb\":" + String(brawn_charger ? "true" : "false") + ",");
    server.sendContent("\"chg_manual\":" + String(chargerManualOverride ? "true" : "false") + ",");
    server.sendContent("\"b_age\":" + String(brawnAge) + ",");
    server.sendContent("\"uart_err\":" + String(brawn_uart_errors) + ",");
    server.sendContent("\"heap\":" + String(freeHeapKb) + ",");
    server.sendContent("\"psram\":" + String(freePsramKb) + ",");
    server.sendContent("\"chg_max\":" + String(conf_chg_max, 1) + ",");
    server.sendContent("\"chg_target\":" + String(getTempCompensatedChargeMax(), 2) + ",");
    server.sendContent("\"scene_run\":" + String(sceneRunning ? "true" : "false") + ",");
    server.sendContent("\"mw\":" + String(maintenanceWindowActive ? "true" : "false") + ",");
    server.sendContent("\"ota_brawn\":" + String(brawnOtaProgress) + ",");

    snprintf(buf, sizeof(buf),
      "\"stats\":{\"count\":%lu,\"last\":%lu,\"total\":%lu,\"pc\":%lu,\"nas\":%lu,\"ups\":%lu},",
      stat_outageCount,
      stat_lastOutageDuration / 1000,
      stat_totalBatteryTime   / 1000,
      stat_pcOnTime,
      stat_nasOnTime,
      stat_upsOnTime
    );
    server.sendContent(buf);

    server.sendContent("\"logs\":\"");

    if (logMutex != NULL && xSemaphoreTake(logMutex, pdMS_TO_TICKS(100)) == pdTRUE) {
      int count = 0, idx = (logIndex - 1 + 30) % 30;
      while (count < 30) {
        if (eventLog[idx][0] != '\0') {
          String safeLog = String(eventLog[idx]); safeLog.replace("\"","\\\"");
          server.sendContent(safeLog + "\\n");
        }
        idx = (idx - 1 + 30) % 30; count++;
      }
      xSemaphoreGive(logMutex);
    }
    server.sendContent("\",");

    char timeStr[15] = "--:-- --";
    struct tm t;
    if (getLocalTime(&t)) {
      char ampm[] = "AM"; int h = t.tm_hour;
      if (h >= 12) strcpy(ampm, "PM"); if (h > 12) h -= 12; if (h == 0) h = 12;
      sprintf(timeStr, "%02d:%02d %s", h, t.tm_min, ampm);
    }
  server.sendContent("\"time\":\"" + String(timeStr) + "\",\"uptime\":\"" + getUptime() + "\"}");
  server.sendContent("");
  });

  server.on("/diag_batt_json", HTTP_GET, []() {
    if (!checkAuth()) { server.send(401, "application/json", "{\"ok\":false}"); return; }

    time_t nowRaw; time(&nowRaw);
    unsigned long nowTs = nowRaw > 0 ? (unsigned long)nowRaw : (millis() / 1000UL);
    unsigned long startTs = nowTs > 86400UL ? (nowTs - 86400UL) : 0;
    unsigned long endTs = nowTs;

    String range = server.arg("range");
    if (server.hasArg("start")) startTs = strtoul(server.arg("start").c_str(), nullptr, 10);
    if (server.hasArg("end"))   endTs   = strtoul(server.arg("end").c_str(),   nullptr, 10);
    else if (range == "30m")  startTs = nowTs > 1800UL   ? (nowTs - 1800UL)   : 0;
    else if (range == "2h")   startTs = nowTs > 7200UL   ? (nowTs - 7200UL)   : 0;
    else if (range == "6h")   startTs = nowTs > 21600UL  ? (nowTs - 21600UL)  : 0;
    else if (range == "24h")  startTs = nowTs > 86400UL  ? (nowTs - 86400UL)  : 0;
    else if (range == "3d")   startTs = nowTs > 259200UL ? (nowTs - 259200UL) : 0;
    else if (range == "7d")   startTs = nowTs > 604800UL ? (nowTs - 604800UL) : 0;

    if (endTs < startTs) { unsigned long tmp = startTs; startTs = endTs; endTs = tmp; }
    if (endTs > nowTs) endTs = nowTs;

    if (!sdStatus) {
      server.send(200, "application/json",
        "{\"ok\":true,\"sd\":false,\"msg\":\"SD unavailable - live values only\",\"start\":" + String(nowTs) +
        ",\"end\":" + String(nowTs) + ",\"sample\":1,\"points\":[[" + String(nowTs) + "," +
        String(voltNetPack, 2) + "," + String(voltUpsPack, 2) + "," + String(chargerRelayIsOn() ? 1 : 0) + "]]}");
      return;
    }

    unsigned long windowSecs = (endTs > startTs) ? (endTs - startTs) : 1UL;
    int maxPoints = constrain(ui_graph, 60, 480);
    unsigned long sampleEvery = max(60UL, windowSecs / (unsigned long)maxPoints);

    if (logMutex != NULL && xSemaphoreTake(logMutex, pdMS_TO_TICKS(5000)) != pdTRUE) {
      server.send(503, "application/json", "{\"ok\":false,\"err\":\"System busy\"}");
      return;
    }

    File f = SD.open("/volt.csv", FILE_READ);
    server.setContentLength(CONTENT_LENGTH_UNKNOWN);
    server.send(200, "application/json", "");
    server.sendContent("{\"ok\":true,\"sd\":true,\"start\":" + String(startTs) + ",\"end\":" + String(endTs) + ",\"sample\":" + String(sampleEvery) + ",\"points\":[");

    bool first = true;
    unsigned long nextEmitTs = startTs;
    unsigned long lastEmitTs = 0;

    if (f) {
      char line[96];
      while (f.available()) {
        size_t n = f.readBytesUntil('\n', line, sizeof(line) - 1);
        if (n == 0) continue;
        line[n] = '\0';

        unsigned long ts = 0;
        float vNet = 0.0f, vUps = 0.0f;
        int chg = -1;
        int fields = sscanf(line, "%lu,%f,%f,%d", &ts, &vNet, &vUps, &chg);
        if (fields < 3) continue;
        if (ts < startTs || ts > endTs) continue;
        if (!first && ts < nextEmitTs && (endTs - ts) > sampleEvery) continue;

        if (!first) server.sendContent(",");
        server.sendContent("[" + String(ts) + "," + String(vNet, 2) + "," + String(vUps, 2) + "," + String(chg) + "]");
        first = false;
        lastEmitTs = ts;
        nextEmitTs = ts + sampleEvery;
      }
      f.close();
    }

    if (endTs >= nowTs && (lastEmitTs == 0 || nowTs > lastEmitTs)) {
      if (!first) server.sendContent(",");
      server.sendContent("[" + String(nowTs) + "," + String(voltNetPack, 2) + "," + String(voltUpsPack, 2) + "," + String(chargerRelayIsOn() ? 1 : 0) + "]");
    }

    server.sendContent("]}");
    if (logMutex != NULL) xSemaphoreGive(logMutex);
    server.sendContent("");
  });

  server.on("/history", HTTP_GET, []() {
    if (!checkAuth()) { server.sendHeader("Location", "/login"); server.send(303); return; }
    esp_task_wdt_reset();
    server.setContentLength(CONTENT_LENGTH_UNKNOWN); server.send(200, "text/html", "");
    sendCommonHeader();

    // ── history-specific CSS ────────────────────────────────────────────────
    server.sendContent(R"HCSS(
<style>
.hist-tabs{display:flex;gap:0;border-bottom:1px solid var(--line-soft);margin-bottom:0;overflow-x:auto;-webkit-overflow-scrolling:touch}
.hist-tab{font-size:12px;font-weight:800;text-transform:uppercase;letter-spacing:.09em;padding:10px 16px;cursor:pointer;color:var(--text-muted);border-bottom:2px solid transparent;margin-bottom:-1px;transition:.15s ease;white-space:nowrap;flex-shrink:0}
.hist-tab.active{color:rgb(var(--c-act-base));border-bottom-color:rgb(var(--c-act-base))}
.hist-tab:hover{color:var(--text-main)}
.htab-panel{padding-top:14px}
.hist-tbl{width:100%;border-collapse:collapse;table-layout:fixed}
.hist-tbl th{font-size:10px;text-transform:uppercase;letter-spacing:.12em;color:var(--text-muted);font-weight:900;padding:8px 10px;border-bottom:1px solid var(--line-soft);text-align:left;white-space:nowrap}
.hist-tbl td{font-size:13px;font-weight:600;padding:10px 10px;border-bottom:1px solid var(--line-soft);vertical-align:middle;overflow:hidden}
.hist-tbl tr:last-child td{border-bottom:none}
.hist-tbl tr:hover td{background:rgba(var(--c-act-base),0.04)}
.hist-tag{display:inline-block;font-size:11px;font-weight:800;padding:3px 9px;border-radius:999px;white-space:nowrap}
.hist-ok{background:rgba(16,185,129,0.12);color:#059669}
.hist-wrn{background:rgba(var(--c-wrn-base),0.12);color:rgb(var(--c-wrn-base))}
.hist-dng{background:rgba(var(--c-dng-base),0.12);color:rgb(var(--c-dng-base))}
.hist-inf{background:rgba(var(--c-act-base),0.10);color:rgb(var(--c-act-base))}
.hist-dt-main{font-size:13px;font-weight:700;color:var(--text-main);white-space:nowrap}
.hist-dt-time{font-size:11px;color:var(--text-muted);margin-top:1px}
.hv-ok{color:#059669}
.hv-wrn{color:rgb(var(--c-wrn-base))}
.hv-dng{color:rgb(var(--c-dng-base))}
.hcol-div{width:1px;padding:0;background:var(--line-soft)}
.hpack-inner{display:flex;flex-direction:column;gap:4px;min-width:0}
.hpack-volt-row{display:flex;align-items:center;gap:8px}
.hpack-volt{font-size:14px;font-weight:800;width:50px;flex-shrink:0}
.hpack-bar-bg{flex:1;height:5px;border-radius:999px;background:rgba(15,23,40,0.10);min-width:36px}
[data-theme='dark'] .hpack-bar-bg{background:rgba(255,255,255,0.12)}
.hpack-bar-fill{height:5px;border-radius:999px}
.hpack-meta{display:flex;align-items:center;gap:5px;flex-wrap:wrap;min-height:16px}
.hpack-trend-up{font-size:11px;font-weight:700;color:#059669}
.hpack-trend-dn{font-size:11px;font-weight:700;color:rgb(var(--c-dng-base))}
.hpack-trend-st{font-size:11px;font-weight:700;color:var(--text-muted)}
.hpack-dot{font-size:10px;color:var(--text-soft)}
.hpack-note{font-size:11px;color:var(--text-muted)}
.hpack-off{font-size:12px;color:var(--text-soft);font-style:italic;line-height:1;display:flex;align-items:center;height:100%}
.hist-pager{display:flex;align-items:center;justify-content:space-between;padding-top:12px;margin-top:4px;border-top:1px solid var(--line-soft);font-size:12px;color:var(--text-muted)}
.hist-pager-btns{display:flex;gap:8px}
.hist-pager-btns button{font-size:11px;font-weight:800;padding:6px 14px;border-radius:12px;border:1px solid var(--card-border);background:var(--card-bg);color:var(--text-main);cursor:pointer;transition:.15s ease;white-space:nowrap}
.hist-pager-btns button:hover{background:rgba(var(--c-act-base),0.08);border-color:rgba(var(--c-act-base),0.20);color:rgb(var(--c-act-base))}
.hist-pager-btns button:disabled{opacity:.35;cursor:default;pointer-events:none}
.hist-col-badge{font-size:10px;font-weight:900;padding:2px 8px;border-radius:999px;margin-left:6px;vertical-align:middle}
.hist-net-badge{background:rgba(16,185,129,0.12);color:#059669}
.hist-ups-badge{background:rgba(var(--c-act-base),0.10);color:rgb(var(--c-act-base))}
@media(max-width:600px){
  .hist-tab{font-size:10px;padding:8px 10px;letter-spacing:.06em}
  .hist-tbl th{padding:7px 6px;font-size:9px}
  .hist-tbl td{padding:10px 6px}
  .hpack-volt{font-size:13px;width:44px}
  .hpack-bar-bg{min-width:20px}
  .hist-col-badge{display:none}
  .hist-pager{flex-direction:column;align-items:flex-start;gap:8px}
  .hist-pager-btns{width:100%;justify-content:flex-end}
}
</style>
)HCSS");

    server.sendContent("<div class='grid-container' style='grid-template-columns:1fr'>");

    // ── SD File Explorer ─────────────────────────────────────────────────────
    server.sendContent("<div class='card'><h3>SD Card File Explorer</h3>");
    if (sdStatus) {
      streamSdFilesHtml();
      server.sendContent("<button class='action-btn btn-soft-dng' style='margin-top:14px' onclick=\"location.href='/clear_sd_auth'\">FORMAT SD CARD</button>");
    } else {
      server.sendContent("<p style='color:rgb(var(--c-dng-base))'>SD Card not detected.</p>");
    }
    server.sendContent("</div>");

    // ── Tabbed history card ──────────────────────────────────────────────────
    server.sendContent("<div class='card'>");
    server.sendContent("<h3>Power History</h3>");

    // tab strip
    server.sendContent(
      "<div class='hist-tabs'>"
        "<div class='hist-tab active' onclick='switchHistTab(\"D\",this)'>Daily Analytics</div>"
        "<div class='hist-tab' onclick='switchHistTab(\"O\",this)'>Outage Timeline</div>"
        "<div class='hist-tab' onclick='switchHistTab(\"B\",this)'>Battery Health</div>"
      "</div>"
    );

    if (!sdStatus) {
      server.sendContent("<p style='color:rgb(var(--c-dng-base));margin-top:14px'>SD Card not detected.</p>");
    } else {

      // ── Tab D: Daily Analytics ─────────────────────────────────────────────
      server.sendContent("<div id='htab-D' class='htab-panel'>");
      server.sendContent(
        "<div class='table-wrapper'><table class='hist-tbl'>"
          "<thead><tr>"
            "<th style='width:100px'>Date</th>"
            "<th style='width:80px'>Outages</th>"
            "<th>On Battery</th>"
            "<th>PC Uptime</th>"
            "<th>NAS Uptime</th>"
            "<th>UPS Uptime</th>"
          "</tr></thead>"
          "<tbody id='hbody-D'></tbody>"
        "</table></div>"
      );
      server.sendContent(
        "<div class='hist-pager'>"
          "<span id='hpg-info-D'></span>"
          "<div class='hist-pager-btns'>"
            "<button id='hpg-prev-D' onclick='prevPage(\"D\")'>&#8592; Prev</button>"
            "<button id='hpg-next-D' onclick='nextPage(\"D\")'>Next &#8594;</button>"
          "</div>"
        "</div>"
      );
      streamHistoryTableHtml();
      server.sendContent("</div>"); // htab-D

      // ── Tab O: Outage Timeline ─────────────────────────────────────────────
      server.sendContent("<div id='htab-O' class='htab-panel' style='display:none'>");
      server.sendContent(
        "<div class='table-wrapper'><table class='hist-tbl'>"
          "<thead><tr>"
            "<th style='width:90px'>Start</th>"
            "<th style='width:70px'>Duration</th>"
            "<th style='width:60px'>NAS</th>"
            "<th style='width:60px'>PC</th>"
            "<th style='width:65px'>Cutoff</th>"
            "<th style='width:75px'>Min NET</th>"
            "<th style='width:75px'>Min UPS</th>"
          "</tr></thead>"
          "<tbody id='hbody-O'></tbody>"
        "</table></div>"
      );
      server.sendContent(
        "<div class='hist-pager'>"
          "<span id='hpg-info-O'></span>"
          "<div class='hist-pager-btns'>"
            "<button id='hpg-prev-O' onclick='prevPage(\"O\")'>&#8592; Prev</button>"
            "<button id='hpg-next-O' onclick='nextPage(\"O\")'>Next &#8594;</button>"
          "</div>"
        "</div>"
      );
      streamOutageTimelineHtml();
      server.sendContent("</div>"); // htab-O

      // ── Tab B: Battery Health ──────────────────────────────────────────────────────
      server.sendContent("<div id='htab-B' class='htab-panel' style='display:none'>");
      server.sendContent(
        "<div class='table-wrapper'><table class='hist-tbl'>"
          "<thead><tr>"
            "<th style='width:88px'>Date</th>"
            "<th style='width:64px'>Duration</th>"
            "<th>NET Pack <span class='hist-col-badge hist-net-badge'>Always on load</span></th>"
            "<th style='width:1px;padding:0'></th>"
            "<th>UPS Pack <span class='hist-col-badge hist-ups-badge'>When UPS on</span></th>"
          "</tr></thead>"
          "<tbody>"
      );
      streamBatteryHealthHtml();
      server.sendContent("</tbody></table></div>");
      server.sendContent("</div>"); // htab-B

    } // sdStatus

    // emit shared pager + tab-switch JS
    emitHistoryPagerScript();

    server.sendContent("</div>"); // card
    server.sendContent("</div>"); // grid-container

    server.sendContent(DASH_FOOT); server.sendContent("");
  });

  server.on("/quick", HTTP_GET, []() {
    if (!checkAuth()) { server.sendHeader("Location", "/login"); server.send(303); return; }
    esp_task_wdt_reset();
    server.setContentLength(CONTENT_LENGTH_UNKNOWN); server.send(200, "text/html", "");
    sendCommonHeader();
    server.sendContent("<div class='grid-container'>");
    server.sendContent(
      "<div class='card full-width'>"
        "<div style='font-size:11px;font-weight:900;text-transform:uppercase;letter-spacing:.16em;color:rgb(var(--c-act-base));margin-bottom:8px'>Guided Actions</div>"
        "<div style='font-size:28px;font-weight:900;letter-spacing:-.05em;color:var(--text-main);margin-bottom:10px'>One-tap scenes for the most common jobs.</div>"
        "<div class='helper-note'>These buttons now run your saved scene definitions. Edit them once and the Dashboard plus Quick page stay in sync.</div>"
      "</div>"
      "<div class='card'>"
        "<h3>Start & Recover</h3>"
        "<div class='helper-note' style='margin-bottom:14px'>For normal bring-up after a shutdown or mains restore.</div>"
        "<div class='btn-grid-2'>"
          "<button class='action-btn btn-solid-act' onclick=\"runCmd('scene_boot_all','" + quickSceneLabel(0, "Start Workspace") + "')\">" + quickSceneLabel(0, "Start Workspace") + "</button>"
          "<button class='action-btn btn-soft-inf' onclick=\"runCmd('scene_chain_on','" + quickSceneLabel(1, "Recover Chain") + "')\">" + quickSceneLabel(1, "Recover Chain") + "</button>"
        "</div>"
        "<div class='btn-grid-2' style='margin-top:14px'>"
          "<button class='action-btn btn-soft-act' onclick=\"runCmd('pc_on','Boot PC')\">BOOT PC</button>"
          "<button class='action-btn btn-soft-act' onclick=\"runCmd('nas_on','Boot NAS')\">BOOT NAS</button>"
        "</div>"
      "</div>"
      "<div class='card' data-cf='1'>"
        "<h3>Quiet & Safe</h3>"
        "<div class='helper-note' style='margin-bottom:14px'>For winding the system down without hunting through several panels.</div>"
        "<div class='btn-grid-2'>"
          "<button class='action-btn btn-soft-wrn' onclick=\"runCmd('scene_quiet','" + quickSceneLabel(2, "Quiet Night") + "')\">" + quickSceneLabel(2, "Quiet Night") + "</button>"
          "<button class='action-btn btn-soft-inf' onclick=\"runCmd('toggle_mode','Toggle Maintenance')\">TOGGLE MAINTENANCE</button>"
        "</div>"
        "<div class='btn-grid-2' style='margin-top:14px'>"
          "<button class='action-btn btn-solid-wrn' onclick=\"runCmd('emergency_hib','Emergency Hibernate')\">EMERGENCY HIBERNATE</button>"
          "<button class='action-btn btn-solid-dng' onclick=\"runCmd('emergency_off','Emergency Shutdown')\">EMERGENCY SHUTDOWN</button>"
        "</div>"
        "<div class='stack-actions' style='margin-top:14px'><button class='action-btn btn-soft-dng' onclick=\"runCmd('abort_scene','Abort Running Scene')\">ABORT SCENE</button></div>"
      "</div>"
      "<div class='card'>"
        "<h3>Power Sources</h3>"
        "<div class='helper-note' style='margin-bottom:14px'>Useful when you want to steer the chain manually.</div>"
        "<div class='btn-grid-3'>"
          "<button class='action-btn btn-soft-inf' onclick=\"runCmd('src_auto','Auto Source')\">AUTO</button>"
          "<button class='action-btn btn-soft-wrn' onclick=\"runCmd('src_net','Network Pack')\">NET PACK</button>"
          "<button class='action-btn btn-soft-act' onclick=\"runCmd('src_ups','Main UPS')\">MAIN UPS</button>"
        "</div>"
        "<div class='btn-grid-2' style='margin-top:14px'>"
          "<button class='action-btn btn-soft-act' onclick=\"runCmd('ups_on','UPS On')\">UPS ON</button>"
          "<button class='action-btn btn-soft-inf' onclick=\"runCmd('mains_on','P110 On')\">P110 ON</button>"
        "</div>"
      "</div>"
      "<div class='card'>"
        "<h3>Use This Page</h3>"
        "<div class='rules-list'>"
          "<div class='rule-item'><span class='rule-label'>"+quickSceneLabel(0, "Start Workspace")+"</span><span class='rule-value'>"+quickSceneSummary(0)+"</span></div>"
          "<div class='rule-item'><span class='rule-label'>"+quickSceneLabel(1, "Recover Chain")+"</span><span class='rule-value'>"+quickSceneSummary(1)+"</span></div>"
          "<div class='rule-item'><span class='rule-label'>"+quickSceneLabel(2, "Quiet Night")+"</span><span class='rule-value'>"+quickSceneSummary(2)+"</span></div>"
          "<div class='rule-item'><span class='rule-label'>Guided Actions</span><span class='rule-value'>This page is your scene launcher. Edit scenes once and the same buttons update everywhere.</span></div>"
        "</div>"
      "</div>"
      "<div class='card full-width'>"
        "<h3>Build Your Own Scene</h3>"
        "<div class='helper-note'>Use the scene editor to build up to five actions per scene with optional delays after each step. For deeper automation, Schedule can still chain tasks with conditions, and the System page can still map Button 2 single, double, and long press.</div>"
        "<div style='margin-top:14px'><a href='/scenes' class='action-btn btn-soft-act'>EDIT SCENES</a></div>"
      "</div>"
    );
    server.sendContent("<div class=\'card-footer\'><button type=\'button\' class=\'cf-cancel\'>Cancel</button><button type=\'button\' class=\'cf-save\'>Save</button></div></div>");
    server.sendContent(DASH_FOOT); server.sendContent("");
  });

  server.on("/scenes", HTTP_GET, []() {
    if (!checkAuth()) { server.sendHeader("Location", "/login"); server.send(303); return; }
    esp_task_wdt_reset();
    server.setContentLength(CONTENT_LENGTH_UNKNOWN); server.send(200, "text/html", "");
    sendCommonHeader();
    server.sendContent("<div class='grid-container'>");
    server.sendContent(
      "<div class='card full-width page-hero'>"
        "<div class='page-kicker'>Scene Builder</div>"
        "<div class='page-title'>Configure the big Quick buttons your way.</div>"
        "<div class='page-sub'>Each scene can run up to five existing actions in order. Optional delay means wait after that step before the next one. The same saved scenes power the Dashboard and Quick page, so you only configure them once.</div>"
        "<div class='stack-actions'>"
          "<a href='/' class='action-btn btn-soft-act'>Dashboard</a>"
          "<a href='/quick' class='action-btn btn-soft-inf'>Quick Page</a>"
          "<a href='/settings' class='action-btn btn-soft-wrn'>System Settings</a>"
        "</div>"
      "</div>"
      "<div class='card full-width'>"
        "<div class='subcard-grid'>"
          "<div class='subcard'><div class='subcard-title'>Delay After Step</div><div class='subcard-copy'>Milliseconds to wait before the next step starts.</div></div>"
          "<div class='subcard'><div class='subcard-title'>Safe Approach</div><div class='subcard-copy'>Scenes only use the same actions you already trust in Schedule and Button 2, so there is no hidden second engine.</div></div>"
          "<div class='subcard'><div class='subcard-title'>Good Pattern</div><div class='subcard-copy'>Example: P110 ON -> UPS Relay ON -> wait -> PC Wake -> NAS Wake.</div></div>"
        "</div>"
      "</div>"
      "<form method='POST' action='/save_scenes' class='full-width' style='display:grid;gap:16px'>"
    );

    const char* sceneFallbacks[QUICK_SCENE_COUNT] = {"Start Workspace", "Recover Chain", "Quiet Night"};
    for (int i = 0; i < QUICK_SCENE_COUNT; i++) {
      String sceneName = quickSceneLabel(i, sceneFallbacks[i]);
      sceneName.replace("&", "&amp;");
      sceneName.replace("\"", "&quot;");
      sceneName.replace("<", "&lt;");
      sceneName.replace(">", "&gt;");
      String summary = quickSceneSummary(i);
      summary.replace("&", "&amp;");
      summary.replace("<", "&lt;");
      summary.replace(">", "&gt;");

      server.sendContent(
        "<div class='card full-width'>"
          "<div class='scene-head'>"
            "<div class='scene-title-wrap'>"
              "<span class='scene-index'>Scene " + String(i + 1) + "</span>"
              "<div style='font-size:22px;font-weight:900;letter-spacing:-.04em;color:var(--text-main)'>" + sceneName + "</div>"
              "<div class='scene-summary-text'>" + summary + "</div>"
            "</div>"
            "<div class='scene-summary'><span class='service-tag'>Dashboard Button</span><span class='service-tag'>Quick Page</span></div>"
          "</div>"
          "<div class='form-group'><label>Scene Name</label><input type='text' name='sc" + String(i) + "_nm' maxlength='27' value='" + sceneName + "'></div>"
          "<div class='scene-step-grid'>"
      );

      for (int s = 0; s < QUICK_SCENE_STEPS; s++) {
        server.sendContent(
          "<div class='scene-step'>"
            "<div class='scene-step-head'><span class='scene-step-badge'>" + String(s + 1) + "</span><div class='scene-step-copy'>Action plus optional delay. Leave action as None to skip this slot.</div></div>"
            "<div class='input-pair'>"
              "<div><label>Action</label><select name='sc" + String(i) + "_a" + String(s) + "'>" + makeSceneActionOptions(quickScenes[i].steps[s]) + "</select></div>"
              "<div><label>Delay After Step (ms)</label><input type='number' name='sc" + String(i) + "_d" + String(s) + "' min='0' max='600000' step='100' value='" + String(quickScenes[i].delays[s]) + "'></div>"
            "</div>"
          "</div>"
        );
      }

      server.sendContent("</div><div class='inline-note'>Tip: for a smooth and safe startup, use power steps first, then a short wait, then device wake actions.</div></div>");
    }

    server.sendContent(
      "<div style='margin-top:24px;padding-bottom:24px;text-align:center'>"
        "<button class='action-btn btn-solid-act' type='submit' style='max-width:420px;margin:0 auto;padding:16px 34px;font-size:15px;min-height:54px'>SAVE SCENES</button>"
      "</div>"
      "</form>"
      "</div>"
    );
    server.sendContent(DASH_FOOT); server.sendContent("");
  });

  server.on("/save_scenes", HTTP_POST, []() {
    if (!checkAuth()) { server.sendHeader("Location", "/login"); server.send(303); return; }
    if (!checkCsrf()) return;

    const char* sceneFallbacks[QUICK_SCENE_COUNT] = {"Start Workspace", "Recover Chain", "Quiet Night"};
    for (int i = 0; i < QUICK_SCENE_COUNT; i++) {
      String name = server.arg("sc" + String(i) + "_nm");
      name.trim();
      name.replace("\r", " ");
      name.replace("\n", " ");
      name.replace("<", "");
      name.replace(">", "");
      name.replace("\"", "");
      name.replace("\'", "");
      if (name.length() == 0) name = sceneFallbacks[i];
      name.toCharArray(quickScenes[i].name, sizeof(quickScenes[i].name));

      for (int s = 0; s < QUICK_SCENE_STEPS; s++) {
        int action = server.arg("sc" + String(i) + "_a" + String(s)).toInt();
        if (action < 0) action = 0;
        quickScenes[i].steps[s] = action;

        unsigned long delayVal = strtoul(server.arg("sc" + String(i) + "_d" + String(s)).c_str(), nullptr, 10);
        if (delayVal > 600000UL) delayVal = 600000UL;
        if (quickScenes[i].steps[s] == 0) delayVal = 0;
        quickScenes[i].delays[s] = delayVal;
      }
    }

    preferences.begin("config", false);
    saveQuickScenes();
    preferences.end();
    addLog("✅ Quick Scene: Scene definitions saved.");
    server.sendHeader("Location", "/scenes");
    server.send(303);
  });

  server.on("/diag", HTTP_GET, []() {
    if (!checkAuth()) { server.sendHeader("Location", "/login"); server.send(303); return; }
    esp_task_wdt_reset();
    server.setContentLength(CONTENT_LENGTH_UNKNOWN); server.send(200, "text/html", "");
    sendCommonHeader();
    server.sendContent("<div class='grid-container'>");
    server.sendContent(
      "<div class='card full-width'>"
        "<div style='font-size:11px;font-weight:900;text-transform:uppercase;letter-spacing:.16em;color:rgb(var(--c-act-base));margin-bottom:8px'>Diagnostics</div>"
        "<div style='font-size:28px;font-weight:900;letter-spacing:-.05em;color:var(--text-main);margin-bottom:10px'>Live health telemetry without heavy charts.</div>"
        "<div class='helper-note'>This page keeps things simple: raw state, link health, memory, and power-path facts that are useful while troubleshooting.</div>"
      "</div>"
      "<div class='card'>"
        "<h3>Connectivity</h3>"
        "<div class='micro-grid'>"
          "<div class='micro-card'><div class='micro-k'>IP Address</div><div class='micro-v' id='diag_ip'>--</div></div>"
          "<div class='micro-card'><div class='micro-k'>WiFi RSSI</div><div class='micro-v' id='diag_rssi'>--</div></div>"
          "<div class='micro-card'><div class='micro-k'>Signal</div><div class='micro-v' id='diag_signal'>--</div></div>"
          "<div class='micro-card'><div class='micro-k'>Brawn Age</div><div class='micro-v' id='diag_brawn_age'>--</div></div>"
        "</div>"
      "</div>"
      "<div class='card'>"
        "<h3>Power Path</h3>"
        "<div class='rules-list'>"
          "<div class='rule-item'><span class='rule-label'>AC Mains</span><span class='rule-value' id='diag_ac_state'>--</span></div>"
          "<div class='rule-item'><span class='rule-label'>UPS Output</span><span class='rule-value' id='diag_ups_state'>--</span></div>"
          "<div class='rule-item'><span class='rule-label'>P110 Sense</span><span class='rule-value' id='diag_p110_state'>--</span></div>"
          "<div class='rule-item'><span class='rule-label'>Active Source</span><span class='rule-value' id='diag_src'>--</span></div>"
        "</div>"
      "</div>"
      "<div class='card'>"
        "<h3>Battery Inputs</h3>"
        "<div class='rules-list'>"
          "<div class='rule-item'><span class='rule-label'>Network Pack</span><span class='rule-value' id='diag_net_v'>--</span></div>"
          "<div class='rule-item'><span class='rule-label'>Main UPS</span><span class='rule-value' id='diag_main_v'>--</span></div>"
          "<div class='rule-item'><span class='rule-label'>Switch Reason</span><span class='rule-value' id='diag_reason'>--</span></div>"
        "</div>"
      "</div>"
      "<div class='card'>"
        "<h3>Runtime</h3>"
        "<div class='micro-grid'>"
          "<div class='micro-card'><div class='micro-k'>Heap Free</div><div class='micro-v' id='diag_heap'>--</div></div>"
          "<div class='micro-card'><div class='micro-k'>PSRAM Free</div><div class='micro-v' id='diag_psram'>--</div></div>"
          "<div class='micro-card'><div class='micro-k'>UART Errors</div><div class='micro-v' id='diag_uart_err'>--</div></div>"
          "<div class='micro-card'><div class='micro-k'>Charger Cmd</div><div class='micro-v' id='diag_charge_cmd'>--</div></div>"
          "<div class='micro-card'><div class='micro-k'>Charger Feedback</div><div class='micro-v' id='diag_charge_fb'>--</div></div>"
        "</div>"
        "<div class='stack-actions' style='margin-top:14px'><button type='button' class='action-btn btn-soft-wrn' onclick=\"runCmd('reboot_brawn','Reboot Brawn ESP32')\">REBOOT BRAWN</button></div>"
      "</div>"
      "<div class='card full-width'>"
        "<h3>Battery Timeline</h3>"
        "<div class='helper-note' style='margin-bottom:14px'>On-demand history from SD logs. It does not auto-refresh, so it will never add background chart load to the Brain or Brawn control path.</div>"
        "<div class='input-pair'>"
          "<div><label>Range</label><select id='diag_range' onchange='toggleDiagRangeInputs()'><option value='30m'>Last 30 minutes</option><option value='2h'>Last 2 hours</option><option value='6h'>Last 6 hours</option><option value='24h' selected>Last 24 hours</option><option value='3d'>Last 3 days</option><option value='7d'>Last 7 days</option><option value='custom'>Custom window</option></select></div>"
          "<div style='display:flex;align-items:flex-end'><button type='button' class='action-btn btn-soft-act' onclick='loadDiagBattery()'>LOAD GRAPH</button></div>"
        "</div>"
        "<div class='input-pair' id='diag_custom_range' style='display:none'>"
          "<div><label>From</label><input type='datetime-local' id='diag_from'></div>"
          "<div><label>To</label><input type='datetime-local' id='diag_to'></div>"
        "</div>"
        "<div id='diagGraphSummary' class='helper-note' style='margin-bottom:12px'>Press Load Graph to fetch battery history.</div>"
        "<div id='diagGraphHost' style='min-height:280px;border-radius:22px;background:linear-gradient(145deg,var(--card-bg),var(--card-bg-soft));box-shadow:var(--shadow-pressed-soft);padding:14px'></div>"
      "</div>"
    );
    server.sendContent("</div>");
    server.sendContent(
      "<script>"
      "function toggleDiagRangeInputs(){"
        "var sel=document.getElementById('diag_range');"
        "var row=document.getElementById('diag_custom_range');"
        "if(!sel||!row)return;"
        "row.style.display=(sel.value==='custom')?'grid':'none';"
      "}"
      "function pad2(n){return (n<10?'0':'')+n;}"
      "function toLocalInputValue(d){return d.getFullYear()+'-'+pad2(d.getMonth()+1)+'-'+pad2(d.getDate())+'T'+pad2(d.getHours())+':'+pad2(d.getMinutes());}"
      "function initDiagRangeDefaults(){"
        "var now=new Date();"
        "var from=new Date(now.getTime()-24*3600*1000);"
        "var iFrom=document.getElementById('diag_from');"
        "var iTo=document.getElementById('diag_to');"
        "if(iFrom)iFrom.value=toLocalInputValue(from);"
        "if(iTo)iTo.value=toLocalInputValue(now);"
        "toggleDiagRangeInputs();"
      "}"
      "function fmtDiagLabel(ts){"
        "var d=new Date(ts*1000);"
        "return d.toLocaleString([], {month:'short',day:'numeric',hour:'2-digit',minute:'2-digit'});"
      "}"
      "function fmtDiagTick(ts,start,end){"
        "var d=new Date(ts*1000);"
        "var span=end-start;"
        "if(span<=86400)return d.toLocaleTimeString([], {hour:'2-digit',minute:'2-digit'});"
        "if(span<=604800)return d.toLocaleString([], {month:'short',day:'numeric',hour:'2-digit'});"
        "return d.toLocaleDateString([], {month:'short',day:'numeric'});"
      "}"
      "function loadDiagBattery(){"
        "var host=document.getElementById('diagGraphHost');"
        "var summary=document.getElementById('diagGraphSummary');"
        "var sel=document.getElementById('diag_range');"
        "if(!host||!summary||!sel)return;"
        "var url='/diag_batt_json?range='+encodeURIComponent(sel.value);"
        "if(sel.value==='custom'){"
          "var from=document.getElementById('diag_from').value;"
          "var to=document.getElementById('diag_to').value;"
          "if(!from||!to){summary.textContent='Pick both From and To for a custom range.';return;}"
          "var fromTs=Math.floor(new Date(from).getTime()/1000);"
          "var toTs=Math.floor(new Date(to).getTime()/1000);"
          "if(!(fromTs>0)||!(toTs>0)||toTs<fromTs){summary.textContent='Invalid custom date range.';return;}"
          "url='/diag_batt_json?start='+fromTs+'&end='+toTs;"
        "}"
        "summary.textContent='Loading battery history...';"
        "host.innerHTML='';"
        "fetch(url).then(function(r){return r.json();}).then(function(d){renderDiagBattery(d);}).catch(function(){summary.textContent='Failed to load battery history.';host.innerHTML='';});"
      "}"
      "function renderDiagBattery(d){"
        "var host=document.getElementById('diagGraphHost');"
        "var summary=document.getElementById('diagGraphSummary');"
        "if(!host||!summary)return;"
        "if(!d||!d.ok||!d.points||!d.points.length){summary.textContent='No battery log data found for that range.';host.innerHTML='';return;}"
        "var pts=d.points;"
        "var w=940,h=320,pL=42,pR=20,pT=20,pB=44,chargeH=26;"
        "var graphBottom=h-pB-chargeH;"
        "var minV=99,maxV=-99;"
        "pts.forEach(function(pnt){if(pnt[1]>0){minV=Math.min(minV,pnt[1]);maxV=Math.max(maxV,pnt[1]);}if(pnt[2]>0){minV=Math.min(minV,pnt[2]);maxV=Math.max(maxV,pnt[2]);}});"
        "if(!isFinite(minV)||!isFinite(maxV)){minV=10;maxV=15;}"
        "minV=Math.floor((minV-0.2)*10)/10;"
        "maxV=Math.ceil((maxV+0.2)*10)/10;"
        "if(maxV-minV<1.0){var mid=(maxV+minV)/2;minV=mid-0.5;maxV=mid+0.5;}"
        "var start=pts[0][0],end=pts[pts.length-1][0];"
        "if(end<=start)end=start+60;"
        "function x(ts){return pL+((ts-start)/(end-start))*(w-pL-pR);}"
        "function y(v){return graphBottom-((v-minV)/(maxV-minV))*(graphBottom-pT);}"
        "var netPath='',upsPath='';"
        "for(var i=0;i<pts.length;i++){"
          "var pt=pts[i],cx=x(pt[0]);"
          "netPath+=(i?' L ':'M ')+cx+' '+y(pt[1]);"
          "upsPath+=(i?' L ':'M ')+cx+' '+y(pt[2]);"
        "}"
        "var chargeTop=graphBottom+8,chargeBottom=h-pB+2;"
        "var chargePath='',chargeRects='',lastChg=(pts[0][3]===1?1:0),segStart=pts[0][0],firstX=x(pts[0][0]);"
        "chargePath='M '+firstX+' '+(lastChg?chargeTop:chargeBottom);"
        "for(var ci=1;ci<pts.length;ci++){"
          "var cpt=pts[ci],cx=x(cpt[0]),chg=(cpt[3]===1?1:0),prevY=(lastChg?chargeTop:chargeBottom),nextY=(chg?chargeTop:chargeBottom);"
          "if(chg!==lastChg){"
            "if(lastChg===1){chargeRects+='<rect x=\"'+x(segStart)+'\" y=\"'+(graphBottom+3)+'\" width=\"'+Math.max(3,cx-x(segStart))+'\" height=\"'+(chargeBottom-graphBottom+4)+'\" rx=\"12\" fill=\"rgba(34,157,118,0.16)\" />';}"
            "chargePath+=' L '+cx+' '+prevY+' L '+cx+' '+nextY;"
            "segStart=cpt[0];"
            "lastChg=chg;"
          "}else{"
            "chargePath+=' L '+cx+' '+nextY;"
          "}"
        "}"
        "if(lastChg===1){chargeRects+='<rect x=\"'+x(segStart)+'\" y=\"'+(graphBottom+3)+'\" width=\"'+Math.max(3,x(end)-x(segStart))+'\" height=\"'+(chargeBottom-graphBottom+4)+'\" rx=\"12\" fill=\"rgba(34,157,118,0.16)\" />';}"
        "var grid='',labels='';"
        "for(var gi=0;gi<5;gi++){var gy=pT+((graphBottom-pT)/4)*gi;grid+='<line x1=\"'+pL+'\" y1=\"'+gy+'\" x2=\"'+(w-pR)+'\" y2=\"'+gy+'\" stroke=\"var(--chart-grid)\" stroke-width=\"1\" />';var val=maxV-((maxV-minV)/4)*gi;labels+='<text x=\"6\" y=\"'+(gy+4)+'\" font-size=\"10\" fill=\"var(--text-muted)\">'+val.toFixed(1)+'V</text>';}"
        "var xGrid='',xLabels='';"
        "for(var xi=0;xi<6;xi++){var ts=start+((end-start)/5)*xi,cx=x(ts),anchor=(xi===0?'start':(xi===5?'end':'middle'));xGrid+='<line x1=\"'+cx+'\" y1=\"'+pT+'\" x2=\"'+cx+'\" y2=\"'+graphBottom+'\" stroke=\"var(--chart-grid)\" stroke-width=\"1\" stroke-dasharray=\"2 4\" />';xLabels+='<text x=\"'+cx+'\" y=\"'+(h-8)+'\" text-anchor=\"'+anchor+'\" font-size=\"10\" fill=\"var(--text-muted)\">'+fmtDiagTick(ts,start,end)+'</text>';}"
        "var axis='<line x1=\"'+pL+'\" y1=\"'+graphBottom+'\" x2=\"'+(w-pR)+'\" y2=\"'+graphBottom+'\" stroke=\"var(--chart-grid)\" stroke-width=\"1.2\" /><line x1=\"'+pL+'\" y1=\"'+chargeTop+'\" x2=\"'+(w-pR)+'\" y2=\"'+chargeTop+'\" stroke=\"rgba(var(--c-act-base),0.16)\" stroke-width=\"1\" /><text x=\"'+(pL-2)+'\" y=\"'+(chargeTop+9)+'\" text-anchor=\"end\" font-size=\"10\" fill=\"rgb(var(--c-act-base))\">CHG</text>';"
        "host.innerHTML='<svg viewBox=\"0 0 '+w+' '+h+'\" style=\"width:100%;height:auto;display:block\"><rect x=\"0\" y=\"0\" width=\"'+w+'\" height=\"'+h+'\" rx=\"20\" fill=\"transparent\" />'+chargeRects+grid+xGrid+axis+'<path d=\"'+netPath+'\" fill=\"none\" stroke=\"rgb(var(--c-act-base))\" stroke-width=\"3.2\" stroke-linecap=\"round\" stroke-linejoin=\"round\" /><path d=\"'+upsPath+'\" fill=\"none\" stroke=\"rgb(var(--c-inf-base))\" stroke-width=\"3.2\" stroke-linecap=\"round\" stroke-linejoin=\"round\" /><path d=\"'+chargePath+'\" fill=\"none\" stroke=\"rgb(var(--c-wrn-base))\" stroke-width=\"2.8\" stroke-linecap=\"round\" stroke-linejoin=\"round\" />'+labels+xLabels+'</svg><div style=\"display:flex;gap:10px;flex-wrap:wrap;margin-top:12px\"><span class=\"service-tag\">Net Pack Voltage</span><span class=\"service-tag\" style=\"color:rgb(var(--c-inf-base));border-color:rgba(var(--c-inf-base),0.18);background:rgba(var(--c-inf-base),0.10)\">Main UPS Voltage</span><span class=\"service-tag\" style=\"color:rgb(var(--c-wrn-base));border-color:rgba(var(--c-wrn-base),0.22);background:rgba(var(--c-wrn-base),0.12)\">Charger Track</span><span class=\"service-tag\" style=\"color:rgb(var(--c-act-base));border-color:rgba(var(--c-act-base),0.18);background:rgba(var(--c-act-base),0.10)\">Charger ON band</span></div>';"
        "summary.textContent='Loaded '+pts.length+' sampled points from '+fmtDiagLabel(start)+' to '+fmtDiagLabel(end)+'.';"
      "}"
      "initDiagRangeDefaults();"
      "</script>"
    );
    server.sendContent(DASH_FOOT); server.sendContent("");
  });

  server.on("/download", HTTP_GET, []() {

    if (!checkAuth()) { server.sendHeader("Location", "/login"); server.send(303); return; }
    if (!sdStatus)  { server.send(500, "text/plain", "SD Card missing"); return; }
    if (!server.hasArg("file")) { server.send(400, "text/plain", "Bad Request"); return; }

    String filePath = server.arg("file");
    if (filePath.indexOf("..") != -1) { server.send(400, "text/plain", "Invalid file path"); return; }
    if (!SD.exists(filePath)) { server.send(404, "text/plain", "File not found"); return; }

    if (logMutex != NULL && xSemaphoreTake(logMutex, pdMS_TO_TICKS(5000)) != pdTRUE) {
      server.send(503, "text/plain", "System busy writing logs. Try again in a few seconds.");
      return;
    }

    File f = SD.open(filePath, FILE_READ);
    if (!f) {
      server.send(500, "text/plain", "Failed to open file");
      xSemaphoreGive(logMutex);
      return;
    }

    server.sendHeader("Content-Type", "application/octet-stream");
    int lastSlash = filePath.lastIndexOf('/');
    String fileName = (lastSlash != -1) ? filePath.substring(lastSlash+1) : filePath;
    server.sendHeader("Content-Disposition", "attachment; filename=\"" + fileName + "\"");
    server.sendHeader("Connection", "close");

    esp_task_wdt_reset();
    server.streamFile(f, "application/octet-stream");
    esp_task_wdt_reset();

    f.close();
    xSemaphoreGive(logMutex);
  });

  server.on("/settings", HTTP_GET, []() {
    if (!checkAuth()) { server.sendHeader("Location", "/login"); server.send(303); return; }
    esp_task_wdt_reset();
    server.setContentLength(CONTENT_LENGTH_UNKNOWN); server.send(200, "text/html", "");
    sendCommonHeader();
    unsigned long settingsBrawnAge = (brawn_last_rx > 0) ? ((millis() - brawn_last_rx) / 1000) : 9999;
    String settingsBrawnState = settingsBrawnAge < 5 ? "Healthy" : (settingsBrawnAge < 15 ? "Delayed" : "Offline");
    String settingsSceneNames = quickSceneLabel(0, "Start Workspace") + " / " + quickSceneLabel(1, "Recover Chain") + " / " + quickSceneLabel(2, "Quiet Night");
    settingsSceneNames.replace("&", "&amp;");
    settingsSceneNames.replace("<", "&lt;");
    settingsSceneNames.replace(">", "&gt;");

    server.sendContent("<form id='sysForm' method='POST' action='/save_settings'>");
    server.sendContent(
"<div class='card full-width page-hero' style='margin-bottom:18px'>"
        "<div class='page-kicker'>System Studio</div>"
        "<div class='page-title'>Tune devices, protection, UI, and services from one place.</div>"
        "<div class='page-sub'>Everything below keeps the same underlying logic. The layout is grouped so it is easier to understand what affects targets, hardware, protection, cloud integrations, and the new scene launcher.</div>"
        "<div class='stack-actions'>"
          "<a href='/scenes' class='action-btn btn-soft-act'>Open Scenes</a>"
          "<a href='/logic' class='action-btn btn-soft-inf'>Open Logic</a>"
          "<a href='/update' class='action-btn btn-soft-wrn'>Firmware Center</a>"
"<a href='/quick' class='action-btn btn-soft-inf'>Quick Actions</a>"
        "</div>"
      "</div>"
      "<div class='card full-width'>"
        "<div class='overview-grid'>"
          "<div class='overview-card'><div class='overview-label'>Theme</div><div class='overview-value'>" + String(ui_theme=="system"?"Match System":(ui_theme=="dark"?"Dark":"Light")) + "</div><div class='overview-meta'>Palette: " + ui_palette + "</div></div>"
          "<div class='overview-card'><div class='overview-label'>Live Refresh</div><div class='overview-value'>" + String(ui_ref) + " ms</div><div class='overview-meta'>Diag points: " + String(ui_graph) + "</div></div>"
          "<div class='overview-card'><div class='overview-label'>Brain / Brawn</div><div class='overview-value'>" + settingsBrawnState + "</div><div class='overview-meta'>Last packet " + String(settingsBrawnAge) + "s ago</div></div>"
          "<div class='overview-card'><div class='overview-label'>Quick Scenes</div><div class='overview-value'>3 profiles</div><div class='overview-meta'>" + settingsSceneNames + "</div></div>"
        "</div>"
      "</div>"
      "<div class='card full-width' style='margin-top:14px'>"
        "<div class='link-grid'>"
          "<a href='#sec-targets' class='jump-link'><strong>Targets</strong><span>Device endpoints, keys, datasets</span></a>"
          "<a href='#sec-hardware' class='jump-link'><strong>Hardware</strong><span>Pins, buses, physical timing</span></a>"
          "<a href='#sec-power' class='jump-link'><strong>Power</strong><span>Batteries, relays, buttons, environment</span></a>"
          "<a href='#sec-network' class='jump-link'><strong>Network</strong><span>WiFi, Telegram, Sinric cloud</span></a>"
          "<a href='#sec-core' class='jump-link'><strong>Core</strong><span>Time sync, security, dashboard theme</span></a>"
          "<a href='#sec-runtime' class='jump-link'><strong>Runtime</strong><span>Polling, alert pacing, scenes</span></a>"
          "<a href='#sec-health' class='jump-link'><strong>Health</strong><span>Brain and Brawn live health</span></a>"
          "<a href='#sec-rgb' class='jump-link'><strong>RGB</strong><span>Board LED modes and colour</span></a>"
        "</div>"
      "</div>"
    );

    server.sendContent("<div class='section-header' id='sec-targets'>Section 1: Targets &amp; Security</div><div class='grid-container'>");
    server.sendContent("<div class='card' data-cf='1'><h3>TrueNAS Target</h3><div class='form-group'><label>IP Address</label><input type='text' name='n_ip' value='"+str_nas_ip+"'></div><div class='form-group'><label>REST Port</label><input type='number' name='n_port' value='"+String(port_nas)+"'></div><div class='form-group'><label>MAC Address</label><input type='text' name='n_mac' value='"+str_nas_mac+"'></div><label class='check-row'><input type='checkbox' name='e_nping' "+String(en_nas_ping?"checked":"")+" > Enable TCP Ping</label><div class=\'card-footer\'><button type=\'button\' class=\'cf-cancel\'>Cancel</button><button type=\'button\' class=\'cf-save\'>Save</button></div></div>");
    server.sendContent("<div class='card' data-cf='1'><h3>PC Target</h3><div class='form-group'><label>IP Address</label><input type='text' name='p_ip' value='"+str_pc_ip+"'></div><div class='form-group'><label>CMD Port</label><input type='number' name='p_port' value='"+String(port_pc)+"'></div><div class='form-group'><label>MAC Address</label><input type='text' name='p_mac' value='"+str_pc_mac+"'></div><label class='check-row'><input type='checkbox' name='e_pping' "+String(en_pc_ping?"checked":"")+" > Enable TCP Ping</label><div class=\'card-footer\'><button type=\'button\' class=\'cf-cancel\'>Cancel</button><button type=\'button\' class=\'cf-save\'>Save</button></div></div>");
    server.sendContent("<div class='card' data-cf='1'><h3>Trusted Devices (No Login)</h3><div class='form-group'><label>PC IP (auto-trusted via PC Target above)</label><input type='text' value='"+str_pc_ip+"' disabled style='opacity:0.5'></div><div class='form-group'><label>Mobile IP</label><input type='text' name='mob_ip' value='"+str_mob_ip+"' placeholder='e.g. 192.168.1.50'></div><div class='helper-note' style='margin-top:4px'>Requests from these IPs will bypass the dashboard login screen.</div><div class=\'card-footer\'><button type=\'button\' class=\'cf-cancel\'>Cancel</button><button type=\'button\' class=\'cf-save\'>Save</button></div></div>");
    server.sendContent("<div class='card' data-cf='secure'><h3>Split-Key Security</h3><div class='form-group'><label>Cloudflare Worker URL</label><input type='text' name='cf_url' value='"+CF_WORKER_URL+"'></div><div class='form-group'><label>CF Fingerprint</label><input type='text' name='cf_fp' value='"+CF_FINGERPRINT+"'></div><div class='form-group'><label>Cloudflare Secret</label><input type='password' name='cf_sec' placeholder='Leave empty to keep'></div><div class='form-group'><label>NAS API Key</label><input type='password' name='nas_key' placeholder='Leave empty to keep'></div><div class=\'card-footer\'><button type=\'button\' class=\'cf-cancel\'>Cancel</button><button type=\'button\' class=\'cf-save\'>Save</button></div></div>");

    server.sendContent("<div class='card full-width'><h3>Encrypted Datasets</h3>"
      "<div class='ds-list'><table style='width:100%'><tr><th>Dataset ID</th><th style='text-align:right'>Remove</th></tr>");
    server.sendContent("<tbody id='ds-list'>");

    for (int i = 0; i < 10; i++) { if (secureDatasets[i].length() > 0) { server.sendContent("<tr><td>" + secureDatasets[i] + "</td><td style='text-align:right'><button type='button' onclick='delDs(" + String(i) + ", this)' class='del-btn'>" + String(ICON_TRASH) + "</button></td></tr>"); } }
    server.sendContent("</tbody></table></div>"
      "<div style='margin-top:14px;display:flex;gap:12px;align-items:center'>"
      "<input type='text' id='dsInput' placeholder='New dataset (e.g. apps)' style='margin:0;flex:1;min-width:0'>"
      "<button type='button' class='action-btn btn-soft-act' onclick='addDs()' style='width:auto;padding:0 20px;min-height:44px;white-space:nowrap;flex-shrink:0'>ADD</button>"
      "</div><div id='dsMsg' style='font-size:12px;margin-top:6px'></div></div>");
    server.sendContent("</div>");

    server.sendContent("<div class='section-header' id='sec-hardware'>Section 2: Timings &amp; Hardware</div><div class='grid-container'>");

    server.sendContent(
      "<div class='card' data-cf='1'><h3>SPI / SD Card Pins</h3>"
      "<div class='input-pair'>"
        "<div><label>SCK</label><input type='number' name='p_sck' value='"+String(pin_spi_sck)+"'></div>"
        "<div><label>MOSI</label><input type='number' name='p_mosi' value='"+String(pin_spi_mosi)+"'></div>"
      "</div>"
      "<div class='input-pair'>"
        "<div><label>MISO</label>"
             "<input type='number' name='p_miso' value='"+String(pin_spi_miso)+"'></div>"
        "<div><label>CS</label><input type='number' name='p_cs' value='"+String(pin_spi_cs)+"'></div>"
      "</div>"

      "<p style='font-size:11px;color:rgb(var(--text-muted));margin:4px 0 14px'>SD card needs 3.3V power. "
        "After changing pins, save &amp; reboot - check Serial monitor for pin config confirmation.</p>"
      "<div class='card-footer'><button type='button' class='cf-cancel'>Cancel</button><button type='button' class='cf-save'>Save</button></div>"
      "</div>"
    );
    server.sendContent("<div class='card'><h3>UART &amp; I2C &amp; DHT Pins</h3>"
      "<p style='font-size:11px;color:var(--text-muted);margin-bottom:12px'>Changes take effect after reboot.</p>"
      "<div class='input-pair'><div><label>UART TX (to Brawn)</label><input type='number' name='p_tx' value='"+String(pin_br_tx)+"'></div>"
      "<div><label>UART RX (from Brawn)</label><input type='number' name='p_rx' value='"+String(pin_br_rx)+"'></div></div>"
      "<div class='input-pair'><div><label>I2C SDA</label><input type='number' name='p_sda' value='"+String(pin_i2c_sda)+"'></div>"
      "<div><label>I2C SCL</label><input type='number' name='p_scl' value='"+String(pin_i2c_scl)+"'></div></div>"
      "<div class='form-group'><label>DHT Pin</label><input type='number' name='p_dht' value='"+String(pin_dht)+"'></div>"
      "<div class=\'card-footer\'><button type=\'button\' class=\'cf-cancel\'>Cancel</button><button type=\'button\' class=\'cf-save\'>Save</button></div></div>");
    server.sendContent("</div>");

    server.sendContent("<div class='section-header' id='sec-power'>Section 3: Power, Environment &amp; Relays</div><div class='grid-container'>");
    server.sendContent("<div class='card' data-cf='1'><h3>Voltage Calibration</h3><div class='form-group'><label>Net Pack LFP Factor</label><input type='number' step='0.001' name='net_fac' value='"+String(conf_net_fac,3)+"'></div><div class='form-group'><label>UPS Pack LFP Factor</label><input type='number' step='0.001' name='ups_fac' value='"+String(conf_ups_fac,3)+"'></div><div class=\'card-footer\'><button type=\'button\' class=\'cf-cancel\'>Cancel</button><button type=\'button\' class=\'cf-save\'>Save</button></div></div>");
    server.sendContent("<div class='card' data-cf='1'><h3>Chemistry Bounds</h3>"
      "<div style='font-size:10px;color:var(--text-muted);margin-bottom:10px;line-height:1.5'>"
        "&#9432; <b>Float (V)</b> = fully charged voltage (charger OFF above this). "
        "<b>Min (V)</b> = low-battery cutover threshold. "
        "<b>Hysteresis</b> = voltage buffer to prevent relay chatter."
      "</div>"
      "<div class='input-pair'><div><label>Net Pack LFP Float (V)</label><input type='number' step='0.1' name='net_flt' value='"+String(net_float,1)+"'></div><div><label>Net Pack LFP Min (V)</label><input type='number' step='0.1' name='net_min' value='"+String(conf_net_min,1)+"'></div></div>"
      "<div class='input-pair'><div><label>UPS Pack LFP Float (V)</label><input type='number' step='0.1' name='ups_flt' value='"+String(ups_float,1)+"'></div><div><label>UPS Pack LFP Min (V)</label><input type='number' step='0.1' name='ups_min' value='"+String(conf_ups_min,1)+"'></div></div>"
      "<div class='form-group'><label>Hysteresis (V)</label><input type='number' step='0.1' name='hyst' value='"+String(hyst_buf,1)+"'></div>"
      "<div class=\'card-footer\'><button type=\'button\' class=\'cf-cancel\'>Cancel</button><button type=\'button\' class=\'cf-save\'>Save</button></div></div>");
    server.sendContent("<div class='card' data-cf='1'><h3>AC Debounce</h3><div class='form-group'><label>Mains Loss (ms)</label><input type='number' name='deb_m' value='"+String(deb_mains)+"'></div><div class='form-group'><label>UPS Output (ms)</label><input type='number' name='deb_u' value='"+String(deb_ups)+"'></div><div class=\'card-footer\'><button type=\'button\' class=\'cf-cancel\'>Cancel</button><button type=\'button\' class=\'cf-save\'>Save</button></div></div>");
    server.sendContent("<div class='card' data-cf='1'><h3>DHT22 Monitor</h3><div class='input-pair'><div><label>Temp Offset (C)</label><input type='number' step='0.1' name='t_off' value='"+String(temp_off,1)+"'></div><div><label>Hum Offset (%)</label><input type='number' step='0.1' name='h_off' value='"+String(hum_off,1)+"'></div></div><div class='input-pair'><div><label>Max Temp (C)</label><input type='number' name='m_tmp' value='"+String(max_temp,1)+"'></div><div><label>Max Hum (%)</label><input type='number' name='m_hum' value='"+String(max_hum,1)+"'></div></div><label class='check-row'><input type='checkbox' name='e_dht' "+String(en_dht_alert?"checked":"")+" > Overheat Alert</label><div class=\'card-footer\'><button type=\'button\' class=\'cf-cancel\'>Cancel</button><button type=\'button\' class=\'cf-save\'>Save</button></div></div>");
    server.sendContent("<div class='card' data-cf='1'><h3>Latching Relay</h3><div class='input-pair'><div><label>SET Pulse (ms)</label><input type='number' name='pls_s' value='"+String(pls_set)+"'></div><div><label>RESET Pulse (ms)</label><input type='number' name='pls_r' value='"+String(pls_rst)+"'></div></div><div class=\'card-footer\'><button type=\'button\' class=\'cf-cancel\'>Cancel</button><button type=\'button\' class=\'cf-save\'>Save</button></div></div>");
    server.sendContent("<div class='card' data-cf='1'><h3>Battery Swap Relay</h3><div class='form-group'><label>Arcing Delay (ms)</label><input type='number' name='d_arc' value='"+String(dly_arc)+"'></div><label class='check-row'><input type='checkbox' name='e_fail' "+String(en_fail_la?"checked":"")+" > Fail-safe to Network Pack</label><div class=\'card-footer\'><button type=\'button\' class=\'cf-cancel\'>Cancel</button><button type=\'button\' class=\'cf-save\'>Save</button></div></div>");
    server.sendContent(
      "<div class='card' data-cf='1'><h3>Push Button</h3>"
      "<div class='input-pair'>"
        "<div><label>Short Press Min (ms)</label><input type='number' name='b_srt' value='"+String(btn_short)+"' min='50' max='5000'></div>"
        "<div><label>Long Press Min (ms)</label><input type='number' name='b_lng' value='"+String(btn_long)+"' min='500' max='30000'></div>"
      "</div>"
      "<label class='check-row'><input type='checkbox' name='e_bcut' "+String(en_btn_cut?"checked":"")+" > Long Press = Emergency UPS Cut (ignore device state)</label>"
      "<hr style='margin:14px 0;border:0;border-top:1px solid var(--card-border)'>"
      "<h4 style='margin:0 0 10px;font-size:12px;text-transform:uppercase;color:var(--text-muted);letter-spacing:1px'>When Button Pressed &amp; UPS is OFF</h4>"
      "<p style='font-size:11px;color:#10b981;margin:0 0 12px'>&#8505; Mains and boot delays removed. All steps are now sense-gated: P110 GPIO19 must confirm before UPS relay fires, and AC_UPS must confirm before devices are booted.</p>"
      "<label class='check-row'><input type='checkbox' name='b_bpc' "+String(btn_boot_pc?"checked":"")+" > Auto Boot PC after UPS ON</label>"
      "<label class='check-row'><input type='checkbox' name='b_bnas' "+String(btn_boot_nas?"checked":"")+" > Auto Boot NAS after UPS ON</label>"
      "<div class='form-group' style='margin-top:12px'><label>WOL Delay after UPS ON (ms)</label>"
      "<p style='font-size:10px;color:var(--text-muted);margin:-4px 0 8px'>How long to wait after UPS output is confirmed before sending Wake-on-LAN. Allows device NIC to initialise. Default: 3000ms.</p>"
      "<input type='number' name='b_uwk' value='"+String(btn_ups_wake)+"' min='500' max='30000'></div>"
      "<div class='card-footer'><button type='button' class='cf-cancel'>Cancel</button><button type='button' class='cf-save'>Save</button></div>"
      "</div>"
    );


    {

      struct { int v; const char* lbl; } b2acts[] = {
        {0,  "Nothing"},

        {1,  "NAS - Wake (WOL)"},
        {2,  "NAS - Shutdown"},
        {3,  "NAS - Restart"},
        {4,  "NAS - Wake + Ensure UPS ON"},
        {6,  "NAS - Force Unlock"},

        {10, "PC - Wake (WOL)"},
        {11, "PC - Shutdown"},
        {12, "PC - Hibernate"},
        {13, "PC - Restart"},
        {14, "PC - Sleep"},

        {20, "UPS Relay - ON (Graceful, waits P110)"},
        {21, "UPS Relay - OFF (Graceful)"},
        {22, "UPS Relay - Force ON (immediate)"},
        {23, "UPS Relay - Force OFF (immediate)"},

        {30, "Battery - Auto Mode"},
        {31, "Battery - Force Network Pack"},
        {32, "Battery - Force Main UPS"},
        {33, "Battery - Reset Depleted Flag"},

        {40, "Speaker - ON"},
        {41, "Speaker - OFF"},
        {42, "Speaker - Toggle"},

        {60, "Charger - ON"},
        {61, "Charger - OFF"},

        {70, "Mains Plug (P110) - ON"},
        {71, "Mains Plug (P110) - OFF"},

        {90, "Scene - Start Workspace"},
        {91, "Scene - Recover Chain"},
        {92, "Scene - Quiet Night"},

        {51, "Telegram - Send /status"},
        {80, "Telegram - Send /help"},

        {50, "System - ESP Reboot"},
        {52, "System - Clear Emergency"},
        {53, "System - Maintenance ON"},
        {54, "System - Maintenance OFF"},
        {55, "System - Trigger Emergency"},
        {56, "System - Maintenance Toggle"},
      };
      int nActs = sizeof(b2acts)/sizeof(b2acts[0]);
      auto makeB2Opts = [&](int cur) -> String {
        String s;
        for (int i = 0; i < nActs; i++) {
          s += "<option value='" + String(b2acts[i].v) + "'" + String(cur==b2acts[i].v?" selected":"") + ">" + b2acts[i].lbl + "</option>";
        }
        return s;
      };
      String selSingle = makeB2Opts(btn2_act_single);
      String selDouble = makeB2Opts(btn2_act_double);
      String selLong   = makeB2Opts(btn2_act_long);
      String selStyle  = "style='width:100%;padding:10px 12px;border-radius:10px;border:1px solid var(--card-border);background:var(--card-bg);color:var(--text-main);font-size:13px'";
      server.sendContent(
        "<div class='card' data-cf='1'><h3>Push Button 2 (Brawn GPIO14)</h3>"
        "<div class='input-pair'>"
          "<div><label>Short Press Min (ms)</label><input type='number' name='b2_srt' value='"+String(btn2_short)+"' min='50' max='5000'></div>"
          "<div><label>Long Press Min (ms)</label><input type='number' name='b2_lng' value='"+String(btn2_long)+"' min='500' max='30000'></div>"
        "</div>"
        "<div class='form-group' style='margin-top:10px'><label>Double-Press Window (ms)</label>"
        "<p style='font-size:10px;color:var(--text-muted);margin:-4px 0 8px'>Time after a short press to wait for a second press to count as double. Default: 400ms.</p>"
        "<input type='number' name='b2_dbl' value='"+String(btn2_dbl_window)+"' min='100' max='2000'></div>"
        "<hr style='margin:14px 0;border:0;border-top:1px solid var(--card-border)'>"
        "<div class='form-group'><label>Single Press Action</label>"
          "<select name='b2_as' "+selStyle+">" + selSingle + "</select></div>"
        "<div class='form-group'><label>Double Press Action</label>"
          "<select name='b2_ad' "+selStyle+">" + selDouble + "</select></div>"
        "<div class='form-group'><label>Long Press Action</label>"
          "<select name='b2_al' "+selStyle+">" + selLong + "</select></div>"
        "<div class=\'card-footer\'><button type=\'button\' class=\'cf-cancel\'>Cancel</button><button type=\'button\' class=\'cf-save\'>Save</button></div></div>"
      );
    }

    server.sendContent("</div>");

    server.sendContent("<div class='section-header' id='sec-network'>Section 4: Network &amp; IoT</div><div class='grid-container'>");
    server.sendContent("<div class='card' data-cf='1'><h3>WiFi Config</h3><div class='form-group'><label>SSID</label><input type='text' name='ssid' value='"+str_ssid+"'></div><div class='form-group'><label>Password</label><input type='password' name='w_pass' placeholder='Leave empty to keep'></div><div class=\'card-footer\'><button type=\'button\' class=\'cf-cancel\'>Cancel</button><button type=\'button\' class=\'cf-save\'>Save</button></div></div>");

    server.sendContent("<div class='card' data-cf='1'><h3>Telegram</h3><div class='form-group'><label>Bot Token</label><input type='password' name='bot' placeholder='Leave empty to keep'></div><div class='form-group'><label>Chat ID</label><input type='text' name='chat' placeholder='Leave empty to keep'></div><div class='input-pair'><div><label>Poll (ms)</label><input type='number' name='t_poll' value='"+String(tele_poll)+"'></div><div><label>Timeout (ms)</label><input type='number' name='t_to' value='"+String(tele_to)+"'></div></div><label class='check-row'><input type='checkbox' name='e_t_pwr' "+String(en_tele_pwr?"checked":"")+" > Power Alerts</label><label class='check-row'><input type='checkbox' name='e_t_chem' "+String(en_tele_chem?"checked":"")+" > Chemistry Alerts</label><label class='check-row'><input type='checkbox' name='e_t_sum' "+String(en_tele_sum?"checked":"")+" > Daily Summary</label><div class=\'card-footer\'><button type=\'button\' class=\'cf-cancel\'>Cancel</button><button type=\'button\' class=\'cf-save\'>Save</button></div></div>");

    server.sendContent("<div class='card' data-cf='1'><h3>SinricPro</h3>"
      "<div class='form-group'><label>App Key</label><input type='password' name='sin_k' placeholder='Leave empty to keep'></div>"
      "<div class='form-group'><label>App Secret</label><input type='password' name='sin_s' placeholder='Leave empty to keep'></div>"
      "<div class='form-group'><label>P110 Power On ID</label>"
      "<p style='font-size:10px;color:var(--text-muted);margin:-4px 0 8px'>Triggered ON when UPS relay turns ON. This is the Tapo P110 Device ID that powers the mains smart plug ON via cloud.</p>"
      "<input type='text' name='sin_m' value='"+sinric_mains+"'></div>"
      "<div class='form-group'><label>P110 Power Off ID</label>"
      "<p style='font-size:10px;color:var(--text-muted);margin:-4px 0 8px'>Standalone cloud switch. Triggered when UPS is OFF &mdash; used to report OFF state to cloud.</p>"
      "<input type='text' name='sin_u' value='"+sinric_ups+"'></div>"
      "<div class=\'card-footer\'><button type=\'button\' class=\'cf-cancel\'>Cancel</button><button type=\'button\' class=\'cf-save\'>Save</button></div></div>");

    server.sendContent("</div>");

    struct tm t_sys; getLocalTime(&t_sys);
    struct tm t_rtc; bool rtc_ok = readRtc(&t_rtc);
    String rtc_str = "ERROR";
    if (rtc_ok) {

      time_t rtc_ep = timegm_portable(&t_rtc);
      struct tm t_loc; localtime_r(&rtc_ep, &t_loc);
      rtc_str = tmToStr(t_loc);
    }
    server.sendContent("<div class='section-header' id='sec-core'>Section 5: Core Architecture &amp; Security</div><div class='grid-container'>");
    server.sendContent("<div class='card' data-cf='1'><h3>Hardware Time Sync</h3><div style='display:grid;grid-template-columns:1fr 1fr;gap:12px;margin-bottom:14px'><div style='background:linear-gradient(145deg,var(--card-bg),var(--card-bg-soft));padding:12px;border:1px solid transparent;border-radius:16px;box-shadow:var(--shadow-tiny)'><div style='font-size:10px;font-weight:800;opacity:0.6;margin-bottom:4px;text-transform:uppercase'>RAM</div><div style='font-size:13px;font-weight:700'>" + tmToStr(t_sys) + "</div></div><div style='background:linear-gradient(145deg,var(--card-bg),var(--card-bg-soft));padding:12px;border:1px solid transparent;border-radius:16px;box-shadow:var(--shadow-tiny)'><div style='font-size:10px;font-weight:800;opacity:0.6;margin-bottom:4px;text-transform:uppercase'>RTC</div><div style='font-size:13px;font-weight:700;color:rgb(var(--c-act-base))'>" + rtc_str + "</div></div></div><button type='button' class='action-btn btn-soft-act' onclick=\"runCmd('sync_ntp','Sync NTP')\">SYNC NTP TO RAM</button><div style='display:flex;gap:10px;margin-top:8px'><button type='button' class='action-btn btn-soft-inf' onclick=\"runCmd('ntp_to_rtc','Full Sync')\">NTP TO RTC</button><button type='button' class='action-btn btn-soft-wrn' onclick=\"runCmd('write_rtc','Write RTC')\">RAM TO RTC</button></div></div>");
    server.sendContent("<div class='card' data-cf='1'><h3>NTP Settings</h3><div class='form-group'><label>Primary</label><input type='text' name='ntp_p' value='"+ntp_pri+"'></div><div class='form-group'><label>Secondary</label><input type='text' name='ntp_s' value='"+ntp_sec+"'></div><div class='input-pair'><div><label>GMT Offset (s)</label><input type='number' name='gmt_o' value='"+String(gmt_off)+"'></div><div><label>DST Offset (s)</label><input type='number' name='dst_o' value='"+String(dst_off)+"'></div></div><div class=\'card-footer\'><button type=\'button\' class=\'cf-cancel\'>Cancel</button><button type=\'button\' class=\'cf-save\'>Save</button></div></div>");
    server.sendContent("<div class='card' data-cf='1'><h3>Watchdogs (WDT)</h3>"
      "<div class='form-group'><label>WiFi Drop Reboot (min)</label>"
      "<p style='font-size:10px;color:var(--text-muted);margin-bottom:6px'>Reboot Brain if WiFi is lost for this many minutes.</p>"
      "<input type='number' name='wdt_brn' value='"+String(wdt_brain)+"' min='1'></div>"
      "<label class='check-row'><input type='checkbox' name='e_wd_r' "+String(en_wdt_reboot?"checked":"")+" > Enable WiFi drop reboot</label>"
      "<div class=\'card-footer\'><button type=\'button\' class=\'cf-cancel\'>Cancel</button><button type=\'button\' class=\'cf-save\'>Save</button></div></div>");
    server.sendContent("<div class='card' data-cf='1'><h3>UART Bridge</h3>"
      "<div class='form-group'><label>Baud Rate</label><select name='ub'><option value='115200' selected>115200</option></select></div>"
      "<p style='font-size:10px;color:var(--text-muted);margin-top:6px'>Fixed for Brain/Brawn compatibility. UART timeout is now managed internally so there is no dead tuning field here anymore.</p>"
      "<div class=\'card-footer\'><button type=\'button\' class=\'cf-cancel\'>Cancel</button><button type=\'button\' class=\'cf-save\'>Save</button></div></div>");
    server.sendContent("<div class='card' data-cf='1'><h3>SD Logging</h3><div class='form-group'><label>Max Log Size (MB)</label><input type='number' name='l_sz' value='"+String(log_max_sz)+"'></div><div class=\'card-footer\'><button type=\'button\' class=\'cf-cancel\'>Cancel</button><button type=\'button\' class=\'cf-save\'>Save</button></div></div>");
    server.sendContent("<div class='card' data-cf='1'><h3>Dashboard Security</h3><div class='form-group'><label>Old Password</label><input type='password' name='old_wp' placeholder='Required to change'></div><div class='form-group'><label>New Password</label><input type='password' name='new_wp' placeholder='New Password'></div><div class=\'card-footer\'><button type=\'button\' class=\'cf-cancel\'>Cancel</button><button type=\'button\' class=\'cf-save\'>Save</button></div></div>");

    server.sendContent("<div class='card' data-cf='secure'><h3>Hardware Key (Part A)</h3><div class='form-group'><label>Part A Key</label><input type='password' name='new_pa' placeholder='Leave empty to keep'></div><div class=\'card-footer\'><button type=\'button\' class=\'cf-cancel\'>Cancel</button><button type=\'button\' class=\'cf-save\'>Save</button></div></div>");
    server.sendContent(
      "<div class='card full-width' data-cf='1'><h3>Render Settings</h3>"
      "<div class='input-pair'>"
        "<div><label>Default Theme</label><select name='ui_th' onchange='previewThemeMode(this.value)'><option value='system' "+String(ui_theme=="system"?"selected":"")+" >Match System</option><option value='dark' "+String(ui_theme=="dark"?"selected":"")+" >Force Dark</option><option value='light' "+String(ui_theme=="light"?"selected":"")+" >Force Light</option></select></div>"
        "<div><label>Accent Palette</label><select id='ui_pal' name='ui_pal' onchange='previewPalette(this.value)'><option value='matte' "+String(ui_palette=="matte"?"selected":"")+" >Matte Calm</option><option value='bright' "+String(ui_palette=="bright"?"selected":"")+" >Bright Pop</option><option value='ocean' "+String(ui_palette=="ocean"?"selected":"")+" >Ocean Blue</option><option value='sage' "+String(ui_palette=="sage"?"selected":"")+" >Sage Green</option><option value='sunset' "+String(ui_palette=="sunset"?"selected":"")+" >Sunset Amber</option><option value='rose' "+String(ui_palette=="rose"?"selected":"")+" >Rose Pink</option><option value='mono' "+String(ui_palette=="mono"?"selected":"")+" >Monochrome</option><option value='midnight' "+String(ui_palette=="midnight"?"selected":"")+" >Midnight Indigo</option></select></div>"
      "</div>"
      "<div class='helper-note' style='margin-bottom:12px'>Theme mode controls light or dark behavior. Accent palette changes the colour family across buttons, highlights, badges, and dashboard widgets.</div>"
      "<div class='stack-actions' style='margin-bottom:12px'><a href='/scenes' class='action-btn btn-soft-act'>Scene Builder</a><a href='/quick' class='action-btn btn-soft-inf'>Preview Quick Page</a></div>"
      "<div class='palette-grid'>"
        "<button type='button' class='palette-option' data-pal='matte' onclick=\"pickPalette('matte')\"><span class='palette-label'>Matte Calm</span><span class='palette-strip'><span class='palette-dot' style='background:#253842'></span><span class='palette-dot' style='background:#2ca779'></span><span class='palette-dot' style='background:#e8b062'></span><span class='palette-dot' style='background:#aac8de'></span></span><span class='palette-meta'>Soft neutral look similar to the current clean matte style.</span></button>"
        "<button type='button' class='palette-option' data-pal='bright' onclick=\"pickPalette('bright')\"><span class='palette-label'>Bright Pop</span><span class='palette-strip'><span class='palette-dot' style='background:#2563eb'></span><span class='palette-dot' style='background:#06b6d4'></span><span class='palette-dot' style='background:#f97316'></span><span class='palette-dot' style='background:#e11d48'></span></span><span class='palette-meta'>Crisp modern blue with stronger contrast and a brighter energy.</span></button>"
        "<button type='button' class='palette-option' data-pal='ocean' onclick=\"pickPalette('ocean')\"><span class='palette-label'>Ocean Blue</span><span class='palette-strip'><span class='palette-dot' style='background:#0f766e'></span><span class='palette-dot' style='background:#155e75'></span><span class='palette-dot' style='background:#3b82f6'></span><span class='palette-dot' style='background:#f59e0b'></span></span><span class='palette-meta'>Cool cyan and blue accents for a technical but still relaxed feel.</span></button>"
        "<button type='button' class='palette-option' data-pal='sage' onclick=\"pickPalette('sage')\"><span class='palette-label'>Sage Green</span><span class='palette-strip'><span class='palette-dot' style='background:#365314'></span><span class='palette-dot' style='background:#16a34a'></span><span class='palette-dot' style='background:#fde68a'></span><span class='palette-dot' style='background:#38bdf8'></span></span><span class='palette-meta'>Natural green palette with softer energy and easy readability.</span></button>"
        "<button type='button' class='palette-option' data-pal='sunset' onclick=\"pickPalette('sunset')\"><span class='palette-label'>Sunset Amber</span><span class='palette-strip'><span class='palette-dot' style='background:#ea580c'></span><span class='palette-dot' style='background:#fb7185'></span><span class='palette-dot' style='background:#fdba74'></span><span class='palette-dot' style='background:#fbcfe8'></span></span><span class='palette-meta'>Warm orange and rose tones that still stay lightweight and matte.</span></button>"
        "<button type='button' class='palette-option' data-pal='rose' onclick=\"pickPalette('rose')\"><span class='palette-label'>Rose Pink</span><span class='palette-strip'><span class='palette-dot' style='background:#e11d48'></span><span class='palette-dot' style='background:#be123c'></span><span class='palette-dot' style='background:#e9d5ff'></span><span class='palette-dot' style='background:#fde68a'></span></span><span class='palette-meta'>Elegant rose accents for a more premium soft-luxury dashboard feel.</span></button>"
        "<button type='button' class='palette-option' data-pal='mono' onclick=\"pickPalette('mono')\"><span class='palette-label'>Monochrome</span><span class='palette-strip'><span class='palette-dot' style='background:#1f2937'></span><span class='palette-dot' style='background:#334155'></span><span class='palette-dot' style='background:#94a3b8'></span><span class='palette-dot' style='background:#e4e4e7'></span></span><span class='palette-meta'>Mostly grayscale with subtle contrast for a very clean industrial look.</span></button>"
        "<button type='button' class='palette-option' data-pal='midnight' onclick=\"pickPalette('midnight')\"><span class='palette-label'>Midnight Indigo</span><span class='palette-strip'><span class='palette-dot' style='background:#3730a3'></span><span class='palette-dot' style='background:#4f46e5'></span><span class='palette-dot' style='background:#c7d2fe'></span><span class='palette-dot' style='background:#f43f5e'></span></span><span class='palette-meta'>Deep indigo highlight palette that looks especially rich in dark mode.</span></button>"
      "</div>"
      "<div class='input-pair' style='margin-top:14px'><div><label>Live Refresh (ms)</label><input type='number' name='ui_r' value='"+String(ui_ref)+"' min='1000' step='500'></div><div><label>Diag Points</label><input type='number' name='ui_g' value='"+String(ui_graph)+"' min='60' max='480' step='20'></div></div>"
      "<div class=\'card-footer\'><button type=\'button\' class=\'cf-cancel\'>Cancel</button><button type=\'button\' class=\'cf-save\'>Save</button></div>"
      "</div>"
    );

    server.sendContent("</div>");
    server.sendContent("<div class='section-header' id='sec-runtime'>Section 6: Runtime Tuning</div><div class='grid-container'>");
    server.sendContent("<div class='card' data-cf='1'><h3>Device Ping Throttle</h3>"
      "<p style='font-size:11px;color:var(--text-muted);margin-bottom:10px'>Interval between TCP-ping checks. Lower = faster detection, higher = less load.</p>"
      "<div class='form-group'><label>Check Interval (ms)</label><input type='number' name='d_chk' value='"+String(dev_check_int)+"'></div>"
      "<p style='font-size:10px;color:var(--text-muted)'>Recommended: 3000&ndash;10000ms</p><div class=\'card-footer\'><button type=\'button\' class=\'cf-cancel\'>Cancel</button><button type=\'button\' class=\'cf-save\'>Save</button></div></div>");
    server.sendContent("<div class='card' data-cf='1'><h3>Alert Throttle</h3>"
      "<p style='font-size:11px;color:var(--text-muted);margin-bottom:10px'>Min time between repeat alerts. One-off events are never throttled.</p>"
      "<div class='form-group'><label>Min Alert Interval (ms)</label><input type='number' name='t_almin' value='"+String(tele_alert_min)+"' min='60000' step='60000'></div>"
      "<p style='font-size:10px;color:var(--text-muted)'>Default: 300000ms (5 min)</p><div class=\'card-footer\'><button type=\'button\' class=\'cf-cancel\'>Cancel</button><button type=\'button\' class=\'cf-save\'>Save</button></div></div>");
    server.sendContent(
      "<div class='card full-width'>"
        "<h3>Quick Scene Launcher</h3>"
        "<div class='subcard-grid'>"
          "<div class='subcard'><div class='subcard-title'>" + quickSceneLabel(0, "Start Workspace") + "</div><div class='subcard-copy'>" + quickSceneSummary(0) + "</div></div>"
          "<div class='subcard'><div class='subcard-title'>" + quickSceneLabel(1, "Recover Chain") + "</div><div class='subcard-copy'>" + quickSceneSummary(1) + "</div></div>"
          "<div class='subcard'><div class='subcard-title'>" + quickSceneLabel(2, "Quiet Night") + "</div><div class='subcard-copy'>" + quickSceneSummary(2) + "</div></div>"
        "</div>"
        "<div class='inline-note'>These three saved scenes power the Dashboard and Quick page. Edit them once to keep the control surface consistent everywhere.</div>"
        "<div class='stack-actions' style='margin-top:14px'><a href='/scenes' class='action-btn btn-soft-act'>Edit Scenes</a><a href='/quick' class='action-btn btn-soft-inf'>Open Quick Page</a></div>"
      "</div>"
    );
    server.sendContent("</div>");

    server.sendContent("</form>");
    server.sendContent(
      "<div id='cf-pw-modal' style='display:none;position:fixed;top:0;left:0;width:100%;height:100%;"
        "background:rgba(8,12,14,0.52);z-index:10100;align-items:center;justify-content:center'>"
        "<div style='background:var(--card-bg);border:1px solid var(--card-border);border-radius:22px;"
          "padding:28px 26px;max-width:380px;width:90%;text-align:center'>"
          "<div style='font-size:28px;margin-bottom:10px'>&#128274;</div>"
          "<div style='font-size:16px;font-weight:900;color:var(--text-main);margin-bottom:6px'>Confirm Dashboard Password</div>"
          "<div style='font-size:12px;color:var(--text-muted);margin-bottom:18px;line-height:1.5'>"
            "This card contains sensitive credentials. Enter your dashboard password to save.</div>"
          "<input id='cf-pw-input' type='password' placeholder='Dashboard password' "
            "style='width:100%;padding:11px 13px;border-radius:14px;border:1px solid var(--card-border);"
            "background:var(--card-bg);color:var(--text-main);font-size:13px;font-weight:700;"
            "margin-bottom:8px;box-sizing:border-box'>"
          "<div id='cf-pw-err' style='font-size:11px;color:rgb(var(--c-dng-base));min-height:16px;margin-bottom:12px'></div>"
          "<div style='display:flex;gap:10px;justify-content:center'>"
            "<button onclick='cfPwCancel()' style='flex:1;padding:10px;border-radius:12px;"
              "border:1px solid var(--card-border);background:var(--card-bg);color:var(--text-main);"
              "font-weight:800;font-size:13px;cursor:pointer'>Cancel</button>"
            "<button onclick='cfPwConfirm()' style='flex:1;padding:10px;border-radius:12px;"
              "border:1px solid transparent;background:var(--grad-act);color:#fff;"
              "font-weight:800;font-size:13px;cursor:pointer'>Confirm</button>"
          "</div>"
        "</div>"
      "</div>"
    );

    server.sendContent("<script>");
    server.sendContent(
      "(function(){"
        "var CSRF=(typeof CSRF_TOKEN!=='undefined'&&CSRF_TOKEN)?CSRF_TOKEN:(window.CSRF_TOKEN||'');"
        "var _pendingSave=null;"
        "window.cfPwCancel=function(){"
          "document.getElementById('cf-pw-modal').style.display='none';"
          "document.getElementById('cf-pw-input').value='';"
          "document.getElementById('cf-pw-err').textContent='';"
          "_pendingSave=null;"
        "};"
        "window.cfPwConfirm=function(){"
          "var pw=document.getElementById('cf-pw-input').value;"
          "if(!pw){document.getElementById('cf-pw-err').textContent='Password required.';return;}"
          "if(_pendingSave){_pendingSave(pw);}"
          "document.getElementById('cf-pw-modal').style.display='none';"
          "document.getElementById('cf-pw-input').value='';"
          "document.getElementById('cf-pw-err').textContent='';"
          "_pendingSave=null;"
        "};"
        "document.addEventListener('keydown',function(e){"
          "if(e.key==='Enter'&&document.getElementById('cf-pw-modal').style.display==='flex')"
            "{e.preventDefault();window.cfPwConfirm();}"
        "});"
        "function initCard(card){"
          "var secure=card.getAttribute('data-cf')==='secure';"
          "var inputs=card.querySelectorAll('input,select,textarea');"
          "var snap={};"
          "inputs.forEach(function(el){"
            "var k=el.name||el.id;"
            "if(!k)return;"
            "snap[k]=el.type==='checkbox'?el.checked:el.value;"
          "});"
          "var saveBtn=card.querySelector('.cf-save');"
          "var cancelBtn=card.querySelector('.cf-cancel');"
          "if(!saveBtn||!cancelBtn)return;"
          "function isDirty(){"
            "var d=false;"
            "inputs.forEach(function(el){"
              "var k=el.name||el.id;"
              "if(!k||snap[k]===undefined)return;"
              "var cur=el.type==='checkbox'?el.checked:el.value;"
              "if(cur!==snap[k])d=true;"
            "});"
            "return d;"
          "}"
          "function setActive(v){"
            "saveBtn.classList.toggle('cf-active',v);"
            "cancelBtn.classList.toggle('cf-active',v);"
          "}"
          "function reset(){"
            "inputs.forEach(function(el){"
              "var k=el.name||el.id;"
              "if(!k||snap[k]===undefined)return;"
              "if(el.type==='checkbox')el.checked=snap[k];"
              "else el.value=snap[k];"
            "});"
            "setActive(false);"
          "}"
          "function doFetch(pw){"
            "var body=new URLSearchParams();"
            "body.append('csrf',CSRF);"
            "if(pw)body.append('_authpw',pw);"
            "inputs.forEach(function(el){"
              "var k=el.name||el.id;"
              "if(!k)return;"
              "if(el.type==='checkbox'){if(el.checked)body.append(k,'on');}"
              "else{body.append(k,el.value);}"
            "});"
            "var th=card.querySelector('[name=ui_th]');"
            "var pal=card.querySelector('[name=ui_pal]');"
            "if(th)localStorage.setItem('theme',th.value);"
            "if(pal)localStorage.setItem('palette',pal.value);"
            "saveBtn.textContent='Saving...';"
            "saveBtn.classList.remove('cf-active');"
            "cancelBtn.classList.remove('cf-active');"
            "fetch('/save_card',{"
              "method:'POST',"
              "headers:{'Content-Type':'application/x-www-form-urlencoded','X-CSRF-Token':CSRF},"
              "body:body.toString()"
            "}).then(function(r){"
              "if(!r.ok){console.error('[save_card] HTTP '+r.status);return r.text().then(function(t){throw new Error('HTTP '+r.status+': '+t.substring(0,80));});}"
              "return r.json();"
            "})"
            ".then(function(d){"
              "if(d.ok){"
                "Object.keys(snap).forEach(function(k){"
                  "var el=Array.from(inputs).find(function(e){return (e.name||e.id)===k;});"
                  "if(el)snap[k]=el.type==='checkbox'?el.checked:el.value;"
                "});"
                "saveBtn.textContent='Saved \u2713';"
                "setTimeout(function(){saveBtn.textContent='Save';},1500);"
              "}else if(d.auth){"
                "document.getElementById('cf-pw-err').textContent='Wrong password.';"
                "document.getElementById('cf-pw-modal').style.display='flex';"
                "document.getElementById('cf-pw-input').focus();"
                "saveBtn.textContent='Save';"
                "setActive(true);"
                "_pendingSave=doFetch;"
              "}else{"
                "saveBtn.textContent='Error';"
                "setActive(true);"
                "setTimeout(function(){saveBtn.textContent='Save';},2000);"
              "}"
            "}).catch(function(err){"
              "console.error('[save_card] catch:',err);"
              "saveBtn.textContent='Error';"
              "setActive(true);"
              "setTimeout(function(){saveBtn.textContent='Save';},2000);"
            "});"
          "}"
          "function saveCard(){"
            "if(secure){"
              "_pendingSave=doFetch;"
              "document.getElementById('cf-pw-input').value='';"
              "document.getElementById('cf-pw-err').textContent='';"
              "document.getElementById('cf-pw-modal').style.display='flex';"
              "setTimeout(function(){document.getElementById('cf-pw-input').focus();},60);"
            "}else{doFetch(null);}"
          "}"
          "inputs.forEach(function(el){"
            "el.addEventListener('input',function(){setActive(isDirty());});"
            "el.addEventListener('change',function(){setActive(isDirty());});"
            "if(el.type!=='checkbox'&&el.tagName!=='SELECT'){"
              "el.addEventListener('keydown',function(e){"
                "if(e.key==='Enter'&&isDirty()){e.preventDefault();saveCard();}"
              "});"
            "}"
          "});"
          "cancelBtn.addEventListener('click',function(e){e.preventDefault();reset();});"
          "saveBtn.addEventListener('click',function(e){e.preventDefault();if(isDirty())saveCard();});"
        "}"
        "document.querySelectorAll('.card[data-cf]').forEach(initCard);"
      "})();"
    );
    server.sendContent(
      "function addDs(){"
        "var v=document.getElementById('dsInput').value.trim();"
        "var msg=document.getElementById('dsMsg');"
        "if(!v){msg.style.color='rgb(var(--c-dng-base))';msg.textContent='Enter a dataset name';return;}"
        "msg.style.color='var(--text-muted)';msg.textContent='Adding...';"
        "fetch('/add_dataset',{method:'POST',"
        "credentials:'same-origin',"
          "headers:{'Content-Type':'application/x-www-form-urlencoded'},"
          "body:'ds_name='+encodeURIComponent(v)})"
        ".then(function(r){return r.json();})"
        ".then(function(d){"
          "if(d.ok){"
            "msg.style.color='rgb(var(--c-act-base))';"
            "msg.textContent='\u2713 '+d.name+' saved';"
            "document.getElementById('dsInput').value='';"
            "var tb=document.getElementById('ds-list');"
            "if(tb){"
              "var tr=document.createElement('tr');"
              "tr.innerHTML='<td>'+d.name+'<\\/td><td style=\"text-align:right\"><span style=\"color:green;font-size:11px\">\u2713<\\/span><\\/td>';"
              "tb.appendChild(tr);"
            "}"
            "setTimeout(function(){msg.textContent='';},3000);"
          "}else{"
            "msg.style.color='rgb(var(--c-dng-base))';"
            "msg.textContent='Error: '+(d.error||'unknown');"
          "}"
        "})"
        ".catch(function(){msg.style.color='rgb(var(--c-dng-base))';msg.textContent='Network error';});"
      "}"

      "function delDs(id, btn){"
        "btn.innerHTML='...';"
        "fetch('/del_dataset',{method:'POST',headers:{'Content-Type':'application/x-www-form-urlencoded;charset=UTF-8','X-CSRF-Token':CSRF_TOKEN},body:'id='+id+'&csrf='+encodeURIComponent(CSRF_TOKEN)})"
        ".then(function(r){return r.json();})"
        ".then(function(d){ if(d.ok) btn.closest('tr').remove(); })"
        ".catch(function(){btn.innerHTML='ERR';});"
      "}"

    );
    server.sendContent("</script>");

    server.sendContent("<div class='section-header' id='sec-health'>Section 7: Health Monitor</div>");
    server.sendContent("<div class='grid-container'>");

    {
      uint32_t freeHeap  = ESP.getFreeHeap();
      uint32_t totalHeap = ESP.getHeapSize();
      int      heapPct   = (int)(100.0f * freeHeap / totalHeap);
      const char* heapCol = heapPct > 40 ? "rgb(var(--c-act-base))" : (heapPct > 20 ? "rgb(var(--c-wrn-base))" : "rgb(var(--c-dng-base))");

      uint32_t freePsram = ESP.getFreePsram();
      uint32_t totalPsram = ESP.getPsramSize();
      String psramStr = (totalPsram > 0) ? (String(freePsram / 1024) + " KB (" + String((int)(100.0f * freePsram / totalPsram)) + "%)") : "Disabled";

      server.sendContent("<div class='card'>");
      server.sendContent("<h3>Brain Health (ESP32-S3)</h3>");
      server.sendContent("<div style='display:grid;grid-template-columns:1fr 1fr;gap:10px'>");
      server.sendContent("<div class='stat-box'><div class='sh-lbl'>Uptime</div><div class='sh-val'>" + getUptime() + "</div></div>");
      server.sendContent(String("<div class='stat-box'><div class='sh-lbl'>Free Heap</div><div class='sh-val' style='color:") + heapCol + "'>" + String(freeHeap / 1024) + " KB (" + String(heapPct) + "%)</div></div>");
      server.sendContent(String("<div class='stat-box'><div class='sh-lbl'>CPU Freq</div><div class='sh-val'>") + String(ESP.getCpuFreqMHz()) + " MHz</div></div>");
      server.sendContent(String("<div class='stat-box'><div class='sh-lbl'>Flash Size</div><div class='sh-val'>") + String(ESP.getFlashChipSize()/1048576) + " MB</div></div>");
      server.sendContent(String("<div class='stat-box'><div class='sh-lbl'>Free PSRAM</div><div class='sh-val'>") + psramStr + "</div></div>");
      server.sendContent(String("<div class='stat-box'><div class='sh-lbl'>Reset Reason</div><div class='sh-val'>") + String((int)esp_reset_reason()) + "</div></div>");
      server.sendContent("</div>");
      server.sendContent("<div style='margin-top:10px;padding-top:10px;border-top:1px solid var(--card-border);font-size:11px;color:var(--text-muted)'>Read-only &mdash; live snapshot at page load</div>");
      server.sendContent("</div>");
    }

    {
      unsigned long sinceBrawn = (brawn_last_rx > 0) ? ((millis() - brawn_last_rx) / 1000) : 9999;
      const char* brawnCol   = (sinceBrawn <  5) ? "rgb(var(--c-act-base))" : (sinceBrawn < 15 ? "rgb(var(--c-wrn-base))" : "rgb(var(--c-dng-base))");
      const char* brawnLabel = (sinceBrawn <  5) ? "OK"                     : (sinceBrawn < 15 ? "DELAYED"                : "OFFLINE");
      const char* errCol     = (brawn_uart_errors == 0) ? "rgb(var(--c-act-base))" : "rgb(var(--c-wrn-base))";
      server.sendContent("<div class='card'>");
      server.sendContent("<h3>Brawn Health (ESP32-WROOM)</h3>");
      server.sendContent("<div style='display:grid;grid-template-columns:1fr 1fr;gap:10px'>");
      server.sendContent(String("<div class='stat-box'><div class='sh-lbl'>UART Status</div><div class='sh-val' style='color:") + brawnCol + "'>" + brawnLabel + "</div></div>");
      server.sendContent(String("<div class='stat-box'><div class='sh-lbl'>Last Packet</div><div class='sh-val'>") + String(sinceBrawn) + "s ago</div></div>");
      server.sendContent(String("<div class='stat-box'><div class='sh-lbl'>UART Errors</div><div class='sh-val' style='color:") + errCol + "'>" + String(brawn_uart_errors) + "</div></div>");
      server.sendContent(String("<div class='stat-box'><div class='sh-lbl'>AC Mains</div><div class='sh-val'>") + (brawn_ac_mains  ? "ON" : "OFF") + "</div></div>");
      server.sendContent(String("<div class='stat-box'><div class='sh-lbl'>UPS Output</div><div class='sh-val'>") + (brawn_ups_mains ? "ON" : "OFF") + "</div></div>");
      server.sendContent("<div class='stat-box'><div class='sh-lbl'>Poll Interval</div><div class='sh-val'>2000ms</div></div>");
      server.sendContent("</div>");
      server.sendContent("<div class='stack-actions' style='margin-top:12px'><button type='button' class='action-btn btn-soft-wrn' onclick=\"runCmd('reboot_brawn','Reboot Brawn ESP32')\">REBOOT BRAWN</button></div>");
      server.sendContent("<div style='margin-top:10px;padding-top:10px;border-top:1px solid var(--card-border);font-size:11px;color:var(--text-muted)'>Live snapshot plus service action for the Brawn controller.</div>");
      server.sendContent("</div>");
    }

    server.sendContent("<div class='card'>");
    server.sendContent("<h3>System Maintenance</h3>");
    server.sendContent("<button class='action-btn btn-soft-wrn' onclick=\"location.href='/factory_reset_auth'\" style='margin-bottom:10px'>FACTORY RESET</button>");
    server.sendContent("<button class='action-btn btn-soft-dng' onclick=\"location.href='/full_reset_auth'\">FULL FACTORY WIPE</button>");
    server.sendContent("</div>");

    server.sendContent("<div class='card'><h3>Firmware Center</h3><p style='font-size:12px;color:var(--text-muted);margin-bottom:14px'>Open the dedicated firmware page for Brain OTA and the new Brawn-over-UART updater. Keeping it in one place makes updates less error-prone.</p><a href='/update' class='action-btn btn-soft-inf'>OPEN FIRMWARE CENTER</a></div>");

    server.sendContent("</div>");

    server.sendContent("<div class='section-header' id='sec-rgb'>Section 8: RGB Status LED</div>");
    server.sendContent("<div class='grid-container'><div class='card full-width' data-cf='1'>");
    server.sendContent("<h3>Onboard RGB LED (GPIO48)</h3>");
    server.sendContent("<p style='font-size:12px;color:var(--text-muted);margin-bottom:18px'>Controls the WS2812 RGB LED on the ESP32-S3 Brain board.</p>");

    const char* modeNames[] = {"Status Auto","Solid","Breathe","Breathe Multi","Strobe","Rainbow","Police","Heartbeat","WiFi Lost","Off"};
    server.sendContent("<div style='display:grid;grid-template-columns:repeat(auto-fill,minmax(130px,1fr));gap:8px;margin-bottom:20px'>");
    for (int m = 0; m < 10; m++) {
      String act = (rgb_mode == m) ? "btn-solid-act" : "btn-soft-act";
      server.sendContent("<button class='action-btn " + act + "' onclick='setRgbMode(" + String(m) + ")' style='padding:10px 6px;font-size:12px'>" + String(modeNames[m]) + "</button>");
    }
    server.sendContent("</div>");

    char hexcol[8]; sprintf(hexcol,"#%02X%02X%02X", rgb_r, rgb_g, rgb_b);
    bool showPicker = (rgb_mode==1||rgb_mode==2||rgb_mode==7);
    server.sendContent(String("<div id='rgb-col-row' style='display:flex;gap:14px;align-items:center;margin-bottom:16px;") +
      (!showPicker ? "opacity:0.3;pointer-events:none" : "") + "'>"+
      "<label style='font-size:12px;font-weight:700;color:var(--text-muted)'>Colour:</label>"+
      "<input type='color' id='rgbPicker' value='" + hexcol + "' style='width:48px;height:36px;border:none;background:none;cursor:pointer;border-radius:8px'>"+
      "<button class='action-btn btn-soft-act' onclick='applyRgbColour()' style='width:auto;padding:0 16px;min-height:36px'>Apply</button>"+
      "</div>");

    server.sendContent(
      "<div style='display:flex;gap:14px;align-items:center;flex-wrap:wrap;margin-bottom:18px'>"
        "<label style='font-size:12px;font-weight:700;color:var(--text-muted)'>Brightness:</label>"
        "<input type='range' id='rgbBright' min='1' max='255' value='" + String(rgb_brightness) + "' style='width:min(280px,100%)'>"
        "<span id='rgbBrightVal' style='font-size:12px;font-weight:700;color:var(--text-main);min-width:38px'>" + String(rgb_brightness) + "</span>"
        "<button class='action-btn btn-soft-act' onclick='saveRgbBrightness()' style='width:auto;padding:0 16px;min-height:36px'>Save Brightness</button>"
      "</div>"
    );

    const char* autoNames[6] = {"AC Healthy", "On Battery", "Maintenance", "WiFi Lost", "Brawn Lost", "Panic"};
    server.sendContent("<div style='font-size:12px;font-weight:800;color:var(--text-muted);margin-bottom:10px'>Status Auto colours</div>");
    server.sendContent("<div style='display:grid;grid-template-columns:repeat(auto-fit,minmax(180px,1fr));gap:10px;margin-bottom:18px'>");
    for (int s = 0; s < 6; s++) {
      char autoHex[8];
      sprintf(autoHex, "#%02X%02X%02X", rgb_auto_colors[s][0], rgb_auto_colors[s][1], rgb_auto_colors[s][2]);
      server.sendContent(
        "<div class='mini-panel'>"
          "<div style='font-size:11px;font-weight:800;color:var(--text-muted);margin-bottom:8px'>" + String(autoNames[s]) + "</div>"
          "<div style='display:flex;gap:10px;align-items:center'>"
            "<input type='color' id='rgbAuto" + String(s) + "' value='" + String(autoHex) + "' style='width:46px;height:36px;border:none;background:none;cursor:pointer;border-radius:8px'>"
            "<button class='action-btn btn-soft-act' onclick='saveRgbAuto(" + String(s) + ")' style='width:auto;padding:0 14px;min-height:36px'>Save</button>"
          "</div>"
        "</div>"
      );
    }
    server.sendContent("</div>");

    bool showMC = (rgb_mode == 3);
    server.sendContent(String("<div id='rgb-mc-row' style='") + (!showMC ? "display:none" : "") + "'>"+
      "<div style='font-size:12px;font-weight:700;color:var(--text-muted);margin-bottom:10px'>Breathe Multi - color slots (active: "+String(rgb_mc_count)+")</div>"+
      "<div style='display:flex;gap:10px;flex-wrap:wrap;align-items:center;margin-bottom:10px'>");
    for (int s = 0; s < 4; s++) {
      char slotHex[8]; sprintf(slotHex,"#%02X%02X%02X", rgb_mc[s][0], rgb_mc[s][1], rgb_mc[s][2]);
      server.sendContent(String("<div style='display:flex;flex-direction:column;align-items:center;gap:6px'>")+
        "<label style='font-size:10px;color:var(--text-muted)'>Slot "+String(s+1)+"</label>"+
        "<input type='color' id='mc"+String(s)+"' value='"+slotHex+"' style='width:44px;height:36px;border:none;background:none;cursor:pointer;border-radius:8px'>"+
        "</div>");
    }
    server.sendContent("</div><div style='display:flex;gap:8px;align-items:center;flex-wrap:wrap'>"
      "<label style='font-size:12px;color:var(--text-muted)'>Active slots:</label>");
    for (int n = 1; n <= 4; n++) {
      String ac2 = (rgb_mc_count == n) ? "btn-solid-act" : "btn-soft-act";
      server.sendContent("<button class='action-btn "+ac2+"' onclick='saveMcColours("+String(n)+")' style='padding:6px 14px;font-size:12px;min-height:32px'>"+String(n)+"</button>");
    }
    server.sendContent("</div><div id='mc-msg' style='font-size:11px;color:var(--text-muted);margin-top:6px'></div></div>");

    server.sendContent(String("<div style='display:flex;align-items:center;gap:10px;font-size:12px;color:var(--text-muted);margin-top:14px'>")+
      "Current mode: <b id='rgb-mode-label'>"+String(modeNames[rgb_mode])+"</b>"+
      "&nbsp;&nbsp;<div id='rgb-dot' style='width:16px;height:16px;border-radius:50%;background:rgb("+
      String(rgb_r)+","+String(rgb_g)+","+String(rgb_b)+");box-shadow:0 0 8px rgba("+
      String(rgb_r)+","+String(rgb_g)+","+String(rgb_b)+",0.7)'></div></div>");

    server.sendContent("<div style='margin-top:16px;font-size:11px;color:var(--text-muted);line-height:1.8'>"
      "<b>Status Auto patterns (Core Health):</b><br>"
      "&#128994; Steady green = AC Power Good &nbsp;|&nbsp; &#128992; Steady amber = On DC Battery<br>"
      "&#128995; Steady purple = Maintenance mode &nbsp;|&nbsp; &#128992; Steady orange = WiFi lost<br>"
      "&#128308;&#128309; Alternating red/off = Brawn offline &nbsp;|&nbsp; &#128308; Steady red = Battery Dead / Low reserve"
      "</div>");

    server.sendContent("<script>"
      "var rgbModeNames=['Status Auto','Solid','Breathe','Breathe Multi','Strobe','Rainbow','Police','Heartbeat','WiFi Lost','Off'];"
      "function setRgbMode(m){"
        "fetch('/rgb_mode',{method:'POST',headers:{'Content-Type':'application/x-www-form-urlencoded;charset=UTF-8','X-CSRF-Token':CSRF_TOKEN},body:'m='+m+'&csrf='+encodeURIComponent(CSRF_TOKEN)}).then(function(){"
          "document.getElementById('rgb-mode-label').innerText=rgbModeNames[m];"
          "var showPick=(m==1||m==2||m==7);"
          "document.getElementById('rgb-col-row').style.opacity=showPick?'1':'0.3';"
          "document.getElementById('rgb-col-row').style.pointerEvents=showPick?'':'none';"
          "document.getElementById('rgb-mc-row').style.display=(m==3)?'':'none';"
        "});"
      "}"
      "function applyRgbColour(){"
        "var h=document.getElementById('rgbPicker').value;"
        "var r=parseInt(h.slice(1,3),16),g=parseInt(h.slice(3,5),16),b=parseInt(h.slice(5,7),16);"
        "fetch('/rgb_colour',{method:'POST',headers:{'Content-Type':'application/x-www-form-urlencoded;charset=UTF-8','X-CSRF-Token':CSRF_TOKEN},body:'r='+r+'&g='+g+'&b='+b+'&csrf='+encodeURIComponent(CSRF_TOKEN)}).then(function(res){return res.json();})"
        ".then(function(d){"
          "if(d.ok){"
            "document.getElementById('rgb-dot').style.background='rgb('+d.r+','+d.g+','+d.b+')';"
            "document.getElementById('rgb-dot').style.boxShadow='0 0 8px rgba('+d.r+','+d.g+','+d.b+',0.7)';"
          "}"
        "});"
      "}"
      "var rgbBrightEl=document.getElementById('rgbBright');"
      "if(rgbBrightEl){rgbBrightEl.addEventListener('input',function(){var v=document.getElementById('rgbBrightVal');if(v)v.textContent=this.value;});}"
      "function saveRgbBrightness(){"
        "var v=document.getElementById('rgbBright').value;"
        "fetch('/rgb_brightness',{method:'POST',headers:{'Content-Type':'application/x-www-form-urlencoded;charset=UTF-8','X-CSRF-Token':CSRF_TOKEN},body:'v='+encodeURIComponent(v)+'&csrf='+encodeURIComponent(CSRF_TOKEN)}).then(function(){showToast('RGB brightness saved','ok');});"
      "}"
      "function saveRgbAuto(slot){"
        "var h=document.getElementById('rgbAuto'+slot).value;"
        "var r=parseInt(h.slice(1,3),16),g=parseInt(h.slice(3,5),16),b=parseInt(h.slice(5,7),16);"
        "fetch('/rgb_auto',{method:'POST',headers:{'Content-Type':'application/x-www-form-urlencoded;charset=UTF-8','X-CSRF-Token':CSRF_TOKEN},body:'slot='+slot+'&r='+r+'&g='+g+'&b='+b+'&csrf='+encodeURIComponent(CSRF_TOKEN)}).then(function(){showToast('Auto colour saved','ok');});"
      "}"
      "function saveMcColours(n){"
        "var msg=document.getElementById('mc-msg');"
        "msg.textContent='Saving...';"
        "var saves=[];"
        "for(var s=0;s<4;s++){"
          "var h=document.getElementById('mc'+s).value;"
          "var r=parseInt(h.slice(1,3),16),g=parseInt(h.slice(3,5),16),b=parseInt(h.slice(5,7),16);"
          "var body='slot='+s+'&r='+r+'&g='+g+'&b='+b+(s===n-1?'&n='+n:'')+'&csrf='+encodeURIComponent(CSRF_TOKEN);"
          "saves.push(fetch('/rgb_mc',{method:'POST',headers:{'Content-Type':'application/x-www-form-urlencoded;charset=UTF-8','X-CSRF-Token':CSRF_TOKEN},body:body}));"
        "}"
        "Promise.all(saves).then(function(){"
          "msg.style.color='rgb(var(--c-act-base))';"
          "msg.textContent='\u2713 '+n+' colour'+(n>1?'s':'')+' saved';"
          "setTimeout(function(){msg.textContent='';},3000);"
        "});"
      "}"
      "</script>");

    server.sendContent("</div></div>");

    server.sendContent(DASH_FOOT); server.sendContent("");
  });

  server.on("/save_card", HTTP_POST, []() {
    if (!checkAuth()) { server.send(401, "application/json", "{\"ok\":false}"); return; }
    if (!checkCsrf()) { server.send(403, "application/json", "{\"ok\":false}"); return; }
    // Secure cards (Split-Key Security, Hardware Key) require dashboard password
    bool isSecureCard = server.hasArg("new_pa") || server.hasArg("cf_sec") ||
                        server.hasArg("nas_key") || (server.hasArg("cf_url") && !server.hasArg("n_ip"));
    if (isSecureCard) {
      String authpw = server.arg("_authpw");
      if (authpw.length() == 0 || getSHA256(authpw) != str_web_pass) {
        server.send(200, "application/json", "{\"ok\":false,\"auth\":true}"); return;
      }
    }
    preferences.begin("config", false);
    auto has  = [&](const char* k) { return server.hasArg(k); };
    auto str  = [&](const char* k) -> String { return server.arg(k); };
    auto intv = [&](const char* k) { return server.arg(k).toInt(); };
    auto fltv = [&](const char* k) { return server.arg(k).toFloat(); };
    auto boolv= [&](const char* k) { return server.hasArg(k); };

    // Section 1 – Targets
    if (has("n_ip"))    { str_nas_ip=str("n_ip");  preferences.putString("n_ip", str_nas_ip); }
    if (has("n_port"))  { port_nas=intv("n_port"); preferences.putInt("n_port", port_nas); }
    if (has("n_mac"))   { str_nas_mac=str("n_mac"); preferences.putString("n_mac", str_nas_mac); parseBytes(str_nas_mac,':',NAS_MAC,6,16); }
    if (has("n_ip")||has("n_port")) en_nas_ping=boolv("e_nping"), preferences.putBool("en_nas_ping", en_nas_ping);
    if (has("p_ip"))    { str_pc_ip=str("p_ip");   preferences.putString("p_ip", str_pc_ip); }
    if (has("p_port"))  { port_pc=intv("p_port");  preferences.putInt("p_port", port_pc); }
    if (has("p_mac"))   { str_pc_mac=str("p_mac"); preferences.putString("p_mac", str_pc_mac); parseBytes(str_pc_mac,':',PC_MAC,6,16); }
    if (has("p_ip")||has("p_port")) en_pc_ping=boolv("e_pping"), preferences.putBool("en_pc_ping", en_pc_ping);
    if (has("mob_ip"))  { str_mob_ip=str("mob_ip"); preferences.putString("mob_ip", str_mob_ip); }
    if (has("cf_url"))  { CF_WORKER_URL=str("cf_url");  preferences.putString("cf_url", CF_WORKER_URL); }
    if (has("cf_fp"))   { CF_FINGERPRINT=str("cf_fp");  preferences.putString("cf_fp",  CF_FINGERPRINT); }
    if (has("cf_sec")  && str("cf_sec").length()  > 0) { CF_ESP_SECRET=str("cf_sec");  preferences.putString("cf_sec",  CF_ESP_SECRET); }
    if (has("nas_key") && str("nas_key").length() > 0) { NAS_API_KEY=str("nas_key");   preferences.putString("nas_key", NAS_API_KEY); }
    if (has("new_wp") && str("new_wp").length() > 0 && getSHA256(str("old_wp")) == str_web_pass) {
      str_web_pass = getSHA256(str("new_wp")); preferences.putString("web_p", str_web_pass); }
    if (has("new_pa") && str("new_pa").length() > 0) { PART_A_HASH=getSHA256(str("new_pa")); preferences.putString("part_a", PART_A_HASH); }

    // Section 2 – Hardware pins
    if (has("p_sck"))  preferences.putInt("p_sck",  intv("p_sck"));
    if (has("p_mosi")) preferences.putInt("p_mosi", intv("p_mosi"));
    if (has("p_miso")) { int m=intv("p_miso"); if(m!=13&&m!=3) preferences.putInt("p_miso",m); }
    if (has("p_cs"))   preferences.putInt("p_cs",   intv("p_cs"));
    if (has("p_tx"))   preferences.putInt("p_tx",   intv("p_tx"));
    if (has("p_rx"))   preferences.putInt("p_rx",   intv("p_rx"));
    if (has("p_sda"))  preferences.putInt("p_sda",  intv("p_sda"));
    if (has("p_scl"))  preferences.putInt("p_scl",  intv("p_scl"));
    if (has("p_dht"))  preferences.putInt("p_dht",  intv("p_dht"));
    if (has("ub"))     preferences.putInt("ub",      intv("ub"));

    // Section 3 – Power
    if (has("net_fac")) { conf_net_fac=fltv("net_fac"); if(conf_net_fac==0)conf_net_fac=1.0f; preferences.putFloat("net_fac",conf_net_fac); }
    if (has("ups_fac")) { conf_ups_fac=fltv("ups_fac"); if(conf_ups_fac==0)conf_ups_fac=1.0f; preferences.putFloat("ups_fac",conf_ups_fac); }
    if (has("net_flt")) { net_float=fltv("net_flt");       preferences.putFloat("net_flt", net_float); }
    if (has("net_min")) { conf_net_min=fltv("net_min");    preferences.putFloat("net_min", conf_net_min); }
    if (has("ups_flt")) { ups_float=fltv("ups_flt");       preferences.putFloat("ups_flt", ups_float); }
    if (has("ups_min")) { conf_ups_min=fltv("ups_min");    preferences.putFloat("ups_min", conf_ups_min); }
    if (has("hyst"))    { hyst_buf=fltv("hyst");           preferences.putFloat("hyst",    hyst_buf); }
    if (has("deb_m"))   { deb_mains=intv("deb_m");         preferences.putULong("deb_m",   deb_mains); }
    if (has("deb_u"))   { deb_ups=intv("deb_u");           preferences.putULong("deb_u",   deb_ups); }
    if (has("t_off"))   { temp_off=fltv("t_off");          preferences.putFloat("t_off",   temp_off); }
    if (has("h_off"))   { hum_off=fltv("h_off");           preferences.putFloat("h_off",   hum_off); }
    if (has("t_off")||has("h_off")) { en_dht_alert=boolv("e_dht"); preferences.putBool("e_dht", en_dht_alert); }
    if (has("m_tmp"))   { max_temp=fltv("m_tmp");          preferences.putFloat("m_tmp",   max_temp); }
    if (has("m_hum"))   { max_hum=fltv("m_hum");           preferences.putFloat("m_hum",   max_hum); }
    if (has("pls_s"))   { pls_set=intv("pls_s");           preferences.putULong("pls_s",   pls_set); }
    if (has("pls_r"))   { pls_rst=intv("pls_r");           preferences.putULong("pls_r",   pls_rst); }
    if (has("d_arc"))   { dly_arc=intv("d_arc");           preferences.putULong("d_arc",   dly_arc); }
    if (has("d_arc"))   { en_fail_la=boolv("e_fail");      preferences.putBool("e_fail",   en_fail_la); }
    if (has("b_srt"))   { btn_short=intv("b_srt");         preferences.putULong("b_srt",   btn_short); }
    if (has("b_lng"))   { btn_long=intv("b_lng");          preferences.putULong("b_lng",   btn_long); }
    if (has("b_srt"))   { en_btn_cut=boolv("e_bcut");      preferences.putBool("e_bcut",   en_btn_cut);
                          btn_boot_pc=boolv("b_bpc");      preferences.putBool("b_bpc",    btn_boot_pc);
                          btn_boot_nas=boolv("b_bnas");    preferences.putBool("b_bnas",   btn_boot_nas); }
    if (has("b_uwk"))   { btn_ups_wake=intv("b_uwk");      preferences.putULong("b_uwk",   btn_ups_wake); }
    if (has("b2_srt"))  { btn2_short=intv("b2_srt");       preferences.putULong("b2_srt",  btn2_short); }
    if (has("b2_lng"))  { btn2_long=intv("b2_lng");        preferences.putULong("b2_lng",  btn2_long); }
    if (has("b2_dbl"))  { btn2_dbl_window=intv("b2_dbl");  preferences.putULong("b2_dbl",  btn2_dbl_window); }
    if (has("b2_as"))   { btn2_act_single=intv("b2_as");   preferences.putInt("b2_as",     btn2_act_single); }
    if (has("b2_ad"))   { btn2_act_double=intv("b2_ad");   preferences.putInt("b2_ad",     btn2_act_double); }
    if (has("b2_al"))   { btn2_act_long=intv("b2_al");     preferences.putInt("b2_al",     btn2_act_long); }

    // Section 4 – Network & IoT
    if (has("ssid"))    preferences.putString("ssid",  str("ssid"));
    if (has("w_pass") && str("w_pass").length() > 0) preferences.putString("w_pass", str("w_pass"));
    if (has("ssid"))    preferences.putBool("stat_ip", boolv("s_ip"));
    if (has("ip_a"))    preferences.putString("ip_a",  str("ip_a"));
    if (has("ip_g"))    preferences.putString("ip_g",  str("ip_g"));
    if (has("ip_s"))    preferences.putString("ip_s",  str("ip_s"));
    if (has("ip_d"))    preferences.putString("ip_d",  str("ip_d"));
    if (has("bot")  && str("bot").length()  > 0) { str_bot_token=str("bot");  preferences.putString("bot",  str_bot_token); }
    if (has("chat") && str("chat").length() > 0) { str_chat_id=str("chat");   preferences.putString("chat", str_chat_id); }
    if (has("t_poll"))  { tele_poll=intv("t_poll");    preferences.putULong("t_poll", tele_poll); }
    if (has("t_to"))    { tele_to=intv("t_to");        preferences.putULong("t_to",   tele_to); }
    if (has("t_poll"))  { en_tele_pwr=boolv("e_t_pwr");  preferences.putBool("e_t_pwr",  en_tele_pwr);
                          en_tele_chem=boolv("e_t_chem"); preferences.putBool("e_t_chem", en_tele_chem);
                          en_tele_sum=boolv("e_t_sum");   preferences.putBool("e_t_sum",  en_tele_sum); }
    if (has("sin_k") && str("sin_k").length() > 0) { sinric_key=str("sin_k"); preferences.putString("sin_k", sinric_key); }
    if (has("sin_s") && str("sin_s").length() > 0) { sinric_sec=str("sin_s"); preferences.putString("sin_s", sinric_sec); }
    if (has("sin_m"))   { sinric_mains=str("sin_m");   preferences.putString("sin_m", sinric_mains); }
    if (has("sin_u"))   { sinric_ups=str("sin_u");     preferences.putString("sin_u", sinric_ups); }

    // Section 5 – Core
    if (has("ntp_p"))   { ntp_pri=str("ntp_p");        preferences.putString("ntp_p",  ntp_pri); }
    if (has("ntp_s"))   { ntp_sec=str("ntp_s");        preferences.putString("ntp_s",  ntp_sec); }
    if (has("gmt_o"))   { gmt_off=intv("gmt_o");       preferences.putLong("gmt_o",    gmt_off); }
    if (has("dst_o"))   { dst_off=intv("dst_o");       preferences.putLong("dst_o",    dst_off); }
    if (has("wdt_brn")) { wdt_brain=intv("wdt_brn");   preferences.putULong("wdt_brn", wdt_brain); }
    if (has("wdt_brn")) { en_wdt_reboot=boolv("e_wd_r"); preferences.putBool("e_wdt_r", en_wdt_reboot); }
    if (has("l_sz"))    { log_max_sz=intv("l_sz");     preferences.putInt("log_sz",    log_max_sz); }

    // Section 6 – Runtime
    if (has("ui_th"))   { ui_theme=str("ui_th");       preferences.putString("ui_th",  ui_theme); }
    if (has("ui_pal"))  { ui_palette=str("ui_pal");    preferences.putString("ui_pal", ui_palette); }
    if (has("ui_r"))    { ui_ref=intv("ui_r"); if(ui_ref<1000)ui_ref=1000; preferences.putInt("ui_ref", ui_ref); }
    if (has("ui_g"))    { ui_graph=constrain(intv("ui_g"),60,480); preferences.putInt("ui_gr", ui_graph); }
    if (has("d_chk"))   { dev_check_int=intv("d_chk"); if(dev_check_int==0)dev_check_int=5000; preferences.putULong("d_chk", dev_check_int); }
    if (has("t_almin")) { tele_alert_min=intv("t_almin"); preferences.putULong("t_almin", tele_alert_min); }

    preferences.end();
    server.send(200, "application/json", "{\"ok\":true}");
  });

  server.on("/save_settings", HTTP_POST, []() {
    if (!checkAuth()) { server.sendHeader("Location", "/login"); server.send(303); return; }
    if (!checkCsrf()) return;
    preferences.begin("config", false);

    String old_web = server.arg("old_wp"), new_web = server.arg("new_wp");
    if (new_web.length() > 0 && getSHA256(old_web) == str_web_pass) { str_web_pass = getSHA256(new_web); preferences.putString("web_p", str_web_pass); }
    String new_pa = server.arg("new_pa");
    if (new_pa.length() > 0) { PART_A_HASH = getSHA256(new_pa); preferences.putString("part_a", PART_A_HASH); }

    preferences.putString("n_ip",     server.arg("n_ip"));
    preferences.putInt("n_port",      server.arg("n_port").toInt());
    preferences.putString("n_mac",    server.arg("n_mac"));
    preferences.putBool("en_nas_ping",server.hasArg("e_nping"));
    preferences.putString("p_ip",     server.arg("p_ip"));
    preferences.putInt("p_port",      server.arg("p_port").toInt());
    preferences.putString("p_mac",    server.arg("p_mac"));
    preferences.putBool("en_pc_ping", server.hasArg("e_pping"));
    preferences.putString("mob_ip",   server.arg("mob_ip"));
    preferences.putString("cf_url",   server.arg("cf_url"));
    preferences.putString("cf_fp",    server.arg("cf_fp"));
    if (server.arg("cf_sec").length()  > 0) preferences.putString("cf_sec",  server.arg("cf_sec"));
    if (server.arg("nas_key").length() > 0) preferences.putString("nas_key", server.arg("nas_key"));


    preferences.putBool("e_wol_a",      server.hasArg("e_wa"));

    { int m = server.arg("p_miso").toInt();
      if (m != 13 && m != 3) preferences.putInt("p_miso", m);
      else Serial.println("WARN: Blocked attempt to set MISO to conflicted pin " + String(m)); }
    preferences.putInt("p_sck",  server.arg("p_sck").toInt());
    preferences.putInt("p_mosi", server.arg("p_mosi").toInt());
    preferences.putInt("p_cs",   server.arg("p_cs").toInt());
    preferences.putInt("p_tx",   server.arg("p_tx").toInt());
    preferences.putInt("p_rx",   server.arg("p_rx").toInt());
    preferences.putInt("p_sda",  server.arg("p_sda").toInt());
    preferences.putInt("p_scl",  server.arg("p_scl").toInt());
    preferences.putInt("p_dht",  server.arg("p_dht").toInt());

    conf_net_fac = server.arg("net_fac").toFloat(); if (conf_net_fac == 0) conf_net_fac = 1.0f;
    conf_ups_fac = server.arg("ups_fac").toFloat(); if (conf_ups_fac == 0) conf_ups_fac = 1.0f;
    preferences.putFloat("net_fac",  conf_net_fac);
    preferences.putFloat("ups_fac",  conf_ups_fac);
    preferences.putFloat("net_flt",  server.arg("net_flt").toFloat());
    preferences.putFloat("net_min",  server.arg("net_min").toFloat());
    preferences.putFloat("ups_flt",  server.arg("ups_flt").toFloat());
    preferences.putFloat("ups_min",  server.arg("ups_min").toFloat());
    preferences.putFloat("hyst",    server.arg("hyst").toFloat());
    preferences.putULong("deb_m",   server.arg("deb_m").toInt());
    preferences.putULong("deb_u",   server.arg("deb_u").toInt());
    preferences.putFloat("t_off",   server.arg("t_off").toFloat());
    preferences.putFloat("h_off",   server.arg("h_off").toFloat());
    preferences.putBool("e_dht",    server.hasArg("e_dht"));
    preferences.putFloat("m_tmp",   server.arg("m_tmp").toFloat());
    preferences.putFloat("m_hum",   server.arg("m_hum").toFloat());
    preferences.putULong("pls_s",   server.arg("pls_s").toInt());
    preferences.putULong("pls_r",   server.arg("pls_r").toInt());
    preferences.putULong("d_arc",   server.arg("d_arc").toInt());
    preferences.putBool("e_fail",   server.hasArg("e_fail"));
    preferences.putULong("b_srt",   server.arg("b_srt").toInt());
    preferences.putULong("b_lng",   server.arg("b_lng").toInt());
    preferences.putBool("e_bcut",   server.hasArg("e_bcut"));
    preferences.putBool("b_bpc",    server.hasArg("b_bpc"));
    preferences.putBool("b_bnas",   server.hasArg("b_bnas"));
    preferences.putULong("b_uwk",   server.arg("b_uwk").toInt());
    btn_ups_wake = preferences.getULong("b_uwk", 3000);

    preferences.putULong("b2_srt",  server.arg("b2_srt").toInt());
    preferences.putULong("b2_lng",  server.arg("b2_lng").toInt());
    preferences.putULong("b2_dbl",  server.arg("b2_dbl").toInt());
    preferences.putInt("b2_as",     server.arg("b2_as").toInt());
    preferences.putInt("b2_ad",     server.arg("b2_ad").toInt());
    preferences.putInt("b2_al",     server.arg("b2_al").toInt());
    btn2_short      = preferences.getULong("b2_srt", 300);
    btn2_long       = preferences.getULong("b2_lng", 2000);
    btn2_dbl_window = preferences.getULong("b2_dbl", 400);
    btn2_act_single = preferences.getInt("b2_as", 0);
    btn2_act_double = preferences.getInt("b2_ad", 0);
    btn2_act_long   = preferences.getInt("b2_al", 0);

    preferences.putString("ssid",   server.arg("ssid"));
    if (server.arg("w_pass").length() > 0) preferences.putString("w_pass", server.arg("w_pass"));
    preferences.putBool("stat_ip",  server.hasArg("s_ip"));
    preferences.putString("ip_a",   server.arg("ip_a"));
    preferences.putString("ip_g",   server.arg("ip_g"));
    preferences.putString("ip_s",   server.arg("ip_s"));
    preferences.putString("ip_d",   server.arg("ip_d"));
    if (server.arg("bot").length()  > 0) preferences.putString("bot",  server.arg("bot"));
    if (server.arg("chat").length() > 0) preferences.putString("chat", server.arg("chat"));
    preferences.putULong("t_poll",  server.arg("t_poll").toInt());
    preferences.putULong("t_to",    server.arg("t_to").toInt());
    preferences.putBool("e_t_pwr",  server.hasArg("e_t_pwr"));
    preferences.putBool("e_t_chem", server.hasArg("e_t_chem"));
    preferences.putBool("e_t_sum",  server.hasArg("e_t_sum"));
    if (server.arg("sin_k").length() > 0) preferences.putString("sin_k", server.arg("sin_k"));
    if (server.arg("sin_s").length() > 0) preferences.putString("sin_s", server.arg("sin_s"));
    preferences.putString("sin_m",  server.arg("sin_m"));
    preferences.putString("sin_u",  server.arg("sin_u"));


    preferences.putString("ntp_p",   server.arg("ntp_p"));
    preferences.putString("ntp_s",   server.arg("ntp_s"));
    preferences.putLong("gmt_o",     server.arg("gmt_o").toInt());
    preferences.putLong("dst_o",     server.arg("dst_o").toInt());
    preferences.putULong("wdt_brn",  server.arg("wdt_brn").toInt());

    preferences.putBool("e_wdt_r",   server.hasArg("e_wd_r"));
    preferences.putInt("ub",         server.arg("ub").toInt());
    if (server.hasArg("uto")) preferences.putULong("uto", server.arg("uto").toInt());
    preferences.putInt("log_sz",     server.arg("l_sz").toInt());
    preferences.putString("ui_th",   server.arg("ui_th"));
    preferences.putString("ui_pal",  server.arg("ui_pal"));
    { int uiRefMs = server.arg("ui_r").toInt(); if (uiRefMs < 1000) uiRefMs = 1000; preferences.putInt("ui_ref", uiRefMs); }
    preferences.putInt("ui_gr",      constrain(server.arg("ui_g").toInt(), 60, 480));

    tele_alert_min = preferences.getULong("t_almin", 300000);
    dev_check_int  = preferences.getULong("d_chk", 5000);
    if (dev_check_int == 0) dev_check_int = 5000;
    ui_theme       = server.arg("ui_th");
    ui_palette     = server.arg("ui_pal");
    ui_ref         = server.arg("ui_r").toInt(); if (ui_ref < 1000) ui_ref = 1000;
    ui_graph       = constrain(server.arg("ui_g").toInt(), 60, 480);
    log_max_sz     = server.arg("l_sz").toInt();


    str_nas_ip      = server.arg("n_ip");
    port_nas        = server.arg("n_port").toInt();
    str_nas_mac     = server.arg("n_mac");
    en_nas_ping     = server.hasArg("e_nping");
    str_pc_ip       = server.arg("p_ip");
    port_pc         = server.arg("p_port").toInt();
    str_pc_mac      = server.arg("p_mac");
    en_pc_ping      = server.hasArg("e_pping");
    str_mob_ip      = server.arg("mob_ip");
    parseBytes(str_nas_mac, ':', NAS_MAC, 6, 16);
    parseBytes(str_pc_mac,  ':', PC_MAC,  6, 16);
    CF_WORKER_URL   = server.arg("cf_url");
    CF_FINGERPRINT  = server.arg("cf_fp");
    if (server.arg("cf_sec").length()  > 0) CF_ESP_SECRET = server.arg("cf_sec");
    if (server.arg("nas_key").length() > 0) NAS_API_KEY   = server.arg("nas_key");
    en_wol_auto     = server.hasArg("e_wa");
    net_float        = server.arg("net_flt").toFloat();
    conf_net_min     = server.arg("net_min").toFloat();
    ups_float        = server.arg("ups_flt").toFloat();
    conf_ups_min     = server.arg("ups_min").toFloat();
    hyst_buf        = server.arg("hyst").toFloat();
    deb_mains       = server.arg("deb_m").toInt();
    deb_ups         = server.arg("deb_u").toInt();
    temp_off        = server.arg("t_off").toFloat();
    hum_off         = server.arg("h_off").toFloat();
    en_dht_alert    = server.hasArg("e_dht");
    max_temp        = server.arg("m_tmp").toFloat();
    max_hum         = server.arg("m_hum").toFloat();
    pls_set         = server.arg("pls_s").toInt();
    pls_rst         = server.arg("pls_r").toInt();
    dly_arc         = server.arg("d_arc").toInt();
    en_fail_la      = server.hasArg("e_fail");
    btn_short       = server.arg("b_srt").toInt();
    btn_long        = server.arg("b_lng").toInt();
    en_btn_cut      = server.hasArg("e_bcut");
    btn_boot_pc     = server.hasArg("b_bpc");
    btn_boot_nas    = server.hasArg("b_bnas");
    if (server.arg("bot").length()  > 0) str_bot_token  = server.arg("bot");
    if (server.arg("chat").length() > 0) str_chat_id    = server.arg("chat");
    tele_poll       = server.arg("t_poll").toInt();
    tele_to         = server.arg("t_to").toInt();
    en_tele_pwr     = server.hasArg("e_t_pwr");
    en_tele_chem    = server.hasArg("e_t_chem");
    en_tele_sum     = server.hasArg("e_t_sum");
    ntp_pri         = server.arg("ntp_p");
    ntp_sec         = server.arg("ntp_s");
    gmt_off         = server.arg("gmt_o").toInt();
    dst_off         = server.arg("dst_o").toInt();
    wdt_brain       = server.arg("wdt_brn").toInt();
    en_wdt_reboot   = server.hasArg("e_wd_r");
    uart_baud       = server.arg("ub").toInt();
    if (server.hasArg("uto")) uart_to = server.arg("uto").toInt();
    ui_theme        = server.arg("ui_th");

    preferences.end();
    server.sendHeader("Location", "/settings");
    server.send(303);
  });

  server.on("/logic", HTTP_GET, []() {
    if (!checkAuth()) { server.sendHeader("Location", "/login"); server.send(303); return; }
    esp_task_wdt_reset();
    server.setContentLength(CONTENT_LENGTH_UNKNOWN); server.send(200, "text/html", ""); sendCommonHeader();
    server.sendContent(
      "<div class='card full-width' style='margin-bottom:18px'>"
        "<div style='font-size:11px;font-weight:900;text-transform:uppercase;letter-spacing:.16em;color:rgb(var(--c-act-base));margin-bottom:8px'>Automation Logic</div>"
        "<div style='font-size:26px;font-weight:900;letter-spacing:-.05em;color:var(--text-main);margin-bottom:10px'>Decide how the system reacts when power conditions change.</div>"
        "<div class='helper-note'>This page is the policy layer: shutdown timing, charger thresholds, battery switching, and recovery behavior. If you want manual control instead, use Quick or Dashboard.</div>"
      "</div>"
    );
    server.sendContent("<div class='split-container'>");
    server.sendContent(
      "<div class='card'><h3>Active Logic Rules</h3><div class='rules-list'>"
        "<div class='rule-item'><span class='rule-label'>NAS Shutdown Delay</span><span class='rule-value'>" + String((conf_nas_delay/1000)/60) + "m " + String((conf_nas_delay/1000)%60) + "s</span></div>"
        "<div class='rule-item'><span class='rule-label'>PC Action</span><span class='rule-value'>" + String(conf_pc_action==1?"Hibernate":"Shutdown") + "</span></div>"
        "<div class='rule-item'><span class='rule-label'>PC Action Delay</span><span class='rule-value'>" + String((conf_pc_delay/1000)/60) + "m " + String((conf_pc_delay/1000)%60) + "s</span></div>"
        "<div class='rule-item'><span class='rule-label'>UPS Cutoff Buffer</span><span class='rule-value'>" + String((conf_ups_buffer/1000)/60) + "m " + String((conf_ups_buffer/1000)%60) + "s</span></div>"
        "<div class='rule-item'><span class='rule-label'>Switch to Main UPS (&lt;)</span><span class='rule-value'>" + String(conf_net_min) + " V</span></div>"
        "<div class='rule-item'><span class='rule-label'>Fallback to Network Pack (&lt;)</span><span class='rule-value'>" + String(conf_ups_min) + " V</span></div>"
        "<div class='rule-item'><span class='rule-label'>Cancel on AC Restore</span><span class='rule-value'>" + String(conf_cancel_on_restore?"YES":"NO") + "</span></div>"
        "<div class='rule-item'><span class='rule-label'>Charger Max / OFF (V)</span><span class='rule-value'>" + String(conf_chg_max, 1) + " V</span></div>"
        "<div class='rule-item'><span class='rule-label'>Charger Min / ON (V)</span><span class='rule-value'>" + String(conf_chg_min, 1) + " V</span></div>"
        "<div class='rule-item'><span class='rule-label'>AC Restore Charge Delay</span><span class='rule-value'>" + String((conf_chg_delay/1000)/60) + "m " + String((conf_chg_delay/1000)%60) + "s</span></div>"
      "</div></div>"
    );
    server.sendContent(
      "<div class='card'><h3>Edit Logic Rules</h3>"
      "<form id='logicForm' method='POST' action='/set_logic'>"
      "<label>NAS Shutdown Wait</label>"
      "<div class='input-pair'><div><label>Minutes</label><input type='number' name='nas_m' value='" + String((conf_nas_delay/1000)/60) + "'></div><div><label>Seconds</label><input type='number' name='nas_s' value='" + String((conf_nas_delay/1000)%60) + "' max='59'></div></div>"
      "<div class='form-group'><label>PC Trigger Action</label><select name='a_pc'><option value='0' " + String(conf_pc_action==0?"selected":"") + ">Shutdown</option><option value='1' " + String(conf_pc_action==1?"selected":"") + ">Hibernate</option></select></div>"
      "<label>PC Trigger Wait</label>"
      "<div class='input-pair'><div><label>Minutes</label><input type='number' name='pc_m' value='" + String((conf_pc_delay/1000)/60) + "'></div><div><label>Seconds</label><input type='number' name='pc_s' value='" + String((conf_pc_delay/1000)%60) + "' max='59'></div></div>"
      "<label>UPS Cutoff Buffer</label>"
      "<div class='input-pair'><div><label>Minutes</label><input type='number' name='ups_m' value='" + String((conf_ups_buffer/1000)/60) + "'></div><div><label>Seconds</label><input type='number' name='ups_s' value='" + String((conf_ups_buffer/1000)%60) + "' max='59'></div></div>"
      "<div class='input-pair'><div><label>Switch TO Main UPS (V)</label><input type='number' step='0.1' name='net_min' value='" + String(conf_net_min) + "'></div><div><label>Fallback to Network Pack (V)</label><input type='number' step='0.1' name='ups_min' value='" + String(conf_ups_min) + "'></div></div>"
      "<label class='check-row'><input type='checkbox' name='cancel' " + String(conf_cancel_on_restore?"checked":"") + "> Cancel if AC Mains Restores</label>"
      "<hr style='border:none;border-top:1px solid var(--card-border);margin:16px 0'>"
      "<h4 style='font-size:13px;font-weight:700;margin-bottom:12px'>&#9889; Network Pack Charger Control</h4>"
      "<div class='input-pair'><div><label>Charger OFF above (V)</label><input type='number' step='0.1' name='chg_max' value='" + String(conf_chg_max, 1) + "'></div><div><label>Charger ON below (V)</label><input type='number' step='0.1' name='chg_min' value='" + String(conf_chg_min, 1) + "'></div></div>"
      "<label>AC Restore Delay before Charger ON</label>"
      "<div class='input-pair'><div><label>Minutes</label><input type='number' name='chg_dly_m' value='" + String((conf_chg_delay/1000)/60) + "'></div><div><label>Seconds</label><input type='number' name='chg_dly_s' value='" + String((conf_chg_delay/1000)%60) + "' max='59'></div></div>"
      "<hr style='border:none;border-top:1px solid var(--card-border);margin:16px 0'>"
      "<h4 style='font-size:13px;font-weight:700;margin-bottom:12px'>&#128197; Scheduled Maintenance Window</h4>"
      "<label class='check-row'><input type='checkbox' name='mw_en' " + String(maintenanceWindowEnabled?"checked":"") + "> Enable a recurring automation pause window</label>"
      "<label class='check-row'><input type='checkbox' id='mw_day' name='mw_day' " + String(maintenanceWindowDaily?"checked":"") + " onchange='toggleMwDays()'> Apply every day</label>"
      "<div id='mw_days_wrap' style='display:" + String(maintenanceWindowDaily?"none":"grid") + ";grid-template-columns:repeat(4,1fr);gap:8px;margin:10px 0 12px'>"
        "<label class='check-row'><input type='checkbox' name='mw_d0' " + String((maintenanceWindowDays & (1<<0))?"checked":"") + "> Sun</label>"
        "<label class='check-row'><input type='checkbox' name='mw_d1' " + String((maintenanceWindowDays & (1<<1))?"checked":"") + "> Mon</label>"
        "<label class='check-row'><input type='checkbox' name='mw_d2' " + String((maintenanceWindowDays & (1<<2))?"checked":"") + "> Tue</label>"
        "<label class='check-row'><input type='checkbox' name='mw_d3' " + String((maintenanceWindowDays & (1<<3))?"checked":"") + "> Wed</label>"
        "<label class='check-row'><input type='checkbox' name='mw_d4' " + String((maintenanceWindowDays & (1<<4))?"checked":"") + "> Thu</label>"
        "<label class='check-row'><input type='checkbox' name='mw_d5' " + String((maintenanceWindowDays & (1<<5))?"checked":"") + "> Fri</label>"
        "<label class='check-row'><input type='checkbox' name='mw_d6' " + String((maintenanceWindowDays & (1<<6))?"checked":"") + "> Sat</label>"
      "</div>"
      "<div class='input-pair'><div><label>Start Time</label><input type='time' name='mw_time' value='" + String((maintenanceWindowStartMin/60)<10?"0":"") + String(maintenanceWindowStartMin/60) + ":" + String((maintenanceWindowStartMin%60)<10?"0":"") + String(maintenanceWindowStartMin%60) + "'></div><div><label>Duration (min)</label><input type='number' name='mw_dur' min='1' max='1440' value='" + String(maintenanceWindowDurationMin) + "'></div></div>"
      "<hr style='border:none;border-top:1px solid var(--card-border);margin:16px 0'>"
      "<h4 style='font-size:13px;font-weight:700;margin-bottom:12px'>&#129520; Voltage Calibration Wizard</h4>"
      "<div class='helper-note' style='margin-bottom:10px'>Enter the live multimeter reading and let the UI calculate the factor for you. This only changes the factor fields until you save the form.</div>"
      "<div class='input-pair'><div><label>Net Pack LFP Factor</label><input type='number' step='0.001' name='net_fac' value='" + String(conf_net_fac, 3) + "'></div><div><label>UPS Pack LFP Factor</label><input type='number' step='0.001' name='ups_fac' value='" + String(conf_ups_fac, 3) + "'></div></div>"
      "<div class='input-pair'><div><label>Meter: Net Pack LFP (V)</label><input type='number' step='0.01' id='wiz_net' placeholder='e.g. 13.72'></div><div><label>Meter: UPS Pack LFP (V)</label><input type='number' step='0.01' id='wiz_ups' placeholder='e.g. 13.95'></div></div>"
      "<div class='stack-actions'><button type='button' class='action-btn btn-soft-inf' onclick='runCalibrationWizard()'>COMPUTE FACTORS</button></div>"
      "</form>"
    );

    server.sendContent(
      "<div style='margin-top:28px;padding:20px 0 48px;text-align:center'>"

        "<button type='button' class='action-btn btn-solid-act' onclick='document.getElementById(\"logicForm\").submit()' "
          "style='max-width:420px;margin:0 auto;padding:18px 40px;font-size:15px;"
          "min-height:56px;box-shadow:var(--shadow-chip)'>"
          "&#10003;&nbsp; Apply Logic Rules"
        "</button>"
      "</div>"
      "<script>function toggleMwDays(){var c=document.getElementById('mw_day');var w=document.getElementById('mw_days_wrap');if(c&&w)w.style.display=c.checked?'none':'grid';}"
      "function runCalibrationWizard(){var n=parseFloat(document.getElementById('wiz_net').value||'0');var u=parseFloat(document.getElementById('wiz_ups').value||'0');var rawN=" + String(voltNetPack, 3) + ";var rawU=" + String(voltUpsPack, 3) + ";if(n>0&&rawN>0){document.querySelector('input[name=\"net_fac\"]').value=(n/rawN).toFixed(3);}if(u>0&&rawU>0){document.querySelector('input[name=\"ups_fac\"]').value=(u/rawU).toFixed(3);}showToast('Calibration factors updated in the form','ok');}"
      "toggleMwDays();</script>"
    );
    server.sendContent("</div>");
    server.sendContent(DASH_FOOT); server.sendContent("");
  });

  server.on("/set_logic", HTTP_POST, []() {
    if (!checkAuth()) { server.sendHeader("Location", "/login"); server.send(303); return; }
    if (!checkCsrf()) return;
    conf_nas_delay  = (server.arg("nas_m").toInt() * 60 + server.arg("nas_s").toInt()) * 1000UL;
    conf_pc_delay   = (server.arg("pc_m").toInt()  * 60 + server.arg("pc_s").toInt())  * 1000UL;
    conf_ups_buffer = (server.arg("ups_m").toInt() * 60 + server.arg("ups_s").toInt()) * 1000UL;
    conf_pc_action        = server.arg("a_pc").toInt();
    conf_cancel_on_restore = server.hasArg("cancel");
    conf_net_min = server.arg("net_min").toFloat();
    conf_ups_min = server.arg("ups_min").toFloat();
    conf_net_fac = server.arg("net_fac").toFloat(); if (conf_net_fac == 0.0f) conf_net_fac = 1.0f;
    conf_ups_fac = server.arg("ups_fac").toFloat(); if (conf_ups_fac == 0.0f) conf_ups_fac = 1.0f;
    maintenanceWindowEnabled = server.hasArg("mw_en");
    maintenanceWindowDaily = server.hasArg("mw_day");
    uint8_t mwMask = 0;
    for (int d = 0; d < 7; d++) if (server.hasArg("mw_d" + String(d))) mwMask |= (1U << d);
    maintenanceWindowDays = (mwMask == 0) ? 0x7F : mwMask;
    String mwTime = server.arg("mw_time");
    maintenanceWindowStartMin = constrain(mwTime.substring(0,2).toInt() * 60 + mwTime.substring(3,5).toInt(), 0, 1439);
    maintenanceWindowDurationMin = constrain(server.arg("mw_dur").toInt(), 1, 1440);
    if (conf_nas_delay < 5000UL) conf_nas_delay = 5000UL;
    if (conf_pc_delay < 5000UL) conf_pc_delay = 5000UL;
    if (conf_ups_buffer < 60000UL) conf_ups_buffer = 60000UL;

    if (server.hasArg("chg_max")) conf_chg_max = server.arg("chg_max").toFloat();
    if (server.hasArg("chg_min")) conf_chg_min = server.arg("chg_min").toFloat();
    if (server.hasArg("chg_dly_m") || server.hasArg("chg_dly_s")) {
      conf_chg_delay = (server.arg("chg_dly_m").toInt() * 60 + server.arg("chg_dly_s").toInt()) * 1000UL;
    }
    preferences.begin("config", false);
    preferences.putULong("d_nas",  conf_nas_delay);
    preferences.putULong("d_pc",   conf_pc_delay);
    preferences.putULong("d_ups",  conf_ups_buffer);
    preferences.putULong("d_chk",  server.arg("d_chk").toInt());
    preferences.putULong("t_almin",server.arg("t_almin").toInt());

    preferences.putInt("a_pc",     conf_pc_action);
    preferences.putBool("cancel",  conf_cancel_on_restore);
    preferences.putFloat("net_fac", conf_net_fac);
    preferences.putFloat("ups_fac", conf_ups_fac);
    preferences.putFloat("net_min", conf_net_min);
    preferences.putFloat("ups_min", conf_ups_min);
    preferences.putFloat("chg_max", conf_chg_max);
    preferences.putFloat("chg_min", conf_chg_min);
    preferences.putULong("chg_dly", conf_chg_delay);
    preferences.putBool("mw_en", maintenanceWindowEnabled);
    preferences.putBool("mw_day", maintenanceWindowDaily);
    preferences.putUChar("mw_days", maintenanceWindowDays);
    preferences.putInt("mw_start", maintenanceWindowStartMin);
    preferences.putInt("mw_dur", maintenanceWindowDurationMin);
    preferences.end();
    saveLogicToSD();
    server.sendHeader("Location", "/logic"); server.send(303);
  });

  server.on("/schedule", HTTP_GET, []() {
    if (!checkAuth()) { server.sendHeader("Location", "/login"); server.send(303); return; }
    esp_task_wdt_reset();
    server.setContentLength(CONTENT_LENGTH_UNKNOWN); server.send(200, "text/html", ""); sendCommonHeader();

    server.sendContent(
      "<style>"
      ".sched-table{width:100%;border-collapse:collapse}"
      ".sched-table th{text-align:left;padding:10px 12px;border-bottom:2px solid var(--card-border);font-size:10px;text-transform:uppercase;letter-spacing:1px;color:var(--text-muted)}"
      ".sched-table td{padding:10px 12px;border-bottom:1px solid var(--card-border);font-size:12px;vertical-align:middle}"
      ".sched-table tr:last-child td{border-bottom:none}"
      ".sched-table tr:hover td{background:rgba(var(--c-act-base),0.03)}"
      ".act-badge{display:inline-block;padding:3px 10px;border-radius:20px;font-size:10px;font-weight:800;text-transform:uppercase;letter-spacing:0.5px}"
      ".act-nas{background:rgba(59,130,246,0.12);color:rgb(59,130,246)}"
      ".act-pc{background:rgba(245,158,11,0.12);color:rgb(245,158,11)}"
      ".act-ups{background:rgba(16,185,129,0.12);color:rgb(16,185,129)}"
      ".act-bat{background:rgba(139,92,246,0.12);color:rgb(139,92,246)}"
      ".act-spk{background:rgba(239,68,68,0.12);color:rgb(239,68,68)}"
      ".act-sys{background:rgba(100,116,139,0.12);color:rgb(100,116,139)}"
      ".type-badge{display:inline-block;padding:2px 8px;border-radius:6px;font-size:9px;font-weight:800;text-transform:uppercase;letter-spacing:0.5px;background:var(--card-border);color:var(--text-muted)}"
      ".cond-pill{display:inline-block;padding:2px 7px;border-radius:5px;font-size:9px;font-weight:700;background:rgba(var(--c-wrn-base),0.12);color:rgb(var(--c-wrn-base));margin:1px}"
      ".optgroup-hdr{font-size:9px;font-weight:800;text-transform:uppercase;letter-spacing:1px;padding:8px 6px 4px;color:var(--text-muted);pointer-events:none;background:transparent}"
      ".chain-arrow{color:rgb(var(--c-act-base));font-weight:800;margin:0 4px}"
      ".fired-count{font-size:9px;color:var(--text-muted);margin-top:2px}"
      ".empty-sched{text-align:center;padding:48px 20px;color:var(--text-muted)}"
      ".empty-sched .icon{font-size:40px;display:block;margin-bottom:12px}"
      "select optgroup{font-size:11px;font-weight:800;background:var(--card-bg)}"
      "select option{font-size:12px;background:var(--card-bg);color:var(--text-main)}"
      "</style>"
    );

    server.sendContent("<div class='grid-container'>");
    server.sendContent(
      "<div class='card full-width'>"
        "<div style='font-size:11px;font-weight:900;text-transform:uppercase;letter-spacing:.16em;color:rgb(var(--c-act-base));margin-bottom:8px'>Scheduling</div>"
        "<div style='font-size:26px;font-weight:900;letter-spacing:-.05em;color:var(--text-main);margin-bottom:10px'>Build routines that run without babysitting.</div>"
        "<div class='helper-note'>Weekly, daily, one-time, and conditional actions all live here. Keep labels short and clear so future-you knows exactly what each task is meant to do.</div>"
      "</div>"
    );
    server.sendContent("<div class='card full-width'>");
    server.sendContent("<h3>&#128197; Scheduled Tasks &nbsp;&mdash;&nbsp; " + String([]{ int n=0; for(int i=0;i<20;i++) if(events[i].active)n++; return n; }()) + " / 20 slots used</h3>");

    bool anyActive = false;
    for (int i = 0; i < 20; i++) if (events[i].active) { anyActive = true; break; }

    if (!anyActive) {
      server.sendContent("<div class='empty-sched'><span class='icon'>&#128197;</span>No scheduled tasks yet. Add one below.</div>");
    } else {
      server.sendContent("<div class='table-wrapper'><table class='sched-table'>");
      server.sendContent("<tr><th>#</th><th>Label / Action</th><th>Type</th><th>Time</th><th>Conditions</th><th>Chain</th><th style='text-align:right'>Actions</th></tr>");

      String days[] = {"Sun","Mon","Tue","Wed","Thu","Fri","Sat"};
      String typeNames[] = {"","OneTime","Weekly","Daily","Weekdays","Weekends"};

      for (int i = 0; i < 20; i++) {
        if (!events[i].active) continue;

        int a = events[i].action;
        const char* bClass = (a>=1&&a<=5) ? "act-nas" : (a>=10&&a<=16) ? "act-pc" : (a>=20&&a<=23) ? "act-ups" : (a>=30&&a<=32) ? "act-bat" : (a>=40&&a<=42) ? "act-spk" : "act-sys";

        String timeStr;
        if (events[i].type == 1) {
          timeStr = String(events[i].day)+"/"+String(events[i].month)+"/"+String(events[i].year)+" ";
        } else if (events[i].type == 2) {
          timeStr = days[events[i].wday]+" ";
        }
        char tBuf[8]; snprintf(tBuf,8,"%02d:%02d",events[i].hour,events[i].minute);
        timeStr += String(tBuf);

        String conds = "";
        if (events[i].cond_ac  == 1) conds += "<span class='cond-pill'>AC ON</span>";
        if (events[i].cond_ac  == 2) conds += "<span class='cond-pill'>AC OFF</span>";
        if (events[i].cond_pc  == 1) conds += "<span class='cond-pill'>PC &#9679;</span>";
        if (events[i].cond_pc  == 2) conds += "<span class='cond-pill'>PC &empty;</span>";
        if (events[i].cond_nas == 1) conds += "<span class='cond-pill'>NAS &#9679;</span>";
        if (events[i].cond_nas == 2) conds += "<span class='cond-pill'>NAS &empty;</span>";
        if (events[i].cond_ups == 1) conds += "<span class='cond-pill'>UPS ON</span>";
        if (events[i].cond_ups == 2) conds += "<span class='cond-pill'>UPS OFF</span>";
        if (events[i].cond_p110 == 1) conds += "<span class='cond-pill'>P110 ON</span>";
        if (events[i].cond_p110 == 2) conds += "<span class='cond-pill'>P110 OFF</span>";
        if (events[i].repeat_count > 0) conds += "<span class='cond-pill'>x"+String(events[i].repeat_count)+"</span>";
        if (conds.length() == 0) conds = "<span style='color:var(--text-muted);font-size:10px'>Always</span>";

        String lbl = String(events[i].label).length() > 0 ? String(events[i].label) : actionName(events[i].action);

        String chainStr = "";
        if (events[i].chain_to >= 0 && events[i].chain_to < 20) {
          chainStr = "<span class='chain-arrow'>&#8594;</span><span style='font-size:10px'>#"+String(events[i].chain_to)+"</span>";
        }

        String firedStr = "";
        if (events[i].fired_count > 0) {
          firedStr = "<div class='fired-count'>Fired: "+String(events[i].fired_count)+(events[i].repeat_count>0?" / "+String(events[i].repeat_count):"")+"</div>";
        }
        if (events[i].last_fired_epoch > 0) {
          time_t lastTs = (time_t)events[i].last_fired_epoch;
          struct tm lastTm;
          if (localtime_r(&lastTs, &lastTm)) {
            char lastBuf[20];
            snprintf(lastBuf, sizeof(lastBuf), "%02d/%02d %02d:%02d", lastTm.tm_mday, lastTm.tm_mon + 1, lastTm.tm_hour, lastTm.tm_min);
            firedStr += "<div class='fired-count'>Last: " + String(lastBuf) + "</div>";
          }
        }

        server.sendContent(
          "<tr>"
          "<td style='font-size:11px;color:var(--text-muted);font-weight:800'>#"+String(i)+"</td>"
          "<td><div><span class='act-badge "+String(bClass)+"'>"+lbl+"</span>"+firedStr+"</div></td>"
          "<td><span class='type-badge'>"+(events[i].type>0&&events[i].type<=5?typeNames[events[i].type]:"?")+"</span></td>"
          "<td style='font-variant-numeric:tabular-nums;font-weight:700'>"+timeStr+"</td>"
          "<td>"+conds+"</td>"
          "<td>"+chainStr+"</td>"
          "<td style='text-align:right'>"
            "<form method='POST' action='/toggle_sched' style='display:inline'>"
              + csrfHiddenInput() +
              "<input type='hidden' name='id' value='"+String(i)+"'>"
              "<button type='submit' class='del-btn' title='"+String(events[i].enabled ? "Disable" : "Enable")+"'>"+String(events[i].enabled ? "&#9711;" : "&#9679;")+"</button>"
            "</form>"
            "<form method='POST' action='/del_sched' style='display:inline;margin-left:6px'>"
              + csrfHiddenInput() +
              "<input type='hidden' name='id' value='"+String(i)+"'>"
              "<button type='submit' class='del-btn' title='Delete'>"+String(ICON_TRASH)+"</button>"
            "</form>"
          "</td>"
          "</tr>"
        );
      }
      server.sendContent("</table></div>");
    }
    server.sendContent("</div>");

    server.sendContent(
      "<div class='card'><h3>&#10133; Add New Task</h3>"
      "<form method='POST' action='/add_sched'>"

      "<div class='form-group'><label>Label (optional)</label>"
      "<input type='text' name='label' placeholder='e.g. Morning Backup Start' maxlength='23'></div>"

      "<div class='form-group'><label>Schedule Type</label>"
      "<select name='type' id='stype' onchange='updSched()'>"
        "<option value='2' selected>&#128197; Weekly (specific weekday)</option>"
        "<option value='3'>&#128260; Daily (every day)</option>"
        "<option value='4'>&#128188; Weekdays only (Mon&ndash;Fri)</option>"
        "<option value='5'>&#127774; Weekends only (Sat&ndash;Sun)</option>"
        "<option value='1'>&#9201; One Time (specific date)</option>"
      "</select></div>"

      "<div class='input-pair' id='row_time'>"
        "<div><label>Time</label><input type='time' name='time' value='08:00'></div>"
        "<div id='wday_wrap'><label>Weekday</label><select name='wday'>"
          "<option value='1'>Monday</option><option value='2'>Tuesday</option>"
          "<option value='3'>Wednesday</option><option value='4'>Thursday</option>"
          "<option value='5'>Friday</option><option value='6'>Saturday</option>"
          "<option value='0'>Sunday</option>"
        "</select></div>"
      "</div>"

      "<div class='form-group' id='date_row' style='display:none'>"
        "<label>Date (One Time)</label><input type='date' name='date'></div>"

      "<div class='form-group'><label>Action</label>"
      "<select name='act'>"
        "<optgroup label='&#128268; NAS'>"
          "<option value='1'>NAS: Wake (WOL)</option>"
          "<option value='2'>NAS: Shutdown</option>"
          "<option value='3'>NAS: Restart</option>"
          "<option value='4'>NAS: Wake + Ensure UPS ON</option>"
          "<option value='6'>NAS: Force Unlock</option>"
        "</optgroup>"
        "<optgroup label='&#128187; PC'>"
          "<option value='10'>PC: Wake (WOL)</option>"
          "<option value='11'>PC: Shutdown</option>"
          "<option value='12'>PC: Hibernate</option>"
          "<option value='13'>PC: Restart</option>"
          "<option value='14'>PC: Sleep</option>"
        "</optgroup>"
        "<optgroup label='&#9889; UPS Relay'>"
          "<option value='20'>UPS: Relay ON (Graceful)</option>"
          "<option value='21'>UPS: Relay OFF (Graceful)</option>"
          "<option value='22'>UPS: Force ON</option>"
          "<option value='23'>UPS: Force OFF</option>"
        "</optgroup>"
        "<optgroup label='&#128267; Battery Source'>"
          "<option value='30'>Battery: AUTO Mode</option>"
          "<option value='31'>Battery: Force Network Pack</option>"
          "<option value='32'>Battery: Force Main UPS</option>"
          "<option value='33'>Battery: Reset Li Depleted</option>"
        "</optgroup>"
        "<optgroup label='&#128266; Speaker'>"
          "<option value='40'>Speaker: ON</option>"
          "<option value='41'>Speaker: OFF</option>"
          "<option value='42'>Speaker: Toggle</option>"
        "</optgroup>"
        "<optgroup label='&#9889; Charger'>"
          "<option value='60'>Charger: ON</option>"
          "<option value='61'>Charger: OFF</option>"
          "<option value='62'>Charger: AUTO (release override)</option>"
        "</optgroup>"
        "<optgroup label='&#128268; Mains Smart Plug (P110)'>"
          "<option value='70'>Mains Plug: ON</option>"
          "<option value='71'>Mains Plug: OFF</option>"
        "</optgroup>"
        "<optgroup label='&#9881; System'>"
          "<option value='50'>System: ESP Reboot</option>"
          "<option value='51'>System: Telegram Status</option>"
          "<option value='52'>System: Clear Emergency</option>"
          "<option value='55'>System: Trigger Emergency</option>"
          "<option value='53'>Maintenance: ON</option>"
          "<option value='54'>Maintenance: OFF</option>"
          "<option value='56'>Maintenance: Toggle</option>"
        "</optgroup>"
      "</select></div>"

      "<div style='background:rgba(var(--c-wrn-base),0.05);border:1px solid rgba(var(--c-wrn-base),0.2);border-radius:12px;padding:14px;margin-bottom:14px'>"
        "<div style='font-size:10px;font-weight:800;text-transform:uppercase;letter-spacing:1px;color:rgb(var(--c-wrn-base));margin-bottom:10px'>&#9888; Run Only If&hellip; (Conditions)</div>"
        "<div class='input-pair'>"
          "<div><label>AC Mains</label><select name='cond_ac'>"
            "<option value='0'>Any state</option>"
            "<option value='1'>AC must be ON</option>"
            "<option value='2'>AC must be OFF (battery)</option>"
          "</select></div>"
          "<div><label>UPS Relay</label><select name='cond_ups'>"
            "<option value='0'>Any state</option>"
            "<option value='1'>UPS relay ON</option>"
            "<option value='2'>UPS relay OFF</option>"
          "</select></div>"
        "</div>"
        "<div class='input-pair'>"
          "<div><label>PC Status</label><select name='cond_pc'>"
            "<option value='0'>Any state</option>"
            "<option value='1'>PC must be ONLINE</option>"
            "<option value='2'>PC must be OFFLINE</option>"
          "</select></div>"
          "<div><label>NAS Status</label><select name='cond_nas'>"
            "<option value='0'>Any state</option>"
            "<option value='1'>NAS must be ONLINE</option>"
            "<option value='2'>NAS must be OFFLINE</option>"
          "</select></div>"
        "</div>"
        "<div class='input-pair'>"
          "<div><label>Mains Smart Plug (P110)</label><select name='cond_p110'>"
            "<option value='0'>Any state</option>"
            "<option value='1'>P110 must be ON (mains present)</option>"
            "<option value='2'>P110 must be OFF (no mains)</option>"
          "</select></div>"
          "<div></div>"
        "</div>"
      "</div>"

      "<div class='input-pair'>"
        "<div><label>Chain To Slot # (after this fires)</label>"
          "<input type='number' name='chain_to' min='-1' max='19' value='-1' placeholder='-1 = none'></div>"
        "<div><label>Repeat Limit (0 = unlimited)</label>"
          "<input type='number' name='repeat_count' min='0' max='999' value='0'></div>"
      "</div>"

      "<button class='action-btn btn-solid-act' type='submit' style='margin-top:8px;padding:16px'>&#10133; ADD TO SCHEDULE</button>"
      "</form></div>"

      "<script>"
        "function updSched(){"
          "var t=document.getElementById('stype').value;"
          "document.getElementById('date_row').style.display=(t==='1')?'':'none';"
          "document.getElementById('wday_wrap').style.display=(t==='2')?'':'none';"
        "}"
        "updSched();"
      "</script>"
    );

    server.sendContent("</div>");
    server.sendContent(DASH_FOOT); server.sendContent("");
  });

  server.on("/add_sched", HTTP_POST, []() {
    if (!checkAuth()) { server.sendHeader("Location", "/login"); server.send(303); return; }
    if (!checkCsrf()) return;
    int id = -1; for (int i = 0; i < 20; i++) if (!events[i].active) { id=i; break; }
    if (id != -1) {
      memset(&events[id], 0, sizeof(SchedEvent));
      events[id].active  = true;
      events[id].enabled = true;
      events[id].chain_to = -1;
      events[id].type    = server.arg("type").toInt();
      events[id].action  = server.arg("act").toInt();
      String t = server.arg("time");
      events[id].hour    = t.substring(0,2).toInt();
      events[id].minute  = t.substring(3,5).toInt();
      if (events[id].type == 1) {
        String d = server.arg("date");
        events[id].year  = d.substring(0,4).toInt();
        events[id].month = d.substring(5,7).toInt();
        events[id].day   = d.substring(8,10).toInt();
      } else {
        events[id].wday = server.arg("wday").toInt();
      }
      events[id].req_ac       = server.hasArg("req_ac");
      events[id].chain        = server.hasArg("chain");
      events[id].cond_ac      = server.arg("cond_ac").toInt();
      events[id].cond_pc      = server.arg("cond_pc").toInt();
      events[id].cond_nas     = server.arg("cond_nas").toInt();
      events[id].cond_ups     = server.arg("cond_ups").toInt();
      events[id].cond_p110    = server.arg("cond_p110").toInt();
      events[id].repeat_count = server.arg("repeat_count").toInt();
      events[id].chain_to     = server.hasArg("chain_to") ? server.arg("chain_to").toInt() : -1;

      String lbl = server.arg("label"); lbl.trim(); lbl.toCharArray(events[id].label, 24);
      saveScheduler(); saveLogicToSD();
    }
    server.sendHeader("Location", "/schedule"); server.send(303);
  });

  server.on("/toggle_sched", HTTP_POST, []() {
    if (!checkAuth()) { server.sendHeader("Location", "/login"); server.send(303); return; }
    if (!checkCsrf()) return;
    if (server.hasArg("id")) {
      int id = server.arg("id").toInt();
      if (id >= 0 && id < 20 && events[id].active) {
        events[id].enabled = !events[id].enabled;
        saveScheduler();
        addLog("📅 Schedule: " + String(events[id].enabled ? "Enabled" : "Paused") + " task #" + String(id));
      }
    }
    server.sendHeader("Location", "/schedule"); server.send(303);
  });

  server.on("/del_sched", HTTP_POST, []() {
    if (!checkAuth()) { server.sendHeader("Location", "/login"); server.send(303); return; }
    if (!checkCsrf()) return;

    if (server.hasArg("id")) {
      int id = server.arg("id").toInt();
      if (id >= 0 && id < 20) {
        events[id].active = false;
        saveScheduler();
        saveLogicToSD();
        addLog("🗑️ Schedule: Deleted task #" + String(id));
      }
    }

    server.sendHeader("Location", "/schedule"); server.send(303);
  });

  server.on("/update", HTTP_GET, []() {
    if (!checkAuth()) { server.sendHeader("Location", "/login"); server.send(303); return; }
    server.setContentLength(CONTENT_LENGTH_UNKNOWN); server.send(200, "text/html", ""); sendCommonHeader();
    server.sendContent(
      "<div style='max-width:760px;margin:0 auto;display:grid;grid-template-columns:repeat(auto-fit,minmax(280px,1fr));gap:14px'>"
        "<div class='card'>"
          "<h3>Brain Firmware Update (ESP32-S3)</h3>"
          "<p class='helper-note' style='margin-top:0'>Upload the Brain firmware binary compiled for the ESP32-S3 N16R8 board.</p>"
          "<form method='POST' action='/update' enctype='multipart/form-data' onsubmit=\"return showUtilityOverlay('Uploading Brain firmware','Uploading the Brain .bin now. Keep this page open until the controller finishes and reboots.');\">"
            "<div class='dropzone'><svg class='dz-icon' viewBox='0 0 24 24'><path d='M19.35 10.04C18.67 6.59 15.64 4 12 4 9.11 4 6.6 5.64 5.36 8.04A5.994 5.994 0 0 0 0 14c0 3.31 2.69 6 6 6h13c2.76 0 5-2.24 5-5 0-2.64-2.05-4.78-4.65-4.96zM14 13v4h-4v-4H7l5-5 5 5h-3z'/></svg><p style='font-size:13px;color:var(--text-muted)'>Upload compiled .bin file</p></div>"
            "<input type='file' name='update' style='margin-bottom:14px'>"
            "<button class='action-btn btn-soft-inf' type='submit'>START BRAIN OTA</button>"
          "</form>"
        "</div>"
        "<div class='card'>"
          "<h3>Brawn Firmware Update (ESP32-WROOM-32)</h3>"
          "<p class='helper-note' style='margin-top:0'>This uses the Brain-to-Brawn UART bridge, so Brawn can stay off Wi-Fi during normal use. Upload only when the power chain is in a safe, supervised state because Brawn will reboot after flashing.</p>"
          "<form method='POST' action='/update_brawn' enctype='multipart/form-data' onsubmit=\"return showUtilityOverlay('Streaming Brawn firmware','Sending the firmware over UART to Brawn. Expect roughly 30 to 40 seconds on 115200 baud.');\">"
            "<div class='dropzone'><svg class='dz-icon' viewBox='0 0 24 24'><path d='M19.35 10.04C18.67 6.59 15.64 4 12 4 9.11 4 6.6 5.64 5.36 8.04A5.994 5.994 0 0 0 0 14c0 3.31 2.69 6 6 6h13c2.76 0 5-2.24 5-5 0-2.64-2.05-4.78-4.65-4.96zM14 13v4h-4v-4H7l5-5 5 5h-3z'/></svg><p style='font-size:13px;color:var(--text-muted)'>Upload Brawn .bin file</p></div>"
            "<input type='file' name='update' style='margin-bottom:14px'>"
            "<button class='action-btn btn-soft-act' type='submit'>START BRAWN OTA</button>"
          "</form>"
        "</div>"
      "</div>"
      "<div style='max-width:760px;margin:14px auto 0'><button class='action-btn btn-soft-dng' onclick=\"location.href='/'\">CANCEL</button></div>"
    );
    server.sendContent(DASH_FOOT); server.sendContent("");
  });

  server.on("/update", HTTP_POST, []() {
    if (!checkAuth()) return;
    if (!checkCsrf()) return;
    esp_task_wdt_add(NULL); esp_task_wdt_reset();
    if (Update.hasError()) {
      server.send(200, "text/html", clayShell("Brain Update Failed",
        "<div class='utility-card'>"
          "<div class='utility-logo' style='background:linear-gradient(180deg,#e59090,#cf4f4f)'>&#9888;</div>"
          "<div class='utility-kicker'>Firmware Center</div>"
          "<div class='utility-title'>Brain Update Failed</div>"
          "<div class='utility-sub'>Upload completed with error #" + String(Update.getError()) + ". The running firmware was kept in place.</div>"
          "<div class='utility-stack'><a class='utility-btn dng' href='/update'>Try Again</a><a class='utility-btn alt' href='/'>Dashboard</a></div>"
        "</div>"));
    } else {
      brainOtaRestartPending = true;
      brainOtaRestartAt = millis() + 2500UL;
      server.send(200, "text/html", clayShell("Brain Update Complete",
        "<div class='utility-card'>"
          "<div class='utility-logo'>&#10003;</div>"
          "<div class='utility-kicker'>Firmware Center</div>"
          "<div class='utility-title'>Brain Update Installed</div>"
          "<div class='utility-sub'>The Brain firmware is valid. The controller will reboot in a moment after this page finishes loading.</div>"
          "<div class='progress-rail'><div class='progress-fill'></div></div>"
          "<div class='utility-meta'>Wait for the ESP to restart, then reconnect to the dashboard automatically.</div>"
        "</div>",
        "setTimeout(function(){location.href='/';},14000);"));
    }
  }, []() {
    if (!checkAuth()) return;
    HTTPUpload& u = server.upload();
    if (u.status == UPLOAD_FILE_START) {
      esp_task_wdt_delete(NULL);
      brainOtaRestartPending = false;
      brainOtaRestartAt = 0;
      addLog("📡 OTA: Upload started: " + String(u.filename.c_str()));
      if (!Update.begin(UPDATE_SIZE_UNKNOWN)) {
        addLog("⚠️ OTA: Update.begin failed. Error #" + String(Update.getError()));
      }
    } else if (u.status == UPLOAD_FILE_WRITE) {
      if (Update.write(u.buf, u.currentSize) != u.currentSize) {
        addLog("⚠️ OTA: Update.write failed. Error #" + String(Update.getError()));
      }
    } else if (u.status == UPLOAD_FILE_END) {
      if (Update.end(true)) {
        addLog("✅ OTA: Upload complete. Size: " + String(u.totalSize) + " bytes");
      } else {
        addLog("⚠️ OTA: Update.end failed. Error #" + String(Update.getError()));
      }
    } else if (u.status == UPLOAD_FILE_ABORTED) {
      Update.abort();
      brainOtaRestartPending = false;
      brainOtaRestartAt = 0;
      esp_task_wdt_add(NULL); esp_task_wdt_reset();
      addLog("🛑 OTA: Upload aborted.");
    }
  });

  server.on("/update_brawn", HTTP_POST, []() {
    if (!checkAuth()) return;
    if (!checkCsrf()) return;
    esp_task_wdt_add(NULL); esp_task_wdt_reset();
    if (!brawnOtaUploadOk && brawnOtaInProgress) abortBrawnOtaSession();
    if (brawnOtaUploadOk) {
      server.send(200, "text/html", clayShell("Brawn Update Complete",
        "<div class='utility-card'>"
          "<div class='utility-logo'>&#10003;</div>"
          "<div class='utility-kicker'>Firmware Center</div>"
          "<div class='utility-title'>Brawn Firmware Sent</div>"
          "<div class='utility-sub'>The Brain finished streaming the firmware to Brawn over UART. Brawn will reboot on its own.</div>"
          "<div class='progress-rail'><div class='progress-fill'></div></div>"
          "<div class='utility-stack'><a class='utility-btn' href='/diag'>Open Diagnostics</a><a class='utility-btn alt' href='/update'>Back to Firmware Center</a></div>"
        "</div>"));
    } else {
      String err = brawnOtaError.length() > 0 ? brawnOtaError : String("Unknown Brawn OTA error");
      server.send(200, "text/html", clayShell("Brawn Update Failed",
        "<div class='utility-card'>"
          "<div class='utility-logo' style='background:linear-gradient(180deg,#e59090,#cf4f4f)'>&#9888;</div>"
          "<div class='utility-kicker'>Firmware Center</div>"
          "<div class='utility-title'>Brawn Update Failed</div>"
          "<div class='utility-sub'>" + err + "</div>"
          "<div class='utility-stack'><a class='utility-btn dng' href='/update'>Try Again</a><a class='utility-btn alt' href='/diag'>Open Diagnostics</a></div>"
        "</div>"));
    }
    brawnOtaUploadOk = false;
    brawnOtaError = "";
  }, []() {
    if (!checkAuth()) return;
    HTTPUpload& u = server.upload();
    if (u.status == UPLOAD_FILE_START) {
      esp_task_wdt_delete(NULL);
      brawnOtaUploadOk = false;
      brawnOtaError = "";
      brawnOtaUploadedBytes = 0;
      brawnOtaUploadTotal = u.totalSize;
      brawnOtaProgress = 0;
      addLog("📡 Brawn OTA: Upload started: " + String(u.filename.c_str()));
      if (!beginBrawnOtaSession(String(u.filename.c_str()))) {
        addLog("⚠️ Brawn OTA: Failed to start. " + brawnOtaError);
      }
    } else if (u.status == UPLOAD_FILE_WRITE) {
      if (brawnOtaError.length() == 0 && !pushBrawnOtaChunk(u.buf, u.currentSize)) {
        addLog("⚠️ Brawn OTA: Chunk send failed. " + brawnOtaError);
        abortBrawnOtaSession();
      }
    } else if (u.status == UPLOAD_FILE_END) {
      if (brawnOtaError.length() == 0 && finishBrawnOtaSession()) {
        addLog("✅ Brawn OTA: Upload complete. Size: " + String(u.totalSize) + " bytes");
      } else if (brawnOtaError.length() == 0) {
        brawnOtaError = "Brawn OTA finalize failed";
        addLog("⚠️ Brawn OTA: Finalize failed.");
        abortBrawnOtaSession();
      }
    } else if (u.status == UPLOAD_FILE_ABORTED) {
      if (brawnOtaError.length() == 0) brawnOtaError = "Upload aborted by client";
      abortBrawnOtaSession();
      esp_task_wdt_add(NULL); esp_task_wdt_reset();
      addLog("🛑 Brawn OTA: Upload aborted.");
    }
  });


  server.on("/clear_log", HTTP_POST, []() {
    if (!checkAuth()) { server.send(401, "text/plain", "Unauthorized"); return; }
    if (!checkCsrf()) return;
    if (logMutex != NULL && xSemaphoreTake(logMutex, pdMS_TO_TICKS(200)) == pdTRUE) {
      for (int i = 0; i < 30; i++) eventLog[i][0] = '\0';
      logIndex = 0;
      xSemaphoreGive(logMutex);
    }
    server.send(200, "text/plain", "ok");
    addLog("🗑️ Security: Terminal log cleared by user.");
  });

  server.on("/cmd", HTTP_POST, []() {
    if (!checkAuth()) { server.sendHeader("Location", "/login"); server.send(303); return; }
    if (!checkCsrf()) return;
    String act = server.arg("do");
    if (act == "reboot")      { server.send(200, "text/plain", "OK"); xTaskCreate([](void*){ vTaskDelay(pdMS_TO_TICKS(3000)); ESP.restart(); vTaskDelete(NULL); }, "WEB_REBOOT", 2048, NULL, 1, NULL); return; }
    if (act == "reboot_brawn"){ rebootBrawn(); server.send(200, "text/plain", "OK"); return; }
    if (act == "abort_scene") { sceneAbortRequested = true; server.send(200, "text/plain", "OK"); return; }
    if (act == "toggle_mode") { maintenanceMode = !maintenanceMode; server.send(200, "text/plain", "OK"); return; }
    if (act == "clear_sd")    {
      if (sdStatus) {
        if (SD.exists("/system.log")) SD.remove("/system.log");
        if (SD.exists("/volt.csv"))   SD.remove("/volt.csv");
        if (SD.exists("/history.csv"))SD.remove("/history.csv");
        if (SD.exists("/outages.jsonl")) SD.remove("/outages.jsonl");
        addLog("🗑️ System: SD Card Logs Cleared.");
      }
      server.send(200, "text/plain", "OK"); return;
    }
    if (act == "src_auto") { sourceOverride = -1; switchReason = "Auto Mode"; upsDepleted = false; }
    else if (act == "src_net") { sourceOverride = 0; }
    else if (act == "src_ups") { sourceOverride = 1; }
    else if (act == "spk_on")     { setSpeaker(true);          server.send(200, "text/plain", "OK"); return; }
    else if (act == "spk_off")    { setSpeaker(false);         server.send(200, "text/plain", "OK"); return; }
    else if (act == "spk_toggle") { setSpeaker(!speakerRelayIsOn()); server.send(200, "text/plain", "OK"); return; }
    else if (act == "chg_on")     { chargerManualOverride = true;  setCharger(true);          server.send(200, "text/plain", "OK"); return; }
    else if (act == "chg_off")    { chargerManualOverride = true;  setCharger(false);         server.send(200, "text/plain", "OK"); return; }
    else if (act == "chg_auto")   { chargerManualOverride = false; addLog("🔄 Charger: returned to AUTO mode."); server.send(200, "text/plain", "OK"); return; }
    else if (act == "scene_boot_all") {
      queueQuickSceneExecution(0, "SCN_ALL");
      server.send(200, "text/plain", "OK"); return;
    }
    else if (act == "scene_chain_on") {
      queueQuickSceneExecution(1, "SCN_PWR");
      server.send(200, "text/plain", "OK"); return;
    }
    else if (act == "scene_quiet") {
      queueQuickSceneExecution(2, "SCN_QT");
      server.send(200, "text/plain", "OK"); return;
    }

if (act == "sync_ntp") {
      xTaskCreate([](void*) {
        applyTimezone();
        configTzTime(system_tz_string, ntp_pri.c_str(), ntp_sec.c_str());
        addLog("📡 System: NTP Sync initiated.");
        vTaskDelete(NULL);
      }, "t_ntp", 4096, NULL, 1, NULL);
      server.send(200, "text/plain", "OK"); return;
    }
    if (act == "ntp_to_rtc") {
      xTaskCreate([](void*) {
        applyTimezone();
        configTzTime(system_tz_string, ntp_pri.c_str(), ntp_sec.c_str());
        vTaskDelay(pdMS_TO_TICKS(2000));
        if (syncRtc()) { addLog("✅ System: NTP to RTC Sync OK."); }
        else           { addLog("🚨 System: NTP to RTC Sync FAILED."); }
        vTaskDelete(NULL);
      }, "t_rtc", 4096, NULL, 1, NULL);
      server.send(200, "text/plain", "OK"); return;
    }
    if (act == "write_rtc") {
      if (syncRtc()) { server.send(200, "text/plain", "OK"); }
      else           { server.send(200, "text/plain", "FAIL"); }
      return;
    }

    if (act == "mains_on")  {
      if (shouldQueueSinricMainsOn()) {
        sinric_pending_mains_on = 1;
        addLog("🔌 Sinric: Mains Smart Plug ON -> triggering UPS Power ON Device.");
      } else if (brawn_p110) {
        addLog("✅ Sinric: Mains Smart Plug ON skipped - P110 already ON.");
      } else if (!brawn_ac_mains) {
        addLog("⚠️ Sinric: Mains Smart Plug ON skipped - AC mains is OFF.");
      } else {
        addLog("⚠️ Sinric: Mains Smart Plug ON skipped - device not configured.");
      }
      server.send(200, "text/plain", "OK"); return;
    }
    if (act == "mains_off") {
      if (shouldQueueSinricMainsOff()) {
        sinric_pending_mains_off = 1;
        addLog("🔌 Sinric: Mains Smart Plug OFF queued through Power Off ID.");
      } else {
        addLog("⚠️ Sinric: Mains Smart Plug OFF skipped - power-off device not configured.");
      }
      server.send(200, "text/plain", "OK"); return;
    }

    if (act == "force_ups_off") {

      xTaskCreate([](void*){ controlUpsRelayForce(false); vTaskDelete(NULL); }, "F_OFF", 4096, NULL, 1, NULL);
      addLog("🛑 CMD: FORCE UPS OFF executed (bypass device check).");
      sendTelegram("🛑 FORCE UPS OFF executed from dashboard.");
      server.send(200, "text/plain", "OK"); return;
    }

    if (!maintenanceMode) {
      if      (act == "pc_on")       { xTaskCreate([](void*){ startBootSequence("PC_SOFT_ON"); vTaskDelete(NULL); }, "PC_ON", 4096, NULL, 1, NULL); }
      else if (act == "nas_on")      { xTaskCreate([](void*){ startBootSequence("NAS_SOFT_ON"); vTaskDelete(NULL); }, "NAS_ON", 4096, NULL, 1, NULL); }
      else if (act == "pc_off")      { shutdownPC(); }
      else if (act == "pc_hibernate"){ hibernatePC(); }
      else if (act == "pc_sleep")    { sleepPC(); }
      else if (act == "pc_restart")  { restartPC(); }
      else if (act == "nas_off")     { shutdownNAS(); }
      else if (act == "nas_restart") { restartNAS(); }


      else if (act == "ups_on")      { xTaskCreate([](void*){ controlUpsRelay(true); vTaskDelete(NULL); }, "UPS_ON", 4096, NULL, 1, NULL); }
      else if (act == "ups_off")     { xTaskCreate([](void*){ controlUpsRelay(false); vTaskDelete(NULL); }, "UPS_OFF", 4096, NULL, 1, NULL); }

      else if (act == "nas_unlock")  { forceUnlock = true; }
      else if (act == "emergency_off") {
        shutdownPC(); shutdownNAS(); emergencyActive = true;
        powerLostTime = millis();
        allDevicesOfflineStart = 0; waitingForUpsCutoff = false; upsCutoffDone = false;
        sendTelegram("🚨 [!] EMERGENCY SHUTDOWN INITIATED");
      }
      else if (act == "emergency_hib") {
        hibernatePC(); shutdownNAS(); emergencyActive = true;
        powerLostTime = millis();
        allDevicesOfflineStart = 0; waitingForUpsCutoff = false; upsCutoffDone = false;
        sendTelegram("🚨 [!] EMERGENCY HIBERNATE INITIATED");
      }
    }
    server.send(200, "text/plain", "OK");
  });
  server.on("/cmd", HTTP_GET, []() {
    if (!checkAuth()) { server.sendHeader("Location", "/login"); server.send(303); return; }
    server.send(405, "text/plain", "Use POST");
  });


  server.on("/cmd_unlock_auth", HTTP_POST, []() {
    if (!checkAuth()) { server.send(401, "text/plain", "Unauthorized"); return; }
    if (!checkCsrf()) return;
    String pass = server.arg("password");
    if (pass.length() == 0 || getSHA256(pass) != str_web_pass) {
      server.send(401, "text/plain", "Wrong password");
      addLog("🛡️ Security: Unlock attempt rejected — wrong password.");
      return;
    }
    forceUnlock = true;
    addLog("✅ Security: TrueNAS dataset unlock authorised via password confirmation.");
    sendTelegram("🔓 TrueNAS unlock triggered from dashboard (password confirmed).");
    server.send(200, "text/plain", "OK");
  });

server.on("/add_dataset", HTTP_POST, []() {
    if (!checkAuth()) { server.send(401, "application/json", "{\"ok\":false,\"error\":\"Unauthorized\"}"); return; }

    String newDs = server.arg("ds_name"); newDs.trim();
    if (newDs.length() > 0) {
      bool added = false;
      for (int i = 0; i < 10; i++) {
        if (secureDatasets[i].length() == 0) {
          secureDatasets[i] = newDs;
          saveDatasets();
          addLog("✅ Security: Dataset added: " + newDs);
          added = true;
          break;
        }
      }
      if (added) { server.send(200, "application/json", "{\"ok\":true,\"name\":\"" + newDs + "\"}"); }
      else       { server.send(200, "application/json", "{\"ok\":false,\"error\":\"Max 10 datasets\"}"); }
    } else {
      server.send(400, "application/json", "{\"ok\":false,\"error\":\"Empty name\"}");
    }
  });

  server.on("/del_dataset", HTTP_POST, []() {
    if (!checkAuth()) { server.send(401, "application/json", "{\"ok\":false,\"error\":\"Unauthorized\"}"); return; }

    if (server.hasArg("id")) {
      int id = server.arg("id").toInt();
      if (id >= 0 && id < 10) {
        addLog("🗑️ Security: Dataset removed: " + secureDatasets[id]);
        secureDatasets[id] = "";
        saveDatasets();
      }
    }
    server.send(200, "application/json", "{\"ok\":true}");
  });

  server.on("/rgb_mc", HTTP_POST, []() {
    if (!checkAuth()) { server.send(403); return; }
    if (!checkCsrf()) return;
    int slot = constrain(server.arg("slot").toInt(), 0, 3);
    rgb_mc[slot][0] = (uint8_t)constrain(server.arg("r").toInt(),0,255);
    rgb_mc[slot][1] = (uint8_t)constrain(server.arg("g").toInt(),0,255);
    rgb_mc[slot][2] = (uint8_t)constrain(server.arg("b").toInt(),0,255);
    if (server.hasArg("n")) rgb_mc_count = constrain(server.arg("n").toInt(),1,4);
    preferences.begin("config", false);

    char kR[6], kG[6], kB[6];
    sprintf(kR, "mc%dr", slot); sprintf(kG, "mc%dg", slot); sprintf(kB, "mc%db", slot);

    preferences.putUChar(kR, rgb_mc[slot][0]);
    preferences.putUChar(kG, rgb_mc[slot][1]);
    preferences.putUChar(kB, rgb_mc[slot][2]);
    preferences.putInt("rgb_mc_n", rgb_mc_count);
    preferences.end();
    server.send(200, "application/json", "{\"ok\":true}");
  });

  server.on("/rgb_mode", HTTP_POST, []() {
    if (!checkAuth()) { server.send(403); return; }
    if (!checkCsrf()) return;
    int m = server.arg("m").toInt();
    if (m >= 0 && m <= 9) {
      rgb_mode = m;
      preferences.begin("config", false);
      preferences.putInt("rgb_mode", rgb_mode);
      preferences.end();
      addLog("🌈 RGB: mode set to " + String(m));
    }
    server.send(200, "application/json", "{\"ok\":true}");
  });

  server.on("/rgb_colour", HTTP_POST, []() {
    if (!checkAuth()) { server.send(403); return; }
    if (!checkCsrf()) return;
    rgb_r = (uint8_t)constrain(server.arg("r").toInt(), 0, 255);
    rgb_g = (uint8_t)constrain(server.arg("g").toInt(), 0, 255);
    rgb_b = (uint8_t)constrain(server.arg("b").toInt(), 0, 255);
    preferences.begin("config", false);
    preferences.putUChar("rgb_r", rgb_r);
    preferences.putUChar("rgb_g", rgb_g);
    preferences.putUChar("rgb_b", rgb_b);
    preferences.end();
    String resp = "{\"ok\":true,\"r\":" + String(rgb_r) + ",\"g\":" + String(rgb_g) + ",\"b\":" + String(rgb_b) + "}";
    server.send(200, "application/json", resp);
  });

  server.on("/rgb_brightness", HTTP_POST, []() {
    if (!checkAuth()) { server.send(403); return; }
    if (!checkCsrf()) return;
    rgb_brightness = (uint8_t)constrain(server.arg("v").toInt(), 1, 255);
    rgbLed.setBrightness(rgb_brightness);
    preferences.begin("config", false);
    preferences.putUChar("rgb_bri", rgb_brightness);
    preferences.end();
    server.send(200, "application/json", "{\"ok\":true}");
  });

  server.on("/rgb_auto", HTTP_POST, []() {
    if (!checkAuth()) { server.send(403); return; }
    if (!checkCsrf()) return;
    int slot = constrain(server.arg("slot").toInt(), 0, 5);
    rgb_auto_colors[slot][0] = (uint8_t)constrain(server.arg("r").toInt(), 0, 255);
    rgb_auto_colors[slot][1] = (uint8_t)constrain(server.arg("g").toInt(), 0, 255);
    rgb_auto_colors[slot][2] = (uint8_t)constrain(server.arg("b").toInt(), 0, 255);
    const char* autoKeys[6] = {"ac", "bat", "mnt", "wifi", "brn", "panic"};
    char keyR[12], keyG[12], keyB[12];
    snprintf(keyR, sizeof(keyR), "ra_%sr", autoKeys[slot]);
    snprintf(keyG, sizeof(keyG), "ra_%sg", autoKeys[slot]);
    snprintf(keyB, sizeof(keyB), "ra_%sb", autoKeys[slot]);
    preferences.begin("config", false);
    preferences.putUChar(keyR, rgb_auto_colors[slot][0]);
    preferences.putUChar(keyG, rgb_auto_colors[slot][1]);
    preferences.putUChar(keyB, rgb_auto_colors[slot][2]);
    preferences.end();
    server.send(200, "application/json", "{\"ok\":true}");
  });

  server.on("/clear_sd_auth", HTTP_GET, []() {
    if (!checkAuth()) { server.sendHeader("Location", "/login"); server.send(303); return; }
    sendPasswordPage("/clear_sd_confirm", "FORMAT SD CARD");
  });

  server.on("/clear_sd_confirm", HTTP_POST, []() {
    if (!checkAuth()) { server.sendHeader("Location", "/login"); server.send(303); return; }
    if (!checkCsrf()) return;
    if (getSHA256(server.arg("password")) == str_web_pass) {
      if (sdStatus) {
        if (SD.exists("/system.log"))    SD.remove("/system.log");
        if (SD.exists("/volt.csv"))      SD.remove("/volt.csv");
        if (SD.exists("/history.csv"))   SD.remove("/history.csv");
        if (SD.exists("/outages.jsonl")) SD.remove("/outages.jsonl");
        addLog("🗑️ System: SD Card Logs Cleared via auth.");
        sendTelegram("🗑️ SD Card logs cleared.");
      }
      server.sendHeader("Location", "/history"); server.send(303);
    } else { server.sendHeader("Location", "/history"); server.send(303); }
  });

  server.on("/factory_reset_auth", HTTP_GET, []() {
    if (!checkAuth()) { server.sendHeader("Location", "/login"); server.send(303); return; }
    sendPasswordPage("/factory_reset_confirm", "FACTORY RESET");
  });

  server.on("/factory_reset_confirm", HTTP_POST, []() {
    if (!checkAuth()) { server.sendHeader("Location", "/login"); server.send(303); return; }
    if (!checkCsrf()) return;
    if (getSHA256(server.arg("password")) == str_web_pass) {
      addLog("🚨 System: Factory Reset initiated.");
      sendTelegram("🚨 System: FACTORY RESET triggered.");
      preferences.begin("config", false); preferences.clear(); preferences.end();
      server.send(200, "text/html", clayShell("Factory Reset Complete",
        "<div class='utility-card'>"
          "<div class='utility-logo'>&#8635;</div>"
          "<div class='utility-kicker'>System Reset</div>"
          "<div class='utility-title'>Preferences Cleared</div>"
          "<div class='utility-sub'>The controller is rebooting with factory defaults.</div>"
          "<div class='progress-rail'><div class='progress-fill'></div></div>"
        "</div>"));
      smartWait(2000); ESP.restart();
    } else { server.sendHeader("Location", "/settings"); server.send(303); }
  });

  server.on("/full_reset_auth", HTTP_GET, []() {
    if (!checkAuth()) { server.sendHeader("Location", "/login"); server.send(303); return; }
    sendPasswordPage("/full_reset_confirm", "FULL FACTORY WIPE");
  });

  server.on("/full_reset_confirm", HTTP_POST, []() {
    if (!checkAuth()) { server.sendHeader("Location", "/login"); server.send(303); return; }
    if (!checkCsrf()) return;
    if (getSHA256(server.arg("password")) == str_web_pass) {
      addLog("🚨 System: FULL FACTORY WIPE initiated.");
      sendTelegram("🚨 System: FULL FACTORY WIPE triggered.");
      preferences.begin("config", false); preferences.clear(); preferences.end();
      if (sdStatus) {
        const char* files[] = {"/system.log","/volt.csv","/history.csv","/stats.json","/logic_backup.json","/schedule.json","/outages.jsonl"};
        for (int i = 0; i < 8; i++) if (SD.exists(files[i])) SD.remove(files[i]);
      }
      server.send(200, "text/html", clayShell("Factory Wipe Complete",
        "<div class='utility-card'>"
          "<div class='utility-logo' style='background:linear-gradient(180deg,#e59090,#cf4f4f)'>&#9888;</div>"
          "<div class='utility-kicker'>System Reset</div>"
          "<div class='utility-title'>Factory Wipe Complete</div>"
          "<div class='utility-sub'>All preferences and SD logs were erased. The controller is rebooting with factory defaults.</div>"
          "<div class='progress-rail'><div class='progress-fill'></div></div>"
        "</div>"));
      smartWait(2000); ESP.restart();
    } else { server.sendHeader("Location", "/settings"); server.send(303); }
  });

  if (sinric_key.length() > 0) {

    SinricPro.restoreDeviceStates(false);

    if (sinric_mains.length() > 0) {
      SinricProSwitch& sMains = SinricPro[sinric_mains.c_str()];
      sMains.onPowerState([](const String& deviceId, bool& state) -> bool {

        return true;
      });
    }

    if (sinric_ups.length() > 0) {
      SinricProSwitch& sUps = SinricPro[sinric_ups.c_str()];
      sUps.onPowerState([](const String& deviceId, bool& state) -> bool {

        return true;
      });
    }

    SinricPro.begin(sinric_key, sinric_sec);
  }

  server.begin();
  sendTelegram("🧠 ESP32 Brain Online 🚀");
  addLog("🚀 System Booted Successfully.");

  xTaskCreatePinnedToCore([](void*) {
    while (true) {
      SDWriteMsg wm;
      if (xQueueReceive(sdWriteQueue, &wm, pdMS_TO_TICKS(1000)) == pdTRUE) {
        if (sdStatus && logMutex != NULL &&
            xSemaphoreTake(logMutex, pdMS_TO_TICKS(500)) == pdTRUE) {
          File f = SD.open(wm.path, FILE_APPEND);
          if (f) {


            if (strstr(wm.path, "volt.csv") != NULL) {
              f.write((const uint8_t*)wm.data, strlen(wm.data));
            } else {
              f.println(wm.data);
            }
            f.close();
          }
          xSemaphoreGive(logMutex);
        }
      }
    }
  }, "SDWriteTask", 4096, NULL, 1, NULL, 0);


  ac_restore_time = millis();


  btn2Queue = xQueueCreate(4, sizeof(unsigned long));


  xTaskCreatePinnedToCore(NetworkLoop, "NetworkTask", 16384, NULL, 2, &TaskCore0, 0);
  xTaskCreatePinnedToCore(ButtonTask, "ButtonTask", 8192, NULL, 3, NULL, 1);
  xTaskCreatePinnedToCore(Btn2Task, "Btn2Task", 8192, NULL, 3, NULL, 1);
}

static void hsvToRgb(float h, float s, float v, uint8_t &r, uint8_t &g, uint8_t &b) {
  int i = (int)(h*6); float f=h*6-i, p=v*(1-s), q=v*(1-f*s), t=v*(1-(1-f)*s);
  float rr,gg,bb;
  switch(i%6){case 0:rr=v;gg=t;bb=p;break;case 1:rr=q;gg=v;bb=p;break;case 2:rr=p;gg=v;bb=t;break;
    case 3:rr=p;gg=q;bb=v;break;case 4:rr=t;gg=p;bb=v;break;default:rr=v;gg=p;bb=q;break;}
  r=(uint8_t)(rr*255);g=(uint8_t)(gg*255);b=(uint8_t)(bb*255);
}

void updateRgbLed() {
  unsigned long now = millis();
  if (now - rgb_last_update < 30) return;
  rgb_last_update = now;

  if (rgb_mode != rgb_mode_prev) {
    rgb_breath_phase = 0.0f;
    rgb_mc_phase     = 0.0f;
    rgb_hb_phase     = 0.0f;
    rgb_mode_prev    = rgb_mode;
  }

  rgbLed.setBrightness(rgb_brightness);

  if (rgb_mode == 9) { rgbLed.setPixelColor(0,0); rgbLed.show(); return; }

  if (rgb_mode == 1) { rgbLed.setPixelColor(0, rgbLed.Color(rgb_r,rgb_g,rgb_b)); rgbLed.show(); return; }

  if (rgb_mode == 2) {
    rgb_breath_phase += 0.025f; if (rgb_breath_phase > TWO_PI) rgb_breath_phase -= TWO_PI;
    float bri = (sinf(rgb_breath_phase)+1.0f)/2.0f;
    rgbLed.setPixelColor(0, rgbLed.Color((uint8_t)(rgb_r*bri),(uint8_t)(rgb_g*bri),(uint8_t)(rgb_b*bri)));
    rgbLed.show(); return;
  }

  if (rgb_mode == 3) {
    int cnt = max(1, rgb_mc_count);
    rgb_mc_phase += 0.025f; if (rgb_mc_phase > TWO_PI) rgb_mc_phase -= TWO_PI;
    float bri = (sinf(rgb_mc_phase)+1.0f)/2.0f;
    static float prev_bri3 = 1.0f;
    if (prev_bri3 > 0.05f && bri <= 0.05f) { rgb_mc_idx = (rgb_mc_idx+1) % cnt; }
    prev_bri3 = bri;
    uint8_t cr=rgb_mc[rgb_mc_idx][0], cg=rgb_mc[rgb_mc_idx][1], cb=rgb_mc[rgb_mc_idx][2];
    rgbLed.setPixelColor(0, rgbLed.Color((uint8_t)(cr*bri),(uint8_t)(cg*bri),(uint8_t)(cb*bri)));
    rgbLed.show(); return;
  }

  if (rgb_mode == 4) {
    rgb_breath_phase += 0.25f; if (rgb_breath_phase > TWO_PI) rgb_breath_phase -= TWO_PI;
    uint8_t v = (sinf(rgb_breath_phase) > 0.5f) ? 220 : 0;
    rgbLed.setPixelColor(0, rgbLed.Color(v,v,v)); rgbLed.show(); return;
  }

  if (rgb_mode == 5) {
    rgb_rainbow_h += 0.003f; if (rgb_rainbow_h > 1.0f) rgb_rainbow_h -= 1.0f;
    uint8_t r,g,b; hsvToRgb(rgb_rainbow_h, 1.0f, 0.7f, r, g, b);
    rgbLed.setPixelColor(0, rgbLed.Color(r,g,b)); rgbLed.show(); return;
  }

  if (rgb_mode == 6) {
    if (now - rgb_police_t > 100) { rgb_police_t = now; rgb_police_s = !rgb_police_s; }
    rgbLed.setPixelColor(0, rgb_police_s ? rgbLed.Color(255,0,0) : rgbLed.Color(0,0,255));
    rgbLed.show(); return;
  }

  if (rgb_mode == 7) {
    rgb_hb_phase += 0.05f; if (rgb_hb_phase > 6.28f) rgb_hb_phase -= 6.28f;
    float t = rgb_hb_phase; float bri = 0.0f;
    if      (t < 0.4f) bri = t/0.4f;
    else if (t < 0.8f) bri = (0.8f-t)/0.4f;
    else if (t < 1.1f) bri = (t-0.8f)/0.3f * 0.7f;
    else if (t < 1.5f) bri = 0.7f*(1.5f-t)/0.4f;
    else               bri = 0.0f;
    bri = bri < 0 ? 0 : bri > 1 ? 1 : bri;
    rgbLed.setPixelColor(0, rgbLed.Color((uint8_t)(rgb_r*bri),(uint8_t)(rgb_g*bri),(uint8_t)(rgb_b*bri)));
    rgbLed.show(); return;
  }

  if (rgb_mode == 8) {
    rgb_breath_phase += 0.14f; if (rgb_breath_phase > TWO_PI) rgb_breath_phase -= TWO_PI;
    float bri = (sinf(rgb_breath_phase)+1.0f)/2.0f;
    rgbLed.setPixelColor(0, rgbLed.Color((uint8_t)(255*bri),(uint8_t)(80*bri),0));
    rgbLed.show(); return;
  }

  bool acOk    = brawn_ac_mains;
  bool brawnOk = (brawn_last_rx > 0 && ((now - brawn_last_rx) < 10000));
  uint8_t* autoAc    = rgb_auto_colors[0];
  uint8_t* autoBat   = rgb_auto_colors[1];
  uint8_t* autoMaint = rgb_auto_colors[2];
  uint8_t* autoWifi  = rgb_auto_colors[3];
  uint8_t* autoBrawn = rgb_auto_colors[4];
  uint8_t* autoPanic = rgb_auto_colors[5];


  if (maintenanceMode) {
    rgbLed.setPixelColor(0, rgbLed.Color(autoMaint[0], autoMaint[1], autoMaint[2]));
  }
  else if (WiFi.status() != WL_CONNECTED) {
    rgbLed.setPixelColor(0, rgbLed.Color(autoWifi[0], autoWifi[1], autoWifi[2]));
  }
  else if (!brawnOk) {
    bool toggle = (now / 500) % 2 == 0;
    if (toggle) rgbLed.setPixelColor(0, rgbLed.Color(autoBrawn[0], autoBrawn[1], autoBrawn[2]));
    else rgbLed.setPixelColor(0, rgbLed.Color(0, 0, 0));
  }
  else if (upsDepleted && !acOk) {
    rgbLed.setPixelColor(0, rgbLed.Color(autoPanic[0], autoPanic[1], autoPanic[2]));
  }
  else if (!acOk) {
    int reservePct = activeBatIsUps ? pctUpsPack : pctNetPack;
    if (reservePct <= 10) {
      bool flash = ((now / 180) % 2) == 0;
      rgbLed.setPixelColor(0, flash ? rgbLed.Color(autoPanic[0], autoPanic[1], autoPanic[2]) : 0);
    } else {
      rgbLed.setPixelColor(0, rgbLed.Color(autoBat[0], autoBat[1], autoBat[2]));
    }
  }
  else {
    rgbLed.setPixelColor(0, rgbLed.Color(autoAc[0], autoAc[1], autoAc[2]));
  }

  rgbLed.show();
}
void loop() {
  esp_task_wdt_reset();
  updateRgbLed();

  if (brainOtaRestartPending && (long)(millis() - brainOtaRestartAt) >= 0) {
    brainOtaRestartPending = false;
    addLog("📡 OTA: Restarting Brain to finish firmware update.");
    delay(120);
    ESP.restart();
  }

  static unsigned long setupBtnTimer    = 0;
  static unsigned long setupBtnLowSince = 0;
  static bool          setupBtnStable   = false;

  if (digitalRead(pin_setup_btn) == LOW) {
    if (setupBtnLowSince == 0) setupBtnLowSince = millis();
    if (!setupBtnStable && (millis() - setupBtnLowSince >= 50)) {
      setupBtnStable = true;
      setupBtnTimer  = millis();
    }
    if (setupBtnStable && (millis() - setupBtnTimer >= 3000)) {
      startSetupPortal();
      setupBtnTimer = 0; setupBtnLowSince = 0; setupBtnStable = false;
    }
  } else {
    setupBtnLowSince = 0;
    setupBtnStable   = false;
    setupBtnTimer    = 0;
  }

  if (WiFi.status() == WL_CONNECTED) {
    server.handleClient();

    if (sinric_key.length() > 0) {
      SinricPro.handle();

      if (sinric_pending_mains_on == 1)       { sinric_pending_mains_on = 2; }
      else if (sinric_pending_mains_on == 2)  {
        sinric_pending_mains_on = 0;
        if (sinric_mains.length() > 0) {
          SinricProSwitch& s = SinricPro[sinric_mains.c_str()];
          s.sendPowerStateEvent(true);
          addLog("✅ Sinric: P110 Mains Plug -> ON reported to cloud.");
          sinric_mains_on_reset_at = millis() + 1200UL;
        }
      }
      if (sinric_pending_mains_off == 1)      { sinric_pending_mains_off = 2; }
      else if (sinric_pending_mains_off == 2) {
        sinric_pending_mains_off = 0;
        if (sinric_ups.length() > 0) {
          SinricProSwitch& s = SinricPro[sinric_ups.c_str()];
          s.sendPowerStateEvent(true);
          addLog("✅ Sinric: P110 Power-Off Device (Power Off ID) -> triggered (pulse ON).");
          sinric_mains_off_reset_at = millis() + 1200UL;
        }
      }
      if (sinric_mains_on_reset_at != 0 && (long)(millis() - sinric_mains_on_reset_at) >= 0) {
        sinric_mains_on_reset_at = 0;
        if (sinric_mains.length() > 0) {
          SinricProSwitch& s = SinricPro[sinric_mains.c_str()];
          s.sendPowerStateEvent(false);
        }
      }
      if (sinric_mains_off_reset_at != 0 && (long)(millis() - sinric_mains_off_reset_at) >= 0) {
        sinric_mains_off_reset_at = 0;
        if (sinric_ups.length() > 0) {
          SinricProSwitch& s = SinricPro[sinric_ups.c_str()];
          s.sendPowerStateEvent(false);
        }
      }

      if (sinric_pending_ups_on == 1)         { sinric_pending_ups_on = 2; }
      else if (sinric_pending_ups_on == 2)    {
        sinric_pending_ups_on = 0;
        if (sinric_ups.length() > 0) {
          SinricProSwitch& s = SinricPro[sinric_ups.c_str()];
          s.sendPowerStateEvent(true);
          addLog("✅ Sinric: P110 Power-Off Device -> ON reported to cloud.");
        }
      }
      if (sinric_pending_ups_off == 1)        { sinric_pending_ups_off = 2; }
      else if (sinric_pending_ups_off == 2)   {
        sinric_pending_ups_off = 0;
        if (sinric_ups.length() > 0) {
          SinricProSwitch& s = SinricPro[sinric_ups.c_str()];
          s.sendPowerStateEvent(false);
          addLog("✅ Sinric: P110 Power-Off Device -> OFF reported to cloud.");
        }
      }
    }
  }

  if (!brawnOtaInProgress) {
    parseBrawnData();
    serviceBrawnOutputSync();
  }

  if (!brawnOtaInProgress && millis() - tmr_uart_ping > 2000) {
    tmr_uart_ping = millis();
    sendBrawnCmd("TELEMETRY", "ALL", 0);
  }

  if (millis() - tmr_stat_update >= 1000) {
    tmr_stat_update = millis();
    if (cached_pc_online)  { stat_pcOnTime++;  day_pcOnTime++;  }
    if (cached_nas_online) { stat_nasOnTime++; day_nasOnTime++; }
    if (brawn_ups_mains)   { stat_upsOnTime++; day_upsOnTime++; }
    if (powerLost)         { stat_totalBatteryTime += 1000; day_batteryTime++; }
  }

  if (millis() - tmr_batt_log > 60000) { tmr_batt_log = millis(); logBattery(); }

  if (en_wdt_reboot) {
    static bool wifiWasLost = false;
    static unsigned long wifiLostAt = 0;
    if (WiFi.status() != WL_CONNECTED) {
      if (!wifiWasLost) { wifiWasLost = true; wifiLostAt = millis(); }
      else if (wdt_brain > 0 && millis() - wifiLostAt > wdt_brain * 60000UL) { addLog("⚠️ WDT: WiFi lost - rebooting."); delay(500); ESP.restart(); }
    } else { wifiWasLost = false; }
  }

  static unsigned long tmr_dht = 0;
  if (dht_enabled && millis() - tmr_dht > 5000) {
    tmr_dht = millis();
    float t = dht_sensor->readTemperature();
    float h = dht_sensor->readHumidity();
    if (!isnan(t)) current_temp = t + temp_off;
    if (!isnan(h)) current_hum  = h + hum_off;
  }

  struct tm t;
  if (getLocalTime(&t)) {
    maintenanceWindowActive = isMaintenanceWindowActive(t);

    if (stat_day != -1 && t.tm_mday != stat_day) {
      appendToHistory(&t, stat_day, stat_month, t.tm_year);
      day_outageCount = 0; day_batteryTime = 0;
      day_pcOnTime = 0; day_nasOnTime = 0; day_upsOnTime = 0;
      stat_day   = t.tm_mday;
      stat_month = t.tm_mon;
      saveStatsSD();
    } else if (stat_day == -1) {
      stat_day   = t.tm_mday;
      stat_month = t.tm_mon;
    }

    if (t.tm_sec == 0 && t.tm_year > 120 && !maintenanceMode && !maintenanceWindowActive) {
      static unsigned long lastSchedRun = 0;
      if (millis() - lastSchedRun > 59000UL) {
        lastSchedRun = millis();
        unsigned long minuteEpoch = (unsigned long)mktime(&t);
        for (int i = 0; i < 20; i++) {
          if (!events[i].active || !events[i].enabled) continue;
          bool run = false;

          if (events[i].type == 1) {
            if (events[i].year  == (t.tm_year+1900) && events[i].month == (t.tm_mon+1) &&
                events[i].day   == t.tm_mday        && events[i].hour  == t.tm_hour    && events[i].minute == t.tm_min) {
              run = true;
            }
          } else if (events[i].type == 2) {
            if (events[i].wday == t.tm_wday && events[i].hour == t.tm_hour && events[i].minute == t.tm_min) run = true;
          } else if (events[i].type == 3) {
            if (events[i].hour == t.tm_hour && events[i].minute == t.tm_min) run = true;
          } else if (events[i].type == 4) {
            if (t.tm_wday >= 1 && t.tm_wday <= 5 && events[i].hour == t.tm_hour && events[i].minute == t.tm_min) run = true;
          } else if (events[i].type == 5) {
            if ((t.tm_wday == 0 || t.tm_wday == 6) && events[i].hour == t.tm_hour && events[i].minute == t.tm_min) run = true;
          }

          if (run) {
            if (events[i].last_fired_epoch == minuteEpoch) {
              run = false;
              addLog("⚠️ Sched skip: already fired this minute");
            }
            if (run) run = scheduleConditionsPass(events[i], true);
          }

          if (run) {
            String lbl = String(events[i].label).length() > 0 ? String(events[i].label) : actionName(events[i].action);
            addLog("📅 Schedule FIRE [" + String(i) + "]: " + lbl);
            queueExecuteAction(events[i].action, "SCH_ACT");
            events[i].fired_count++;
            events[i].last_fired_epoch = minuteEpoch;
            if (events[i].type == 1) {
                events[i].active = false;
            }
            if (events[i].repeat_count > 0 && events[i].fired_count >= events[i].repeat_count) {
              events[i].active = false;
              addLog("📅 Schedule [" + String(i) + "]: repeat limit reached, auto-deleted");
            }

            if (events[i].chain_to >= 0 && events[i].chain_to < 20 && events[i].chain_to != i) {
              int ct = events[i].chain_to;
              if (events[ct].active && events[ct].enabled && events[ct].last_fired_epoch != minuteEpoch && scheduleConditionsPass(events[ct], true)) {
                addLog("📅 Schedule CHAIN [" + String(i) + "]->[" + String(ct) + "]: " + actionName(events[ct].action));
                queueExecuteAction(events[ct].action, "SCH_CHN");

                events[ct].fired_count++;
                events[ct].last_fired_epoch = events[i].last_fired_epoch;
                if (events[ct].repeat_count > 0 && events[ct].fired_count >= events[ct].repeat_count) {
                  events[ct].active = false;
                  addLog("📅 Schedule [" + String(ct) + "]: repeat limit reached, auto-deleted");
                }
              }
            }
            saveScheduler();
          }
        }
      }
    }
  }

  static unsigned long tmr_bat_logic = 0;
  if (millis() - tmr_bat_logic > 1000) {
    tmr_bat_logic = millis();
  if (brawn_last_rx == 0) {
    switchReason = "Waiting: No Brawn data yet";
  } else if (sourceOverride != -1) {
    if      (sourceOverride == 1 && !activeBatIsUps) { if (!lastSentBatIsUps) { setBatteryRelay(true);  lastSentBatIsUps = true;  } activeBatIsUps = true;  switchReason = "Manual: Force Main UPS"; }
    else if (sourceOverride == 0 &&  activeBatIsUps) { if ( lastSentBatIsUps) { setBatteryRelay(false); lastSentBatIsUps = false; } activeBatIsUps = false; switchReason = "Manual: Force Network Pack"; }
  } else {
    if (!powerLost) {
      upsDepleted = false;
      if (activeBatIsUps) { if (lastSentBatIsUps) { setBatteryRelay(false); lastSentBatIsUps = false; } activeBatIsUps = false; switchReason = "Mains Restored"; }
      else               { switchReason = "Mains Online (Charging)"; }
    } else {
      bool laConnected = (voltNetPack >= 1.0f);
      bool liConnected = (voltUpsPack  >= 1.0f);

      if (!activeBatIsUps) {
        if (!laConnected) {
          switchReason = "Net Pack sensor N/C";
        } else if (voltNetPack < conf_net_min) {
          if (!upsDepleted && liConnected && voltUpsPack > (conf_ups_min + hyst_buf)) {
            if (!lastSentBatIsUps) { setBatteryRelay(true); lastSentBatIsUps = true; }
            activeBatIsUps = true; switchReason = "Switched: Net Pack Low -> Main UPS";
          } else if (!liConnected) {
            switchReason = "Net Pack Low but Main UPS N/C";
          }
        } else { switchReason = "Net Pack " + String(voltNetPack,1) + "V > " + String(conf_net_min,1) + "V"; }
      } else {
        if (!liConnected) {
          upsDepleted = true;
          if (lastSentBatIsUps) { setBatteryRelay(false); lastSentBatIsUps = false; }
          activeBatIsUps = false; switchReason = "Fallback: Main UPS N/C";
        } else if (voltUpsPack < conf_ups_min) {
          upsDepleted = true;
          if (lastSentBatIsUps) { setBatteryRelay(false); lastSentBatIsUps = false; }
          activeBatIsUps = false; switchReason = "Fallback: Main UPS Low";
        } else { switchReason = "Running on Main UPS"; }
      }
    }
  }
  }

  if (!brawn_ac_mains && !powerLost) {
    if (!signalUnstable) {
      signalUnstable = true;
      signalLossTime = millis();
      // Snapshot voltages NOW — before debounce delay lets the battery drain further
      lastHealthDeltaNet = max(0.0f, net_float - voltNetPack);
      lastHealthDeltaUps = max(0.0f, ups_float - voltUpsPack);
    }
    else if (millis() - signalLossTime >= deb_mains) {
      powerLost = true;
      powerLostTime = millis();
      time_t nowTs; time(&nowTs);
      outageStartEpoch = nowTs > 1700000000 ? (unsigned long)nowTs : 0UL;
      outageMinVoltageNet = voltNetPack;
      outageMinVoltageUps = voltUpsPack;
      outageNasShutdownSent = false;
      outagePcShutdownSent = false;
      outageCutoffTriggered = false;
      nasRetrySent = false;
      pcRetrySent = false;
      nasOfflineConfirmed = false;
      pcOfflineConfirmed = false;
      nasShutdownSentAt = 0;
      pcShutdownSentAt = 0;
      // Health data captured at signal-unstable time; written to outage record on restore

      nasDone        = false;
      pcDone         = false;
      upsCutoffDone  = false;
      stat_outageCount++; day_outageCount++;
      saveStatsSD();
      addLog("🚨 Alert: Mains Power Loss Confirmed by Brawn.");
      sendTelegram("🚨 Power Failure Detected!");
    }
  } else if (brawn_ac_mains) {
    signalUnstable = false;
    if (powerLost) {
      powerLost = false;
      ac_restore_time = millis();
      stat_lastOutageDuration = millis() - powerLostTime;
      emergencyActive = false;
      // Reset retry timestamps so a future outage won't inherit stale values
      nasShutdownSentAt = 0;
      pcShutdownSentAt  = 0;
      nasRetrySent      = false;
      pcRetrySent       = false;
      saveStatsSD();
      addLog("✅ Mains Power Restored.");
      sendTelegram("✅ Power Restored");
      time_t nowTs; time(&nowTs);
      unsigned long endEpoch = nowTs > 1700000000 ? (unsigned long)nowTs : 0UL;
      unsigned long durSec = stat_lastOutageDuration / 1000UL;
      appendOutageRecord(outageStartEpoch, endEpoch, durSec, outageNasShutdownSent, outagePcShutdownSent, outageCutoffTriggered, outageMinVoltageNet, outageMinVoltageUps, brawn_ups_mains);
      if (en_tele_pwr && (millis() - lastOutageSummaryAt > 10000UL)) {
        String summary = "Outage ended: " + String(durSec / 60UL) + " min on battery. ";
        summary += "NAS " + String(nasOfflineConfirmed ? "offline confirmed" : (outageNasShutdownSent ? "shutdown sent" : "untouched")) + ". ";
        summary += "PC " + String(pcOfflineConfirmed ? "offline confirmed" : (outagePcShutdownSent ? "shutdown sent" : "untouched")) + ". ";
        summary += "UPS " + String(outageCutoffTriggered ? "cut after buffer." : "still on.");
        sendTelegram(summary);
        lastOutageSummaryAt = millis();
      }
      if (conf_cancel_on_restore) {
        nasDone = true; pcDone = true; upsCutoffDone = true;
        waitingForUpsCutoff = false; allDevicesOfflineStart = 0;
      }
    }
  }



  if (!brawn_ac_mains && (chargerRelayIsOn() || chargerState)) {
    if (chargerState == true || chargerRelayIsOn()) {
      bool announce = chargerState;
      chargerManualOverride = false;
      setCharger(false);
      if (announce) addLog("🔌 Logic: AC lost. Charger SSR OFF.");
    }
  } else if (brawn_ac_mains && !chargerManualOverride) {
    float chgMaxTarget = getTempCompensatedChargeMax();
    if (voltNetPack >= chgMaxTarget && (chargerRelayIsOn() || chargerState)) {
      if (chargerState == true || chargerRelayIsOn()) {
        bool announce = chargerState;
        setCharger(false);
        if (announce) addLog("🔋 Logic: Network Pack full (" + String(chgMaxTarget, 2) + "V temp target). Charger OFF.");
      }
    } else if (voltNetPack <= conf_chg_min && (!chargerRelayIsOn() || !chargerState)) {
      if (millis() - ac_restore_time >= conf_chg_delay) {
        if (chargerState == false || !chargerRelayIsOn()) {
          bool announce = !chargerState;
          setCharger(true);
          if (announce) addLog("🔋 Logic: Network Pack needs charge. Charger ON.");
        }
      }
    }
  }
  if (powerLost || emergencyActive) {
    if (voltNetPack > 1.0f && voltNetPack < outageMinVoltageNet) outageMinVoltageNet = voltNetPack;
    if (voltUpsPack > 1.0f && voltUpsPack < outageMinVoltageUps) outageMinVoltageUps = voltUpsPack;
  }

  if ((powerLost || emergencyActive) && !maintenanceMode && !maintenanceWindowActive) {
    unsigned long elapsed = millis() - powerLostTime;
    if (!emergencyActive) {
      if (!nasDone && elapsed >= conf_nas_delay) {
        addLog("🗄️ Logic: NAS Shutdown initiated.");
        shutdownNAS();
        nasDone = true;
        outageNasShutdownSent = true;
        nasShutdownSentAt = millis();
      }
      if (!pcDone  && elapsed >= conf_pc_delay)  {
        addLog("💻 Logic: PC Shutdown/Hibernate initiated.");
        if (conf_pc_action == 1) hibernatePC(); else shutdownPC();
        pcDone = true;
        outagePcShutdownSent = true;
        pcShutdownSentAt = millis();
      }
    }

    if (millis() - lastTcpRetryCheck > 2000UL) {
      lastTcpRetryCheck = millis();
      if (nasDone && !nasRetrySent && cached_nas_online && nasShutdownSentAt > 0 && (millis() - nasShutdownSentAt >= 30000UL)) {
        addLog("🗄️ Logic: NAS still online after 30s. Retrying shutdown.");
        shutdownNAS();
        nasRetrySent = true;
      }
      if (pcDone && !pcRetrySent && cached_pc_online && pcShutdownSentAt > 0 && (millis() - pcShutdownSentAt >= 30000UL)) {
        addLog("💻 Logic: PC still online after 30s. Retrying shutdown.");
        if (conf_pc_action == 1) hibernatePC(); else shutdownPC();
        pcRetrySent = true;
      }
      if (outageNasShutdownSent && !nasOfflineConfirmed && !cached_nas_online) {
        nasOfflineConfirmed = true;
        sendTelegram("🗄️ NAS confirmed offline after outage command.");
      } else if (outageNasShutdownSent && !nasOfflineConfirmed && nasShutdownSentAt > 0 && (millis() - nasShutdownSentAt >= 120000UL)) {
        nasOfflineConfirmed = true;
        sendTelegram("⚠️ NAS still online after 120s - shutdown may have failed.");
      }
      if (outagePcShutdownSent && !pcOfflineConfirmed && !cached_pc_online) {
        pcOfflineConfirmed = true;
        sendTelegram("💻 PC confirmed offline after outage command.");
      } else if (outagePcShutdownSent && !pcOfflineConfirmed && pcShutdownSentAt > 0 && (millis() - pcShutdownSentAt >= 120000UL)) {
        pcOfflineConfirmed = true;
        sendTelegram("⚠️ PC still online after 120s - shutdown may have failed.");
      }
    }

    static unsigned long lastOfflineCheck = 0;
    if (millis() - lastOfflineCheck > 2000) {
      lastOfflineCheck = millis();
      bool nasBlocksCutoff = deviceCanBlockUpsCutoff(en_nas_ping, cached_nas_online);
      bool pcBlocksCutoff = deviceCanBlockUpsCutoff(en_pc_ping, cached_pc_online);
      if (!nasBlocksCutoff && !pcBlocksCutoff) {
        if (allDevicesOfflineStart == 0) { allDevicesOfflineStart = millis(); waitingForUpsCutoff = true; }
        if (waitingForUpsCutoff && !upsCutoffDone && (millis() - allDevicesOfflineStart >= conf_ups_buffer)) {
          if (queueUpsRelayAction(false, true)) {
            upsCutoffDone  = true;
            emergencyActive = false;
            outageCutoffTriggered = true;
            addLog("🛑 Logic: Buffer expired. UPS Output Cut queued.");
          } else {
            addLog("🚨 Logic: UPS cutoff queue failed.");
          }
        }
      } else {
        // At least one device is still blocking — reset the cutoff timer
        allDevicesOfflineStart = 0;
        waitingForUpsCutoff = false;
      }
    }
  }
}
