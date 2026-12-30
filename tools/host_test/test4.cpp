#ifndef HOST_DIR
#define HOST_DIR "."   // this folder (test data)
#endif
#ifndef OUT_DIR
#define OUT_DIR "out"  // renders and logs
#endif
#include <functional>
// Host test for rev 4: on-board SGP4 / Starlink model vs skyfield, the element download
// pipeline, passes, and the new UI (tap card, pass arc, trails, table list, status line).
#define SAT_HOST_TEST
#include "lvgl.h"
#include <ArduinoJson.h>
#include <map>
#include <string>
#include <chrono>
#include <fstream>
#include <sstream>

namespace sat { double sat_host_now = 0; }
using sat::sat_host_now;
int host_tasks_created = 0;
size_t host_psram_allocs = 0;
int host_warnings = 0;
std::map<std::string, std::string> host_http_bodies;
static std::string key_moon_json;
std::string host_last_url;

#include "sat_tracker.h"
#define SKY_IMPL
#include "sky_about.h"
#include "sky_sdfw.h"
#include "sky_update.h"
#include "sky_rocket.h"
#include "sky_octopus.h"
#include "sky_eclipse.h"
#include "sky_tz.h"
#include "sky_history.h"
extern "C" const lv_font_t mono16, mono18, mono24, roboto34, pm14, pm16;  // pm14/pm16: just the plus-minus sign, Roboto Mono  // roboto34: setup_title (Roboto 300, 34 px)

static int failures = 0;
#define CHECK(cond, ...)                                                   \
  do {                                                                     \
    if (!(cond)) {                                                         \
      failures++;                                                          \
      printf("FAIL %s:%d ", __FILE__, __LINE__);                           \
      printf(__VA_ARGS__);                                                 \
      printf("\n");                                                        \
    }                                                                      \
  } while (0)

static uint16_t fb[480 * 480];
static long g_flush_px = 0;
static void flush_cb(lv_display_t *d, const lv_area_t *a, uint8_t *px) {
  g_flush_px += (long) lv_area_get_size(a);
  const uint16_t *p = (const uint16_t *) px;
  for (int y = a->y1; y <= a->y2; y++)
    for (int x = a->x1; x <= a->x2; x++) fb[y * 480 + x] = *p++;
  lv_display_flush_ready(d);
}
static void save_ppm(const char *path) {
  FILE *f = fopen(path, "wb");
  fprintf(f, "P6 480 480 255\n");
  for (int i = 0; i < 480 * 480; i++) {
    uint16_t c = (uint16_t) ((fb[i] >> 8) | (fb[i] << 8));
    unsigned char rgb[3] = {(unsigned char) ((c >> 11) << 3), (unsigned char) (((c >> 5) & 63) << 2), (unsigned char) ((c & 31) << 3)};
    fwrite(rgb, 1, 3, f);
  }
  fclose(f);
}
static lv_obj_t *label(lv_obj_t *p, int x, int y, const char *t, const lv_font_t *f, uint32_t col) {
  lv_obj_t *l = lv_label_create(p);
  lv_label_set_text(l, t);
  lv_obj_set_pos(l, x, y);
  lv_obj_set_style_text_font(l, f, 0);
  lv_obj_set_style_text_color(l, lv_color_hex(col), 0);
  return l;
}
static std::string slurp(const char *path) {
  std::ifstream f(path, std::ios::binary);
  std::stringstream b;
  b << f.rdbuf();
  return b.str();
}
static void run_jobs() {
  uint8_t job;
  while (xQueueReceive(sat::net::queue, &job, 0) == pdTRUE) {
    sat::net::queued.fetch_and(~(1u << job));  // as task_main does (ARCH-4)
    if (!sat::net::paused) sat::net::run_job(job);
  }
}

extern "C" const lv_font_t mdi14, mdi20, mdi40;
int main() {
  std::ifstream fin(HOST_DIR "/vectors4.json");
  std::stringstream ss;
  ss << fin.rdbuf();
  JsonDocument V;
  deserializeJson(V, ss.str());
  const double T0 = V["T0"], LAT = V["observer"]["lat"], LON = V["observer"]["lon"], ALT = V["observer"]["alt"];
  sat::geo::Observer obs;
  obs.set(LAT, LON, ALT);
  printf("sizeof(elsetrec) %zu, SlElem %zu, SatRec %zu, Pass %zu\n", sizeof(sat::sgp4::elsetrec), sizeof(sat::net::SlElem),
         sizeof(sat::SatRec), sizeof(sat::Pass));

  // ============ VER-1: element parsing and propagation vs skyfield
  std::map<int32_t, sat::net::SgpSat> sgp;
  std::map<int32_t, sat::net::SlElem> sl;
  for (const char *grp : {"iss", "sat", "starlink"}) {
    std::string csv = slurp(V["csv"][grp].as<const char *>());
    sat::net::LineSplitter ls;
    int n = 0;
    ls.on_line = [&](char *line) {
      sat::net::Omm o;
      if (!sat::net::parse_omm(line, o)) return;
      n++;
      if (strcmp(grp, "starlink") == 0) { CHECK(sat::net::make_sl(o, sl[o.id]), "sl init"); }
      else { CHECK(sat::net::make_sgp(o, sgp[o.id]), "sgp4init %d", o.id); }
    };
    ls.feed(csv.data(), csv.size());
    ls.finish();
    printf("%-8s %d rows parsed\n", grp, n);
  }
  double sgp_max = 0, sl_max[8] = {0};
  for (JsonObject o : V["truth"].as<JsonArray>()) {
    const int32_t id = o["id"];
    const bool is_sl = strcmp(o["kind"], "starlink") == 0;
    int k = 0;
    for (JsonObject p : o["pts"].as<JsonArray>()) {
      const double t = T0 + p["dt"].as<double>();
      double x[3] = {0, 0, 0};
      if (is_sl) sat::net::sl_ecef(sl[id], t, x);
      else CHECK(sat::net::sgp_ecef(sgp[id], t, x), "sgp4 %d", id);
      const sat::geo::AzEl a = sat::net::azel_of(obs, x);
      if (p["el"].as<double>() > -5) {
        const double e = sat::geo::separation(a, {p["az"], p["el"]});
        if (is_sl) sl_max[k] = std::max(sl_max[k], e);
        else sgp_max = std::max(sgp_max, e);
      }
      k++;
    }
  }
  printf("SGP4 (bright sats + ISS) max error vs skyfield: %.4f deg\n", sgp_max);
  CHECK(sgp_max < 0.02, "sgp4 error %.3f", sgp_max);
  const int offs[8] = {0, 10, 30, 90, 600, 3600, 6 * 3600, 20 * 3600};
  for (int k = 0; k < 8; k++) printf("  Starlink J2 model at +%6ds: max %.3f deg\n", offs[k], sl_max[k]);
  CHECK(sl_max[7] < 1.0, "starlink model error %.3f", sl_max[7]);
  {  // fix + dead reckoning: fix at T0, predict T0+10 s, +30 s and +90 s
    double mx = 0;
    for (JsonObject o : V["truth"].as<JsonArray>()) {
      if (strcmp(o["kind"], "starlink") == 0) continue;
      auto &s = sgp[o["id"].as<int32_t>()];
      sat::SatRec r;
      if (!sat::net::sgp_rec(s, T0, r, obs)) continue;
      for (JsonObject p : o["pts"].as<JsonArray>()) {
        const double dt = p["dt"];
        if (dt > 90 || p["el"].as<double>() < 0) continue;
        const auto a = sat::geo::azel(obs, sat::geo::sat_ecef(r, T0 + dt));
        mx = std::max<double>(mx, sat::geo::separation(a, {p["az"], p["el"]}));
      }
    }
    printf("Dead reckoning up to 90 s past a fix: max %.3f deg\n", mx);
    CHECK(mx < 0.3, "dead reckoning %.3f", mx);
  }
  {  // timing
    auto t0 = std::chrono::steady_clock::now();
    double x[3] = {0, 0, 0};
    for (int i = 0; i < 10000; i++) sat::net::sgp_ecef(sgp[25544], T0 + i, x);
    auto t1 = std::chrono::steady_clock::now();
    for (int i = 0; i < 10000; i++) sat::net::sl_ecef(sl.begin()->second, T0 + i, x);
    auto t2 = std::chrono::steady_clock::now();
    auto t3 = std::chrono::steady_clock::now();
    for (int i = 0; i < 1000; i++) { sat::net::SgpSat tmp; sat::net::Omm o{}; o.n_revday = 15.06; o.ecc = 0.0002; o.incl = 53; o.epoch = T0; o.id = 1; o.bstar = 1e-4; sat::net::make_sgp(o, tmp); }
    printf("host: sgp4init %.2f us\n", std::chrono::duration<double, std::micro>(std::chrono::steady_clock::now() - t3).count() / 1000);
    printf("host: sgp4 %.2f us, starlink model %.2f us per call\n",
           std::chrono::duration<double, std::micro>(t1 - t0).count() / 10000,
           std::chrono::duration<double, std::micro>(t2 - t1).count() / 10000);
  }

  // ============ VER-2 pipeline on real LVGL
  lv_init();
  lv_display_t *disp = lv_display_create(480, 480);
  alignas(LV_DRAW_BUF_ALIGN) static uint16_t draw_buf[480 * 480 / 8];
  lv_display_set_buffers(disp, draw_buf, nullptr, sizeof(draw_buf), LV_DISPLAY_RENDER_MODE_PARTIAL);
  lv_display_set_flush_cb(disp, flush_cb);
  lv_obj_t *page1 = lv_obj_create(nullptr), *page2 = lv_obj_create(nullptr);
  for (auto *p : {page1, page2}) {
    lv_obj_set_style_bg_color(p, lv_color_hex(sat::PAGE_BG), 0);
    lv_obj_set_style_text_color(p, lv_color_hex(0xC9D3F2), 0);
    lv_obj_remove_flag(p, LV_OBJ_FLAG_SCROLLABLE);
  }
  const lv_font_t *f12 = &lv_font_montserrat_12, *f16 = &lv_font_montserrat_16;
  label(page1, 10, 4, "Sky Tracker", f16, 0xFF8A1F);
  sat::Widgets w;
  w.status = label(page1, 10, 27, "", f12, 0x7E8BB3);
  w.counts = label(page1, 0, 0, "", f12, 0x7E8BB3);
  lv_obj_align(w.counts, LV_ALIGN_TOP_RIGHT, -10, 31);
  w.clock = label(page1, 0, 0, "--:--", f16, 0xC9D3F2);
  lv_obj_align(w.clock, LV_ALIGN_TOP_RIGHT, -10, 1);
  w.sky = lv_obj_create(page1);
  lv_obj_set_pos(w.sky, 56, 62);
  lv_obj_set_size(w.sky, 368, 368);
  lv_obj_set_style_radius(w.sky, 184, 0);
  lv_obj_set_style_bg_color(w.sky, lv_color_hex(sat::SKY_BG), 0);
  lv_obj_set_style_border_width(w.sky, 0, 0);
  lv_obj_set_style_pad_all(w.sky, 0, 0);
  w.foot_iss = label(page1, 10, 432, "", f16, 0xC9D3F2);
  w.foot_pass = label(page1, 10, 454, "", f16, 0xFFD54A);
  // the list page as sky-tracker.yaml builds it (UI-10c): a title row with Close, and the list in a scrolling box under it
  label(page2, 8, 12, "List", f16, 0xFF8A1F);
  {
    lv_obj_t *cb = lv_button_create(page2);
    lv_obj_set_pos(cb, 376, 4);
    lv_obj_set_size(cb, 96, 36);
    lv_obj_set_style_bg_color(cb, lv_color_hex(0x1A2547), 0);
    lv_obj_set_style_shadow_width(cb, 0, 0);
    lv_obj_t *cl = lv_label_create(cb);
    lv_label_set_text(cl, "Close");
    lv_obj_set_style_text_font(cl, f16, 0);
    lv_obj_center(cl);
  }
  lv_obj_t *list_box = lv_obj_create(page2);
  lv_obj_remove_style_all(list_box);
  lv_obj_set_pos(list_box, 0, 44);
  lv_obj_set_size(list_box, 480, 436);
  lv_obj_set_style_pad_bottom(list_box, 8, 0);
  lv_obj_set_scroll_dir(list_box, LV_DIR_VER);
  w.list = lv_table_create(list_box);
  lv_obj_set_pos(w.list, 10, 0);
  lv_obj_set_style_text_font(w.list, f12, LV_PART_ITEMS);
  lv_obj_set_style_pad_hor(w.list, 4, LV_PART_ITEMS);  // UI-10e
  lv_obj_set_style_pad_ver(w.list, 5, LV_PART_ITEMS);
  lv_obj_set_style_bg_opa(w.list, LV_OPA_TRANSP, 0);
  lv_obj_set_style_bg_opa(w.list, LV_OPA_TRANSP, LV_PART_ITEMS);
  lv_obj_set_style_border_width(w.list, 0, 0);
  lv_obj_set_style_border_color(w.list, lv_color_hex(0x22305A), LV_PART_ITEMS);
  lv_obj_set_style_border_width(w.list, 1, LV_PART_ITEMS);
  lv_obj_set_style_border_side(w.list, LV_BORDER_SIDE_TOP, LV_PART_ITEMS);  // UI-10d
  w.label_font = f12;
  w.title_font = f16;
  // Montserrat has no plus-minus sign (the device's Roboto Mono fonts do): the stand-ins fall back to it
  static lv_font_t card14 = lv_font_montserrat_14, alert16 = lv_font_montserrat_16;
  card14.fallback = &pm14;
  alert16.fallback = &pm16;
  w.card_font = &card14;  // stands in for mono14
  w.card_title_font = f16;               // (no 18 pt Montserrat in the host LVGL)
  w.alert_font = &alert16;  // stands in for mono15
  w.card_icon_big = &mdi40;
  w.icon_font = &mdi14;
  w.card_icon_font = &mdi20;
  {  // almanac Moon picture, lower right (UI-20 / UI-36)
    static uint8_t mbuf[32 * 32 * 4];
    lv_obj_t *cv = lv_canvas_create(page1);
    lv_canvas_set_buffer(cv, mbuf, 32, 32, LV_COLOR_FORMAT_ARGB8888);
    lv_obj_set_pos(cv, 438, 360);
    w.moon_img = cv;
  }
  lv_screen_load(page1);

  // canned CelesTrak bodies
  host_http_bodies["CATNR=25544&FORMAT=csv"] = slurp(V["csv"]["iss"].as<const char *>());
  host_http_bodies["CATNR=48274&FORMAT=csv"] = slurp(HOST_DIR "/csv4_css.csv");  // UI-52
  host_http_bodies["GROUP=visual&FORMAT=csv"] = slurp(V["csv"]["sat"].as<const char *>());
  host_http_bodies["GROUP=starlink&FORMAT=csv"] = slurp(V["csv"]["starlink"].as<const char *>());
  host_http_bodies["GROUP=gps-ops&FORMAT=csv"] = slurp(HOST_DIR "/csv4_gps.csv");
  host_http_bodies["GROUP=galileo&FORMAT=csv"] = slurp(HOST_DIR "/csv4_gal.csv");
  host_http_bodies["GROUP=glo-ops&FORMAT=csv"] = slurp(HOST_DIR "/csv4_glo.csv");
  host_http_bodies["GROUP=beidou&FORMAT=csv"] = slurp(HOST_DIR "/csv4_bds.csv");
  host_http_bodies["GROUP=geo&FORMAT=csv"] = slurp(HOST_DIR "/csv4_geo.csv");
  host_http_bodies["satcat/records.php?GROUP=visual"] = "[{\"NORAD_CAT_ID\":694,\"OWNER\":\"US\"},{\"NORAD_CAT_ID\":40003,\"OWNER\":\"PRC\"}]";

  {  // UI-37: NOAA Kp in the current object form, 3 days back and 3 ahead, a Kp 5 peak ahead
    std::string js = "[";
    const int64_t t0 = ((int64_t) T0 / 10800) * 10800;
    for (int i = -24; i <= 24; i++) {
      const int64_t tt = t0 + i * 10800;
      time_t tv = (time_t) tt; struct tm g; gmtime_r(&tv, &g);
      char row[160];
      const float kp = i == 4 ? 5.33f : 2.0f + 0.33f * (i & 1);
      snprintf(row, sizeof(row), "%s{\"time_tag\":\"%04d-%02d-%02dT%02d:00:00\",\"kp\":%.2f,\"observed\":\"%s\",\"noaa_scale\":null}",
               i == -24 ? "" : ",", g.tm_year + 1900, g.tm_mon + 1, g.tm_mday, g.tm_hour, kp, i > 0 ? "predicted" : "observed");
      js += row;
    }
    js += "]";
    host_http_bodies["noaa-planetary-k-index-forecast.json"] = js;
  }
  sat::Config c;
  c.lat = LAT;
  c.lon = LON;
  c.alt_m = ALT;
  sat_host_now = T0;
  // REAL_SKY=1: the real sky now, from CelesTrak data cached by ./fetch_celestrak.py (no checks)
  const bool real_sky = getenv("REAL_SKY") != nullptr;
  // RENDER_REAL=1: the whole run (and its renders) on the cached CelesTrak lists; checks made
  // against the made-up test lists will fail, so this run is for the renders only (VER-3)
  const bool render_real = getenv("RENDER_REAL") != nullptr;
  if (real_sky || render_real) {
    const struct { const char *key, *file; } RS[] = {
        {"CATNR=25544&FORMAT=csv", "iss.csv"},         {"CATNR=48274&FORMAT=csv", "css.csv"},
        {"GROUP=visual&FORMAT=csv", "visual.csv"},     {"GROUP=starlink&FORMAT=csv", "starlink.csv"},
        {"GROUP=gps-ops&FORMAT=csv", "gps-ops.csv"},   {"GROUP=galileo&FORMAT=csv", "galileo.csv"},
        {"GROUP=glo-ops&FORMAT=csv", "glo-ops.csv"},   {"GROUP=beidou&FORMAT=csv", "beidou.csv"},
        {"GROUP=geo&FORMAT=csv", "geo.csv"},           {"satcat/records.php?GROUP=visual", "satcat_visual.json"}};
    for (const auto &r : RS) {
      const std::string body = slurp((std::string(HOST_DIR "/cache/celestrak/") + r.file).c_str());
      if (body.empty()) {
        printf("REAL_SKY: no cache/celestrak/%s - run ./fetch_celestrak.py first\n", r.file);
        return 1;
      }
      host_http_bodies[r.key] = body;
    }
    if (real_sky)
      sat_host_now = (double) time(nullptr);
  }
  sat::setup(c, w);
  sat::tick();  // queues the element download
  run_jobs();   // downloads, computes passes
  if (real_sky) {
    for (int k = 0; k < 4; k++) { sat_host_now += 2; sat::tick(); run_jobs(); }
    sat::tick();
    lv_obj_invalidate(lv_screen_active());
    lv_refr_now(disp);
    save_ppm(OUT_DIR "/real_sky.ppm");
    printf("REAL_SKY: ISS %d, %zu satellites, %zu Starlink -> " OUT_DIR "/real_sky.ppm\n", (int) sat::net::have_iss,
           sat::net::sats.size(), sat::net::starlink.size());
    return 0;
  }
  CHECK(sat::net::have_iss && sat::net::sats.size() == 60 && sat::net::starlink.size() == 600, "elements %d/%zu/%zu",
        sat::net::have_iss, sat::net::sats.size(), sat::net::starlink.size());
  for (int k = 0; k < 3; k++) { sat_host_now += 2; sat::tick(); run_jobs(); }
  sat_host_now += 2; sat::tick();
  int bound = 0, bound_sl = 0;
  for (auto &m : sat::ui.sats) bound += m.id >= 0;
  for (auto &m : sat::ui.starlink) bound_sl += m.id >= 0;
  printf("Markers bound: %d satellites (%d overhead), %d Starlink (%d in cone of %d overhead), ISS %s\n", bound,
         sat::live.sat_total, bound_sl, sat::ui.starlink_in_cone, sat::live.starlink_total, sat::ui.iss.id >= 0 ? "yes" : "no");
  CHECK(bound > 0 && sat::ui.iss.id == 25544, "nothing bound");
  // markers where skyfield says they are (T0 + elapsed)
  {
    double mx = 0;
    const double t = sat_host_now;
    for (auto &m : sat::ui.sats) {
      if (m.id < 0 || !m.up || !sgp.count(m.id)) continue;  // GNSS markers have no skyfield vector
      auto a = sat::geo::azel(obs, sat::geo::sat_ecef(m.rec, t));
      auto &s = sgp[m.id];
      double x[3] = {0, 0, 0};
      sat::net::sgp_ecef(s, t, x);
      mx = std::max<double>(mx, sat::geo::separation(a, sat::net::azel_of(obs, x)));
    }
    printf("Drawn satellites vs direct SGP4 at draw time: max %.3f deg\n", mx);
    CHECK(mx < 0.1, "marker error %.3f", mx);
  }
  // passes vs skyfield
  {
    JsonArray P = V["passes"];
    CHECK(sat::live.passes.size() >= 2, "passes %zu", sat::live.passes.size());
    double worst = 0;
    for (size_t i = 0; i < sat::live.passes.size() && i < P.size(); i++) {
      const auto &p = sat::live.passes[i];
      worst = std::max({worst, fabs(p.start - P[i]["rise"].as<double>()), fabs(p.end - P[i]["set"].as<double>()),
                        fabs(p.max - P[i]["max"].as<double>())});
      printf("Pass %zu: rise %+.0f s  max %+.0f s (%.1f° vs %.1f°)  set %+.0f s  %s  %s->%s->%s\n", i,
             p.start - P[i]["rise"].as<double>(), p.max - P[i]["max"].as<double>(), p.max_el,
             P[i]["max_el"].as<double>(), p.end - P[i]["set"].as<double>(), p.visible ? "visible" : "not visible",
             p.start_dir, p.max_dir, p.end_dir);
    }
    CHECK(worst < 20, "pass timing off by %.0f s", worst);
  }
  char st[200];
  sat::status_text(sat_host_now, st, sizeof(st));
  printf("Status: %s\n", st);
  CHECK(strstr(st, "Orbital data updated") != nullptr, "status '%s'", st);

  // ---- UI-28 orbit classes / UI-29 debris
  {
    using namespace sat::net;
    using namespace sat;
    auto cls_of = [](const char *name, double n, double e) {
      Omm o{};
      snprintf(o.name, sizeof(o.name), "%s", name);
      o.epoch = sat_host_now; o.n_revday = n; o.ecc = e; o.incl = 50; o.id = 99999;
      SgpSat s;
      make_sgp(o, s);
      return std::make_pair((int) s.cls, s.debris);
    };
    auto t4b = cls_of("TITAN 4B R/B", 15.10646547, 0.00407311);
    auto mol = cls_of("MOLNIYA 1-93", 2.006, 0.72);
    auto geo = cls_of("INTELSAT 21", 1.00272, 0.0002);
    auto gps = cls_of("GPS BIIF-5 (PRN 30)", 2.0056, 0.005);
    auto deb = cls_of("COSMOS 2251 DEB", 14.3, 0.002);
    CHECK(t4b.first == C_CLS_LEO && t4b.second, "Titan 4B R/B: class %d debris %d", t4b.first, t4b.second);
    CHECK(mol.first == C_CLS_HEO && !mol.second, "Molniya class %d", mol.first);
    CHECK(geo.first == C_CLS_GEO, "GEO class %d", geo.first);
    CHECK(gps.first == C_CLS_MEO, "GPS class %d", gps.first);
    CHECK(deb.second, "DEB not flagged");
    CHECK(meo_sats.size() == 37, "GNSS list %zu", meo_sats.size());
    int tags[4] = {0, 0, 0, 0};
    for (auto &s : meo_sats) tags[0] += s.tag == 'G', tags[1] += s.tag == 'E', tags[2] += s.tag == 'R', tags[3] += s.tag == 'C';
    CHECK(tags[0] == 12 && tags[1] == 9 && tags[2] == 8 && tags[3] == 8, "tags G%d E%d R%d C%d", tags[0], tags[1], tags[2], tags[3]);
    int meo_rec = 0, sq = 0;
    for (auto &r : sat::live.sats) meo_rec += r.cls == C_CLS_MEO;
    for (auto &m : sat::ui.sats) sq += m.id >= 0 && m.style == sat::MS_SQUARE;
    printf("MEO records above: %d, square markers: %d\n", meo_rec, sq);
    CHECK(meo_rec > 0 && sq > 0, "no MEO markers");
    CHECK(geo_sats.empty() && sat::live.geo.empty(), "GEO downloaded while off");
    // GEO on
    sat::set_layers(true, true, true, true);
    sat_host_now += 2; sat::tick(); run_jobs(); sat_host_now += 2; sat::tick(); run_jobs(); sat::tick();
    printf("GEO: %zu listed, %zu above, %zu dots\n", geo_sats.size(), sat::live.geo.size(), sat::ui.geo_pts.size());
    CHECK(geo_sats.size() == 40 && !sat::ui.geo_pts.empty(), "GEO pipeline %zu/%zu", geo_sats.size(), sat::ui.geo_pts.size());
    // tap a GEO dot far from other markers -> card says GEO
    const auto &gp = sat::ui.geo_pts[0];
    sat::select_object(sat::K_GEO, sat::live.geo[gp.idx].id);
    const char *body = lv_label_get_text(sat::ui.card_body);
    CHECK(strstr(body, "Orbit GEO") != nullptr, "GEO card: %s", body);
    CHECK(strstr(body, " km") != nullptr && strstr(body, "km/s") != nullptr, "km card: %s", body);
    sat::set_miles(true);
    body = lv_label_get_text(sat::ui.card_body);
    { float h = 0; const char *hp = strstr(body, "Height ");
      CHECK(hp && sscanf(hp, "Height %f mi", &h) == 1 && h > 21000 && h < 23000 && strstr(body, "mi/s") && !strstr(body, " km"),
            "miles card: %s", body); }
    const char *hcell = lv_table_get_cell_value(sat::ui.w.list, 1, 6);
    CHECK(strstr(hcell, " mi") != nullptr, "miles list: %s", hcell);
    sat::set_miles(false);
    CHECK(strstr(lv_table_get_cell_value(sat::ui.w.list, 1, 6), " km") != nullptr, "back to km");
    sat::deselect();
    // MEO off: no MEO records next round
    sat::set_layers(true, true, false, true);
    for (int k = 0; k < 6; k++) { sat_host_now += 2; sat::tick(); run_jobs(); }
    int meo_left = 0;
    for (auto &r : sat::live.sats) meo_left += r.cls == C_CLS_MEO;
    CHECK(meo_left == 0, "MEO still listed: %d", meo_left);
    sat::set_layers(true, true, true, false);
    for (int k = 0; k < 3; k++) { sat_host_now += 2; sat::tick(); run_jobs(); }
    CHECK(sat::ui.geo_pts.empty(), "GEO dots after off: %zu", sat::ui.geo_pts.size());
    // list has the class column
    CHECK(!strcmp(lv_table_get_cell_value(sat::ui.w.list, 0, 3), "CL"), "list header");
    CHECK(!strcmp(lv_table_get_cell_value(sat::ui.w.list, 1, 0), sat::ICON_ISS), "list ISS icon");
    CHECK(!strcmp(lv_table_get_cell_value(sat::ui.w.list, 2, 0), sat::ICON_SUN), "list Sun icon");
    // UI-35: a debris object (R/B) is drawn as a trash can when the switch is on
    {
      int k = -1;
      for (size_t i = 0; i < sat::net::sats.size() && k < 0; i++)
        if (sat::net::sats[i].cls == sat::C_CLS_LEO)
          for (auto &m : sat::ui.sats)
            if (m.id == sat::net::sats[i].id && m.up) { k = (int) i; break; }
      { int leo = 0, up = 0; for (auto &r : sat::live.sats) leo += r.cls == sat::C_CLS_LEO; for (auto &m : sat::ui.sats) up += m.id >= 0 && m.up;
        printf("debris test setup: live %zu (LEO %d), markers up %d, net sats %zu, sats_on %d\n", sat::live.sats.size(), leo, up, sat::net::sats.size(), sat::ui.sats_on); }
      CHECK(k >= 0, "no LEO satellite up to turn into debris");
      if (k >= 0) {
        auto &ss = sat::net::sats[k];
        const bool was = ss.debris;
        ss.debris = true;
        sat::set_debris(false); for (int n = 0; n < 3; n++) { sat_host_now += 2; sat::tick(); run_jobs(); }
        sat::set_debris(true);  for (int n = 0; n < 3; n++) { sat_host_now += 2; sat::tick(); run_jobs(); }
        sat::Marker *mk = nullptr;
        for (auto &m : sat::ui.sats) if (m.id == ss.id) mk = &m;
        int rec = 0; for (auto &r : sat::live.sats) rec += r.id == ss.id && r.debris;
        printf("debris test: id %d rec %d marker %s style %d label '%s' hidden %d dot hidden %d\n", (int) ss.id, rec,
               mk ? "yes" : "no", mk ? mk->style : -1, mk ? lv_label_get_text(mk->label) : "",
               mk ? lv_obj_has_flag(mk->label, LV_OBJ_FLAG_HIDDEN) : -1, mk ? lv_obj_has_flag(mk->dot, LV_OBJ_FLAG_HIDDEN) : -1);
        CHECK(rec == 1 && mk && mk->style == sat::MS_DEBRIS && !lv_obj_has_flag(mk->label, LV_OBJ_FLAG_HIDDEN) &&
              !strcmp(lv_label_get_text(mk->label), "\xF3\xB0\xA9\xB9"), "debris not drawn");
        // the reported case: LEO off, Debris on -> the debris still shows, other LEO do not
        sat::set_layers(false, false, true, false);
        for (int n = 0; n < 3; n++) { sat_host_now += 2; sat::tick(); run_jobs(); }
        int deb = 0, leo_payload = 0;
        for (auto &r : sat::live.sats) { deb += r.debris; leo_payload += !r.debris && r.cls == sat::C_CLS_LEO; }
        sat::Marker *mk2 = nullptr;
        for (auto &m : sat::ui.sats) if (m.id == ss.id) mk2 = &m;
        printf("LEO off + debris on: %d debris, %d LEO payloads, marker %s\n", deb, leo_payload, mk2 ? "yes" : "no");
        CHECK(deb == 1 && leo_payload == 0 && mk2 && !lv_obj_has_flag(mk2->label, LV_OBJ_FLAG_HIDDEN), "debris with LEO off");
        sat::set_layers(true, true, true, false);
        for (int n = 0; n < 3; n++) { sat_host_now += 2; sat::tick(); run_jobs(); }
        ss.debris = was;
      }
    }
  }

  // run 60 s with trails on
  for (int k = 0; k < 30; k++) { sat_host_now += 2; sat::tick(); run_jobs(); lv_timer_handler(); }
  int trails = 0;
  for (auto &m : sat::ui.sats) trails += m.tr_area.x2 >= m.tr_area.x1;
  printf("Trails drawn: %d\n", trails);
  CHECK(trails > 0, "no trails");

  // tap the ISS (or the highest satellite if the ISS is down)
  {
    sat::Marker *target = sat::ui.iss.up ? &sat::ui.iss : nullptr;
    int kind = sat::K_ISS;
    if (!target)
      for (auto &m : sat::ui.sats) if (m.id >= 0 && m.up && (!target || m.el > target->el)) { target = &m; kind = sat::K_SAT; }
    CHECK(target != nullptr, "nothing to tap");
    if (target) {
      sat::select_object(kind, target->id);
      CHECK(!lv_obj_has_flag(sat::ui.card, LV_OBJ_FLAG_HIDDEN), "card hidden");
      printf("Card: %s\n%s\n", lv_label_get_text(sat::ui.card_title), lv_label_get_text(sat::ui.card_body));
    }
    // force an ISS selection for the arc even when it is below the horizon
    sat::ui.sel_kind = sat::K_ISS;
    sat::arc_update(sat_host_now);
    printf("ISS pass arc points: %zu\n", sat::ui.arc.size());
    CHECK(sat::ui.arc.size() >= 2, "no pass arc");
    if (!sat::ui.iss.up) sat::ui.sel_kind = kind;
  }
  sat::set_layers(true, true, true, true);  // render with every class on
  for (int k = 0; k < 3; k++) { sat_host_now += 2; sat::tick(); run_jobs(); }
  sat::tick();
  lv_obj_invalidate(lv_screen_active());
  lv_refr_now(disp);
  save_ppm(OUT_DIR "/renders/r4_map.ppm");
  CHECK(!strcmp(lv_label_get_text(sat::ui.card_icon), "\xF3\xB0\x91\xB1"), "card icon (satellite-variant)");
  for (auto &m : sat::ui.sats)
    if (m.id >= 0 && m.up && m.rec.cls == sat::C_CLS_LEO) {
      m.rec.debris = true;  // pretend: render a debris card
      sat::select_object(sat::K_SAT, m.id);
      CHECK(!strcmp(lv_label_get_text(sat::ui.card_icon), "\xF3\xB0\xA9\xB9"), "debris card icon");
      lv_refr_now(disp);
      save_ppm(OUT_DIR "/renders/r4_debris.ppm");
      break;
    }
  sat::deselect();
  sat::draw_list(sat_host_now);
  lv_screen_load(page2);
  lv_refr_now(disp);
  save_ppm(OUT_DIR "/renders/r4_list.ppm");
  {  // UI-10: a tap on a list row opens that object's card; the header and "+ N more" do not
    lv_area_t la;
    lv_obj_get_coords(sat::ui.w.list, &la);
    const int n = (int) sat::ui.row_sel_kind.size(), total = la.y2 - la.y1 + 1;
    lv_obj_t *const box = lv_obj_get_parent(sat::ui.w.list);  // the scrolling box: a row is only under a finger once scrolled into it
    auto row_y = [&](int r) {
      const int mid = (int) ((r + 0.5) * total / n);
      lv_obj_scroll_to_y(box, std::max(0, mid - 200), LV_ANIM_OFF);
      lv_obj_update_layout(box);
      lv_area_t a;
      lv_obj_get_coords(sat::ui.w.list, &a);
      return a.y1 + mid;
    };
    CHECK(n > 5 && n == (int) sat::ui.row_kind.size(), "list row map (%d rows)", n);
    CHECK(!sat::list_pick(row_y(0)), "header row opens nothing");
    int tested = 0, scratch = 0;
    for (int r = 1; r < n; r++) {
      const int k = sat::ui.row_sel_kind[r];
      if (k < 0 || k == sat::K_INFO)
        continue;
      const bool in_pool = (k == sat::K_SAT && sat::ui.sat_slot.count(sat::ui.row_sel_id[r])) ||
                           (k == sat::K_STARLINK && sat::ui.starlink_slot.count(sat::ui.row_sel_id[r]));
      const bool pooled_kind = k == sat::K_SAT || k == sat::K_STARLINK;
      if (pooled_kind && in_pool && tested > 12)
        continue;
      CHECK(sat::list_pick(row_y(r)), "row %d is a pick", r);
      sat::list_open();
      CHECK(sat::card_open() && sat::ui.sel_kind == k && sat::ui.sel_id == sat::ui.row_sel_id[r],
            "row %d (kind %d) opens its card (sel %d)", r, k, sat::ui.sel_kind);
      if (pooled_kind && !in_pool)
        scratch++;
      sat::deselect();
      tested++;
      if (tested > 40)
        break;
    }
    printf("list rows opened: %d (%d satellites without a map marker)\n", tested, scratch);
    for (int r = 1; r < n && scratch == 0; r++) {  // a satellite the map has no marker for: the card comes from its record
      if (sat::ui.row_sel_kind[r] != sat::K_SAT)
        continue;
      const int32_t id = sat::ui.row_sel_id[r];
      auto it = sat::ui.sat_slot.find(id);
      if (it == sat::ui.sat_slot.end())
        continue;
      const auto saved = *it;
      sat::ui.sat_slot.erase(it);
      CHECK(sat::list_pick(row_y(r)), "unmarked row is a pick");
      sat::list_open();
      CHECK(sat::card_open() && sat::ui.sel_kind == sat::K_SAT && sat::ui.sel_id == id, "satellite without a marker opens its card");
      sat::deselect();
      sat::ui.sat_slot.insert(saved);
      scratch++;
      printf("unmarked satellite %d opened its card\n", id);
    }
    for (int r = 1; r < n; r++)  // a launch row opens the launch's details card
      if (sat::ui.row_sel_kind[r] == sat::K_INFO) {
        CHECK(sat::list_pick(row_y(r)), "launch row is a pick");
        sat::list_open();
        CHECK(sat::card_open() && sat::ui.sel_kind == sat::K_INFO && sat::info_alert.info == sat::AI_LAUNCH, "launch row opens its card");
        sat::deselect();
        printf("launch row opened\n");
        break;
      }
    {  // UI-94: a Starship launch whose booster / ship the tower is to catch says so on its card
      JsonDocument d;
      deserializeJson(d, R"({"rocket":{"launcher_stage":[{"landing":{"type":{"name":"Return to Launch Site"}}}],
                              "spacecraft_stage":[{"landing":{"type":{"name":"Return to Launch Site"}}}]}})");
      CHECK(sat::net::tower_bits(d["rocket"]) == 3, "booster and ship catch read");
      deserializeJson(d, R"({"rocket":{"launcher_stage":[{"landing":{"type":{"name":"Return to Launch Site"}}}],
                              "spacecraft_stage":[{"landing":{"type":{"name":"Ocean"}}}]}})");
      CHECK(sat::net::tower_bits(d["rocket"]) == 1, "booster-only catch read, ocean ship ignored");
      deserializeJson(d, R"({"rocket":{"launcher_stage":[{"landing":{"type":{"name":"Ocean"}}}]}})");
      CHECK(sat::net::tower_bits(d["rocket"]) == 0, "no catch read");
      {
        const bool pushed = sat::live.launches.empty();  // (the list has no launches yet at this point of the run)
        if (pushed) sat::live.launches.push_back(sat::net::LaunchRec{});
        auto &l = sat::live.launches[0];
        const auto saved = l;
        snprintf(l.rocket, sizeof(l.rocket), "Starship");
        l.net = sat::clock_now() + 3600;
        const char *want[4] = {nullptr, nullptr, "Tower catch planned for the upper stage", "Tower catch planned for the upper stage"};  // (bit 1: the booster, not shown)
        for (int k = 0; k < 4; k++) {
          l.tower = (uint8_t) k;
          sat::Alert a{};
          a.info = sat::AI_LAUNCH;
          a.idx = 0;
          sat::info_alert = a;
          sat::select_object(sat::K_INFO, 0);
          sat::info_card_update(sat::clock_now());
          const char *body = lv_label_get_text(sat::ui.card_body);
          CHECK(want[k] ? strstr(body, want[k]) != nullptr : strstr(body, "Tower catch") == nullptr, "launch card tower line %d: %s", k, body);
          sat::deselect();
        }
        l = saved;
        if (pushed) sat::live.launches.clear();
      }
    }
    CHECK(tested > 5, "list rows tested (%d)", tested);
    {  // UI-10d: a cell that changes redraws only its own area; the row lines MUST survive that (LVGL draws a
       // BOTTOM border one pixel below the cell, outside the area it invalidates: the line under the row above
       // lost a cell's width of itself each time, "horizontal lines partially missing randomly")
      lv_obj_scroll_to_y(box, 0, LV_ANIM_OFF);
      lv_obj_update_layout(box);
      lv_screen_load(page2);
      lv_obj_invalidate(lv_screen_active());
      lv_refr_now(disp);
      lv_area_t ta;
      lv_obj_get_coords(sat::ui.w.list, &ta);
      const int rowh = (ta.y2 - ta.y1 + 1) / n;
      auto line_px = [&](int x, int y) {  // is a row line (the 0x22305A) drawn at x, y
        const uint16_t c = (uint16_t) ((fb[y * 480 + x] >> 8) | (fb[y * 480 + x] << 8));  // the display's own pixels, as save_ppm
        const int r = (c >> 11) << 3, g = ((c >> 5) & 63) << 2, b = (c & 31) << 3;
        return std::abs(r - 0x22) < 16 && std::abs(g - 0x30) < 16 && std::abs(b - 0x5A) < 24;
      };
      // a x inside the EL column (6th of 7; 300 .. 360 without the icon font): 10 + 0/26 + 134 + 42 + 36 + 78
      int line_y = -1;  // the line between the header and the first row: whichever of the two rows' edges carries it
      (void) rowh;  // (rows can wrap in the host's wider font: the header's line is the first one below its text)
      for (int y = ta.y1 + 8; y < ta.y1 + 60 && line_y < 0; y++)
        if (line_px(330, y))
          line_y = y;
      CHECK(line_y >= 0, "the line under the header is drawn before a cell changes");
      char cur[24];
      snprintf(cur, sizeof(cur), "%s", lv_table_get_cell_value(sat::ui.w.list, 1, 5));
      for (int k = 0; k < 3; k++) {  // the first row's EL cell changes, as it does every few seconds
        lv_table_set_cell_value(sat::ui.w.list, 1, 5, k % 2 ? "-12.3\xC2\xB0" : "7.7\xC2\xB0");
        lv_refr_now(disp);
      }
      CHECK(line_y >= 0 && line_px(330, line_y) && line_px(315, line_y) && line_px(355, line_y),
            "the line under the header survives a change of the cell below it (y %d)", line_y);
      lv_table_set_cell_value(sat::ui.w.list, 1, 5, cur);
      lv_refr_now(disp);
    }
    {  // UI-10c: a tap on the title row or Close is not a row, whatever is scrolled under it
      lv_obj_scroll_to_y(box, 300, LV_ANIM_OFF);
      lv_obj_update_layout(box);
      CHECK(!sat::list_pick(10) && !sat::list_pick(43), "taps above the scrolling box are not rows");
      lv_obj_scroll_to_y(box, 0, LV_ANIM_OFF);
    }
    {  // UI-10b: named stars and constellations above the horizon, each opening its card
      int stars = 0, consts = 0;
      for (int r = 1; r < n; r++) {
        const int k = sat::ui.row_sel_kind[r];
        if (k != sat::K_STAR && k != sat::K_CONST)
          continue;
        (k == sat::K_STAR ? stars : consts)++;
        if ((k == sat::K_STAR ? stars : consts) > 1)
          continue;
        CHECK(sat::list_pick(row_y(r)), "star/constellation row is a pick");
        sat::list_open();
        CHECK(sat::card_open() && sat::ui.sel_kind == k && sat::ui.sel_id == sat::ui.row_sel_id[r], "row %d opens its %s card", r,
              k == sat::K_STAR ? "star" : "constellation");
        sat::deselect();
      }
      {  // UI-46b / UI-50b: the object a card is for is lit on the map: a constellation's figure, a ring round a star
        lv_screen_load(page1);
        auto lit = [&]() {  // pixels of the figure's highlight colour (0xFFC857) or the ring's white, on the sky disc
          lv_obj_invalidate(lv_screen_active());
          lv_refr_now(disp);
          int fig = 0;
          for (int y = 62; y < 430; y++)
            for (int x = 56; x < 424; x++) {
              const uint16_t c = (uint16_t) ((fb[y * 480 + x] >> 8) | (fb[y * 480 + x] << 8));
              const int r = (c >> 11) << 3, g = ((c >> 5) & 63) << 2, b = (c & 31) << 3;
              if (std::abs(r - 0xFF) < 12 && std::abs(g - 0xC8) < 14 && std::abs(b - 0x57) < 20)
                fig++;
            }
          return fig;
        };
        int ci = -1, si = -1;
        for (int r = 1; r < n; r++) {
          if (ci < 0 && sat::ui.row_sel_kind[r] == sat::K_CONST && sat::ui.row_sel_id[r] == 1 + 0) ci = sat::ui.row_sel_id[r];
          if (si < 0 && sat::ui.row_sel_kind[r] == sat::K_STAR) si = sat::ui.row_sel_id[r];
        }
        for (int r = 1; r < n && ci < 0; r++)  // any constellation with a figure
          if (sat::ui.row_sel_kind[r] == sat::K_CONST) ci = sat::ui.row_sel_id[r];
        const int base = lit();
        sat::select_object(sat::K_CONST, ci);
        const int with = lit();
        printf("constellation %d highlight: %d px lit (was %d)\n", ci, with, base);
        {  // a render of a big figure (Cygnus, if it is up): the figure lit, its card open
          int cyg = -1;
          for (int q = 0; q < sat::sky::N_NAMES; q++)
            if (!strcmp(sat::sky::NAMES[q].text, "Cygnus")) cyg = q;
          if (cyg >= 0) {
            sat::select_object(sat::K_CONST, cyg);
            lit();
            save_ppm(OUT_DIR "/renders/r25_const_lit.ppm");
            sat::select_object(sat::K_CONST, ci);
          }
        }
        CHECK(with > base + 40, "the selected constellation's figure is lit (%d px, was %d)", with, base);
        sat::deselect();
        CHECK(lit() <= base + 2, "and goes back when its card closes");
        {  // UI-46c: a touch on a constellation's line finds its constellation; far from every line finds none
          int found = 0, checked = 0, wrong = 0;
          for (const auto &g : sat::ui.star_segs) {
            const int mx = (g.x0 + g.x1) / 2, my = (g.y0 + g.y1) / 2;
            const int who = sat::const_at(mx + 2, my + 2);
            checked++;
            if (who >= 0) found++;
            if (who < 0) wrong++;
          }
          printf("figure touches: %d of %d lines found a constellation\n", found, checked);
          CHECK(checked > 20 && wrong == 0, "every line of a figure answers a touch (%d of %d)", found, checked);
          CHECK(sat::const_at(-100, -100) == -1, "a touch far from every figure finds none");
          // the lines of Cygnus answer with Cygnus
          int cy = -1;
          for (int q = 0; q < sat::sky::N_NAMES; q++)
            if (!strcmp(sat::sky::NAMES[q].text, "Cygnus")) cy = q;
          int lo = 0;
          for (int j = 0; j < cy; j++) lo += sat::sky::CFIG[sat::sky::CFIG_OFF[j]];
          const int hi = lo + sat::sky::CFIG[sat::sky::CFIG_OFF[cy]];
          int ok = 0, tot = 0;
          for (const auto &g : sat::ui.star_segs)
            if (g.poly >= lo && g.poly < hi) {
              tot++;
              ok += sat::const_at((g.x0 + g.x1) / 2, (g.y0 + g.y1) / 2) == cy;
            }
          CHECK(tot > 0 && ok == tot, "touching Cygnus's lines finds Cygnus (%d of %d)", ok, tot);
        }
        sat::select_object(sat::K_STAR, si);
        CHECK(!lv_obj_has_flag(sat::ui.sel_ring, LV_OBJ_FLAG_HIDDEN), "a star's card rings the star");
        lit();
        save_ppm(OUT_DIR "/renders/r25_star_ring.ppm");
        sat::deselect();
        lv_screen_load(page2);
      }
      printf("list: %d stars, %d constellations\n", stars, consts);
      CHECK(stars > 0 && consts > 0 && sat::ui.stars_shown, "stars and constellations are on the list (%d, %d)", stars, consts);
    }
  }
  lv_screen_load(page1);
  {  // UI-6a: a new Moon (Oct 10 2026, 4 degrees from the Sun) is drawn under the Sun's halo, a far one over it
    const double keep = sat_host_now;
    lv_screen_load(page1);
    sat_host_now = 1791655200.0;  // 2026-10-10 18:00 UTC: 10:00 in Wasilla, Sun up, the Moon beside it
    sat::draw_sun_moon(sat_host_now, sat_host_now);
    printf("new moon: sun shown %d moon shown %d over %d, sun el %.1f moon el %.1f\n", sat::ui.sun_shown, sat::ui.moon_shown,
           sat::ui.sun_over, sat::ui.sm.sun.el, sat::ui.sm.moon.el);
    CHECK(sat::ui.sun_shown && sat::ui.moon_shown && sat::ui.sun_over &&
              lv_obj_get_index(sat::ui.sun) > lv_obj_get_index(sat::ui.moon),
          "the Sun is drawn over a new Moon");
    sat_host_now = 1792000800.0;  // four days on: far from the Sun
    sat::draw_sun_moon(sat_host_now, sat_host_now);
    CHECK(!sat::ui.sun_over && lv_obj_get_index(sat::ui.sun) < lv_obj_get_index(sat::ui.moon), "the Moon is over the Sun again once apart");
    sat_host_now = keep;
    sat::draw_sun_moon(sat_host_now, sat_host_now);
  }

  // error: CelesTrak refuses; the old data stays and the status says so
  {
    sat::net::sats_loaded = sat::net::iss_loaded = sat::net::starlink_loaded = sat_host_now - 13 * 3600;
    const std::string iss_body = host_http_bodies["CATNR=25544&FORMAT=csv"];
    host_http_bodies["CATNR=25544&FORMAT=csv"] = "HTTP403";
    sat::ui.next_elem = 0;
    sat_host_now += 2; sat::tick(); run_jobs();
    sat_host_now += 2; sat::tick();
    sat::status_text(sat_host_now, st, sizeof(st));
    printf("Status after 403: %s\n", st);
    CHECK(strstr(st, "403") && strstr(st, "retrying in 1h 59m"), "status '%s'", st);
    CHECK(sat::net::have_iss && !sat::net::sats.empty(), "old data dropped");
    lv_obj_invalidate(lv_screen_active());
    lv_refr_now(disp);
    save_ppm(OUT_DIR "/renders/r4_error.ppm");
    if (render_real) {  // VER-3: the later renders show CelesTrak answering again, no error line
      host_http_bodies["CATNR=25544&FORMAT=csv"] = iss_body;
      sat::net::status.error[0] = 0;
      sat::net::status.next_try = 0;
      sat::live.status.error[0] = 0;
      sat::live.status.loaded = sat_host_now;
    }
  }
  // offline: no downloads, positions continue
  {
    sat::host_net_up = false;
    host_last_url.clear();
    sat::ui.next_elem = 0;
    sat::net::status.next_try = 0;
    for (int k = 0; k < 30; k++) { sat_host_now += 2; sat::tick(); run_jobs(); }
    CHECK(host_last_url.empty(), "download while offline: %s", host_last_url.c_str());
    CHECK(sat::ui.iss.id >= 0, "positions stopped offline");
    sat::host_net_up = true;
  }
  // toggles
  sat::set_trails(false);
  int left = 0;
  for (auto &m : sat::ui.sats) left += m.tr_area.x2 >= m.tr_area.x1;
  CHECK(left == 0, "trails left after switch-off: %d", left);
  // UI-40..45: planets, alerts, alignments, Starlink train, horizon dimming, night mode
  {
    sat::night_install();
    sat::host_tz_s = -8 * 3600;  // AKDT for the renders
    const auto saved_status = sat::live.status;
    const double t0 = sat_host_now;
    double best_t = t0;
    int best_n = -1;
    for (int k = 0; k < 96; k++) {  // the next 24 h: the moment with the most planets in view
      const double tt = t0 + k * 900.0;
      sat::ui.sm = sat::astro::compute(tt, sat::config().lat, sat::config().lon, 0);
      sat::update_planets(tt, true);
      int n = 0;
      for (int p = 0; p < sat::planets::N_PLANETS; p++) n += sat::ui.planet_visible[p] ? 2 : sat::ui.planet_shown[p];
      if (k % 8 == 0) printf("scan %.0f sun %.1f sat el %.1f shown %d on %d\n", tt, sat::ui.sm.sun.el, sat::ui.planet_azel[4].el, sat::ui.planet_shown[4], sat::ui.planets_on);
      if (n > best_n) { best_n = n; best_t = tt; }
    }
    sat_host_now = best_t;
    sat::ui.planet_next = 0;
    for (int k = 0; k < 3; k++) { sat::tick(); run_jobs(); sat_host_now += 1; }
    sat::align_scan = sat::AlignScan{};
    for (int k = 0; k <= sat::ALIGN_DAYS; k++) sat::align_step(sat_host_now);
    sat::astro_collect();
    printf("planets at %.0f:", sat_host_now);
    for (int p = 0; p < sat::planets::N_PLANETS; p++)
      printf(" %s el %.0f mag %.1f%s", sat::planets::name(p), sat::ui.planet_azel[p].el, sat::ui.planet_mag[p], sat::ui.planet_visible[p] ? "*" : "");
    printf("\nconj %d %s-%s %.2f at %.0f; parade %d n=%d at %.0f\n", sat::conj_ev.valid, sat::conj_ev.valid ? sat::planets::name(sat::conj_ev.a) : "",
           sat::conj_ev.valid ? sat::planets::name(sat::conj_ev.b) : "", sat::conj_ev.sep, sat::conj_ev.t, sat::parade_ev.valid, sat::parade_ev.count, sat::parade_ev.t);
    CHECK(sat::parade_ev.valid && sat::parade_ev.count >= 4, "no planet parade found in 60 days");
    CHECK(sat::parade_ev.valid && __builtin_popcount(sat::parade_ev.mask) == sat::parade_ev.count, "parade names match its count");
    CHECK(sat::conj_ev.valid && sat::conj_ev.a == sat::planets::MARS && sat::conj_ev.b == sat::planets::JUPITER && sat::conj_ev.sep < 1.5f,
          "Mars-Jupiter conjunction not found");
    // a synthetic Starlink train behind the highest Starlink in view
    sat::Marker *hi = nullptr;
    for (auto &m : sat::ui.starlink) if (m.id >= 0 && m.up && m.el > 15 && (!hi || m.el > hi->el)) hi = &m;
    CHECK(hi != nullptr, "no Starlink high enough for the train");
    if (hi) {
      sat::net::SlElem base{};
      for (auto &e : sat::net::starlink) if (e.id == hi->id) base = e;
      for (int k = 1; k <= 8; k++) {
        sat::net::SlElem e = base;
        e.id = 900000 + k;
        e.num = 9000 + k;
        e.launch = 26150;
        e.m0 -= k * 0.009;
        sat::net::starlink.push_back(e);
      }
      for (auto &e : sat::net::starlink) if (e.id == hi->id) e.launch = 26150;
      { int nn = 0; for (auto &e : sat::net::starlink) nn += e.launch == 26150; printf("net cars %d of %zu\n", nn, sat::net::starlink.size()); }
      sat::net::do_starlink(); sat::tick();
      int tagged = 0, pub = 0;
      for (auto &m : sat::ui.starlink) tagged += m.id >= 0 && m.rec.launch == 26150;
      for (auto &r : sat::live.starlink) pub += r.launch == 26150;
      printf("train cars: published %d, bound %d (base el %.0f)\n", pub, tagged, hi->el);
    }
    printf("trains: %d (%zu cars)\n", sat::ui.n_trains, sat::ui.n_trains ? sat::ui.trains[0].idx.size() : (size_t) 0);
    CHECK(sat::ui.n_trains >= 1 && sat::ui.trains[0].idx.size() >= 8, "train not found");
    // a visible ISS pass in 12 minutes, for its alert
    sat::Pass fake;
    fake.start = (int64_t) sat_host_now + 720; fake.max = fake.start + 300; fake.end = fake.start + 600;
    fake.max_el = 64; fake.visible = true;
    strcpy(fake.start_dir, "NW"); strcpy(fake.max_dir, "NE"); strcpy(fake.end_dir, "SE");
    const auto saved_passes = sat::live.passes;
    sat::live.passes.insert(sat::live.passes.begin(), fake);
    sat::live.status.error[0] = 0;
    sat::Alert al[sat::MAX_ALERTS];
    const int na = sat::collect_alerts(sat_host_now, al, sat::MAX_ALERTS);
    for (int k = 0; k < na; k++) printf("alert %d: %s\n", k, al[k].text);
    CHECK(na >= 3, "only %d alerts", na);
    {
      char lt[24];
      CHECK(sat::launch_text(sat::ISS_LAUNCHED, lt, sizeof(lt)) && !strcmp(lt, "20 Nov 1998"), "launch text %s", lt);
      CHECK(sat::net::launch_from_text("1998-11-20") == sat::ISS_LAUNCHED, "launch parse %u", sat::net::launch_from_text("1998-11-20"));
      sat::Marker *mk = nullptr;
      for (auto &m : sat::ui.sats) if (m.id >= 0 && m.up && m.el > 20) { mk = &m; break; }
      if (mk) {
        mk->rec.launched = sat::net::launch_from_text("2024-01-03");
        sat::select_object(sat::K_SAT, mk->id);
        printf("sat card:\n%s\n", lv_label_get_text(sat::ui.card_body));
        CHECK(strstr(lv_label_get_text(sat::ui.card_body), "Launched 3 Jan 2024") != nullptr, "sat launch line");
        lv_obj_invalidate(lv_screen_active()); lv_refr_now(disp);
        save_ppm(OUT_DIR "/renders/r5_satcard.ppm");
        sat::deselect();
      }
    }
    const double base_t = ceil(sat_host_now / (6.0 * na)) * 6.0 * na;
    char fn[80];
    for (int k = 0; k < na; k++) {
      sat_host_now = base_t + 6.0 * k + 1;
      sat::live.status.error[0] = 0;
      sat::tick(); sat::draw_hud(sat_host_now);
      lv_obj_invalidate(lv_screen_active()); lv_refr_now(disp);
      snprintf(fn, sizeof(fn), OUT_DIR "/renders/r5_alert%d.ppm", k);
      save_ppm(fn);
      printf("status %d: %s\n", k, lv_label_get_text(sat::ui.w.status));
    }
    // planet card (the brightest planet in view)
    int pc = -1;
    for (int p = 0; p < sat::planets::N_PLANETS; p++) if (sat::ui.planet_shown[p] && (pc < 0 || sat::ui.planet_mag[p] < sat::ui.planet_mag[pc])) pc = p;
    if (pc >= 0) {
      sat::select_object(sat::K_PLANET, pc);
      printf("planet card %s:\n%s\n", sat::planets::name(pc), lv_label_get_text(sat::ui.card_body));
      CHECK(strstr(lv_label_get_text(sat::ui.card_body), "Greek") != nullptr, "planet card");
      lv_obj_invalidate(lv_screen_active()); lv_refr_now(disp);
      save_ppm(OUT_DIR "/renders/r5_planetcard.ppm");
      sat::deselect();
    }
    // UI-46: a constellation card
    for (const auto &nt : sat::ui.names) if (nt.shown) {
      sat::select_object(sat::K_CONST, nt.idx);
      printf("constellation card %s:\n%s\n", sat::sky::NAMES[nt.idx].text, lv_label_get_text(sat::ui.card_body));
      CHECK(strstr(lv_label_get_text(sat::ui.card_body), "Brightest:") != nullptr, "constellation card");
      lv_obj_invalidate(lv_screen_active()); lv_refr_now(disp);
      save_ppm(OUT_DIR "/renders/r5_constcard.ppm");
      for (const char *want : {"Orion", "Ursa Major", "Cassiopeia", "Cygnus", "Andromeda", "Lyra"})
        for (int q = 0; q < sat::sky::N_NAMES; q++) if (!strcmp(sat::sky::NAMES[q].text, want)) {
          sat::select_object(sat::K_CONST, q);
          lv_obj_invalidate(lv_screen_active()); lv_refr_now(disp);
          char fn[96]; snprintf(fn, sizeof(fn), OUT_DIR "/renders/r5_cc_%c%c.ppm", want[0], want[1]); save_ppm(fn); { lv_area_t cc; lv_obj_get_coords(sat::ui.card,&cc); printf("CCBOX %c%c %d %d %d\n", want[0], want[1], (int)cc.x1,(int)cc.y1,(int)cc.x2); }
        }
      sat::select_object(sat::K_MOON, 0); lv_refr_now(disp); save_ppm(OUT_DIR "/renders/r5_moonafter.ppm");
      sat::select_object(sat::K_CONST, nt.idx); lv_refr_now(disp);
      { lv_area_t c1,c2,c3; lv_obj_get_coords(sat::ui.card,&c1); lv_obj_get_coords(sat::ui.card_title,&c2); lv_obj_get_coords(sat::ui.card_icon,&c3);
        printf("card %d-%d title %d-%d icon %d-%d (%d)\n",(int)c1.x1,(int)c1.x2,(int)c2.x1,(int)c2.x2,(int)c3.x1,(int)c3.x2,(int)lv_obj_get_width(sat::ui.card_icon)); }
      sat::deselect();
      break;
    }
    {  // every rank 1-2 name has its lore
      int miss = 0;
      for (int i = 0; i < sat::sky::N_NAMES; i++)
        if (sat::sky::NAMES[i].rank <= sat::NAME_MAX_RANK && !sat::lore::find(sat::sky::NAMES[i].text)) { printf("no lore: %s\n", sat::sky::NAMES[i].text); miss++; }
      CHECK(miss == 0, "%d constellations without lore", miss);
    }
    {  // UI-63 comets (JPL rows, faint, plus one bright made up for the test) and UI-64 Milky Way
      std::string cj = slurp(HOST_DIR "/fixtures/comet_real.json");  // a JPL SBDB answer (fixture)
      if (cj.find("\"data\":[") == std::string::npos) printf("SKIP UI-63 comets: no comet_real.json fixture\n"); else {
      char row[256];
      const double jd_now = sat_host_now / 86400.0 + 2440587.5;
      int node = 60, argp = 120, incl = 140;  // turn the made-up orbit until the comet stands well up now
      bool found = false;
      for (int in : {140, 100, 60, 30}) for (int wp = 0; wp < 360 && !found; wp += 30) for (int nd = 0; nd < 360 && !found; nd += 10) {
        sat::comets::El tc{};
        tc.q = 0.9; tc.e = 1.0005; tc.tp = jd_now + 15; tc.om = nd; tc.w = wp; tc.i = in; tc.M1 = 4.5f; tc.K1 = 10;
        const auto pp = sat::comets::position(tc, jd_now);
        const double lst = sat::astro::rad(sat::astro::wrap360(sat::astro::gmst_deg(jd_now) + sat::config().lon));
        const auto aa = sat::astro::horizontal(pp.equ, sat::config().lat, lst);
        if (aa.el > 20 && aa.el < 70 && pp.mag < 5.0 && pp.d > 0.3) { node = nd; argp = wp; incl = in; found = true; }
      }
      printf("test comet orbit found %d: node %d w %d i %d\n", found, node, argp, incl);
      snprintf(row, sizeof(row), "[\"     C/2026 Z9 (Testfield)\",\"1.0005\",\"0.9\",\"%.4f\",\"%d\",\"%d\",\"%d\",\"4.5\",\"10\"],",
               jd_now + 15, node, argp, incl);
      cj.insert(cj.find("\"data\":[") + 8, row);
      host_http_bodies["sbdb_query.api"] = cj;
      host_last_url.clear();
      sat::net::comet_next = 0;
      sat::net::do_comets(sat_host_now);
      printf("comet url %s\n", host_last_url.c_str());
      sat::tick();
      sat::update_comets(sat_host_now, true);
      int shown = 0;
      for (int k = 0; k < sat::Ui::MAX_COMETS; k++) if (sat::ui.comet_idx[k] >= 0) {
        const auto &c = sat::live.comet_list[sat::ui.comet_idx[k]];
        printf("comet slot %d: %s [%s] mag %.1f az %.0f el %.1f shown %d vis %d head %d,%d tail %d,%d\n", k, c.name, c.tag,
               sat::ui.comet_mag[k], sat::ui.comet_azel[k].az, sat::ui.comet_azel[k].el, sat::ui.comet_shown[k],
               sat::ui.comet_visible[k], sat::ui.comet_x[k], sat::ui.comet_y[k], sat::ui.comet_tx[k], sat::ui.comet_ty[k]);
        shown += sat::ui.comet_shown[k];
      }
      CHECK(sat::live.comet_list.size() >= 2 && host_last_url.find("sbdb_query.api") != std::string::npos &&
            host_last_url.find("%7CRG%7C") != std::string::npos, "comet list (%zu)", sat::live.comet_list.size());
      CHECK(shown == 1 && sat::ui.comet_idx[1] < 0 && !strcmp(sat::live.comet_list[sat::ui.comet_idx[0]].tag, "Testfield"),
            "one bright comet on the map");
      {  // UI-41g: its alert follows Comet Alerts (no longer Sky events)
        auto comet_alerts = [&]() {
          static sat::Alert xa[sat::MAX_ALERTS];
          const int nx = sat::collect_alerts(sat_host_now, xa, sat::MAX_ALERTS);
          int c = 0;
          for (int i = 0; i < nx; i++) c += strstr(xa[i].text, "Comet ") != nullptr;
          return c;
        };
        const int c0 = comet_alerts();
        sat::set_sky_alerts(false);
        const int c1 = comet_alerts();
        sat::set_sky_alerts(true);
        sat::set_comet_alerts(false);
        const int c2 = comet_alerts();
        sat::set_comet_alerts(true);
        CHECK(c0 == 1 && c1 == 1 && c2 == 0, "comet alert switch %d %d %d", c0, c1, c2);
      }
      printf("mw spans %zu bands %zu cells %zu\n", sat::ui.mw_spans.size(), sat::ui.mw_band.size(), sat::ui.mw_cells.size());
      CHECK(sat::ui.mw_spans.size() > 200, "milky way spans");
      lv_obj_invalidate(lv_screen_active()); lv_refr_now(disp);
      save_ppm(OUT_DIR "/renders/r13_mw_comet.ppm");
      // tap the comet: its card
      sat::select_object(sat::K_COMET, sat::ui.comet_idx[0]);
      printf("comet card %s:\n%s\n", lv_label_get_text(sat::ui.card_title), lv_label_get_text(sat::ui.card_body));
      CHECK(strstr(lv_label_get_text(sat::ui.card_body), "Nearest the Sun") && sat::card_open(), "comet card");
      lv_obj_invalidate(lv_screen_active()); lv_refr_now(disp);
      save_ppm(OUT_DIR "/renders/r13_comet_card.ppm");
      sat::deselect();
      sat::Alert al[sat::MAX_ALERTS];
      const int na = sat::collect_alerts(sat_host_now, al, sat::MAX_ALERTS);
      bool ca = false;
      for (int i = 0; i < na; i++) { ca |= strstr(al[i].text, "Comet Testfield visible") != nullptr; if (strstr(al[i].text, "Comet")) printf("  alert: %s\n", al[i].text); }
      CHECK(ca, "comet alert");
      // Milky Way off: no spans; back on
      sat::set_milky_way(false); sat_host_now += 1; sat::tick();
      CHECK(sat::ui.mw_spans.empty(), "milky way off");
      lv_obj_invalidate(lv_screen_active()); lv_refr_now(disp);
      save_ppm(OUT_DIR "/renders/r13_no_mw.ppm");
      sat::set_milky_way(true); sat_host_now += 1; sat::tick();
      sat::set_comets(false);
      CHECK(!sat::ui.comet_shown[0], "comets off");
      sat::set_comets(true);
      CHECK(sat::ui.comet_shown[0], "comets on again");
    } }
    // night mode
    sat::set_night(true);
    sat::tick();
    CHECK(sat::ui.night_active, "night mode not active in the dark");
    lv_obj_invalidate(lv_screen_active()); lv_refr_now(disp);
    save_ppm(OUT_DIR "/renders/r5_night.ppm");
    sat::set_night(false);
    sat::tick();
    sat::live.passes = saved_passes;
    sat::live.status = saved_status;
    sat::host_tz_s = 0;
    sat_host_now = t0; sat::tick(); run_jobs(); sat::tick();
  }
  // ---- DATA-10 flash cache round trip
  {
    using namespace sat::net;
    host_part_enabled = true;
    // make sure every group has something to save
    printf("cache before: iss %d sats %zu starlink %zu owners %zu\n", have_iss, sats.size(), starlink.size(), owners.size());
    cache_part = esp_partition_find_first(ESP_PARTITION_TYPE_DATA, 0x40, "skydata");
    const size_t ns = sats.size(), nl = starlink.size(), no = owners.size();
    const int32_t id0 = ns ? sats[0].id : 0; const double m0 = nl ? starlink[0].m0 : 0; const double iss_ep = iss.epoch;
    const double sl_t = sats_loaded, ll_t = starlink_loaded;
    cache_save_a(); cache_save_b();
    const size_t nm = meo_sats.size(), ng = geo_sats.size();
    cache_save_list(CACHE_C_OFF, CACHE_C_MAX, meo_sats, meo_loaded, "GNSS");
    cache_save_list(CACHE_D_OFF, CACHE_D_MAX, geo_sats, geo_loaded, "GEO");
    meo_sats.clear(); geo_sats.clear();
    double ml = 0, gl = 0;
    CHECK(cache_load_list(CACHE_C_OFF, CACHE_C_MAX, meo_sats, ml, "GNSS") && meo_sats.size() == nm && meo_sats[0].tag == 'G', "GNSS cache %zu", meo_sats.size());
    CHECK(cache_load_list(CACHE_D_OFF, CACHE_D_MAX, geo_sats, gl, "GEO") && geo_sats.size() == ng && geo_sats[0].cls == sat::C_CLS_GEO, "GEO cache %zu", geo_sats.size());
    sats.clear(); starlink.clear(); owners.clear(); have_iss = false; iss = SgpSat{}; sats_loaded = starlink_loaded = iss_loaded = 0;
    cfg.sats_on = cfg.starlink_on = true;
    cache_load();
    CHECK(have_iss && iss.epoch == iss_ep, "cache ISS epoch %f vs %f", iss.epoch, iss_ep);
    CHECK(sats.size() == ns && (!ns || sats[0].id == id0), "cache sats %zu vs %zu", sats.size(), ns);
    CHECK(starlink.size() == nl && (!nl || starlink[0].m0 == m0), "cache starlink %zu vs %zu", starlink.size(), nl);
    CHECK(owners.size() == no, "cache owners %zu vs %zu", owners.size(), no);
    CHECK(sats_loaded == sl_t && starlink_loaded == ll_t, "cache load times");
    // a damaged byte in the payload must be caught
    host_flash[CACHE_B_OFF + CACHE_HDR + 5] ^= 0x55;
    starlink.clear(); cache_load();
    CHECK(starlink.empty(), "damaged Starlink cache was loaded");
    // a changed satellite group drops the satellites but keeps the ISS
    cfg.sat_group = "stations"; sats.clear(); cache_load();
    CHECK(sats.empty() && have_iss, "group change: sats %zu", sats.size());
    cfg.sat_group = "visual"; cache_load();  // back to the group everything else is served for
    // DATA-12: a 403 hold survives a reboot
    status.next_try = 0; hold_save(sat_host_now + 7200); status.next_try = 0; cache_load();
    CHECK(status.next_try == sat_host_now + 7200, "hold not carried over: %f", status.next_try);
    status.next_try = 0;
    // UI-54a: the launch list survives a reboot, and holds off the next download (UI-76: a launch inside 90 min of
    // when it was saved is read again every 15/5 min, one further out just before that window)
    {
      const double ln0 = launch_next;
      sat::pvector<LaunchRec> lv(3);
      snprintf(lv[0].name, sizeof(lv[0].name), "Falcon Heavy | NROL-97");
      lv[0].net = sat_host_now + 1400;
      lv[2].net = sat_host_now + 9000;
      launch_cache_save(lv, sat_host_now - 600);
      pending.launches.clear();
      launch_next = 0;
      launch_cache_load();
      CHECK(pending.launches.size() == 3 && !strcmp(pending.launches[0].name, "Falcon Heavy | NROL-97") &&
            launch_next == sat_host_now - 600 + 900, "launch cache: read again by the near-launch schedule (%zu)", pending.launches.size());
      {  // a launch 4 h out: the next read is just before its 90-minute window, not 3 h on (it may slip meanwhile)
        sat::pvector<LaunchRec> far(1);
        far[0].net = sat_host_now + 4 * 3600.0;
        CHECK(launch_poll_at(far, sat_host_now) == far[0].net - 85 * 60.0 &&
              launch_poll_at(far, far[0].net - 3600) == far[0].net - 3600 + 900,
              "launch poll: before the window, then every 15 min");
      }
      host_flash[CACHE_LAUNCH_OFF + 40] ^= 0x55;
      pending.launches.clear();
      launch_cache_load();
      CHECK(pending.launches.empty(), "damaged launch cache was loaded");
      launch_next = ln0;
    }
    // DATA-10: a layer switched on after boot comes from flash, with no download first
    {
      const auto jc0 = jc;
      meo_sats.clear(); geo_sats.clear(); meo_loaded = geo_loaded = 0;
      jc.meo_on = jc.geo_on = true; jc.starlink_on = false; jc.sats_on = jc.debris_on = false;
      host_last_url.clear();
      do_elements();
      CHECK(meo_sats.size() == nm && geo_sats.size() == ng && meo_loaded == ml && geo_loaded == gl,
            "lazy fill: meo %zu geo %zu", meo_sats.size(), geo_sats.size());
      CHECK(host_last_url.empty(), "lazy fill downloaded first: %s", host_last_url.c_str());
      jc = jc0;
    }
    printf("cache: %zu sats, %zu starlink, %zu owners round-tripped\n", ns, nl, no);
  }
  // ---- preview: dots vs all icons, at the ISS's next culmination
  {
    sat::deselect();
    const sat::Pass *p = nullptr;
    for (const auto &x : sat::live.passes) {
      if (x.end <= sat_host_now) continue;
      if (!p) p = &x;
      const auto sm = sat::astro::compute((double) x.max, sat::config().lat, sat::config().lon, 0);
      printf("pass %lld max_el %.0f moon el %.0f\n", (long long) x.max, x.max_el, sm.moon.el);
      if (sm.moon.el > 5) { p = &x; break; }
    }
    if (p) sat_host_now = (double) p->max;
    for (int k = 0; k < 4; k++) { sat_host_now += 1; sat::tick(); run_jobs(); }
    sat::tick();
    printf("preview: ISS up %d el %.1f, Moon el %.1f illum %.2f\n", sat::ui.iss.up, sat::ui.iss.el,
           sat::ui.sm.moon.el, sat::ui.sm.moon_illum);
    lv_obj_invalidate(lv_screen_active());
    lv_refr_now(disp);
    save_ppm(OUT_DIR "/renders/preview_icons.ppm");

    // map Moon at several phases and Sun directions (UI-6), for the preview strip
    lv_obj_t *cv = lv_canvas_create(sat::ui.w.sky);
    lv_draw_buf_t *mb = lv_draw_buf_create(sat::MOON_PX, sat::MOON_PX, LV_COLOR_FORMAT_ARGB8888, 0);
    lv_canvas_set_draw_buf(cv, mb);
    const float ks[8] = {0.03f, 0.15f, 0.35f, 0.5f, 0.65f, 0.85f, 0.97f, 0.5f};
    const float angs[8] = {0, 0.3f, 0.6f, 1.57f, 2.4f, 3.14f, 3.6f, -0.8f};
    FILE *f = fopen(OUT_DIR "/renders/moon_map_strip.raw", "wb");
    for (int i = 0; i < 8; i++) {
      lv_draw_buf_clear(mb, nullptr);
      sat::render_moon(cv, ks[i], cosf(angs[i]), sinf(angs[i]));
      for (int y = 0; y < sat::MOON_PX; y++)
        fwrite((uint8_t *) mb->data + y * mb->header.stride, 4, sat::MOON_PX, f);
    }
    fclose(f);
    lv_obj_delete(cv);
  }
  // UI-6b: the Sun rises out of the ring: nothing below -0.5 degrees, then a part of it behind the rim mask, slowly more of it,
  // and wholly inside once it is well up
  {
    double t0 = sat_host_now;
    auto sun_at = [&](float lo, float hi, const char *render) {
      double tt = t0;
      float el = -99;
      bool found = false;
      for (int k = 0; k < 24 * 60 && !found; k++) {
        tt = t0 + k * 60.0;
        el = sat::astro::compute(tt, sat::config().lat, sat::config().lon, 0).sun.el;
        const auto prev = sat::astro::compute(tt - 60.0, sat::config().lat, sat::config().lon, 0).sun.el;
        found = el >= lo && el < hi && el > prev;  // (rising)
      }
      sat_host_now = tt; sat::tick(); run_jobs(); sat::tick();
      sat::draw_sun_moon(sat_host_now, sat_host_now);
      lv_obj_update_layout(sat::ui.w.sky);
      const int cx = lv_obj_get_x(sat::ui.sun) + sat::SUN_HALO_PX / 2 - sat::ui.cx;
      const int cy = lv_obj_get_y(sat::ui.sun) + sat::SUN_HALO_PX / 2 - sat::ui.cy;
      const float d = sqrtf((float) (cx * cx + cy * cy));
      printf("sun el %.2f az %.0f, centre %.1f px from zenith (ring %d), mask %d, shown %d\n", sat::ui.sm.sun.el, sat::ui.sm.sun.az, d,
             sat::ui.radius, !lv_obj_has_flag(sat::ui.rim_mask, LV_OBJ_FLAG_HIDDEN), !lv_obj_has_flag(sat::ui.sun, LV_OBJ_FLAG_HIDDEN));
      if (render) {
        lv_obj_invalidate(lv_screen_active()); lv_refr_now(disp);
        char fn[80];
        snprintf(fn, sizeof(fn), OUT_DIR "/renders/%s.ppm", render);
        save_ppm(fn);
      }
      return std::make_pair(found, d);
    };
    const bool mask_on = [] { return !lv_obj_has_flag(sat::ui.rim_mask, LV_OBJ_FLAG_HIDDEN); }();
    (void) mask_on;
    auto a = sun_at(-0.4f, -0.2f, "r4_sunrise_a");
    CHECK(a.first && !lv_obj_has_flag(sat::ui.sun, LV_OBJ_FLAG_HIDDEN) && a.second > sat::ui.radius &&
              !lv_obj_has_flag(sat::ui.rim_mask, LV_OBJ_FLAG_HIDDEN),
          "sun just before the horizon: outside the ring behind the mask (%.1f)", a.second);
    auto b = sun_at(0.2f, 1.5f, "r4_sunedge");
    CHECK(b.first && b.second + sat::SUN_HALO_PX / 2 > sat::ui.radius && b.second < a.second && !lv_obj_has_flag(sat::ui.rim_mask, LV_OBJ_FLAG_HIDDEN),
          "sun just above the horizon: partly inside, partly masked (%.1f)", b.second);
    auto c = sun_at(4.0f, 6.0f, "r4_sunrise_c");
    CHECK(c.first && c.second < b.second, "sun moves in as it rises (%.1f)", c.second);
    auto d = sun_at(20.0f, 25.0f, nullptr);
    CHECK(d.first && d.second + sat::SUN_HALO_PX / 2 <= sat::ui.radius && lv_obj_has_flag(sat::ui.rim_mask, LV_OBJ_FLAG_HIDDEN),
          "sun well up: wholly inside, no mask (%.1f)", d.second);
    {
      double tt = t0;  // and below the horizon: hidden
      for (int k = 0; k < 24 * 60; k++) {
        tt = t0 + k * 60.0;
        if (sat::astro::compute(tt, sat::config().lat, sat::config().lon, 0).sun.el < -3.0f) break;
      }
      sat_host_now = tt; sat::tick(); run_jobs(); sat::tick();
      sat::draw_sun_moon(sat_host_now, sat_host_now);
      CHECK(lv_obj_has_flag(sat::ui.sun, LV_OBJ_FLAG_HIDDEN), "sun below the horizon is not drawn");
    }
    sat_host_now = t0; sat::tick(); run_jobs(); sat::tick();
  }
  // HW-9a: declination from the location (WMM2025, checked against pygeomag)
  {
    const auto f = sat::wmm::compute(61.581, -149.439, 0.1, 2026.73);
    CHECK(fabs(f.decl - 14.169907) < 1e-4 && fabs(f.incl - 74.286076) < 1e-4, "WMM %.6f %.6f", f.decl, f.incl);
    const auto s2 = sat::wmm::compute(-33.9, 151.2, 0.0, 2025.0);
    printf("WMM: Wasilla %.2f°, Sydney %.2f°; device decl %.2f, maglat %.1f\n", f.decl, s2.decl, sat::declination(), sat::ui.maglat);
    CHECK(fabs(sat::declination() - f.decl) < 0.3, "device declination %.2f", sat::declination());
  }
  // UI-37: Kp parsed in both forms
  {
    sat::pvector<sat::net::KpPt> k;
    CHECK(sat::net::parse_kp(host_http_bodies["noaa-planetary-k-index-forecast.json"].c_str(), k) == 49 && k[30].predicted && !k[10].predicted, "Kp object form %zu", k.size());
    const char *old = "[[\"time_tag\",\"kp\",\"observed\",\"noaa_scale\"],[\"2026-09-19 00:00:00\",\"2.33\",\"observed\",null],[\"2026-09-27 03:00:00\",\"4.67\",\"predicted\",\"G1\"]]";
    CHECK(sat::net::parse_kp(old, k) == 2 && fabsf(k[1].kp - 4.67f) < 1e-3 && k[1].predicted && !k[0].predicted, "Kp array form %zu", k.size());
    float n, m;
    CHECK(sat::kp_values(sat_host_now, n, m) && m >= n && sat::live.kp.size() == 49, "Kp values %.2f %.2f (live %zu)", n, m, sat::live.kp.size());
  }
  // UI-41b: solstices and equinoxes (USNO: 2026-06-21 08:24, 2026-09-23 00:05, 2026-12-21 20:50, 2027-03-20 20:24 UTC)
  {
    const double want[4] = {1782030240, 1790121900, 1797886200, 1805574240};
    double t = 1780000000;
    for (int i = 0; i < 4; i++) {
      sat::SeasonEv e = sat::next_season(t);
      printf("season kind %d at %.0f (want %.0f, %+.0f min)\n", e.kind, e.t, want[i], (e.t - want[i]) / 60);
      CHECK(fabs(e.t - want[i]) < 40 * 60, "season %d off", i);
      t = e.t + 86400;
    }
    sat::Alert al[sat::MAX_ALERTS];
    const int n = sat::collect_alerts(1797886200 - 2 * 86400, al, sat::MAX_ALERTS);
    bool found = false;
    for (int i = 0; i < n; i++) { printf("alert: %s\n", al[i].text); if (strstr(al[i].text, "Winter solstice")) found = true; }
    CHECK(found, "solstice alert");
  }
  // UI-36: Sun and Moon cards, the path arc, the almanac Moon tap
  {
    sat::select_object(sat::K_SUN, 0);
    const char *sb = lv_label_get_text(sat::ui.card_body);
    printf("Sun card:\n%s\n", sb);
    CHECK(strstr(sb, "Noon") && strstr(sb, "Aurora ") && strstr(sb, "Dark"), "sun card: %s", sb);
    CHECK(!strcmp(lv_label_get_text(sat::ui.card_title), "Sun"), "sun title");
    CHECK(sat::body.path.size() > 10 && !sat::body.ticks.empty(), "sun path %zu/%zu", sat::body.path.size(), sat::body.ticks.size());
    lv_obj_invalidate(lv_screen_active()); lv_refr_now(disp);
    save_ppm(OUT_DIR "/renders/r4_suncard.ppm");
    { auto t0=std::chrono::steady_clock::now(); for(int q=0;q<50;q++){ sat::body.until=0; sat::body_info_update(sat::K_SUN, sat_host_now); }
      double us=std::chrono::duration<double,std::micro>(std::chrono::steady_clock::now()-t0).count()/50;
      auto t1=std::chrono::steady_clock::now(); for(int q=0;q<2000;q++){ volatile auto r=sat::astro::compute(sat_host_now+q*60, 61.6, -149.4, 100); (void)r; }
      double cu=std::chrono::duration<double,std::micro>(std::chrono::steady_clock::now()-t1).count()/2000;
      auto t2=std::chrono::steady_clock::now(); for(int q=0;q<50;q++){ sat::body.until=0; sat::body_info_update(sat::K_MOON, sat_host_now); }
      double mu=std::chrono::duration<double,std::micro>(std::chrono::steady_clock::now()-t2).count()/50;
      printf("BENCH sun %.0f us, moon %.0f us, compute %.2f us -> sun ~%.0f computes, moon ~%.0f\n", us, mu, cu, us/cu, mu/cu); }
    sat::set_miles(true);
    CHECK(strstr(lv_label_get_text(sat::ui.card_body), "million mi") != nullptr, "sun card miles: %s", lv_label_get_text(sat::ui.card_body));
    sat::set_miles(false);
    CHECK(strstr(lv_label_get_text(sat::ui.card_body), "million km") != nullptr, "sun card km");
    sat::deselect();
    lv_obj_send_event(sat::ui.w.moon_img, LV_EVENT_CLICKED, nullptr);
    CHECK(sat::ui.sel_kind == sat::K_MOON, "moon icon tap: %d", sat::ui.sel_kind);
    const char *mb = lv_label_get_text(sat::ui.card_body);
    printf("Moon card:\n%s\n", mb);
    CHECK(strstr(mb, "days old") && strstr(mb, "Full") && strstr(mb, "Distance"), "moon card: %s", mb);
    CHECK(!lv_obj_has_flag(sat::ui.card_moon, LV_OBJ_FLAG_HIDDEN), "moon picture hidden");
    lv_obj_invalidate(lv_screen_active()); lv_refr_now(disp);
    save_ppm(OUT_DIR "/renders/r4_mooncard.ppm");
    lv_obj_send_event(sat::ui.w.moon_img, LV_EVENT_CLICKED, nullptr);  // a touch with the card up closes it
    CHECK(!sat::card_open(), "moon card still open");
    // phase times: new Moon 2026-09-11 03:27 UTC, full 2026-09-26 16:49 UTC (USNO)
    const double nm = sat::astro::moon_phase_time(1789000000.0, 0, 1), fm = sat::astro::moon_phase_time(1789000000.0, 180, 1);
    printf("next new %.0f (want ~1789097220), full %.0f (want ~1790441340)\n", nm, fm);
    CHECK(fabs(nm - 1789097220.0) < 3 * 3600 && fabs(fm - 1790441340.0) < 3 * 3600, "phase times off");
  }
  // UI-38: aurora notice on the status line and the northern glow
  {
    const double t0 = sat_host_now;
    double tt = t0;  // a dark evening hour
    for (int k = 0; k < 48; k++) {
      tt = t0 + k * 1800.0;
      if (sat::astro::compute(tt, sat::config().lat, sat::config().lon, 0).sun.el < -14) break;
    }
    auto saved = sat::live.kp;
    const auto saved_status = sat::live.status;
    sat::live.status.error[0] = 0;  // an error would take the line (and does, by design)
    for (auto &k : sat::live.kp) k.kp = 5.0f;
    sat_host_now = tt; sat::aur.until = 0; sat::draw_hud(tt);
    // alerts rotate once a minute: find the aurora one among them, and put it on the line
    static sat::Alert aal[sat::MAX_ALERTS];
    auto aurora_alert = [&]() -> const sat::Alert * {
      const int na = sat::collect_alerts(tt, aal, sat::MAX_ALERTS);
      for (int i = 0; i < na; i++) if (strstr(aal[i].text, "Aurora")) return &aal[i];
      return nullptr;
    };
    const sat::Alert *aa = aurora_alert();
    sat::alert_override = aa;
    sat::draw_hud(tt);
    const char *st = lv_label_get_text(sat::ui.w.status);
    printf("aurora line: %s (dark %d, kp %.1f)\n", st, sat::aur.dark_now, sat::aur.kp);
    CHECK(sat::aur.show && sat::aur.likely && sat::aur.dark_now && strstr(st, "Aurora likely until") && strstr(st, "strong"), "aurora notice: %s", st);
    CHECK(sat::ui.aurora_icon && !lv_obj_has_flag(sat::ui.aurora_icon, LV_OBJ_FLAG_HIDDEN), "aurora icon hidden");
    sat::tick(); run_jobs(); sat::tick();
    lv_obj_invalidate(lv_screen_active()); lv_refr_now(disp);
    save_ppm(OUT_DIR "/renders/r4_aurora_likely.ppm");
    for (auto &k : sat::live.kp) k.kp = 3.0f;  // low in the north only
    sat::alert_override = nullptr;
    sat::aur.until = 0; sat::draw_hud(tt);
    aa = aurora_alert();
    printf("faint aurora alert: %s\n", aa ? aa->text : "(none)");
    CHECK(sat::aur.show && !sat::aur.likely && aa == nullptr, "UI-38b: no alert for a faint aurora (%s)", aa ? aa->text : "");
    lv_obj_invalidate(lv_screen_active()); lv_refr_now(disp);
    save_ppm(OUT_DIR "/renders/r4_aurora_possible.ppm");
    for (auto &k : sat::live.kp) k.kp = 0.3f;  // nothing
    sat::aur.until = 0; sat::draw_hud(tt);
    printf("Kp 0.3 line: %s\n", lv_label_get_text(sat::ui.w.status));
    CHECK(!sat::aur.show && !strstr(lv_label_get_text(sat::ui.w.status), "Aurora"), "notice at Kp 0.3");  // other glyph alerts may hold the icon (4.5.15)
    sat::live.kp = saved;
    sat::live.status = saved_status;
    sat::aur.until = 0;
    sat_host_now = t0; sat::tick(); run_jobs(); sat::tick();
  }
  {  // UI-27: debug page orbital lines
    char ob[400];
    sat::orbital_debug(ob, sizeof(ob), sat_host_now);
    printf("%s", ob);
    CHECK(strstr(ob, "ORBITAL DATA\n  newest") && strstr(ob, "decl 14.2"), "orbital debug: %s", ob);
  }
  // UI-35: "debris off" restored before setup survives net_init (boot order)
  CHECK(sat::net::cfg.debris_on == sat::ui.debris_on, "net debris %d vs ui %d", sat::net::cfg.debris_on, sat::ui.debris_on);
  // UI-35: debris off drops R/B and DEB objects from the computed set
  {
    sat::set_debris(false);
    for (int k = 0; k < 3; k++) { sat_host_now += 2; sat::tick(); run_jobs(); }
    int deb = 0;
    for (auto &r : sat::live.sats) deb += r.debris;
    CHECK(deb == 0, "debris still listed: %d", deb);
    sat::set_debris(true);
    for (int k = 0; k < 3; k++) { sat_host_now += 2; sat::tick(); run_jobs(); }
  }
  // UI-24: with the card up, a tap anywhere on the sky only closes it
  // UI-34: owner flag after the ISO code
  {
    sat::Marker *mk = nullptr;
    for (auto &m : sat::ui.sats) if (m.id >= 0 && m.up) { mk = &m; break; }
    CHECK(mk != nullptr, "no marker for the flag card");
    if (mk) {
      strcpy(mk->rec.cc, "USA");
      sat::select_object(sat::K_SAT, mk->id);
      CHECK(!lv_obj_has_flag(sat::ui.card_flag, LV_OBJ_FLAG_HIDDEN), "no card flag for USA");
      lv_obj_invalidate(lv_screen_active());
      lv_refr_now(disp);
      save_ppm(OUT_DIR "/renders/r4_flagcard.ppm");
      strcpy(mk->rec.cc, "ESA");  // ESA gets the EU flag
      sat::card_update(sat_host_now);
      CHECK(!lv_obj_has_flag(sat::ui.card_flag, LV_OBJ_FLAG_HIDDEN), "no flag for ESA");
      lv_obj_invalidate(lv_screen_active()); lv_refr_now(disp);
      save_ppm(OUT_DIR "/renders/r4_esacard.ppm");
      strcpy(mk->rec.cc, "ISS");  // multinational: no flag
      sat::card_update(sat_host_now);
      CHECK(lv_obj_has_flag(sat::ui.card_flag, LV_OBJ_FLAG_HIDDEN), "flag shown for ISS");
      CHECK(sat::card_open(), "card not open");
      sat::deselect();
      CHECK(!sat::card_open(), "card still open");
    }
  }
  // ARCH-4: repeated requests for a waiting job merge into one queued run
  {
    uint8_t j; while (xQueueReceive(sat::net::queue, &j, 0) == pdTRUE) sat::net::queued.fetch_and(~(1u << j));
    for (int k = 0; k < 30; k++) { sat::enqueue(sat::JOB_ISS); sat::enqueue(sat::JOB_ABOVE); }
    CHECK(uxQueueMessagesWaiting(sat::net::queue) == 2, "queued %u", (unsigned) uxQueueMessagesWaiting(sat::net::queue));
    run_jobs();
  }
  // ---- 4.5.15: sky events, bright stars, time scrub, Tiangong
  {
    const double save_now = sat_host_now;
    auto settle = [&](double tt) {
      sat_host_now = tt;
      sat::sev = sat::SkyEvents();
      for (int k = 0; k < 120; k++) sat::eclipse_step(tt);
      sat::sky_events_step(tt);
      sat::tick(); run_jobs(); sat::tick();
    };
    auto alerts = [&](double tt, const char *want) {
      sat::Alert al[sat::MAX_ALERTS];
      const int n = sat::collect_alerts(tt, al, sat::MAX_ALERTS);
      bool f = false;
      for (int i = 0; i < n; i++) { printf("  alert: %s\n", al[i].text); if (strstr(al[i].text, want)) f = true; }
      return f;
    };
    // Geminids: peak ~2026-12-14 (radiant up in the evening)
    const double gem = 1797141600;  // 2026-12-13 06:00 UTC
    settle(gem);
    printf("Geminids peak at %.0f\n", sat::sev.peak[7]);
    CHECK(fabs(sat::sev.peak[7] - 1797256266) < 12 * 3600, "Geminid peak %.0f", sat::sev.peak[7]);
    CHECK(alerts(gem, "Geminids peak"), "Geminid alert");
    {  // before the clock is set every peak is 0 (January 1970): no "Quadrantids peak today" on the boot screen
      const double now_save = sat_host_now, pk_save = sat::sev.peak[0];
      sat_host_now = 120;
      sat::sev.peak[0] = 0;
      sat::Alert al2[sat::MAX_ALERTS];
      const int n2 = sat::collect_alerts(120, al2, sat::MAX_ALERTS);
      bool shower = false;
      for (int i = 0; i < n2; i++)
        shower |= strstr(al2[i].text, "peak") != nullptr;
      CHECK(!shower, "no meteor shower alert before the clock is set");
      sat_host_now = now_save;
      sat::sev.peak[0] = pk_save;
    }
    const auto st_save = sat::live.status;
    sat::live.status.error[0] = 0;
    sat::live.status.data_time = sat::live.status.loaded = gem - 600;
    for (int k = 0; k < 20; k++) {  // rotate to the shower alert and render it
      sat::draw_hud(gem + 6 * k);
      if (strstr(lv_label_get_text(sat::ui.w.status), "Geminids")) break;
    }
    lv_obj_invalidate(lv_screen_active()); lv_refr_now(disp);
    save_ppm(OUT_DIR "/renders/r6_alert.ppm");
    sat::live.status = st_save;
    CHECK(sat::ui.radiant == 7 && sat::ui.radiant_up, "radiant %d up %d", sat::ui.radiant, sat::ui.radiant_up);
    lv_obj_invalidate(lv_screen_active()); lv_refr_now(disp);
    save_ppm(OUT_DIR "/renders/r6_radiant.ppm");
    sat::select_object(sat::K_SHOWER, 7);
    printf("shower card:\n%s\n", lv_label_get_text(sat::ui.card_body));
    CHECK(strstr(lv_label_get_text(sat::ui.card_body), "Phaethon") != nullptr, "shower card");
    lv_obj_invalidate(lv_screen_active()); lv_refr_now(disp);
    save_ppm(OUT_DIR "/renders/r6_showercard.ppm");
    sat::deselect();
    // a bright star card (Capella is up on a December night)
    sat::select_object(sat::K_STAR, 3);
    printf("star card:\n%s\n", lv_label_get_text(sat::ui.card_body));
    CHECK(strstr(lv_label_get_text(sat::ui.card_body), "Auriga") != nullptr, "star card");
    lv_obj_invalidate(lv_screen_active()); lv_refr_now(disp);
    save_ppm(OUT_DIR "/renders/r6_starcard.ppm");
    sat::deselect();
    // time scrub: +6 h
    sat::scrub_open();
    CHECK(sat::ui.scrub_on && !lv_obj_has_flag(sat::ui.scrub_panel, LV_OBJ_FLAG_HIDDEN), "scrub open");
    lv_slider_set_value(sat::ui.scrub_slider, 36, LV_ANIM_OFF);
    lv_obj_send_event(sat::ui.scrub_slider, LV_EVENT_VALUE_CHANGED, nullptr);
    sat::tick();
    int shown = 0;
    for (auto &m : sat::ui.sats) shown += m.id >= 0 && m.shown;
    printf("scrub: %s, markers shown %d\n", lv_label_get_text(sat::ui.scrub_label), shown);
    CHECK(shown == 0 && fabs(sat::ui.scrub_s - 6 * 3600) < 1, "scrub view");
    lv_obj_invalidate(lv_screen_active()); lv_refr_now(disp);
    save_ppm(OUT_DIR "/renders/r6_scrub.ppm");
    sat::scrub_close();
    sat::tick();
    shown = 0;
    for (auto &m : sat::ui.sats) shown += m.id >= 0 && m.shown;
    CHECK(!sat::ui.scrub_on && shown > 0, "scrub closed, markers %d", shown);
    // total lunar eclipse 2028-12-31 16:52 UTC, seen from here (07:16-08:28 local)
    const double ecl = 1861815600;  // 2028-12-30 19:00 UTC
    settle(ecl);
    CHECK(alerts(ecl, "Blood Moon: total lunar eclipse tomorrow"), "eclipse alert (a Blood Moon)");
    // UI-48b: the full Moon of that eclipse is the Blood Moon, in the full-Moon alert too
    CHECK(!strcmp(sat::sev.full_name, "Blood Moon") && sat::sev.full_blood && sat::sev.full_blood_vis, "blood moon: %s", sat::sev.full_name);
    CHECK(alerts(ecl + 86400, "Blood Moon tonight - full at") || alerts(ecl, "Blood Moon tomorrow - total lunar eclipse"), "blood moon alert");
    // full Moon names: 2026-10-26 is the Hunter's Moon
    settle(1792900000);
    printf("full: %s at %.0f super %d\n", sat::sev.full_name, sat::sev.full_t, sat::sev.full_super);
    CHECK(!strcmp(sat::sev.full_name, "Hunter's Moon"), "hunter's moon: %s", sat::sev.full_name);
    // Moon near a planet or star in the next 18 h, over the next month
    int nconj = 0;
    for (double tt = save_now; tt < save_now + 30 * 86400.0; tt += 12 * 3600.0) {
      sat::sev.conj_next_at = 0;
      sat::moon_conj_update(tt);
      if (sat::sev.conj_with) {
        nconj++;
        char w[32]; sat::when_text(tt, sat::sev.conj_t, w, sizeof(w));
        printf("  conj %.0f: Moon near %s %s, %.1f deg\n", tt, sat::sev.conj_with, w, sat::sev.conj_sep);
      }
    }
    CHECK(nconj > 0, "no Moon conjunctions in a month");
    // UI-52 Tiangong: passes from Tokyo (from 61.6 N it barely clears the horizon)
    {
      const auto jc0 = sat::net::jc;
      sat::pvector<sat::Pass> v;
      sat::net::find_passes(sat::net::css, v);
      printf("Tiangong passes here: %zu\n", v.size());
      sat::net::jc.lat = 35.68; sat::net::jc.lon = 139.69;
      sat::net::find_passes(sat::net::css, v);
      printf("Tiangong passes from Tokyo: %zu (first peak %.0f)\n", v.size(), v.empty() ? 0.0 : v[0].max_el);
      CHECK(!v.empty(), "no Tiangong passes from 35N");
      sat::net::jc = jc0;
      CHECK(sat::ui.css.id == 48274, "Tiangong marker id %d", (int) sat::ui.css.id);
    }
    sat_host_now = save_now;
    sat::sev = sat::SkyEvents();
    sat::tick();
  }
  // ---- 4.5.19: SatNOGS fallback, solar wind, launches, deep-sky objects, finder
  {
    // DATA-13 TLE -> elements (values checked against python-sgp4 2.27)
    sat::net::Omm o;
    CHECK(sat::net::tle_to_omm("0 ISS (ZARYA)", "1 25544U 98067A   26271.14212772  .00006053  00000-0  11922-3 0  9996",
                               "2 25544  51.6312 150.5592 0007113 196.8918 163.1834 15.48675883587710", o), "tle parse");
    printf("TLE: %s %s epoch %.3f ndot %.3g bstar %.5g n %.8f e %.7f\n", o.name, o.intl, o.epoch, o.ndot, o.bstar, o.n_revday, o.ecc);
    CHECK(fabs(o.epoch - 1790565879.835) < 0.01 && fabs(o.bstar - 1.1922e-4) < 1e-9 && fabs(o.ndot - 6.053e-5) < 1e-10 &&
          fabs(o.n_revday - 15.48675883) < 1e-8 && fabs(o.ecc - 7.113e-4) < 1e-9 && !strcmp(o.intl, "1998-067A") &&
          !strcmp(o.name, "ISS (ZARYA)"), "tle values");
    sat::net::SgpSat sg;
    CHECK(sat::net::make_sgp(o, sg), "tle sgp4 init");
    // the fallback path: CelesTrak refusing, SatNOGS answering
    host_http_bodies["norad_cat_id=25544"] = "[{\"tle0\":\"0 ISS (ZARYA)\",\"tle1\":\"1 25544U 98067A   26271.14212772  .00006053  00000-0  11922-3 0  9996\",\"tle2\":\"2 25544  51.6312 150.5592 0007113 196.8918 163.1834 15.48675883587710\",\"norad_cat_id\":25544}]";
    const double iss_ep = sat::net::iss.epoch;
    sat::net::fallback_next = 0;
    sat::net::iss_loaded = 0;
    const bool fb = sat::net::stations_fallback(sat_host_now);
    printf("fallback: %d, ISS epoch %.0f -> %.0f\n", fb, iss_ep, sat::net::iss.epoch);
    CHECK(sat::net::iss.epoch >= iss_ep && sat::net::iss_loaded == sat_host_now, "SatNOGS fallback");
    {  // DATA-13: SatNOGS filled in: a failed ISS download is not a warning on the screen; a failed list still is
      snprintf(sat::net::status.error, sizeof(sat::net::status.error), "CelesTrak ISS download failed (HTTP 503)");
      sat::net::finish_fallback();
      CHECK(sat::net::status.error[0] == 0, "ISS 503 with SatNOGS: no error shown (%s)", sat::net::status.error);
      snprintf(sat::net::status.error, sizeof(sat::net::status.error), "CelesTrak refused the visual download (HTTP 403)");
      sat::net::finish_fallback();
      CHECK(strstr(sat::net::status.error, "visual") && strstr(sat::net::status.error, "SatNOGS"),
            "a failed satellite list still shows (%s)", sat::net::status.error);
      sat::net::status.error[0] = 0;
    }
    {  // UI-54: a long country name is shortened, not cut off
      char w[48];
      sat::net::launch_where(w, sizeof(w), "Xichang Satellite Launch Center, People's Republic of China");
      CHECK(!strcmp(w, "Xichang Satellite Launch Center, China"), "launch pad name: %s", w);
      sat::net::launch_where(w, sizeof(w), "Cape Canaveral SFS, FL, USA");
      CHECK(!strcmp(w, "Cape Canaveral SFS, FL, USA"), "launch pad name unchanged: %s", w);
    }
    // UI-55 solar wind: newest first, an inactive source mixed in
    std::string mag = "[", wind = "[";
    for (int i = 0; i < 40; i++) {
      char b[400];
      snprintf(b, sizeof(b), "%s{\"time_tag\": \"2026-09-26T0%d:%02d:00\", \"active\": %s, \"source\": \"ACE\", \"bt\": 9.5, \"bz_gsm\": %s}",
               i ? "," : "", 5 - i / 60, 59 - i % 60, i % 3 == 2 ? "false" : "true", i % 3 == 2 ? "null" : "-8.0");
      mag += b;
      snprintf(b, sizeof(b), "%s{\"time_tag\": \"2026-09-26T0%d:%02d:00\", \"active\": true, \"proton_speed\": 520.0, \"proton_density\": 4.2}",
               i ? "," : "", 5 - i / 60, 59 - i % 60);
      wind += b;
    }
    mag += "]"; wind += "]";
    host_http_bodies["rtsw_mag_1m.json"] = mag;
    host_http_bodies["rtsw_wind_1m.json"] = wind;
    // UI-54 launches: one from Kodiak in 5 h, one from Florida in 40 min, one flown
    char lj[3200];
    auto iso = [](double t, char *b) { time_t tt = (time_t) t; struct tm g; gmtime_r(&tt, &g); strftime(b, 32, "%Y-%m-%dT%H:%M:%SZ", &g); };
    char t1[32], t2[32], t3[32];
    iso(sat_host_now + 5 * 3600, t1); iso(sat_host_now + 40 * 60, t2); iso(sat_host_now - 3 * 3600, t3);
    snprintf(lj, sizeof(lj), "{\"count\":3,\"results\":["
      "{\"name\":\"Minotaur IV | NROL-174\",\"net\":\"%s\",\"status\":{\"abbrev\":\"Go\"},\"pad\":{\"latitude\":\"57.435\",\"longitude\":\"-152.337\",\"location\":{\"name\":\"Pacific Spaceport Complex, Alaska, USA\"},\"country\":{\"alpha_3_code\":\"USA\"}},\"rocket\":{\"configuration\":{\"name\":\"Minotaur IV\"}},\"mission\":{\"a\":{\"b\":{\"c\":{\"d\":{\"e\":{\"f\":{\"g\":{\"h\":[1]}}}}}}}}},"
      "{\"name\":\"Falcon 9 | Starlink 12-5\",\"id\":\"abc-123\",\"net\":\"%s\",\"status\":{\"abbrev\":\"Go\"},\"pad\":{\"latitude\":28.56,\"longitude\":-80.577,\"location\":{\"name\":\"Cape Canaveral SFS, FL, USA\"},\"country\":{\"alpha_3_code\":\"USA\"}},\"rocket\":{\"configuration\":{\"name\":\"Falcon 9\"}}},"
      "{\"name\":\"Electron | Test\",\"net\":\"%s\",\"status\":{\"abbrev\":\"Success\"},\"pad\":{\"latitude\":-39.26,\"longitude\":177.86,\"location\":{\"name\":\"Mahia, NZ\"},\"country\":{\"alpha_3_code\":\"NZL\"}},\"rocket\":{\"configuration\":{\"name\":\"Electron\"}}}]}", t1, t2, t3);
    host_http_bodies["launches/upcoming"] = lj;
    sat::net::wind_next = sat::net::launch_next = 0;
    sat::net::do_wind(sat_host_now);
    sat::net::do_launches(sat_host_now);
    sat::net::pending.wind.t = sat_host_now - 60;  // the canned samples are old; pretend they are new
    sat::tick();
    printf("wind: Bz %.1f Bt %.1f v %.0f n %.1f; launches %zu\n", sat::live.wind.bz, sat::live.wind.bt, sat::live.wind.speed,
           sat::live.wind.density, sat::live.launches.size());
    CHECK(fabs(sat::live.wind.bz + 8.0f) < 0.01f && fabs(sat::live.wind.speed - 520) < 0.1f && sat::live.launches.size() == 3,
          "wind/launches");
    CHECK(sat::wind_warning(sat_host_now), "wind warning");
    {  // UI-80c: a launch's links come from its own reply: the best-ranked https video, else the best info page
      host_http_bodies["/launches/abc-123/"] =
          "{\"vid_urls\":[{\"priority\":10,\"url\":\"https://example.com/b\"},{\"priority\":2,\"url\":\"https://www.youtube.com/watch?v=abc\"},{\"priority\":1,\"url\":\"http://insecure.example/x\"}],"
          "\"info_urls\":[{\"priority\":5,\"url\":\"https://www.nasa.gov/page\"}]}";
      host_http_bodies["/launches/def-456/"] = "{\"vid_urls\":[],\"info_urls\":[{\"priority\":5,\"url\":\"https://www.nasa.gov/page\"}]}";
      host_http_bodies["/launches/ghi-789/"] = "{\"vid_urls\":[],\"info_urls\":[]}";
      static char lbuf[8192];
      sat::pvector<sat::net::LaunchRec> v;
      const char *ids[3] = {"abc-123", "def-456", "ghi-789"};
      for (int i = 0; i < 3; i++) {
        sat::net::LaunchRec r;
        snprintf(r.id, sizeof(r.id), "%s", ids[i]);
        snprintf(r.name, sizeof(r.name), "L%d", i);
        r.net = sat_host_now + (5 + i) * 3600.0;
        v.push_back(r);
      }
      sat::net::launch_links(v, lbuf, sat_host_now);  // (two calls per refresh)
      CHECK(!strcmp(v[0].watch, "https://www.youtube.com/watch?v=abc"), "launch links: best video (%s)", v[0].watch);
      CHECK(!strcmp(v[1].watch, "https://www.nasa.gov/page"), "launch links: else the info page (%s)", v[1].watch);
      CHECK(v[2].watch[0] == 0, "launch links: only two calls a refresh, none for the third yet");
      sat::net::launch_links(v, lbuf, sat_host_now + 60);
      CHECK(v[2].watch[0] == 0, "launch links: no video or info link, no QR link");
      CHECK(!strcmp(v[0].watch, "https://www.youtube.com/watch?v=abc"), "launch links: kept (%s)", v[0].watch);
    }
    sat::Alert al[sat::MAX_ALERTS];
    const int na = sat::collect_alerts(sat_host_now, al, sat::MAX_ALERTS);
    bool kod = false, fl = false;
    for (int i = 0; i < na; i++) {
      printf("  alert: %s\n", al[i].text);
      kod |= strstr(al[i].text, "Minotaur IV from Pacific Spaceport Complex in 5h") != nullptr;
      fl |= strstr(al[i].text, "Falcon 9 launches in 40m") != nullptr;
    }
    CHECK(kod && fl, "launch alerts");
    {  // UI-54 a launch 2 days out alerts too; UI-54c space events within 3 days
      char ej[1600], te1[32], te2[32], te3[32];
      iso(sat_host_now + 2 * 86400 + 3600, te1); iso(sat_host_now + 5 * 86400, te2); iso(sat_host_now + 26 * 3600, te3);
      snprintf(ej, sizeof(ej), "{\"count\":3,\"results\":["
        "{\"name\":\"SpaceX Crew-12 Crew Dragon Undocking\",\"date\":\"%s\",\"type\":{\"id\":8,\"name\":\"Spacecraft Undocking\"},\"date_precision\":{\"abbrev\":\"MIN\"},\"location\":\"International Space Station\","
        "\"vid_urls\":[{\"priority\":11,\"url\":\"https://plus.nasa.gov/scheduled-video/crew-12-undocking/\"},{\"priority\":10,\"url\":\"https://www.youtube.com/watch?v=-jPQmjMWy9I\"}]},"
        "{\"name\":\"Far Away Docking\",\"date\":\"%s\",\"type\":{\"id\":2,\"name\":\"Docking\"},\"date_precision\":{\"abbrev\":\"MIN\"}},"
        "{\"name\":\"Vague Month Event\",\"date\":\"%s\",\"type\":{\"id\":16,\"name\":\"Orbital Insertion\"},\"date_precision\":{\"abbrev\":\"M\"}}]}",
        te1, te2, te3);
      host_http_bodies["events/upcoming"] = ej;
      sat::net::event_next = 0;
      sat::net::do_events(sat_host_now);
      sat::tick();
      CHECK(sat::live.events.size() == 3, "events parsed (%zu)", sat::live.events.size());
      CHECK(!strcmp(sat::live.events[1].watch, "https://www.youtube.com/watch?v=-jPQmjMWy9I"),  // (sorted by time: the undocking is second)
            "event webcast: the best-ranked link (UI-80b): '%s'", sat::live.events[1].watch);
      const int n2 = sat::collect_alerts(sat_host_now, al, sat::MAX_ALERTS);
      bool und = false, far = false, vague = false;
      for (int i = 0; i < n2; i++) {
        printf("  alert: %s\n", al[i].text);
        und |= strstr(al[i].text, "SpaceX Crew-12 Crew Dragon Undocking in 2d 1h") != nullptr;
        far |= strstr(al[i].text, "Far Away") != nullptr;
        vague |= strstr(al[i].text, "Vague") != nullptr;
      }
      CHECK(und && !far && !vague, "event alerts: within 3 days, exact times only");
      const auto st0 = sat::live.status;
      sat::live.status.error[0] = 0;  // the test data's CelesTrak error would hide the alerts
      sat::live.status.loaded = sat_host_now - 60;
      for (int k = 0; k < 12; k++) {  // a render of each alert as the status line rotates
        sat::draw_hud(sat_host_now + k * sat::ALERT_ROTATE_S);
        if (strstr(lv_label_get_text(sat::ui.w.status), "Undocking")) {
          lv_obj_invalidate(lv_screen_active());
          lv_refr_now(disp);
          save_ppm(OUT_DIR "/renders/r16_event_alert.ppm");
          // UI-41d: a tap on the alert opens its details card
          lv_obj_send_event(sat::alert_zone, LV_EVENT_CLICKED, nullptr);
          printf("event details: %s\n%s\n", lv_label_get_text(sat::ui.card_title), lv_label_get_text(sat::ui.card_body));
          CHECK(sat::ui.sel_kind == sat::K_INFO && strstr(lv_label_get_text(sat::ui.card_body), "SpaceX Crew-12 Crew Dragon Undocking") &&
                strstr(lv_label_get_text(sat::ui.card_body), "International Space Station"), "event alert tap: details card");
          {  // UI-80b: the QR code button, centred under the text
            lv_obj_update_layout(sat::ui.card);
            lv_area_t qa, ca;
            lv_obj_get_coords(sat::ui.card_qr, &qa);
            lv_obj_get_coords(sat::ui.card, &ca);
            const int off = (qa.x1 + qa.x2) / 2 - (ca.x1 + ca.x2) / 2;
            CHECK(!lv_obj_has_flag(sat::ui.card_qr, LV_OBJ_FLAG_HIDDEN) && std::abs(off) <= 2,
                  "event card: the QR code button, centred (off by %d)", off);
          }
          {  // UI-80d: a tap on the button shows the code (white all over, 424 px), a tap on that closes it
            const uint32_t before = lv_obj_get_child_count(lv_layer_top());
            lv_obj_send_event(sat::ui.card_qr, LV_EVENT_CLICKED, nullptr);
            lv_obj_t *big = sat::qr_big;
            if (big)
              lv_obj_update_layout(big);
            CHECK(big != nullptr && lv_obj_get_child_count(lv_layer_top()) == before + 1 && lv_obj_get_width(big) == 480 && lv_obj_get_child_count(big) == 2,
                  "a tap on the event card's QR button shows the full-screen code");
            if (big) {
              lv_obj_update_layout(big);
              lv_obj_t *q = lv_obj_get_child(big, 0);
              CHECK(lv_obj_get_width(q) == 424, "the enlarged QR code is 424 px (%d)", (int) lv_obj_get_width(q));
              lv_obj_invalidate(lv_screen_active());
              lv_refr_now(disp);
              save_ppm(OUT_DIR "/renders/r16_event_qr_big.ppm");
              lv_obj_send_event(big, LV_EVENT_CLICKED, nullptr);
            }
            CHECK(sat::qr_big == nullptr && lv_obj_get_child_count(lv_layer_top()) == before && sat::qr_big_timer == nullptr, "a tap on the enlarged code closes it");
          }
          lv_obj_invalidate(lv_screen_active());
          lv_refr_now(disp);
          save_ppm(OUT_DIR "/renders/r16_event_details.ppm");
          sat::deselect();
          break;
        }
      }
      {  // UI-54d: launch and event alerts carry their country's flag
        static sat::Alert fa[sat::MAX_ALERTS];
        const int nf = sat::collect_alerts(sat_host_now, fa, sat::MAX_ALERTS);
        int launch_flags = 0, event_flags = 0;
        for (int i = 0; i < nf; i++) {
          if (fa[i].info == sat::AI_LAUNCH && fa[i].flag == sat::card_flag_for("USA")) launch_flags++;
          if (fa[i].info == sat::AI_EVENT && fa[i].flag == sat::card_flag_for("USA")) event_flags++;
        }
        CHECK(launch_flags >= 1 && event_flags >= 1, "alert flags: launches %d, events %d", launch_flags, event_flags);
      }
      for (int k = 0; k < 12; k++) {  // and a launch alert
        sat::draw_hud(sat_host_now + k * sat::ALERT_ROTATE_S);
        if (strstr(lv_label_get_text(sat::ui.w.status), "launches in") || strstr(lv_label_get_text(sat::ui.w.status), " from ")) {
          lv_obj_send_event(sat::alert_zone, LV_EVENT_CLICKED, nullptr);
          printf("launch details: %s\n%s\n", lv_label_get_text(sat::ui.card_title), lv_label_get_text(sat::ui.card_body));
          CHECK(sat::ui.sel_kind == sat::K_INFO && strstr(lv_label_get_text(sat::ui.card_body), "Status:") &&
                strstr(lv_label_get_text(sat::ui.card_body), "From "), "launch alert tap: details card");
          CHECK(sat::ui.card_flag && !lv_obj_has_flag(sat::ui.card_flag, LV_OBJ_FLAG_HIDDEN) &&
                lv_image_get_src(sat::ui.card_flag) == sat::card_flag_for("USA"), "launch card flag");
          lv_obj_invalidate(lv_screen_active());
          lv_refr_now(disp);
          save_ppm(OUT_DIR "/renders/r16_launch_details.ppm");
          sat::deselect();
          break;
        }
      }
      {  // a planet alert opens the planet's own card; no alert: the tap is not taken
        sat::Alert pa = {};
        snprintf(pa.text, sizeof(pa.text), "Jupiter visible - SE, 30\xC2\xB0 up");
        int shown_p = -1;  // one on the map (planet alerts only come for those)
        for (int q = 0; q < sat::planets::N_PLANETS && shown_p < 0; q++)
          if (sat::ui.planet_shown[q]) shown_p = q;
        pa.kind = sat::K_PLANET, pa.id = shown_p < 0 ? 0 : shown_p, pa.col = 0xFFFFFF;
        sat::shown_alert = pa;
        sat::shown_alert_ok = true;
        lv_obj_send_event(sat::alert_zone, LV_EVENT_CLICKED, nullptr);
        CHECK(shown_p < 0 || (sat::ui.sel_kind == sat::K_PLANET && sat::ui.sel_id == shown_p), "planet alert tap: planet card (%d)", shown_p);
        sat::deselect();
        sat::shown_alert_ok = false;
        lv_obj_send_event(sat::alert_zone, LV_EVENT_CLICKED, nullptr);
        CHECK(!sat::card_open(), "no alert: tap ignored");
      }
      {  // UI-41e: launch and docking alerts each have their own switch
        auto count = [&](const char *what) {
          static sat::Alert xa[sat::MAX_ALERTS];
          const int nx = sat::collect_alerts(sat_host_now, xa, sat::MAX_ALERTS);
          int c = 0;
          for (int i = 0; i < nx; i++) c += strstr(xa[i].text, what) != nullptr;
          return c;
        };
        const int l0 = count("launches in") + count(" from "), e0 = count("Undocking");
        sat::set_alert_kinds(true, false, true);
        const int l1 = count("launches in") + count(" from "), e1 = count("Undocking");
        sat::set_alert_kinds(true, true, false);
        const int l2 = count("launches in") + count(" from "), e2 = count("Undocking");
        sat::set_alert_kinds(true, true, true);
        CHECK(l0 > 0 && e0 > 0 && l1 == 0 && e1 == e0 && l2 == l0 && e2 == 0, "alert kinds %d/%d %d/%d %d/%d", l0, e0, l1, e1, l2, e2);
      }
      {  // BOOT-3: the pools made after setup sit where ui_build left room for them
        bool ok = sat::pools_ready();
        for (int i = 0; ok && i < sat::STARLINK_POOL; i++)
          ok = lv_obj_get_index(sat::ui.starlink[i].dot) == sat::ui.pool_at + i;
        for (int k = 0; ok && k < sat::SAT_POOL; k++)
          ok = lv_obj_get_index(sat::ui.sats[k].dot) == sat::ui.pool_at + sat::STARLINK_POOL + k &&
               lv_obj_get_index(sat::ui.sats[k].label) == sat::ui.pool_at + sat::STARLINK_POOL + sat::SAT_POOL + k;
        CHECK(ok && lv_obj_get_index(sat::ui.iss.dot) > sat::ui.pool_at + sat::STARLINK_POOL + 2 * sat::SAT_POOL - 1,
              "marker pool order");
      }
      {  // UI-72: after a minute untouched, a card and the picture viewer close
        sat::select_object(sat::K_MOON, 0);
        sat::idle_close();
        CHECK(!sat::card_open(), "idle closes the card");
        sat::img_view_open_now(0);
        sat::idle_close();
        CHECK(!sat::img_view_open(), "idle closes the picture viewer");
      }
      {  // UI-41d: the tap zone covers the header's left part, not the counts or the map
        auto hit = [&](int x, int y) { lv_point_t pt = {x, y}; return lv_indev_search_obj(lv_screen_active(), &pt); };
        CHECK(sat::alert_zone && hit(10, 5) == sat::alert_zone && hit(390, 50) == sat::alert_zone &&
              hit(30, 40) == sat::alert_zone && hit(240, 120) != sat::alert_zone && hit(460, 40) != sat::alert_zone,
              "alert tap zone");
        for (lv_obj_t *ic : {sat::ui.aurora_icon, sat::ui.alert_img}) {  // and on either icon slot
          lv_area_t c;
          lv_obj_get_coords(ic, &c);
          const bool was = lv_obj_has_flag(ic, LV_OBJ_FLAG_HIDDEN);
          lv_obj_remove_flag(ic, LV_OBJ_FLAG_HIDDEN);
          CHECK(hit((c.x1 + c.x2) / 2, (c.y1 + c.y2) / 2) == sat::alert_zone, "a tap on the alert icon reaches the zone");
          if (was) lv_obj_add_flag(ic, LV_OBJ_FLAG_HIDDEN);
        }
      }
      {  // UI-41f: the Moon's alerts follow Lunar, not Sky events
        auto counts = [&](int &moon, int &other) {
          static sat::Alert xa[sat::MAX_ALERTS];
          // half a day before the next full Moon (sev.full_t), when its alert is up
          const double tm = sat::sev.full_t > sat_host_now ? sat::sev.full_t - 43200 : sat_host_now;
          const int nx = sat::collect_alerts(tm, xa, sat::MAX_ALERTS);
          moon = other = 0;
          for (int i = 0; i < nx; i++) (xa[i].col == sat::C_MOON ? moon : other)++;
        };
        int m0, o0, m1, o1, m2, o2;
        counts(m0, o0);
        sat::set_lunar_alerts(false);
        counts(m1, o1);
        sat::set_lunar_alerts(true);
        sat::set_sky_alerts(false);
        counts(m2, o2);
        sat::set_sky_alerts(true);
        printf("lunar alerts: on %d/%d, Lunar off %d/%d, Sky events off %d/%d (moon/other)\n", m0, o0, m1, o1, m2, o2);
        CHECK(m0 > 0 && m1 == 0 && o1 == o0 && m2 == m0, "Lunar switch");
      }
      {  // UI-52b: Space stations off hides both stations and their list rows
        sat::set_stations(false);
        CHECK(!sat::ui.iss.up && !sat::ui.css.up && !sat::ui.iss.shown, "stations hidden");
        sat::set_stations(true);
        CHECK(sat::ui.iss.id < 0 || sat::ui.iss.up || sat::ui.iss_azel.el < 0, "ISS back");
      }
      if (getenv("ALERT_INV")) {  // what an alert switch redraws
        static std::vector<lv_area_t> inv;
        lv_display_add_event_cb(disp, [](lv_event_t *e) {
            if (const lv_area_t *ar = (const lv_area_t *) lv_event_get_param(e)) inv.push_back(*ar);
          }, LV_EVENT_INVALIDATE_AREA, nullptr);
        double tt = sat_host_now;
        sat::draw_hud(tt);
        lv_refr_now(disp);
        for (int k = 1; k <= 6; k++) {
          inv.clear();
          g_flush_px = 0;
          tt += sat::ALERT_ROTATE_S;
          sat::draw_hud(tt);
          auto a0 = std::chrono::steady_clock::now();
          lv_refr_now(disp);
          const double us = std::chrono::duration<double, std::micro>(std::chrono::steady_clock::now() - a0).count();
          printf("ALERT_INV switch to \"%s\": %ld px flushed, %.0f us\n", lv_label_get_text(sat::ui.w.status), g_flush_px, us);
          for (const auto &ar : inv)
            printf("   inval %d,%d-%d,%d (%d px)\n", (int) ar.x1, (int) ar.y1, (int) ar.x2, (int) ar.y2, (int) lv_area_get_size(&ar));
        }
      }
      sat::live.status = st0;
    }
    printf("next launch: %s\n", sat::next_launch_text().c_str());
    // UI-54b: Launch Library refuses (429): RocketLaunch.Live's free feed fills in
    {
      const std::string ll = host_http_bodies["launches/upcoming"];
      host_http_bodies["launches/upcoming"] = "HTTP429";
      char ta[32], tb[32];
      auto isom = [](double t, char *b) { time_t tt = (time_t) t; struct tm g; gmtime_r(&tt, &g); strftime(b, 32, "%Y-%m-%dT%H:%MZ", &g); };
      isom(sat_host_now + 3 * 3600, ta);
      isom(sat_host_now + 20 * 60, tb);
      char rj[1600];
      snprintf(rj, sizeof(rj), "{\"valid_auth\":false,\"count\":3,\"result\":["
        "{\"name\":\"NROL-97\",\"t0\":\"%s\",\"win_open\":null,\"sort_date\":\"1\",\"result\":-1,\"vehicle\":{\"name\":\"Falcon Heavy\"},\"pad\":{\"location\":{\"name\":\"Kennedy Space Center\",\"state\":\"FL\",\"country\":\"United States\"}}},"
        "{\"name\":\"Kodiak Test\",\"t0\":null,\"win_open\":\"%s\",\"sort_date\":\"1\",\"result\":-1,\"vehicle\":{\"name\":\"Minotaur IV\"},\"pad\":{\"location\":{\"name\":\"Pacific Spaceport Complex\",\"state\":\"AK\",\"country\":\"United States\"}}},"
        "{\"name\":\"Someday\",\"t0\":null,\"win_open\":null,\"sort_date\":\"%.0f\",\"result\":-1,\"vehicle\":{\"name\":\"Neutron\"},\"pad\":{\"location\":{\"name\":\"Wallops Island\",\"state\":\"VA\",\"country\":\"United States\"}}}]}",
        tb, ta, sat_host_now + 40 * 86400);
      host_http_bodies["rocketlaunch.live/json/launches/next"] = rj;
      sat::net::launch_next = 0;
      sat::net::do_launches(sat_host_now);
      sat::tick();
      const auto &L = sat::live.launches;
      printf("backup launches %zu: %s / %s / %s\n", L.size(), L.size() > 0 ? L[0].name : "", L.size() > 1 ? L[1].name : "",
             L.size() > 2 ? L[2].status : "");
      CHECK(L.size() == 3 && !strcmp(L[0].name, "Falcon Heavy | NROL-97") && !strcmp(L[0].status, "Go") &&
                fabs(L[0].net - (floor((sat_host_now + 20 * 60) / 60) * 60)) < 1 && !strcmp(L[0].where, "Kennedy Space Center, FL") &&
                fabs(L[1].lat - 57.43f) < 0.01f && !strcmp(L[2].status, "TBD") && sat::net::launch_next > sat_host_now + 3600,
            "launches from RocketLaunch.Live when Launch Library refuses");
      host_http_bodies["launches/upcoming"] = ll;
      host_http_bodies.erase("rocketlaunch.live/json/launches/next");
      sat::net::launch_next = 0;
      sat::net::do_launches(sat_host_now);
      sat::tick();
    }
    sat::draw_list(sat_host_now);
    lv_obj_invalidate(lv_screen_active()); lv_refr_now(disp);
    // UI-56 deep-sky card and the map ring
    for (int i = 0; i < sat::ev::N_DSO; i++) if (!strcmp(sat::ev::DSO[i].cat, "M31")) {
      sat::select_object(sat::K_DSO, i);
      printf("DSO card: %s\n%s\n", lv_label_get_text(sat::ui.card_title), lv_label_get_text(sat::ui.card_body));
      CHECK(strstr(lv_label_get_text(sat::ui.card_title), "Andromeda Galaxy (M31)"), "dso card");
      lv_obj_invalidate(lv_screen_active()); lv_refr_now(disp);
      save_ppm(OUT_DIR "/renders/r7_dsocard.ppm");
    }
    printf("DSO on the map: %zu\n", sat::ui.dso_pts.size());
    // UI-57 finder for Jupiter: heading pointing at it -> straight ahead
    sat::deselect();
    sat::finder_open_for(sat::K_PLANET, 3, "Jupiter");
    CHECK(sat::sv.holds == 1 && sat::sv.n_under > 0 && !lv_obj_is_visible(sat::ui.w.sky),
          "PERF-22: the finder hides the map under it (holds %d, %d objects)", sat::sv.holds, sat::sv.n_under);
    float az, el;
    CHECK(sat::finder_target(sat_host_now, az, el), "finder target");
    sat::finder_update(az - 60);  // display pointing 60 deg left of it
    printf("finder: %s / %s\n", lv_label_get_text(sat::fnd.turn), lv_label_get_text(sat::fnd.up));
    CHECK(strstr(lv_label_get_text(sat::fnd.turn), "Turn right 60"), "finder turn");
    lv_obj_invalidate(lv_screen_active()); lv_refr_now(disp);
    save_ppm(OUT_DIR "/renders/r7_finder.ppm");
    sat::finder_update(az + 3);
    CHECK(strstr(lv_label_get_text(sat::fnd.turn), "Straight ahead"), "finder ahead");
    lv_obj_invalidate(lv_screen_active()); lv_refr_now(disp);
    save_ppm(OUT_DIR "/renders/r7_finder_ahead.ppm");
    sat::finder_close();
    CHECK(sat::sv.holds == 0 && sat::sv.n_under == 0 && lv_obj_is_visible(sat::ui.w.sky),
          "PERF-22: the map is back after the finder closes (holds %d, %d objects)", sat::sv.holds, sat::sv.n_under);
      {  // UI-15a: the map follows the compass calmly (no redraw for a press on the screen)
        CHECK(!sat::heading_update_due(4.0f, 99999, 99999), "heading: under 5 degrees is ignored");
        CHECK(sat::heading_update_due(6.0f, 99999, 99999), "heading: a real change is applied when idle");
        CHECK(!sat::heading_update_due(6.0f, 500, 99999), "heading: at most one redraw in 1.5 s");
        CHECK(!sat::heading_update_due(8.0f, 99999, 200), "heading: not while a finger is on the screen");
        CHECK(sat::heading_update_due(45.0f, 100, 100), "heading: a big swing is followed at once");
        CHECK(sat::heading_update_due(-170.0f, 100, 100), "heading: either way round");
      }
    {  // UI-29b: fixed texts follow the distance unit
      const bool was = sat::ui.miles;
      sat::ui.miles = false;
      CHECK(!strcmp(sat::units_text("Olympus Mons, {km:22} high; {kmh:2,000}; {km:1.39 million} across; {km2:2,000}"),
                    "Olympus Mons, 22 km high; 2,000 km/h; 1.39 million km across; 2,000 km2"), "units: km");
      sat::ui.miles = true;
      const char *m = sat::units_text("{km:22} {kmh:2,000} {km:1.39 million} {km2:2,000} {km:384,400} {km:280,000}");
      CHECK(!strcmp(m, "14 mi 1,240 mph 0.86 million mi 772 sq mi 239,000 mi 174,000 mi"), "units: miles (%s)", m);
      sat::ui.miles = was;
    }
    {  // UI-86: a swipe steps along the planets strip (Mercury, Venus, Earth, Mars ... Pluto) and wraps
      namespace p = sat::planets;
      const int V = sat::VIEW_PLANET;
      CHECK(sat::planet_swipe_target(V + p::MERCURY, 1) == V + p::VENUS, "swipe: Mercury -> Venus");
      CHECK(sat::planet_swipe_target(V + p::VENUS, 1) == sat::net::IMG_EARTH, "swipe: Venus -> Earth");
      CHECK(sat::planet_swipe_target(sat::net::IMG_EARTH, 1) == V + p::MARS, "swipe: Earth -> Mars");
      CHECK(sat::planet_swipe_target(V + p::MARS, -1) == sat::net::IMG_EARTH, "swipe: Mars back to Earth");
      CHECK(sat::planet_swipe_target(V + p::N_PLANETS + 2, 1) == V + p::MERCURY, "swipe: Pluto wraps to Mercury");
      CHECK(sat::planet_swipe_target(V + p::MERCURY, -1) == V + p::N_PLANETS + 2, "swipe: Mercury wraps back to Pluto");
      CHECK(sat::planet_swipe_target(sat::net::IMG_SUN, 1) < 0, "swipe: not on the Sun tab");
      {  // UI-86b: the Alaska tab swaps Poker Flat and the NOAA region (only where there is a region)
        const bool reg = sat::my_region() != nullptr;
        CHECK(sat::planet_swipe_target(sat::net::IMG_ALLSKY, 1) == (reg ? (int) sat::net::IMG_REGION : -1), "swipe: Poker Flat -> NOAA");
        CHECK(sat::planet_swipe_target(sat::net::IMG_REGION, -1) == (reg ? (int) sat::net::IMG_ALLSKY : -1), "swipe: NOAA -> Poker Flat");
      }
    }
    {  // UI-16c: the Settings heading field follows the compass while it owns the heading
      lv_obj_t *ta = lv_textarea_create(lv_screen_active());
      lv_textarea_set_text(ta, "7");
      lv_obj_t *stl = lv_label_create(lv_screen_active());
      sat::settings_bind(ta, nullptr, nullptr, nullptr, stl);
      const float h0 = sat::ui.heading;
      sat::set_heading(123);  // unlocked: the user's field is left alone
      CHECK(!strcmp(lv_textarea_get_text(ta), "7"), "UI-16c: an unlocked heading field keeps its text (%s)", lv_textarea_get_text(ta));
      sat::set_locks(false, true);
      sat::set_heading(301.4f);
      CHECK(!strcmp(lv_textarea_get_text(ta), "301"), "UI-16c: the locked heading field follows the compass (%s)", lv_textarea_get_text(ta));
      sat::settings_tab_now = 1;
      sat::settings_note_refresh();
      CHECK(!strcmp(lv_label_get_text(stl), "Heading from compass"), "UI-16c: the lock note shows on the Location tab (%s)", lv_label_get_text(stl));
      sat::settings_tab_now = 0;
      sat::settings_note_refresh();
      CHECK(lv_label_get_text(stl)[0] == 0, "UI-16c: ...and not on the other tabs (%s)", lv_label_get_text(stl));
      sat::set_locks(false, false);
      sat::settings_tab_now = 0;
      sat::settings_bind(nullptr, nullptr, nullptr, nullptr, nullptr);
      lv_obj_delete(stl);
      lv_obj_delete(ta);
      sat::set_heading(h0);
    }
    sat::live.launches.clear();
    sat::live.wind = sat::net::SolarWind();
  }
  {  // ---- 4.5.20: UI-58 OVATION aurora chance, UI-59 SUVI Sun image
    const double day_now = sat_host_now;
    const auto &cfg0 = sat::config();
    auto mkjson = [&](double t, int peak) {
      auto pct = [&](double la) { return std::max(0.0, peak - 8.0 * fabs(la - 66.0)); };
      std::string oj = "{\"Observation Time\": \"";
      char ts[40];
      { time_t tt = (time_t) (t - 1200); struct tm g; gmtime_r(&tt, &g); strftime(ts, sizeof(ts), "%Y-%m-%dT%H:%M:%SZ", &g); }
      oj += ts; oj += "\", \"Forecast Time\": \"";
      { time_t tt = (time_t) (t + 1800); struct tm g; gmtime_r(&tt, &g); strftime(ts, sizeof(ts), "%Y-%m-%dT%H:%M:%SZ", &g); }
      oj += ts; oj += "\", \"Data Format\": \"[Longitude, Latitude, Aurora]\", \"coordinates\": [";
      for (int lo = 0; lo < 360; lo++)
        for (int la = -90; la <= 90; la++) {
          char b[32];
          snprintf(b, sizeof(b), "%s[%d, %d, %d]", lo || la > -90 ? ", " : "", lo, la, (int) lround(pct(la)));
          oj += b;
        }
      return oj + "], \"type\": \"MultiPoint\"}";
    };
    auto pctw = [](double la) { return std::max(0.0, 60.0 - 8.0 * fabs(la - 66.0)); };
    sat::net::jc = sat::net::cfg;
    // daylight: no download
    const bool day = sat::astro::compute(day_now, cfg0.lat, cfg0.lon, cfg0.alt_m).sun.el > -6;
    host_http_bodies["ovation_aurora_latest.json"] = mkjson(day_now, 60);
    host_last_url.clear();
    sat::net::ovation_next = 0;
    sat::net::do_ovation(day_now);
    printf("OVATION in daylight (%d): url '%s'\n", day, host_last_url.c_str());
    if (day)
      CHECK(host_last_url.find("ovation") == std::string::npos, "no OVATION download in daylight");
    {  // a daylight hour: never fetched
      double tl = day_now;
      while (tl < day_now + 86400 && sat::astro::compute(tl, cfg0.lat, cfg0.lon, cfg0.alt_m).sun.el < 5) tl += 600;
      host_last_url.clear();
      sat::net::ovation_next = 0;
      sat::net::do_ovation(tl);
      CHECK(host_last_url.empty(), "daylight: no OVATION download (%s)", host_last_url.c_str());
    }
    // the next dark hour
    double td = day_now;
    while (td < day_now + 86400 && sat::astro::compute(td, cfg0.lat, cfg0.lon, cfg0.alt_m).sun.el > -14) td += 600;
    sat_host_now = td;
    sat::tick();
    printf("dark at +%.1f h, Kp gate %.2f\n", (td - day_now) / 3600, sat::net::kp_gate);
    // quiet night: a weak oval, no wind warning, Kp below the gate -> 75 min
    sat::net::wind_seen = sat::net::SolarWind();
    const float gate_was = sat::net::kp_gate;
    sat::net::kp_gate = 9;  // whatever the canned Kp says, quiet
    host_http_bodies["ovation_aurora_latest.json"] = mkjson(td, 8);
    sat::net::ov_seen = sat::net::AuroraChance();
    sat::net::ovation_next = 0;
    sat::net::do_ovation(td);
    CHECK(!sat::net::ovation_active_last && fabs(sat::net::ovation_next - td - sat::net::OVATION_QUIET_S) < 1, "quiet: 75 min");
    host_last_url.clear();
    sat::net::do_ovation(td + 600);
    CHECK(host_last_url.empty(), "quiet: not due after 10 min");
    // a solar wind warning 20 min later wakes it at once
    sat::net::wind_seen.t = td + 1200; sat::net::wind_seen.bz = -12; sat::net::wind_seen.speed = 600;
    host_http_bodies["ovation_aurora_latest.json"] = mkjson(td, 60);
    sat::net::do_ovation(td + 1260);
    printf("wake-up: url '%s', active %d, next in %.0f min\n", host_last_url.c_str(), sat::net::ovation_active_last,
           (sat::net::ovation_next - td - 1260) / 60);
    CHECK(host_last_url.find("ovation") != std::string::npos && sat::net::ovation_active_last &&
          fabs(sat::net::ovation_next - td - 1260 - sat::net::OVATION_ACTIVE_S) < 1, "wind warning wakes the aurora fetch");
    sat::net::kp_gate = gate_was;
    sat::net::wind_seen = sat::net::SolarWind();
    sat::tick();
    const double olat = sat::net::cfg.lat;
    const double fy = olat - floor(olat);
    const double want = lround(pctw(floor(olat))) * (1 - fy) + lround(pctw(floor(olat) + 1)) * fy;
    char oc[48];
    sat::ovation_text(oc, sizeof(oc));
    printf("OVATION: here %.1f (want %.1f) view %.0f az %.0f: \"%s\"\n", sat::live.ovation.here, want,
           sat::live.ovation.view, sat::live.ovation.view_az, oc);
    CHECK(fabs(sat::live.ovation.here - want) < 0.05 && sat::live.ovation.view == 60 && !strcmp(oc + strlen(oc) - 5, "low N") &&
          sat::aurora_chance() > 0, "ovation chance");
    // the nowcast alert
    {
      sat::aur.until = 0;
      sat::aurora_update(td);
      sat::Alert al2[sat::MAX_ALERTS];
      const int n2 = sat::collect_alerts(td, al2, sat::MAX_ALERTS);
      bool now_alert = false;
      for (int i = 0; i < n2; i++) {
        printf("  alert @dark: %s\n", al2[i].text);
        now_alert |= strstr(al2[i].text, "Aurora likely now - 25% overhead, 60% low N") != nullptr;
      }
      printf("aurora @dark: dark %d show %d likely %d nowcast %d kp %.1f\n", sat::aur.dark_now, sat::aur.show, sat::aur.likely,
             sat::aur.nowcast, sat::aur.kp);
      CHECK(sat::aur.dark_now && now_alert, "ovation nowcast alert");
    }
    // the Sun card: chance line, "Sun image" button, the picture requested
    using sat::net::IMG_SUN;
    using sat::net::IMG_MOON;
    sat::select_object(sat::K_SUN, 0);
    printf("Sun card:\n%s\n", lv_label_get_text(sat::ui.card_body));
    CHECK(strstr(lv_label_get_text(sat::ui.card_body), "Aurora chance ") && !lv_obj_has_flag(sat::ui.card_img_btn, LV_OBJ_FLAG_HIDDEN) &&
          !strcmp(lv_label_get_text(sat::ui.card_img_lbl), "Image") && sat::img_req[IMG_SUN].asked, "sun card chance + button");
    lv_obj_invalidate(lv_screen_active()); lv_refr_now(disp);
    save_ppm(OUT_DIR "/renders/r8_suncard.ppm");
    // the viewer while the picture downloads (the host runs jobs at once: hold that state)
    auto hold_loading = [](int k, uint8_t stage, int32_t got, int32_t tot) {
      sat::img_req[k].asked = true;
      sat::img_req[k].seq = sat::live.img[k].seq;
      sat::img_req[k].at = sat_host_now;
      sat::net::img_stage_kind = (uint8_t) k;
      sat::net::img_stage = stage;
      sat::net::img_bytes = got;
      sat::net::img_total = tot;
    };
    sat::deselect();
    sat::img_view_open_now(IMG_SUN);
    hold_loading(IMG_SUN, sat::net::STG_DOWNLOAD, 520 * 1024, 1124 * 1024);
    sat::img_view_update(sat_host_now);
    lv_refr_now(disp);
    printf("sun view (loading): \"%s\" bar %d\n", lv_label_get_text(sat::sv.msg), (int) lv_bar_get_value(sat::sv.bar));
    CHECK(strstr(lv_label_get_text(sat::sv.msg), "46%  -  520 of 1124 KB") && lv_bar_get_value(sat::sv.bar) == 46 &&
          !lv_obj_has_flag(sat::sv.bar, LV_OBJ_FLAG_HIDDEN), "sun view progress");
    save_ppm(OUT_DIR "/renders/r8_sunload.ppm");
    sat::net::img_stage = sat::net::STG_IDLE;
    // GOES SUVI 304: the frame list names each exposure; the newest that shows the Sun is used
    auto suvi_name = [](double t) { char b[96]; time_t tt = (time_t) t; struct tm g; gmtime_r(&tt, &g);
      strftime(b, sizeof(b), "or_suvi-l2-ci304_g19_s%Y%m%dT%H%M%SZ_e%Y%m%dT%H%M%SZ_v1-0-2.png", &g); return std::string(b); };
    auto suvi_list = [&](std::initializer_list<double> ts) { std::string j = "[";
      for (double t : ts) j += std::string(j.size() > 1 ? "," : "") + "{\"url\":\"/images/animations/suvi/primary/304/" + suvi_name(t) + "\"}";
      host_http_bodies["suvi-primary-304.json"] = j + "]"; };
    const double t3 = floor(sat_host_now - 900), t1 = floor(sat_host_now - 420), t2 = floor(sat_host_now - 60), t4 = floor(sat_host_now - 20);
    const std::string good = slurp(HOST_DIR "/fixtures/suvi_good.png"), dark = slurp(HOST_DIR "/fixtures/suvi_dark.png");
    host_http_bodies[suvi_name(t3)] = good;
    host_http_bodies[suvi_name(t1)] = good;
    suvi_list({t3, t1});
    sat::net::do_image(IMG_SUN);
    printf("progress after: %ld of %ld\n", (long) sat::net::img_bytes, (long) sat::net::img_total);
    CHECK(sat::net::img_total > 100000 && sat::net::img_bytes == sat::net::img_total && sat::net::img_stage == sat::net::STG_IDLE,
          "download progress counted");
    sat::tick();
    const auto &si = sat::live.img[IMG_SUN];
    printf("sun image: ok %d obs %.0f (want %.0f) src %s err '%s' px %p\n", si.ok, si.obs, t1, si.src, si.err,
           (void *) sat::live.img_px[IMG_SUN]);
    CHECK(si.ok && sat::live.img_px[IMG_SUN] && fabs(si.obs - t1) < 1 && !strcmp(si.src, "GOES-19") && !si.shadow,
          "sun image decoded");
    if (sat::live.img_px[IMG_SUN]) {
      const uint16_t mid = sat::live.img_px[IMG_SUN][180 * 360 + 180];
      CHECK((mid >> 11) > 20, "sun image centre is bright (%04x)", mid);
    }
    sat::img_view_update(sat_host_now);
    lv_obj_invalidate(lv_screen_active()); lv_refr_now(disp);
    printf("sun view: \"%s\" / \"%s\"\n", lv_label_get_text(sat::sv.cap1), lv_label_get_text(sat::sv.cap2));
    CHECK(strstr(lv_label_get_text(sat::sv.cap1), "GOES-19 SUVI, 30.4 nm") && strstr(lv_label_get_text(sat::sv.cap2), "Taken ") &&
          !lv_obj_has_flag(sat::sv.img, LV_OBJ_FLAG_HIDDEN) && lv_obj_has_flag(sat::sv.bar, LV_OBJ_FLAG_HIDDEN), "sun view shows it");
    save_ppm(OUT_DIR "/renders/r8_sunview.ppm");
    {  // UI-59f: pictures shown as they arrive: each row is final when reported, the rows come
       // top down, and the streamed result is the same as decoding at the end
      namespace net = sat::net;
      constexpr int N = net::IMG_PX;
      static uint16_t a[N * N], b[N * N], snap[N * N];
      struct Rec { uint16_t *buf; int last; bool order; int stage; const char *tag; };
      auto save565 = [](const uint16_t *px, const char *path) {
        FILE *f = fopen(path, "wb");
        fprintf(f, "P6 %d %d 255\n", N, N);
        for (int i = 0; i < N * N; i++) {
          const uint16_t c = px[i];
          const unsigned char rgb[3] = {(unsigned char) ((c >> 11) << 3), (unsigned char) (((c >> 5) & 63) << 2), (unsigned char) ((c & 31) << 3)};
          fwrite(rgb, 1, 3, f);
        }
        fclose(f);
      };
      static Rec rec;
      auto on_rows = [](int upto, void *ctx) {
        Rec *r = (Rec *) ctx;
        if (upto < r->last) r->order = false;
        for (int y = r->last; y < upto; y++) memcpy(snap + y * N, r->buf + y * N, N * 2);
        r->last = std::max(r->last, upto);
        // the comps: the picture at about a quarter, half and three quarters
        const int want = (r->stage + 1) * N / 4;
        if (r->stage < 3 && upto >= want) {
          char fn[96];
          snprintf(fn, sizeof(fn), OUT_DIR "/renders/r19_prog_%s_%d.ppm", r->tag, r->stage);
          static uint16_t show[N * N];
          memcpy(show, r->buf, sizeof(show));
          for (int y = upto; y < N; y++)  // not in yet: the page colour (a first picture)
            for (int x = 0; x < N; x++) show[y * N + x] = 0x0863;
          FILE *f = fopen(fn, "wb");
          fprintf(f, "P6 %d %d 255\n", N, N);
          for (int i = 0; i < N * N; i++) {
            const uint16_t c = show[i];
            const unsigned char rgb[3] = {(unsigned char) ((c >> 11) << 3), (unsigned char) (((c >> 5) & 63) << 2), (unsigned char) ((c & 31) << 3)};
            fwrite(rgb, 1, 3, f);
          }
          fclose(f);
          r->stage++;
        }
      };
      auto masked_rows = [](int upto, void *ctx) {  // as JpgStream: round edge on each new row
        Rec *r = (Rec *) ctx;
        static int done = 0;
        if (r->last == 0) done = 0;
        const float r0 = r->tag[0] == 'm' ? 166 : 176, r1 = 180;
        for (; done < upto; done++) net::round_mask_row(r->buf + done * N, done, N, r0, r1);
      };
      struct Both { Rec *r; void (*a)(int, void *); void (*b)(int, void *); };
      for (int kind = 0; kind < 3; kind++) {
        const std::string jpg = slurp(kind == 0 ? HOST_DIR "/fixtures/moon_test.jpg" : HOST_DIR "/fixtures/earth_test.jpg");
        static uint16_t acc[N * N * 3];
        // reference: decoded at the end, then the round edge on the whole picture
        const char *e1 = kind == 0 ? tracker::jpg::decode_half((const uint8_t *) jpg.data(), jpg.size(), a, N, N)
                                   : tracker::jpg::decode_fit((const uint8_t *) jpg.data(), jpg.size(), a, N, N, acc);
        net::round_mask(a, N, kind == 0 ? 166 : 176, 180);
        // streamed: the row callback masks and records
        rec = Rec{b, 0, true, 0, kind == 0 ? "moon" : "earth"};
        static Both both;
        both = Both{&rec, masked_rows, on_rows};
        tracker::jpg::Progress st;
        st.rows = [](int upto, void *ctx) { Both *x = (Both *) ctx; x->a(upto, x->r); x->b(upto, x->r); };
        st.ctx = &both;
        for (int i = 0; i < N * N; i++) b[i] = 0x0863;
        const char *e2 = kind == 0 ? tracker::jpg::decode_half((const uint8_t *) jpg.data(), jpg.size(), b, N, N, &st)
                                   : tracker::jpg::decode_fit((const uint8_t *) jpg.data(), jpg.size(), b, N, N, acc, &st);
        CHECK(!e1 && !e2 && rec.order && rec.last == N, "%s streams top down to the last row (%d)", rec.tag, rec.last);
        CHECK(!memcmp(a, b, sizeof(a)), "%s: streamed picture = decoded at the end", rec.tag);
        CHECK(!memcmp(snap, b, sizeof(a)), "%s: each row final when reported", rec.tag);
        char fn[96];
        snprintf(fn, sizeof(fn), OUT_DIR "/renders/r19_prog_%s_3.ppm", rec.tag);
        save565(b, fn);
      }
      {  // the Sun: the round edge row by row = on the whole picture
        const std::string png = slurp(HOST_DIR "/fixtures/suvi_good.png");
        tracker::png::Decoder d;
        d.begin(a, N, N, 0x000000, net::SUN_CROP);
        for (size_t i = 0; i < png.size(); i += 4096) d.feed((const uint8_t *) png.data() + i, std::min<size_t>(4096, png.size() - i));
        d.release();
        net::round_mask(a, N, 158, 178);
        tracker::png::Decoder d2;
        d2.begin(b, N, N, 0x000000, net::SUN_CROP);
        rec = Rec{b, 0, true, 0, "sun"};
        d2.on_row = [](uint16_t *row, int y, void *ctx) {
          net::round_mask_row(row, y, N, 158, 178);
          Rec *r = (Rec *) ctx;
          if (y + 1 < r->last) r->order = false;
          memcpy(snap + y * N, row, N * 2);
          r->last = std::max(r->last, y + 1);
          const int want = (r->stage + 1) * N / 4;
          if (r->stage < 3 && y + 1 >= want) {
            char fn[96];
            snprintf(fn, sizeof(fn), OUT_DIR "/renders/r19_prog_sun_%d.ppm", r->stage);
            static uint16_t show[N * N];
            memcpy(show, r->buf, sizeof(show));
            for (int yy = y + 1; yy < N; yy++)
              for (int x = 0; x < N; x++) show[yy * N + x] = 0x0863;
            FILE *f = fopen(fn, "wb");
            fprintf(f, "P6 %d %d 255\n", N, N);
            for (int i = 0; i < N * N; i++) {
              const uint16_t c = show[i];
              const unsigned char rgb[3] = {(unsigned char) ((c >> 11) << 3), (unsigned char) (((c >> 5) & 63) << 2), (unsigned char) ((c & 31) << 3)};
              fwrite(rgb, 1, 3, f);
            }
            fclose(f);
            r->stage++;
          }
        };
        d2.row_ctx = &rec;
        for (size_t i = 0; i < png.size(); i += 4096) d2.feed((const uint8_t *) png.data() + i, std::min<size_t>(4096, png.size() - i));
        d2.release();
        CHECK(d2.done && rec.order && rec.last == N, "sun streams top down to the last row (%d)", rec.last);
        CHECK(!memcmp(a, b, sizeof(a)), "sun: row-by-row round edge = on the whole picture");
        CHECK(!memcmp(snap, b, sizeof(a)), "sun: each row final when reported");
        save565(b, OUT_DIR "/renders/r19_prog_sun_3.ppm");
      }
    }
    {  // UI-59f / PERF-15a: the viewer shows the work buffer as it streams, redrawing just the new rows
      namespace net = sat::net;
      constexpr int N = net::IMG_PX;
      uint16_t *wb = net::img_work_buf;
      static uint16_t own[N * N];
      if (!wb) wb = net::img_work_buf = own;
      for (int i = 0; i < N * N; i++) wb[i] = 0x001F;  // the picture before: blue
      net::img_stage_kind = IMG_SUN;
      net::img_stage = net::STG_DOWNLOAD;
      net::img_prog_rows = 1;
      sat::img_req[IMG_SUN].asked = true;
      sat::img_req[IMG_SUN].seq = sat::live.img[IMG_SUN].seq;  // loading
      sat::img_view_update(sat_host_now);
      lv_obj_invalidate(lv_screen_active());
      lv_refr_now(disp);
      for (int y = 0; y < 200; y++) for (int x = 0; x < N; x++) wb[y * N + x] = 0xF800;  // 199 new rows: red
      net::img_prog_rows = 200;
      sat::img_view_update(sat_host_now);
      lv_refr_now(disp);  // (no full invalidation: only what the viewer asked for)
      lv_area_t a;
      lv_obj_get_coords(sat::sv.img, &a);
      auto px = [&](int x, int y) { const uint16_t c = fb[(a.y1 + y) * 480 + a.x1 + x]; return (uint16_t) ((c >> 8) | (c << 8)); };
      CHECK(sat::sv.dsc_px == wb && px(180, 100) == 0xF800 && px(180, 300) == 0x001F,
            "streaming: new rows drawn (%04x), the rest still the old picture (%04x)", px(180, 100), px(180, 300));
      net::img_stage = net::STG_IDLE;
      net::img_prog_rows = -1;
      sat::img_req[IMG_SUN].asked = false;
      if (net::img_work_buf == own) net::img_work_buf = nullptr;
    }
    // an update in progress: the caption says so
    hold_loading(IMG_SUN, sat::net::STG_DOWNLOAD, 30 * 1024, 70 * 1024);
    sat::img_view_update(sat_host_now);
    CHECK(strstr(lv_label_get_text(sat::sv.cap2), "updating 42%"), "sun update progress in caption (%s)", lv_label_get_text(sat::sv.cap2));
    sat::net::img_stage = sat::net::STG_IDLE;
    // the same frame again: not downloaded
    {
      const uint32_t sq = sat::live.img[IMG_SUN].seq;
      host_last_url.clear();
      sat::net::do_image(IMG_SUN);
      sat::tick();
      CHECK(sat::live.img[IMG_SUN].ok && sat::live.img[IMG_SUN].seq == sq + 1 && !sat::live.img_new[IMG_SUN] &&
            host_last_url.find(".json") != std::string::npos, "sun image repeat skipped");
    }
    {  // a newer frame replaces the one showing
      host_http_bodies[suvi_name(t2)] = good;
      suvi_list({t3, t1, t2});
      sat::net::do_image(IMG_SUN);
      sat::tick();
      sat::img_view_update(sat_host_now);
      CHECK(fabs(sat::live.img[IMG_SUN].obs - t2) < 1 && strstr(lv_label_get_text(sat::sv.cap2), "1m ago"),
            "sun: a newer frame replaces it (%s)", lv_label_get_text(sat::sv.cap2));
    }
    {  // UI-59: GOES in Earth's shadow: the newest frame is dark; the last good one stays, captioned
      host_http_bodies[suvi_name(t4)] = dark;
      suvi_list({t3, t1, t2, t4});
      const uint32_t sq = sat::live.img[IMG_SUN].seq;
      sat::net::do_image(IMG_SUN);
      sat::tick();
      sat::img_view_update(sat_host_now);
      printf("sun shadow: \"%s\" obs %.0f\n", lv_label_get_text(sat::sv.cap2), sat::live.img[IMG_SUN].obs);
      CHECK(sat::live.img[IMG_SUN].seq == sq + 1 && fabs(sat::live.img[IMG_SUN].obs - t2) < 1 && sat::live.img[IMG_SUN].shadow &&
            strstr(lv_label_get_text(sat::sv.cap2), "GOES in Earth's shadow"), "dark frame skipped, shadow captioned");
    }
    sat::img_view_close();
    // ---- UI-60 the Moon: NASA SVS's frame for this hour (UI-60c: the address is built, the phase computed)
    {
      const int64_t hr = (int64_t) floor(sat_host_now / 3600) * 3600;
      char key[96];
      {
        time_t tt = (time_t) hr; struct tm g; gmtime_r(&tt, &g);
        CHECK(g.tm_year + 1900 == 2026, "moon test runs in 2026 (set 5587), not %d", g.tm_year + 1900);
        snprintf(key, sizeof(key), "a005500/a005587/frames/730x730_1x1_30p.jpg/_jcr_content/items/moon.%04d.jpg", g.tm_yday * 24 + g.tm_hour + 1);
      }
      printf("moon view asks %s\n", key);
      host_http_bodies[key] = slurp(HOST_DIR "/fixtures/moon_test.jpg");
      key_moon_json = key;
      sat::select_object(sat::K_MOON, 0);
      CHECK(!lv_obj_has_flag(sat::ui.card_img_btn, LV_OBJ_FLAG_HIDDEN) && !strcmp(lv_label_get_text(sat::ui.card_img_lbl), "Image"),
            "moon card button");
      lv_obj_invalidate(lv_screen_active()); lv_refr_now(disp);
      save_ppm(OUT_DIR "/renders/r9_mooncard.ppm");
      sat::deselect();
      sat::img_view_open_now(IMG_MOON);
      hold_loading(IMG_MOON, sat::net::STG_DOWNLOAD, 41 * 1024, 107 * 1024);
      sat::img_view_update(sat_host_now);
      lv_refr_now(disp);
      save_ppm(OUT_DIR "/renders/r9_moonload.ppm");
      sat::net::img_stage = sat::net::STG_IDLE;
      sat::net::do_image(IMG_MOON);
      sat::tick();
      const auto &mi = sat::live.img[IMG_MOON];
      printf("moon image: ok %d err '%s' phase %.1f age %.1f dist %.0f obs %.0f (hr %lld) su %d\n", mi.ok, mi.err, mi.phase, mi.age,
             mi.dist_km, mi.obs, (long long) hr, mi.south_up);
      const float want_phase = sat::astro::compute((double) hr, sat::config().lat, sat::config().lon, sat::config().alt_m).moon_illum * 100.0f;
      CHECK(mi.ok && sat::live.img_px[IMG_MOON] && fabs(mi.phase - want_phase) < 0.01f && mi.age >= 0 && mi.age < 29.6f &&
            mi.dist_km > 356000 && mi.dist_km < 407000 && mi.obs == (double) hr && !mi.south_up, "moon image decoded");
      sat::img_view_update(sat_host_now);
      lv_obj_invalidate(lv_screen_active()); lv_refr_now(disp);
      printf("moon view: \"%s\" / \"%s\"\n", lv_label_get_text(sat::sv.cap1), lv_label_get_text(sat::sv.cap2));
      char want_cap[48];
      snprintf(want_cap, sizeof(want_cap), "%.0f%% lit, %.1f days old, ", mi.phase, mi.age);
      CHECK(strstr(lv_label_get_text(sat::sv.cap1), want_cap) && strstr(lv_label_get_text(sat::sv.cap1), "km away") &&
            strstr(lv_label_get_text(sat::sv.cap2), "north up"), "moon view captions");
      save_ppm(OUT_DIR "/renders/r9_moonview.ppm");
      {  // UI-87: the eclipse view, at the real geometry of two real eclipses
        auto utc = [](int y, int mo, int d, int h, int mi) {
          struct tm tmv = {};
          tmv.tm_year = y - 1900, tmv.tm_mon = mo - 1, tmv.tm_mday = d, tmv.tm_hour = h, tmv.tm_min = mi;
          return (double) timegm(&tmv);
        };
        const double keep = sat_host_now;
        namespace ev = sat::ev;
        // total solar eclipse 12 Aug 2026 at Burgos (Spain), new Moon at 17:37 UTC
        ev::Eclipse es;
        const bool okS = ev::solar_eclipse(utc(2026, 8, 12, 17, 37), 42.34, -3.70, 860, es);
        CHECK(okS && es.type == ev::ECL_TOTAL_SOLAR && es.c0 > 0, "eclipse view: the 2026 total solar eclipse is total at Burgos (type %d)", es.type);
        // total lunar eclipse 7 Sep 2025 seen from India (80 E)
        ev::Eclipse el;
        const bool okL = ev::lunar_eclipse(utc(2025, 9, 7, 18, 11), 13.0, 80.2, 10, el);
        CHECK(okL && el.type == ev::ECL_TOTAL_LUNAR && el.c0 > 0 && el.t0 > 0, "eclipse view: the 2025 lunar eclipse is total from India (type %d)", el.type);
        // annular solar eclipse 6 Feb 2027, Argentina
        ev::Eclipse ea;
        const bool okA = ev::solar_eclipse(utc(2027, 2, 6, 15, 57), -43.0, -69.0, 100, ea);
        CHECK(okA && ea.type == ev::ECL_ANNULAR && ea.c0 > 0, "eclipse view: the 2027 annular eclipse is annular in Argentina (type %d)", ea.type);
        struct Shot { const ev::Eclipse *e; double t; const char *name; double lat, lon; };
        const Shot shots[] = {{&es, es.t_max - 22 * 60, "r27_eclipse_solar_partial", 42.34, -3.70}, {&es, (es.c0 + es.c1) / 2, "r27_eclipse_solar_total", 42.34, -3.70},
                              {&ea, (ea.c0 + ea.c1) / 2, "r27_eclipse_solar_annular", -43.0, -69.0},
                              {&el, el.t_max - 45 * 60, "r27_eclipse_lunar_partial", 13.0, 80.2}, {&el, (el.c0 + el.c1) / 2, "r27_eclipse_lunar_total", 13.0, 80.2}};
        for (const Shot &sh : shots) {
          sat_host_now = sh.t;
          CHECK(sat::eclipse::open_for(*sh.e, false, sh.lat, sh.lon, false), "eclipse view opens (%s)", sh.name);
          lv_obj_invalidate(lv_screen_active()); lv_refr_now(disp);
          char path[160];
          snprintf(path, sizeof(path), OUT_DIR "/renders/%s.ppm", sh.name);
          save_ppm(path);
          printf("%s: %s / %s / %s\n", sh.name, lv_label_get_text(sat::eclipse::st.title), lv_label_get_text(sat::eclipse::st.line1),
                 lv_label_get_text(sat::eclipse::st.line2));
          sat::eclipse::close();
        }
        CHECK(!sat::eclipse::showing(), "eclipse view closes");
        sat_host_now = keep;
      }
      host_last_url.clear();
      sat::net::do_image(IMG_MOON);  // same hour: the JPEG is not fetched again
      CHECK(host_last_url.empty(), "moon repeat skipped (%s)", host_last_url.c_str());
      sat::net::img_have[IMG_MOON] = -1;  // fetch the frame again
      host_http_close_kept = true;  // 4.5.33: the server dropped the kept connection meanwhile
      sat::net::do_image(IMG_MOON);
      sat::tick();
      CHECK(!host_http_close_kept && sat::live.img[IMG_MOON].ok, "moon: a closed kept connection is replaced (%s)",
            sat::live.img[IMG_MOON].err);
      {  // UI-60c: a year with no built-in set: its id is read from NASA's page for the other set
        namespace net = sat::net;
        host_http_bodies["moon-phase-and-libration-2028-south-up/"] =
            std::string(5000, ' ') + "orientation. (There is also a <a href=\"https://svs.gsfc.nasa.gov/5801\">north-up version of this page</a>.)";
        host_http_bodies["moon-phase-and-libration-2028/"] = "<p>no link here</p>";
        CHECK(net::moon_set_id(2028, false, sat_host_now) == 5801, "moon set 2028 north read from the south-up page");
        CHECK(net::moon_set_id(2028, true, sat_host_now) == 0, "moon set 2028 south: no link, none");
        CHECK(net::moon_set_id(2026, true, sat_host_now) == 5588 && net::moon_set_id(2027, false, sat_host_now) == 5691, "moon sets built in");
        host_http_bodies.erase("moon-phase-and-libration-2028-south-up/");
        host_http_bodies.erase("moon-phase-and-libration-2028/");
      }
      sat::img_view_close();
    }
    {  // NASA unreachable with the Moon viewer open: it asks again every IMG_RETRY_S, however long the viewer stays
      namespace net = sat::net;
      const std::string saved = host_http_bodies[key_moon_json];
      host_http_bodies.erase(key_moon_json);
      sat::net::img_have[IMG_MOON] = -1;  // the frame is not showing yet (a repeat of the hour asks nothing)
      sat::img_view_open_now(IMG_MOON);
      int asks = 0;
      const double t0 = sat_host_now;
      for (int i = 0; i < 30 && asks < 4; i++) {  // a minute: the viewer closes then (UI-72)
        sat_host_now += 2;
        sat::tick();
        sat::img_view_update(sat_host_now);
        if (net::queued.load() & (1u << sat::JOB_MOONIMG)) {
          asks++;
          net::queued.fetch_and(~(1u << sat::JOB_MOONIMG));
          net::do_image(IMG_MOON);
          sat::tick();
          printf("moon retry: ask %d at +%.0f s: \"%s\"\n", asks, sat_host_now - t0, sat::live.img[IMG_MOON].err);
        }
      }
      CHECK(asks >= 4, "moon: NASA unreachable, the viewer asked %d times in %.0f s (4 expected)", asks, sat_host_now - t0);
      host_http_bodies[key_moon_json] = saved;
      sat::img_view_close();
    }
    // ---- UI-62 the Earth (GOES GeoColor), frames named by scan time (UI-59d)
    {
      const double f10 = floor(sat_host_now / 600.0) * 600.0;  // this 10-minute frame is not up yet (404)
      char st1[32], st2[32];
      sat::net::star_stamp(f10 - 600, st1, sizeof(st1));
      sat::net::star_stamp(f10 - 1200, st2, sizeof(st2));
      host_http_bodies[std::string(st1) + "_GOES18-ABI-FD-GEOCOLOR-678x678.jpg"] = slurp(HOST_DIR "/fixtures/earth_test.jpg");
      sat::img_view_open_now(sat::net::IMG_EARTH, -1);
      hold_loading(sat::net::IMG_EARTH, sat::net::STG_DOWNLOAD, 180 * 1024, 460 * 1024);
      sat::img_view_update(sat_host_now);
      printf("earth loading: \"%s\" / \"%s\"\n", lv_label_get_text(sat::sv.cap1), lv_label_get_text(sat::sv.cap2));
      CHECK(strstr(lv_label_get_text(sat::sv.cap1), "Blue Marble") && strstr(lv_label_get_text(sat::sv.cap1), "39%") &&
                strstr(lv_label_get_text(sat::sv.cap2), "Apollo 17") && sat::bm_in_px && sat::sv.tab[2] && sat::sv.tab[3],
            "earth loading: the Blue Marble, the progress in the caption, its credit under it");
      lv_obj_invalidate(lv_screen_active()); lv_refr_now(disp);
      save_ppm(OUT_DIR "/renders/r10_earth_loading.ppm");
      sat::net::img_stage = sat::net::STG_IDLE;
      host_last_url.clear();
      sat::net::do_image(sat::net::IMG_EARTH);
      sat::tick();
      const auto &ei = sat::live.img[sat::net::IMG_EARTH];
      printf("earth image: ok %d err '%s' src %s obs %.0f (want %.0f) url %s\n", ei.ok, ei.err, ei.src, ei.obs,
             f10 - 600, host_last_url.c_str());
      CHECK(ei.ok && sat::live.img_px[sat::net::IMG_EARTH] && !strcmp(ei.src, "GOES-18") && fabs(ei.obs - (f10 - 600)) < 1 &&
            host_last_url.find(st1) != std::string::npos, "earth image decoded (newest frame that exists)");
      sat::img_view_update(sat_host_now);
      lv_obj_invalidate(lv_screen_active()); lv_refr_now(disp);
      printf("earth view: \"%s\" / \"%s\"\n", lv_label_get_text(sat::sv.cap1), lv_label_get_text(sat::sv.cap2));
      CHECK(strstr(lv_label_get_text(sat::sv.cap1), "GOES-18 ") && strstr(lv_label_get_text(sat::sv.cap1), " ago") &&
            strstr(lv_label_get_text(sat::sv.cap2), "NOAA GOES-18") && !sat::bm_in_px, "earth captions");
      {  // UI-62b: the corners fade into the page colour
        const uint16_t cpx = sat::live.img_px[sat::net::IMG_EARTH][0];
        CHECK(cpx == (uint16_t) ((7 >> 3) << 11 | (11 >> 2) << 5 | (24 >> 3)), "earth corner masked (%04x)", cpx);
      }
      save_ppm(OUT_DIR "/renders/r10_earth.ppm");
      const uint32_t sq = sat::live.img[sat::net::IMG_EARTH].seq;
      host_last_url.clear();
      const int opens0 = host_http_opens, inits0 = host_http_inits;
      sat::net::do_image(sat::net::IMG_EARTH);  // the newest there is is showing: no download
      sat::tick();
      printf("earth repeat: opens %d inits %d last '%s'\n", host_http_opens - opens0, host_http_inits - inits0, host_last_url.c_str());
      CHECK(sat::live.img[sat::net::IMG_EARTH].seq == sq + 1 && sat::live.img[sat::net::IMG_EARTH].ok && !sat::live.img_new[sat::net::IMG_EARTH] &&
            host_http_opens - opens0 == 1 && host_http_inits - inits0 == 0,
            "earth repeat skipped (one 404 on the kept connection)");
      CHECK(sat::net::img_work_owner == -1, "work buffer free after the copy");
      // ---- UI-62a the region (Alaska for the test location), label strip cropped
      host_http_bodies["_GOES18-ABI-ak-GEOCOLOR-500x500.jpg"] = slurp(HOST_DIR "/fixtures/region_test.jpg");
      sat::img_view_open_now(sat::net::IMG_REGION, -1);
      host_last_url.clear();
      sat::net::do_image(sat::net::IMG_REGION);
      sat::tick();
      sat::img_view_update(sat_host_now);
      lv_obj_invalidate(lv_screen_active()); lv_refr_now(disp);
      const auto &ri = sat::live.img[sat::net::IMG_REGION];
      printf("region: ok %d err '%s' url %s cap \"%s\"\n", ri.ok, ri.err, host_last_url.c_str(), lv_label_get_text(sat::sv.cap1));
      CHECK(ri.ok && host_last_url.find("SECTOR/ak/GEOCOLOR/") != std::string::npos && host_last_url.find("-ak-GEOCOLOR-500x500.jpg") != std::string::npos &&
            strstr(lv_label_get_text(sat::sv.cap1), "Alaska") && strstr(lv_label_get_text(sat::sv.cap1), "GOES-18") && sat::sv.pf &&
            sat::alaska_last_kind == sat::net::IMG_REGION, "region image");
      save_ppm(OUT_DIR "/renders/r10_region.ppm");
      sat::img_view_close();
    }
    // ---- UI-61 planets drawn on the device, opened from their cards
    host_http_bodies["Venus-real_color.jpg"] = slurp(HOST_DIR "/fixtures/venus_test.jpg");
    host_http_bodies["500px-Jupiter_and_its_shrunken"] = slurp(HOST_DIR "/fixtures/jupiter_test.jpg");
    host_http_bodies["500px-Saturn_from_Cassini"] = slurp(HOST_DIR "/fixtures/saturn_test.jpg");
    for (int p = 0; p < 5; p++) {  // (for the browser preview: tonight's view values)
      const auto v = sat::pview::compute(p, sat::astro::jd((double) time(nullptr)));
      printf("PVIEW %d phase %.2f lit %.4f limb %.2f blat %.2f diam %.2f\n", p, v.phase_deg, v.lit, v.limb_pa, v.earth_lat, v.diam);
    }
    sat::img_req[sat::net::IMG_PLANET] = {};  // (earlier card views asked before these existed and got 404s)
    for (int p : {sat::planets::JUPITER, sat::planets::SATURN, sat::planets::VENUS, sat::planets::MERCURY, sat::planets::MARS}) {
      sat::select_object(sat::K_PLANET, p);
      CHECK(!lv_obj_has_flag(sat::ui.card_img_btn, LV_OBJ_FLAG_HIDDEN), "planet card Image button");
      sat::deselect();
      sat::img_view_open_now(sat::VIEW_PLANET + p);
      lv_obj_invalidate(lv_screen_active()); lv_refr_now(disp);
      CHECK(sat::sv.n_under > 0 && !lv_obj_is_visible(sat::ui.w.sky), "the viewer hides the map under it (%d objects, sky visible %d)", sat::sv.n_under, (int) lv_obj_is_visible(sat::ui.w.sky));
      printf("planet view %d: tab %s | \"%s\" / \"%s\"\n", p, sat::sv.tab[2] ? lv_label_get_text(lv_obj_get_child(sat::sv.tab[2], 0)) : "-",
             lv_label_get_text(sat::sv.cap1), lv_label_get_text(sat::sv.cap2));
      run_jobs();
      sat::tick();  // the photo reaches the loop
      sat::sv.drawn_at = 0;
      sat::img_view_update(sat_host_now);
      lv_obj_invalidate(lv_screen_active()); lv_refr_now(disp);
      printf("   -> \"%s\" / \"%s\" photo_of %d req_of %d asked %d ok %d err '%s' px %p url %s\n", lv_label_get_text(sat::sv.cap1), lv_label_get_text(sat::sv.cap2), sat::planet_px_of,
             sat::planet_req_of, sat::img_req[sat::net::IMG_PLANET].asked, sat::live.img[sat::net::IMG_PLANET].ok,
             sat::live.img[sat::net::IMG_PLANET].err, (void *) sat::live.img_px[sat::net::IMG_PLANET], host_last_url.c_str()); printf("   seq live %u req %u pend %u fresh %d\n", (unsigned) sat::live.img[4].seq, (unsigned) sat::img_req[4].seq, (unsigned) sat::net::pending.img[4].seq, (int) sat::net::pending.img[4].fresh);
      if (p == sat::planets::MERCURY && !sat::photos::get(p).data)  // no photo to be had: drawn instead
        CHECK(strstr(lv_label_get_text(sat::sv.cap2), "Photo unavailable") && sat::planet_px, "planet drawn fallback");
      else
        CHECK(sat::sv.tab[2] && !strcmp(lv_label_get_text(lv_obj_get_child(sat::sv.tab[2], 0)), "Planets") && sat::sv.pf &&
              lv_label_get_text(sat::sv.cap2)[0] && !lv_obj_has_flag(sat::sv.cap2, LV_OBJ_FLAG_HIDDEN) &&
              sat::planet_src_of == p, "planet photo view");
      char fnp[96], lname[24];  // r10_planet<index>_<name>
      snprintf(lname, sizeof(lname), "%s", sat::view_name(p));
      for (char *c = lname; *c; c++)
        *c = (char) tolower((unsigned char) *c);
      snprintf(fnp, sizeof(fnp), OUT_DIR "/renders/r10_planet%d_%s.ppm", p, lname);
      save_ppm(fnp);
      if (p <= sat::planets::MARS) {  // UI-61g: "Tonight's phase" off and on again
        CHECK(sat::sv.phase_mark && lv_obj_has_state(sat::sv.phase_mark, LV_STATE_CHECKED), "phase switch on");
        lv_obj_remove_state(sat::sv.phase_mark, LV_STATE_CHECKED);
        lv_obj_send_event(sat::sv.phase_mark, LV_EVENT_VALUE_CHANGED, nullptr);
        lv_obj_invalidate(lv_screen_active()); lv_refr_now(disp);
        CHECK(!sat::planet_phase, "phase off: full photo");
        snprintf(fnp, sizeof(fnp), OUT_DIR "/renders/r12_nophase%d.ppm", p);
        save_ppm(fnp);
        lv_obj_add_state(sat::sv.phase_mark, LV_STATE_CHECKED);
        lv_obj_send_event(sat::sv.phase_mark, LV_EVENT_VALUE_CHANGED, nullptr);
        CHECK(sat::planet_phase, "phase on again");
      } else {
        CHECK(sat::sv.phase_mark == nullptr, "no phase box for %d", p);
      }
      if (p == sat::planets::JUPITER) {
        int shown = 0;
        for (auto *l : sat::sv.mlab) shown += !lv_obj_has_flag(l, LV_OBJ_FLAG_HIDDEN);
        CHECK(shown >= 2, "jupiter moon letters (%d)", shown);
        // switch tab to the Moon and back: the planet tab stays
        sat::img_view_open_now(sat::net::IMG_MOON, sat::sv.planet);
        CHECK(sat::sv.tab[3] && sat::sv.kind == sat::net::IMG_MOON, "planet tab kept on switching");
      }
      sat::img_view_close();
    }
    // Uranus, Neptune and Pluto: pictures only (no orbit data), in the Planets strip
    for (int o = 0; o < sat::photos::N_OUTER; o++) {
      const int p = sat::planets::N_PLANETS + o;
      sat::img_view_open_now(sat::VIEW_PLANET + p);
      sat::sv.drawn_at = 0;
      sat::img_view_update(sat_host_now);
      lv_obj_invalidate(lv_screen_active()); lv_refr_now(disp);
      CHECK(sat::sv.pf && sat::planet_src_of == p && !lv_obj_has_flag(sat::sv.img, LV_OBJ_FLAG_HIDDEN) &&
                strstr(lv_label_get_text(sat::sv.cap1), sat::photos::outer(o).name) &&
                lv_label_get_text(sat::sv.cap2)[0] && !sat::sv.phase_mark,
            "outer planet %s: its picture, a caption, a credit, no phase switch", sat::photos::outer(o).name);
      char fnp[96], lname[24];  // r10_planet<index>_<name>
      snprintf(lname, sizeof(lname), "%s", sat::view_name(p));
      for (char *c = lname; *c; c++)
        *c = (char) tolower((unsigned char) *c);
      snprintf(fnp, sizeof(fnp), OUT_DIR "/renders/r10_planet%d_%s.ppm", p, lname);
      save_ppm(fnp);
      sat::img_view_close();
    }
    {  // UI-84: touch the planet: its fact card (each one fits the card); the card goes when touched
      static const int KINDS[11] = {sat::VIEW_PLANET + sat::planets::MERCURY, sat::VIEW_PLANET + sat::planets::VENUS, sat::net::IMG_EARTH,
                                   sat::VIEW_PLANET + sat::planets::MARS, sat::VIEW_PLANET + sat::planets::JUPITER,
                                   sat::VIEW_PLANET + sat::planets::SATURN, sat::VIEW_PLANET + (int) sat::planets::N_PLANETS,
                                   sat::VIEW_PLANET + (int) sat::planets::N_PLANETS + 1, sat::VIEW_PLANET + (int) sat::planets::N_PLANETS + 2,
                                    sat::net::IMG_SUN, sat::net::IMG_MOON};
      for (int i = 0; i < 11; i++) {
        sat::img_view_open_now(KINDS[i]);
        sat::sv.drawn_at = 0;
        sat::img_view_update(sat_host_now);
        CHECK(sat::facts_index(KINDS[i]) == i && sat::sv.facts == nullptr, "fact card %d: none until touched", i);
        lv_obj_send_event(sat::sv.img, LV_EVENT_CLICKED, nullptr);
        lv_obj_update_layout(sat::sv.facts);
        lv_obj_invalidate(lv_screen_active()); lv_refr_now(disp);
        const int over = lv_obj_get_scroll_bottom(sat::sv.facts);
        const char *nm = lv_label_get_text(lv_obj_get_child(sat::sv.facts, 0));
        printf("fact card %d %s: %d px of text past the card's end\n", i, nm, over);
        CHECK(sat::sv.facts && !lv_obj_has_flag(sat::sv.facts, LV_OBJ_FLAG_HIDDEN) && !strcmp(nm, sat::facts::get(i).name) && over <= 0,
              "fact card %s shown, its text fits (%d px over)", nm, over);
        char fnp[96], lname[24];
        snprintf(lname, sizeof(lname), "%s", nm);
        for (char *c = lname; *c; c++)
          *c = (char) tolower((unsigned char) *c);
        snprintf(fnp, sizeof(fnp), OUT_DIR "/renders/r26_facts_%d_%s.ppm", i, lname);
        save_ppm(fnp);
        lv_obj_send_event(sat::sv.facts, LV_EVENT_CLICKED, nullptr);
        CHECK(lv_obj_has_flag(sat::sv.facts, LV_OBJ_FLAG_HIDDEN), "fact card %s put away by a touch", nm);
        sat::img_view_close();
      }
    }
    {  // UI-61d: the photos are built in: Venus again with no network body at all
      host_http_bodies.erase("Venus-real_color.jpg");
      run_jobs();  // jobs queued by earlier tests (the Sun's) run now, not under the Venus check
      host_last_url.clear();
      sat::net::img_have[sat::net::IMG_PLANET] = -1;
      sat::img_req[sat::net::IMG_PLANET] = {};
      sat::planet_src_of = -1;
      const double keep_now = sat_host_now;
      if (getenv("VENUS_NOW")) sat_host_now = (double) time(nullptr);
      sat::img_view_open_now(sat::VIEW_PLANET + sat::planets::VENUS);
      run_jobs();
      sat::tick();
      sat::sv.drawn_at = 0;
      sat::img_view_update(sat_host_now);
      if (getenv("VENUS_NOW")) { lv_obj_invalidate(lv_screen_active()); lv_refr_now(disp); save_ppm(OUT_DIR "/venus_now.ppm"); sat_host_now = keep_now; }
      printf("venus built in: \"%s\" url '%s'\n", lv_label_get_text(sat::sv.cap2), host_last_url.c_str());
      CHECK(sat::planet_src_of == sat::planets::VENUS && host_last_url.empty() && !strcmp(lv_label_get_text(sat::sv.cap2), "NASA Mariner 10"),
            "venus photo built in, no download");
      sat::img_view_close();
    }
    sat::live.ovation = sat::net::AuroraChance();
    sat::net::ov_seen = sat::net::AuroraChance();
    sat_host_now = day_now;
    sat::aur.until = 0;
    sat::tick();
  }
  // ---- UI-65 the logo; UI-66 firmware from a microSD card
  {
    const lv_image_dsc_t *ld = sat::logo_dsc();
    CHECK(ld && ld->header.w == 200 && ld->header.cf == LV_COLOR_FORMAT_RGB565A8, "logo unpacked");
    {  // the boot page's logo and wordmark, on the real panel size (the rest of that page is YAML)
      lv_obj_t *scr = lv_obj_create(nullptr);
      lv_obj_set_style_bg_color(scr, lv_color_hex(0), 0);
      lv_screen_load(scr);
      lv_obj_t *box = lv_obj_create(scr);
      lv_obj_remove_style_all(box);
      lv_obj_set_size(box, 200, 200);
      lv_obj_align(box, LV_ALIGN_TOP_MID, 0, 30);
      CHECK(sat::logo_show(box, 200) != nullptr, "logo shown");
      lv_obj_t *box2 = lv_obj_create(scr);
      lv_obj_remove_style_all(box2);
      lv_obj_set_size(box2, 112, 112);
      lv_obj_set_pos(box2, 12, 300);
      sat::logo_show(box2, 112);
      lv_refr_now(disp);
      save_ppm(OUT_DIR "/renders/r12_logo.ppm");
    }
    namespace sd = sat::sdfw;
    sd::init("4.5.38", &mono16, &mono16, &mono16);
    const std::string dir = OUT_DIR "/sdcard";
    system(("rm -rf " + dir + " && mkdir -p " + dir).c_str());
    auto img = [&](const char *name, size_t n, char fill, const char *ver) {
      std::string b(n, fill);
      b[0] = (char) 0xE9;
      memcpy(&b[32 + 112], "Oct  2 2026", 11);
      char tag[80];
      snprintf(tag, sizeof(tag), "Project akcoder.sky_tracker version %s", ver);
      if (ver[0] != '!')  // '!' = an older image: no descriptor version, only the tag
        memcpy(&b[48], ver, strlen(ver) + 1);  // esp_app_desc_t.version
      else
        snprintf(tag, sizeof(tag), "Project akcoder.sky_tracker version %s", ver + 1), memcpy(&b[48], ESPHOME_VERSION, sizeof(ESPHOME_VERSION));
      memcpy(&b[22000], tag, strlen(tag) + 1);  // as in a real build (the first 256 KB)
      std::ofstream(dir + "/" + name, std::ios::binary) << b;
    };
    img("sky_tracker_firmware_4.5.9.bin", 300000, 'a', "4.5.9");  // the old name: not looked for any more
    img("SKY-Tracker-ESP32S3.OTA.BIN", 400000, 'b', "4.10.0");    // the release's file name, any case
    std::ofstream(dir + "/notes.txt") << "hi";
    {
      img("old.bin", 300000, 'c', "!4.2.1");  // descriptor holds ESPHome's version: fall back to the tag
      char v[24];
      sd::read_version((dir + "/old.bin").c_str(), v, sizeof(v));
      CHECK(!strcmp(v, "4.2.1"), "older image: version from the tag");
      sd::read_version((dir + "/SKY-Tracker-ESP32S3.OTA.BIN").c_str(), v, sizeof(v));
      CHECK(!strcmp(v, "4.10.0"), "version from the app descriptor");
      remove((dir + "/old.bin").c_str());
    }
    auto boot = [&]() { sd::state = sd::S_NONE; sd::declined = 0; sd::boot_probe(); sd::ui_update(); };  // RAM starts clean
    auto probe = [&]() { sd::ui_update(); };
    sd::host_dir.clear();
    boot();
    CHECK(sd::state == sd::S_NONE && !sd::sui.root, "no card, no prompt");
    sd::host_dir = dir;
    boot();
    printf("sd offer: %s ver %s size %u built %s\n", sd::offer.file, sd::offer.ver, (unsigned) sd::offer.size, sd::offer.built);
    CHECK(sd::state == sd::S_OFFER && !strcmp(sd::offer.ver, "4.10.0") && sd::offer.size == 400000 && sd::sui.root &&
          !strcmp(lv_label_get_text(sd::sui.l1), "On the card: 4.10.0") && !strcmp(lv_label_get_text(sd::sui.l2), "Installed: 4.5.38"),
          "card offers the newest firmware");
    lv_refr_now(disp);
    save_ppm(OUT_DIR "/renders/r12_sd_prompt.ppm");
    lv_obj_send_event(sd::sui.btn[0], LV_EVENT_CLICKED, nullptr);  // Not now
    probe();
    CHECK(!sd::sui.root && sd::declined == sd::offer.key, "not now: not asked again this boot");
    boot();
    CHECK(sd::state == sd::S_OFFER && sd::sui.root, "next boot: asked again");
    sd::close_ui();
    sd::host_same_build = true;  // the same build as running: never offered
    boot();
    CHECK(sd::state == sd::S_CARD && !sd::sui.root, "the running build is not offered");
    sd::host_same_build = false;
    boot();
    lv_obj_send_event(sd::sui.btn[1], LV_EVENT_CLICKED, nullptr);  // Update
    CHECK(sd::state == sd::S_FLASHING && !strcmp(lv_label_get_text(sd::sui.title), "Updating firmware"), "update starts");
    sd::done_bytes = 180000;
    sd::ui_update();
    lv_refr_now(disp);
    save_ppm(OUT_DIR "/renders/r12_sd_progress.ppm");
    printf("sd progress: \"%s\"\n", lv_label_get_text(sd::sui.l1));
    CHECK(lv_bar_get_value(sd::sui.bar) == 45 && !strchr(lv_label_get_text(sd::sui.l1), '%'), "progress: the bar, no percentage");
    run_jobs();
    sd::ui_update();
    CHECK(sd::state == sd::S_DONE && sd::host_flashed.size() == 400000 && sd::host_flashed[1] == 'b' &&
          !strcmp(lv_label_get_text(sd::sui.title), "Update installed"), "written, restarting");
    sat_host_now += 2;
    sd::ui_update();
    CHECK(sd::host_restarts == 1, "restarted");
    sd::close_ui();
    sd::state = sd::S_NONE;
    sd::host_dir.clear();
  }
  // ---- UI-68 internet updates: Settings > Updates, and the hourly check's offer
  {
    namespace up = sat::upd;
    up::set_button(nullptr);  // (the YAML gives its own icon first: init makes none)
    up::init(nullptr, &roboto34, &mono16, &mono16);  // as the YAML: setup_title, mono16
    up::ent = &up::host;
    auto adv = [&](double s) { sat_host_now += s; up::host_ms = (uint32_t) (uint64_t) (sat_host_now * 1000.0); };
    up::host_ms = (uint32_t) (uint64_t) (sat_host_now * 1000.0);
    up::host = up::HostUpdate();
    up::host.current_version = "4.6.0";
    up::host.state = 1;
    up::check_now();
    CHECK(up::host.checks == 1 && up::ui_.mode == up::M_CHECKING, "check started");
    adv(2);
    up::tick();
    CHECK(up::ui_.mode == up::M_LATEST && strstr(lv_label_get_text(up::ui_.l1), "4.6.0 is the latest"), "up to date");
    lv_obj_send_event(up::ui_.btn[0], LV_EVENT_CLICKED, nullptr);
    CHECK(!up::ui_.root, "closed");
    // UI-68a: the map page's gear and the update icon beside it, as the YAML builds them
    lv_screen_load(page1);
    auto mkbtn = [&](int x, const char *sym, uint32_t col) {
      lv_obj_t *b = lv_button_create(page1);
      lv_obj_set_size(b, 46, 46);
      lv_obj_align(b, LV_ALIGN_BOTTOM_RIGHT, x, -2);
      lv_obj_set_style_bg_opa(b, LV_OPA_TRANSP, 0);
      lv_obj_set_style_shadow_width(b, 0, 0);
      lv_obj_set_style_border_width(b, 0, 0);
      lv_obj_t *l = lv_label_create(b);
      lv_obj_set_style_text_font(l, &lv_font_montserrat_28, 0);
      lv_obj_set_style_text_color(l, lv_color_hex(col), 0);
      lv_label_set_text(l, sym);
      lv_obj_center(l);
      return b;
    };
    mkbtn(-2, LV_SYMBOL_SETTINGS, 0xB8BEC9);
    lv_obj_t *ub = mkbtn(-50, LV_SYMBOL_DOWNLOAD, 0xFFB547);
    up::set_button(ub);
    up::tick();
    CHECK(lv_obj_has_flag(ub, LV_OBJ_FLAG_HIDDEN), "no icon while up to date");
    up::host.state = 2;
    up::host.latest_version = "4.6.1";
    up::tick();  // the hourly check found 4.6.1: an icon, no prompt
    CHECK(!up::ui_.root && !lv_obj_has_flag(ub, LV_OBJ_FLAG_HIDDEN), "hourly find: icon only");
    lv_obj_invalidate(page1);
    lv_refr_now(disp);
    save_ppm(OUT_DIR "/renders/r15_update_icon.ppm");
    // UI-68c: the release's notes, as GitHub's manifest carries them (Markdown, curly quotes)
    up::host.summary = "## New\n- **Launch countdown**: a full-screen T-minus clock from 10 minutes out, with GO/HOLD and a "
                       "\xE2\x80\x9Cwebcast live\xE2\x80\x9D badge\n- Space weather alerts from NOAA: storm watches, storms, "
                       "big flares\n- Re-entry alerts: rocket stages and satellites about to come down\n- All-sky camera: "
                       "the University of Alaska\xE2\x80\x99s Poker Flat camera\n- On this day: a moment from space history\n\n\n"
                       "## Fixed\n- The display can no longer stay shifted down 10 rows (`Display Resyncs` counts it)\n"
                       "- No more pauses on the map\n\nFaster\n- The screen lights at about 2.4 s (was about 7 s)";
    up::offer_now();  // the icon tapped
    CHECK(up::ui_.mode == up::M_AVAILABLE && strstr(lv_label_get_text(up::ui_.l1), "4.6.1"), "icon opens the prompt");
    {
      const char *nt = lv_label_get_text(up::ui_.notes_lbl);
      printf("update notes:\n%s\n", nt);
      CHECK(!lv_obj_has_flag(up::ui_.notes, LV_OBJ_FLAG_HIDDEN) && strstr(nt, "New\n- Launch countdown: a full-screen") &&
                !strchr(nt, '*') && !strchr(nt, '`') && !strchr(nt, '#') && strstr(nt, "\"webcast live\"") &&
                strstr(nt, "Alaska's") && !strstr(nt, "\n\n\n"),
            "update prompt shows the release notes, cleaned");
    }
    lv_refr_now(disp);
    save_ppm(OUT_DIR "/renders/r13_update.ppm");
    lv_obj_send_event(up::ui_.btn[0], LV_EVENT_CLICKED, nullptr);  // Not now
    up::tick();
    CHECK(!up::ui_.root && !lv_obj_has_flag(ub, LV_OBJ_FLAG_HIDDEN), "not now: closed, the icon stays");
    up::tick();
    CHECK(!up::ui_.root, "never opens by itself");
    up::check_now();  // asked again from Settings: offered again
    adv(1);
    up::tick();
    CHECK(up::ui_.mode == up::M_AVAILABLE, "settings check offers it");
    lv_obj_send_event(up::ui_.btn[1], LV_EVENT_CLICKED, nullptr);  // Update
    CHECK(up::host.performs == 1 && up::ui_.mode == up::M_INSTALLING, "install started");
    up::host.has_progress = true;
    up::host.progress = 37;
    up::tick();
    CHECK(lv_bar_get_value(up::ui_.bar) == 37 && !strchr(lv_label_get_text(up::ui_.l1), '%'), "install progress: the bar, no percentage");
    CHECK(lv_obj_has_flag(ub, LV_OBJ_FLAG_HIDDEN), "no icon while installing");
    up::close();
    // the web page's / HA's upload: the same card and bar; a failure says so and can be closed
    up::ota_begin("Receiving the file");
    CHECK(up::ui_.mode == up::M_INSTALLING && !strcmp(lv_label_get_text(up::ui_.l1), "Receiving the file") &&
              !lv_obj_has_flag(up::ui_.bar, LV_OBJ_FLAG_HIDDEN),
          "upload: the install card");
    up::ota_progress(52);
    CHECK(lv_bar_get_value(up::ui_.bar) == 52, "upload: bar");
    up::ota_end(false);
    CHECK(up::ui_.mode == up::M_INSTALL_FAILED && !strcmp(lv_label_get_text(up::ui_.title), "Update failed") &&
              !lv_obj_has_flag(up::ui_.btn[0], LV_OBJ_FLAG_HIDDEN),
          "upload failed: says so, Close");
    up::close();
    up::set_button(nullptr);
    lv_obj_delete(ub);
    // an OLDER release is never offered (ESPHome calls any difference "available")
    up::host = up::HostUpdate();
    up::host.current_version = "4.6.10";
    up::host.latest_version = "4.6.9";
    up::host.state = 2;
    up::tick();
    CHECK(!up::ui_.root && up::host.performs == 0, "older release not offered");
    up::check_now();
    adv(2);
    up::tick();
    CHECK(up::ui_.mode == up::M_LATEST, "older release: up to date");
    up::close();
    up::host.latest_version = "4.6.11";
    up::host.state = 2;  // (a new check says available again; the older one had been put right to "no update")
    up::tick();
    up::offer_now();
    CHECK(up::ui_.mode == up::M_AVAILABLE, "newer release offered");
    up::close();
  }
  // ---- UI-70 time zone picker
  {
    namespace tz = sat::tz;
    tz::set_global(tz::ZONES[10]);  // HA's zone: UTC, say
    tz::set(2);                      // Alaska
    CHECK(tz::same(tz::get_global(), tz::ZONES[2]) && tz::get_global().std_offset_seconds == 9 * 3600, "Alaska applied");
    tz::set_global(tz::ZONES[10]);  // an HA time sync puts its zone back...
    tz::tick();
    CHECK(tz::same(tz::get_global(), tz::ZONES[2]), "...and the choice wins again");
    tz::set(0);
    CHECK(tz::same(tz::get_global(), tz::ZONES[10]), "Auto: back to HA's zone");
    tz::set_global(tz::ZONES[3]);
    tz::tick();
    CHECK(tz::same(tz::get_global(), tz::ZONES[3]), "Auto leaves HA's zone alone");
    // the Display tab as the YAML lays it out (rows 42 px apart, the zone row on top)
    lv_obj_t *scr = lv_obj_create(nullptr);
    lv_obj_set_style_bg_color(scr, lv_color_hex(0), 0);
    lv_screen_load(scr);
    auto lab = [&](int x, int y, const char *t, const lv_font_t *f, uint32_t col) {
      lv_obj_t *l = lv_label_create(scr);
      lv_obj_set_style_text_font(l, f, 0);
      lv_obj_set_style_text_color(l, lv_color_hex(col), 0);
      lv_label_set_text(l, t);
      lv_obj_set_pos(l, x, y);
      return l;
    };
    auto swi = [&](int x, int y, bool on) {
      lv_obj_t *w = lv_switch_create(scr);
      lv_obj_set_pos(w, x, y);
      lv_obj_set_size(w, 56, 28);
      if (on) lv_obj_add_state(w, LV_STATE_CHECKED);
    };
    lab(16, 16, "SETTINGS", &mono16, 0xFF8A1F);
    lab(16, 66, "Display    Location    Celestial", &mono16, 0xC9D3F2);
    const int Y = 100;
    lab(16, Y + 16, "Time zone", &mono16, 0xC9D3F2);
    lab(128, Y + 14, "\xF3\xB0\x87\xA7", &mdi20, 0x7EE0B0);  // earth
    lv_obj_t *dd = lv_dropdown_create(scr);
    lv_obj_set_pos(dd, 190, Y + 8);
    lv_obj_set_size(dd, 260, 36);
    lv_dropdown_set_options(dd, "Auto (from HA)\nHawaii\nAlaska\nPacific\nMountain\nArizona\nCentral\nEastern\nAtlantic\nNewfoundland\nUTC\nLondon\nCentral Europe\nEastern Europe\nMoscow\nIndia\nChina\nJapan\nSydney\nAuckland");
    lv_dropdown_set_selected(dd, 2);
    lv_obj_set_style_text_font(dd, &mono16, 0);
    lv_obj_set_style_text_color(dd, lv_color_hex(0xEEF2FF), 0);
    lv_obj_set_style_bg_color(dd, lv_color_hex(0x0E1836), 0);
    lv_obj_set_style_border_color(dd, lv_color_hex(0x3A4E86), 0);
    lv_obj_set_style_border_width(dd, 2, 0);
    lv_obj_set_style_pad_all(dd, 6, 0);
    lv_obj_set_style_text_font(dd, &lv_font_montserrat_14, LV_PART_INDICATOR);
    lv_obj_set_style_text_color(dd, lv_color_hex(0x7E8BB3), LV_PART_INDICATOR);
    lab(16, Y + 58, "Time format", &mono16, 0xC9D3F2);
    lab(190, Y + 58, "12h", &mono16, 0xC9D3F2);
    swi(232, Y + 52, false);
    lab(298, Y + 58, "24h", &mono16, 0xC9D3F2);
    lab(16, Y + 100, "Brightness", &mono16, 0xC9D3F2);
    lv_obj_t *sl = lv_slider_create(scr);
    lv_obj_set_pos(sl, 200, Y + 104);
    lv_obj_set_size(sl, 250, 14);
    lv_slider_set_value(sl, 70, LV_ANIM_OFF);
    lab(16, Y + 142, "Auto bright", &mono16, 0xC9D3F2);
    swi(232, Y + 136, true);
    lab(298, Y + 144, "dims after sunset", &mono16, 0x7E8BB3);
    lab(16, Y + 184, "Miles", &mono16, 0xC9D3F2);
    swi(232, Y + 178, true);
    lab(16, Y + 226, "Night mode", &mono16, 0xC9D3F2);
    lab(128, Y + 224, "\xF3\xB0\x96\x94", &mdi20, 0xFF6B6B);  // weather-night
    swi(232, Y + 220, false);
    lv_refr_now(disp);
    // (its picture is drawn from the real settings page: docs/comps/settings_display*.png)
    lv_dropdown_open(dd);
    if (lv_obj_t *list = lv_dropdown_get_list(dd)) {
      lv_obj_set_style_text_font(list, &mono16, 0);
      lv_obj_set_style_text_color(list, lv_color_hex(0xEEF2FF), 0);
      lv_obj_set_style_bg_color(list, lv_color_hex(0x0E1836), 0);
      lv_obj_set_style_border_color(list, lv_color_hex(0x3A4E86), 0);
      lv_obj_set_style_max_height(list, 300, 0);
    }
    lv_refr_now(disp);

    lv_dropdown_close(dd);
    lv_screen_load(page1);
    lv_obj_delete(scr);
  }
  // ---- UI-69 launch animation at a launch's T-0
  {
    namespace rk = sat::rocket;
    rk::init(&mono18);
    lv_screen_load(page1);
    CHECK(std::all_of(rk::st.img_buf, rk::st.img_buf + rk::FLAMES, [](lv_draw_buf_t *b) { return b != nullptr; }), "rocket drawn, every flame");
    if (getenv("ROCKET_GIF")) {  // the flames side by side, 3x, for review
      FILE *f = fopen(OUT_DIR "/flames.ppm", "wb");
      fprintf(f, "P6 %d %d 255\n", rk::FLAMES * rk::IW * 3, rk::IH * 3);
      for (int y = 0; y < rk::IH * 3; y++)
        for (int i = 0; i < rk::FLAMES; i++)
          for (int x = 0; x < rk::IW * 3; x++) {
            const uint8_t *p = rk::st.img_buf[i]->data + (y / 3) * rk::st.img_buf[i]->header.stride + (x / 3) * 4;
            const int a = p[3];  // over the map's navy
            unsigned char c[3] = {(unsigned char) ((p[2] * a + 0x0E * (255 - a)) / 255), (unsigned char) ((p[1] * a + 0x18 * (255 - a)) / 255), (unsigned char) ((p[0] * a + 0x36 * (255 - a)) / 255)};
            fwrite(c, 1, 3, f);
          }
      fclose(f);
    }
    while (lv_obj_get_child_count(lv_layer_top()) > 0)
      lv_obj_delete(lv_obj_get_child(lv_layer_top(), 0));
    sat::live.launches.clear();
    sat::net::LaunchRec lr;
    snprintf(lr.name, sizeof(lr.name), "Falcon 9 | Starlink Group 12-7");
    snprintf(lr.rocket, sizeof(lr.rocket), "Falcon 9");
    snprintf(lr.status, sizeof(lr.status), "Go");
    lr.net = sat::clock_now() + 30;
    sat::live.launches.push_back(lr);
    rk::check();
    CHECK(!rk::playing(), "not before T-0");
    sat_host_now += 31;
    rk::check();
    CHECK(rk::playing() && !strcmp(lv_label_get_text(rk::st.label), "Falcon 9 \xC2\xB7 Starlink Group 12-7"), "plays at T-0");
    const float us[4] = {0.05f, 0.3f, 0.55f, 0.8f};
    float done = 0;
    for (int f = 0; f < 4; f++) {
      // step through in 33 ms frames so the smoke trail builds as on the device
      while (done < us[f] * rk::DUR_S) {
        sat_host_now += 0.033;
        done += 0.033f;
        rk::frame();
      }
      lv_refr_now(disp);
      char fn[64];
      snprintf(fn, sizeof(fn), OUT_DIR "/renders/r14_rocket%d.ppm", f);
      save_ppm(fn);
    }
    sat_host_now += 0.7f * rk::DUR_S;  // the rocket is gone, the last puffs are still fading
    rk::frame();
    CHECK(rk::playing(), "plays on while the smoke is still on the display");
    sat_host_now += 0.7f * rk::DUR_S;  // all of it faded: the next frame sees it clear and ends
    rk::frame();
    rk::frame();
    CHECK(!rk::playing() && lv_obj_get_child_count(lv_layer_top()) == 0, "cleans up after itself");
    rk::check();
    CHECK(!rk::playing(), "once per launch");
    if (getenv("ROCKET_PERF")) {  // dirty pixels and render time per 33 ms frame
      static int big_n = 0;
      if (getenv("ROCKET_INV")) lv_display_add_event_cb(disp, [](lv_event_t *e) {
          const lv_area_t *ar = (const lv_area_t *) lv_event_get_param(e);
          if (ar && lv_area_get_size(ar) > 15000 && big_n++ < 30) printf("  big inval %d,%d-%d,%d (%d px)\n", (int) ar->x1, (int) ar->y1, (int) ar->x2, (int) ar->y2, (int) lv_area_get_size(ar));
        }, LV_EVENT_INVALIDATE_AREA, nullptr);
      {
        std::function<int(lv_obj_t *)> cnt = [&](lv_obj_t *o) { int n = 1; for (uint32_t i = 0; i < lv_obj_get_child_count(o); i++) n += cnt(lv_obj_get_child(o, i)); return n; };
        int vis = 0; std::function<void(lv_obj_t *)> cv = [&](lv_obj_t *o) { if (lv_obj_has_flag(o, LV_OBJ_FLAG_HIDDEN)) return; vis++; for (uint32_t i = 0; i < lv_obj_get_child_count(o); i++) cv(lv_obj_get_child(o, i)); };
        cv(lv_screen_active());
        printf("ROCKET_PERF objects on the map page: %d (visible %d)\n", cnt(lv_screen_active()), vis);
      }
      rk::play("Falcon 9 | Starlink Group 12-7");
      lv_refr_now(disp);
      long tot = 0, mx = 0; double us = 0, umx = 0; int n = 0;
      while (rk::playing()) {
        sat_host_now += 0.016;  // the device's 16 ms refresh; REFR_START runs frame()
        g_flush_px = 0;
        auto a = std::chrono::steady_clock::now();
        lv_refr_now(disp);
        double d = std::chrono::duration<double, std::micro>(std::chrono::steady_clock::now() - a).count();
        if (!rk::playing()) break;
        if (getenv("ROCKET_SPIKES") && d > 1500) printf("  spike n=%d t=%.2fs px=%ld us=%.0f\n", n, n * 0.016, g_flush_px, d);
        tot += g_flush_px; mx = std::max(mx, g_flush_px); us += d; umx = std::max(umx, d); n++;
      }
      printf("ROCKET_PERF (16 ms refresh) frames %d  avg px %ld (%.0f%% screen)  max px %ld  avg %.0f us  max %.0f us\n", n, tot / n, 100.0 * tot / n / 230400, mx, us / n, umx);
    }
    if (getenv("ROCKET_GIF")) {  // the README animation: the real code, frame by frame
      system("rm -rf " OUT_DIR "/rgif && mkdir -p " OUT_DIR "/rgif");
      if (sat::ui.w.status)  // not the test data's CelesTrak error
        lv_label_set_text(sat::ui.w.status, "Falcon 9 lifting off now - Cape Canaveral SFS");
      rk::play("Falcon 9 | Starlink Group 12-7");
      for (int f = 0; rk::playing(); f++) {
        sat_host_now += 0.033;  // a 30 fps GIF; each refresh runs frame() itself
        lv_refr_now(disp);
        if (!rk::playing())
          break;
        char fn[80];
        snprintf(fn, sizeof(fn), OUT_DIR "/rgif/f%03d.ppm", f);
        save_ppm(fn);
      }
    }
    {  // UI-69m: the splashdown plays over the map and cleans up after itself
      const bool gif = getenv("SPLASH_GIF") != nullptr;
      if (gif)
        system("rm -rf " OUT_DIR "/sgif && mkdir -p " OUT_DIR "/sgif");
      static sat::Alert sa = {};  // a real splashdown alert on the line: parachute icon, centred by draw_hud
      snprintf(sa.text, sizeof(sa.text), "SpaceX Crew-12 Crew Dragon Splashdown now");
      sa.col = sat::C_EVENT;
      sa.glyph = "\xF3\xB0\xB2\xB4";  // parachute
      sa.kind = -1;
      sat::alert_override = &sa;
      sat::draw_hud(sat_host_now);
      rk::play_splash_now();
      CHECK(rk::playing() && rk::st.splash && rk::st.sea && rk::st.lines, "splashdown plays");
      int frames = 0;
      for (int f = 0; rk::playing() && f < 400; f++) {
        sat_host_now += 0.033;
        lv_refr_now(disp);
        if (!rk::playing())
          break;
        frames++;
        if (gif) {
          char fn[80];
          snprintf(fn, sizeof(fn), OUT_DIR "/sgif/f%03d.ppm", f);
          save_ppm(fn);
        }
      }
      CHECK(!rk::playing() && rk::st.sea == nullptr && rk::st.lines == nullptr && frames > 150, "splashdown ends (%d frames)", frames);
      sat::alert_override = nullptr;
    }
    {  // UI-93: the Starship catch plays over the map, the arms close and it cleans up after itself
      const bool gif = getenv("CATCH_GIF") != nullptr;
      if (gif)
        system("rm -rf " OUT_DIR "/cgif && mkdir -p " OUT_DIR "/cgif");
      rk::play_catch_now();
      CHECK(rk::playing() && rk::st.starcatch && rk::st.scene && !rk::st.splash && !rk::st.undock, "starship catch plays");
      int frames = 0;
      float deg_mid = -1, y_mid = -1, fl_mid = -1, x_mid = -1, tilt_mid = -1;
      for (int f = 0; rk::playing() && f < 400; f++) {
        sat_host_now += 0.033;
        lv_refr_now(disp);
        if (!rk::playing())
          break;
        frames++;
        const float ts = f * 0.033f;
        if (ts > 2.0f && deg_mid < 0)
          deg_mid = rk::st.sc_deg, y_mid = rk::st.sc_y, fl_mid = rk::st.sc_fl, x_mid = rk::st.sc_x, tilt_mid = rk::st.sc_tilt;
        if (gif) {
          char fn[80];
          snprintf(fn, sizeof(fn), OUT_DIR "/cgif/f%03d.ppm", f);
          save_ppm(fn);
        }
      }
      CHECK(deg_mid > 0.99f && y_mid > 0 && y_mid < rk::CT_Y_END && fl_mid > 40, "catch: arms wide and engines burning on the way down (%.2f open, y %.0f, flame %.0f)", deg_mid, y_mid, fl_mid);
      CHECK(x_mid > rk::CT_X + 20 && tilt_mid > 3, "catch: coming in from the side away from the tower, tilted (x %.0f, %.0f deg)", x_mid, tilt_mid);
      CHECK(!rk::playing() && rk::st.scene == nullptr && frames > 200, "catch ends (%d frames)", frames);
      float x_e, y_e, t_e, d_e, f_e;
      rk::catch_pose(4.2f, x_e, y_e, t_e, d_e, f_e);
      CHECK(d_e > 0.05f && d_e < 0.9f && y_e < rk::CT_Y_END - 3 && x_e > rk::CT_X && f_e > 40, "catch: the arms are part-closed while the ship is still sinking and drifting in, plume burning (%.2f open, y %.0f, x %.0f)", d_e, y_e, x_e);
      rk::catch_pose(8.0f, x_e, y_e, t_e, d_e, f_e);
      CHECK(x_e == rk::CT_X && y_e == rk::CT_Y_END && t_e == 0 && d_e == 0 && f_e == 0, "catch: held beside the tower, wrapped in the closed arms with the engines out (y %.0f, %.2f open, flame %.0f)", y_e, d_e, f_e);
      rk::catch_pose(0.0f, x_e, y_e, t_e, d_e, f_e);
      CHECK(y_e + rk::CT_SH_H < 0 && d_e > 0.99f && x_e > rk::CT_X + 60 && t_e > 20, "catch: starts off the top with the arms open");
    }
    if (getenv("ABOUT_GIF")) {  // UI-67a: the shooting star over the About page's logo
      lv_obj_t *old = lv_screen_active();
      lv_obj_t *scr = lv_obj_create(nullptr);
      lv_obj_set_style_bg_color(scr, lv_color_hex(0x000000), 0);
      lv_screen_load(scr);
      lv_obj_t *box = lv_obj_create(scr);
      lv_obj_remove_style_all(box);
      lv_obj_set_size(box, 112, 112);
      lv_obj_set_pos(box, 12, 50);
      sat::logo_show(box, 112);
      sat::logo_meteor(box);
      lv_obj_t *l = lv_label_create(scr);
      lv_label_set_text(l, "Sky Tracker");
      lv_obj_set_style_text_font(l, &mono18, 0);
      lv_obj_set_style_text_color(l, lv_color_hex(0xFFFFFF), 0);
      lv_obj_set_pos(l, 138, 56);
      system("rm -rf " OUT_DIR "/agif && mkdir -p " OUT_DIR "/agif");
      lv_rand_set_seed(7);
      for (int f = 0; f < 300; f++) {  // 10 s
        sat_host_now += 0.033;
        sat::logo_meteor_step();
        lv_refr_now(disp);
        char fn[80];
        snprintf(fn, sizeof(fn), OUT_DIR "/agif/f%03d.ppm", f);
        save_ppm(fn);
      }
      lv_screen_load(old);
      lv_obj_delete(scr);
    }
    if (getenv("BOOT_GIF")) {  // UI-69k: the launch over a mock of the boot screen (wifi_page)
      lv_obj_t *old = lv_screen_active();
      lv_obj_t *scr = lv_obj_create(nullptr);
      lv_obj_set_style_bg_color(scr, lv_color_hex(0x000000), 0);
      lv_screen_load(scr);
      lv_obj_t *box = lv_obj_create(scr);
      lv_obj_remove_style_all(box);
      lv_obj_set_size(box, 200, 200);
      lv_obj_align(box, LV_ALIGN_TOP_MID, 0, 46);
      sat::logo_show(box, 200);
      auto lbl = [&](const char *t, const lv_font_t *f, uint32_t c, int y) {
        lv_obj_t *l = lv_label_create(scr);
        lv_label_set_text(l, t);
        lv_obj_set_style_text_font(l, f, 0);
        lv_obj_set_style_text_color(l, lv_color_hex(c), 0);
        lv_obj_set_style_text_align(l, LV_TEXT_ALIGN_CENTER, 0);
        lv_obj_set_width(l, 380);
        lv_obj_align(l, LV_ALIGN_TOP_MID, 0, y);
      };
      lbl("Sky Tracker", &mono18, 0xFFFFFF, 266);  // (the harness mono24 has caps only)
      lbl("Connecting to Wi-Fi", &mono18, 0xFFFFFF, 306);
      lbl("Home Network", &mono16, 0x9AA6C8, 334);
      lbl("GPS: connected, searching\nCompass: connected (QMC5883L)", &mono16, 0x7E8BB3, 372);
      system("rm -rf " OUT_DIR "/bgif && mkdir -p " OUT_DIR "/bgif");
      rk::play_boot();
      CHECK(rk::playing() && rk::st.banner == nullptr, "boot launch: plays, no banner");
      const int switch_at = getenv("BOOT_SWITCH") ? atoi(getenv("BOOT_SWITCH")) : -1;  // the map takes over mid-flight, as when Wi-Fi connects
      for (int f = 0; rk::playing(); f++) {
        sat_host_now += 0.033;
        if (f == switch_at)
          lv_screen_load(page1);
        lv_refr_now(disp);
        if (!rk::playing())
          break;
        char fn[80];
        snprintf(fn, sizeof(fn), OUT_DIR "/bgif/f%03d.ppm", f);
        save_ppm(fn);
      }
      lv_screen_load(old);
      lv_obj_delete(scr);
    }
    {  // a frame that takes long does not leave a gap in the smoke trail (the map's first draw once took ~1 s)
      rk::play("Falcon 9 | Gap test");
      for (int f = 0; f < 20 && rk::playing(); f++) {
        sat_host_now += 0.033;
        lv_refr_now(disp);
      }
      const int before = rk::st.puff_next;
      sat_host_now += 1.2;
      lv_refr_now(disp);
      CHECK(rk::playing() && rk::st.puff_next - before >= 7, "smoke: a 1.2 s frame still leaves its puffs (%d new)", rk::st.puff_next - before);
      while (rk::playing()) {
        sat_host_now += 0.2;
        lv_refr_now(disp);
      }
    }
    {  // the banner keeps a long name on one line inside its border
      rk::play("Falcon 9 Block 5 | SDA Tranche 1 Transport Layer A");
      lv_refr_now(disp);
      lv_obj_update_layout(rk::st.banner);
      lv_area_t lb, bb;
      lv_obj_get_coords(rk::st.label, &lb);
      lv_obj_get_coords(rk::st.banner, &bb);
      printf("banner label %d..%d in %d..%d: '%s'\n", (int) lb.y1, (int) lb.y2, (int) bb.y1, (int) bb.y2, lv_label_get_text(rk::st.label));
      CHECK(lb.y1 >= bb.y1 + 2 && lb.y2 <= bb.y2 - 2, "banner text inside its border");
      if (getenv("ROCKET_GIF")) save_ppm(OUT_DIR "/banner_long.ppm");
      rk::stop();
    }
    rk::play_now();
    CHECK(rk::playing(), "button plays it");
    CHECK(sat::rocket::active(), "sat::tick pauses while it plays (UI-69b)");
    lv_obj_send_event(rk::st.catcher, LV_EVENT_CLICKED, nullptr);
    CHECK(!rk::playing() && lv_obj_get_child_count(lv_layer_top()) == 0, "a tap skips it");
    {  // UI-69f undocking at the ISS at its time
      sat::live.events.clear();
      sat::net::EventRec e;
      snprintf(e.name, sizeof(e.name), "SpaceX Crew-12 Crew Dragon Undocking");
      snprintf(e.type, sizeof(e.type), "Spacecraft Undocking");
      e.exact = true;
      e.iss = true;
      e.t = sat::clock_now() - 3;
      sat::live.events.push_back(e);
      rk::check();
      CHECK(rk::playing() && rk::st.undock && !strcmp(lv_label_get_text(rk::st.label), "SpaceX Crew-12 Crew Dragon Undocking"), "undocking plays at its time");
      if (getenv("UNDOCK_GIF")) {
        system("rm -rf " OUT_DIR "/ugif && mkdir -p " OUT_DIR "/ugif");
        static sat::Alert ua = {};  // the alert line says what is happening, as on the device
        snprintf(ua.text, sizeof(ua.text), "SpaceX Crew-12 Crew Dragon Undocking now");
        ua.col = sat::C_EVENT;
        ua.glyph = "\xF3\xB1\x8E\x83";
        ua.kind = -1;
        sat::alert_override = &ua;
        sat::draw_hud(sat_host_now);
        rk::play_scene(true, e.name);
        for (int f = 0; rk::playing(); f++) {
          sat_host_now += 0.033;
          lv_refr_now(disp);
          if (!rk::playing()) break;
          char fn[80];
          snprintf(fn, sizeof(fn), OUT_DIR "/ugif/f%03d.ppm", f);
          save_ppm(fn);
        }
        sat::alert_override = nullptr;
      }
      sat_host_now += 7;
      rk::frame();
      CHECK(!rk::playing() && lv_obj_get_child_count(lv_layer_top()) == 0, "undocking cleans up");
      rk::check();
      CHECK(!rk::playing(), "undocking once");
      rk::play_undock_now();
      CHECK(rk::playing() && rk::st.undock, "undocking button");
      rk::stop();
      sat::live.events.clear();
    }
    {  // UI-94: the Starship catch plays at the time of Launch Library's catch-attempt event, once, and only for such an event
      rk::stop();
      sat::live.events.clear();
      sat::net::EventRec e;
      snprintf(e.name, sizeof(e.name), "Starship Orbital Catch Attempt");
      snprintf(e.type, sizeof(e.type), "Spacecraft Landing");
      e.exact = false;
      e.t = sat::clock_now() - 3;
      sat::live.events.push_back(e);
      rk::check();
      CHECK(!rk::playing(), "catch event with an uncertain time does not play");
      sat::live.events[0].exact = true;
      sat::live.events[0].t = sat::clock_now() + 600;
      rk::check();
      CHECK(!rk::playing(), "catch event waits for its time");
      sat::live.events[0].t = sat::clock_now() - 3;
      rk::check();
      CHECK(rk::playing() && rk::st.starcatch && !strcmp(lv_label_get_text(rk::st.label), "Starship Orbital Catch Attempt"), "catch plays at its time");
      rk::stop();
      rk::check();
      CHECK(!rk::playing(), "catch plays once");
      sat::live.events.clear();
      snprintf(e.name, sizeof(e.name), "Dragon Landing Burn Test");
      e.exact = true;
      e.t = sat::clock_now() - 3;
      sat::live.events.push_back(e);
      rk::check();
      CHECK(!rk::playing(), "a landing event that is not a catch does not start the catch");
      sat::live.events.clear();
    }
    {  // UI-69p docking at the ISS at its time
      sat::live.events.clear();
      sat::net::EventRec e;
      snprintf(e.name, sizeof(e.name), "SpaceX CRS-35 Dragon Docking");
      snprintf(e.type, sizeof(e.type), "Docking");
      e.exact = true;
      e.iss = true;
      e.t = sat::clock_now() - 3;
      sat::live.events.push_back(e);
      rk::check();
      CHECK(rk::playing() && rk::st.dock && rk::st.undock && !strcmp(lv_label_get_text(rk::st.label), "SpaceX CRS-35 Dragon Docking"),
            "docking plays at its time");
      const bool gif = getenv("DOCK_GIF") != nullptr;
      if (gif) {
        system("rm -rf " OUT_DIR "/dgif && mkdir -p " OUT_DIR "/dgif");
        static sat::Alert da = {};
        snprintf(da.text, sizeof(da.text), "SpaceX CRS-35 Dragon Docking now");
        da.col = sat::C_EVENT;
        da.glyph = "\xF3\xB1\x8E\x83";
        da.kind = -1;
        sat::alert_override = &da;
        sat::draw_hud(sat_host_now);
        rk::play_scene(false, e.name, false, false, true);
      }
      int frames = 0;
      float x0 = 0, y0 = 0, x1 = 0, y1 = 0;
      rk::dock_capsule_at(0, x0, y0);
      rk::dock_capsule_at(rk::DOCK_GO, x1, y1);
      CHECK(y0 + rk::CAP_H < 0 && (int) y1 == rk::PORT_Y - rk::CAP_H && (int) x1 == rk::PORT_X - rk::CAP_W / 2,
            "docking path: in from off the top, nose at the port at contact (%.0f,%.0f -> %.0f,%.0f)", x0, y0, x1, y1);
      for (int f = 0; rk::playing() && f < 400; f++) {
        sat_host_now += 0.033;
        lv_refr_now(disp);
        if (!rk::playing())
          break;
        frames++;
        if (gif) {
          char fn[80];
          snprintf(fn, sizeof(fn), OUT_DIR "/dgif/f%03d.ppm", f);
          save_ppm(fn);
        }
      }
      sat::alert_override = nullptr;
      CHECK(!rk::playing() && lv_obj_get_child_count(lv_layer_top()) == 0 && frames > 150, "docking ends and cleans up (%d frames)", frames);
      rk::check();
      CHECK(!rk::playing(), "docking once");
      rk::play_dock_now();
      CHECK(rk::playing() && rk::st.dock, "docking button");
      rk::stop();
      sat::live.events.clear();
    }
    {  // UI-54: a launch past its time says "launched", not "in 0s"; one whose time was never confirmed says nothing
      sat::live.launches.clear();
      sat::net::LaunchRec l;
      snprintf(l.rocket, sizeof(l.rocket), "Falcon 9");
      snprintf(l.name, sizeof(l.name), "Falcon 9 | Starlink Group 15-25");
      snprintf(l.where, sizeof(l.where), "Vandenberg SFB, CA, USA");
      snprintf(l.status, sizeof(l.status), "Go");
      l.net = sat::clock_now() - 60;
      sat::live.launches.push_back(l);
      sat::Alert la[sat::MAX_ALERTS];
      auto launch_text = [&]() {
        const int n = sat::collect_alerts(sat_host_now, la, sat::MAX_ALERTS);
        for (int i = 0; i < n; i++)
          if (strstr(la[i].text, "Falcon 9")) return std::string(la[i].text);
        return std::string();
      };
      std::string tx = launch_text();
      CHECK(tx.find("launched") != std::string::npos && tx.find(" in 0s") == std::string::npos && tx.find("launches in") == std::string::npos,
            "a launch past its time says it launched (%s)", tx.c_str());
      snprintf(sat::live.launches[0].status, sizeof(l.status), "TBD");
      CHECK(launch_text().empty(), "...and one whose time was never confirmed says nothing");
      sat::live.launches[0].net = sat::clock_now() + 1800;
      snprintf(sat::live.launches[0].status, sizeof(l.status), "Go");
      tx = launch_text();
      CHECK(tx.find("launches in") != std::string::npos || tx.find(" in ") != std::string::npos, "a launch ahead still counts down (%s)", tx.c_str());
      sat::live.launches.clear();
    }
    {  // UI-90 the UFO and the cat, drawn on a dark sky: frames for the preview sheet
      namespace oc = sat::octo;
      static uint16_t bgmap[480 * 480];  // the real sky page (RENDER_REAL=1: on the cached CelesTrak lists), as the test left it with no card open
      sat::dbg::run("close");
      sat::tick();
      lv_obj_invalidate(lv_screen_active());
      lv_refr_now(lv_display_get_default());
      for (int i = 0; i < 480 * 480; i++)
        bgmap[i] = (uint16_t) ((fb[i] >> 8) | (fb[i] << 8));  // (the panel is byte-swapped)
      {
        lv_area_t sb = {0, 0, 0, 0};
        if (sat::ui.w.sky)
          lv_obj_get_coords(sat::ui.w.sky, &sb);
        printf("REAL DISC: sky object at %d,%d size %d; ui.cx %d cy %d radius %d\n", (int) sb.x1, (int) sb.y1, (int) (sb.x2 - sb.x1 + 1), sat::ui.cx, sat::ui.cy, sat::ui.radius);
      }
      static uint16_t buf[480 * 480];
      auto frame = [&](const char *name, int who, float t, int idx, int idy, int item = 0, int planet = 2, int var = 0) {
        for (int i = 0; i < 480 * 480; i++)
          buf[i] = oc::c565(0x0B1220);
        for (int i = 0; i < 60; i++)  // a few stars
          buf[((i * 97) % 470) * 480 + (i * 211) % 470] = 0xFFFF;
        oc::disc_origin();  // the real disc: the sky object's corner plus ui.cx, ui.cy
        if ((who == oc::CR_CAT && !strncmp(name, "cat_s", 5)) || who == oc::CR_UFO)  // the story frames: on the real map
          memcpy(buf, bgmap, sizeof(buf));
        oc::critter = who;
        oc::in_dx = idx, oc::in_dy = idy, oc::out_dx = -idx, oc::out_dy = -idy;
        const oc::Rz rz = {(uint8_t *) buf, 480 * 2, 0, 0, 479, 479};
        if (who == oc::CR_CAT) {
          oc::n_ctg = 3;
          const float TX[3] = {150, 300, 215}, TY[3] = {160, 110, 330};
          for (int i = 0; i < 3; i++)
            oc::ctg[i] = {TX[i], TY[i], 14, {nullptr, nullptr}, false};
          oc::cat_plan();
          if (!strncmp(name, "cat_s", 5)) {  // stand-ins for what it shoots: on the map until their shot lands, back when the disc comes back
            static const uint32_t COL[3] = {0xFFD84A, 0xC8C8D0, 0xD4603C};  // the Sun, the Moon, Mars
            static const float RAD[3] = {13, 11, 8};
            for (int i = 0; i < 3; i++)
              if (!(t >= oc::shot_hit(i) && t < oc::cp.t_rest)) {
                oc::disc(rz, oc::ctg[i].x, oc::ctg[i].y, RAD[i] + 3, oc::c565(COL[i]), 8);
                oc::disc(rz, oc::ctg[i].x, oc::ctg[i].y, RAD[i], oc::c565(COL[i]));
              }
          }
        }
        if (who == oc::CR_UFO) {  // the UFO takes a thing off the map: item 0 Sun, 1 Moon, 2 planet (planet), 3 ISS, 4 satellite, 5 star, 6 constellation, 7 cow
          oc::n_ctg = 1;
          oc::ctg[0] = {300, 330, 12, {nullptr, nullptr}, false, (uint8_t) item, (int8_t) planet};
          if (item == 6) {  // a figure: the Big Dipper, in the lower middle
            static const float Q[7][2] = {{250, 300}, {275, 310}, {298, 322}, {320, 336}, {330, 360}, {362, 356}, {358, 334}};
            oc::fig.n = 0;
            for (int i = 0; i + 1 < 7; i++)
              oc::fig.s[oc::fig.n++] = {Q[i][0], Q[i][1], Q[i + 1][0], Q[i + 1][1], true};
            oc::fig.bx0 = 250, oc::fig.bx1 = 362, oc::fig.by0 = 300, oc::fig.by1 = 360;
            snprintf(oc::ufo_c, sizeof(oc::ufo_c), "Ursa Major");
            oc::ctg[0].x = 306, oc::ctg[0].y = 330;
          } else if (item == 7)
            oc::ctg[0].y = 415;
          oc::hover_x = 260, oc::hover_y = 262;
          oc::ufo_setup();
          if (t < oc::UFO_LIFT && item != 7) {  // the thing on the map, before the beam takes hold
            if (item == 5)
              oc::disc(rz, 300, 330, 3, oc::c565(0xFFFFFF));
            else
              oc::paint_item(rz, oc::ctg[0].x, oc::ctg[0].y, 1.0f, t);
          }
          oc::paint_ufo(rz, t);
          if (!rk::st.font)
            rk::st.font = &mono18;
          oc::st.t = t;
          oc::bubble_geom(t - oc::ufo_delay, oc::beat_at(t - oc::ufo_delay), oc::st.bx, oc::st.by, oc::st.bw, oc::st.bh);
          if (oc::st.bw > 0) {  // the speech bubble, through a canvas on the same pixels
            static lv_draw_buf_t db;
            static lv_obj_t *cv = nullptr;
            lv_draw_buf_init(&db, 480, 480, LV_COLOR_FORMAT_RGB565, 960, buf, sizeof(buf));
            if (!cv)
              cv = lv_canvas_create(lv_screen_active());
            lv_canvas_set_draw_buf(cv, &db);
            lv_layer_t layer;
            lv_canvas_init_layer(cv, &layer);
            oc::paint_bubble(&layer);
            lv_canvas_finish_layer(cv, &layer);
          }
        } else
          oc::paint_cat(rz, t);
        char path[160];
        snprintf(path, sizeof(path), OUT_DIR "/renders/critter_%s.ppm", name);
        FILE *f = fopen(path, "wb");
        fprintf(f, "P6\n480 480\n255\n");
        for (int i = 0; i < 480 * 480; i++) {
          const uint16_t c = buf[i];
          fputc(((c >> 11) & 31) * 255 / 31, f), fputc(((c >> 5) & 63) * 255 / 63, f), fputc((c & 31) * 255 / 31, f);
        }
        fclose(f);
      };
      frame("ufo_arrive", oc::CR_UFO, 1.0f, 1, 0, 4);
      frame("ufo_hover", oc::CR_UFO, 3.6f, 1, 0, 4);
      frame("ufo_beam", oc::CR_UFO, 5.4f, 1, 0, 4);
      frame("ufo_leave", oc::CR_UFO, 8.9f, 1, 0, 4);
      frame("item_saturn", oc::CR_UFO, 5.0f, 1, 0, 2, 4);
      frame("item_jupiter", oc::CR_UFO, 5.0f, 1, 0, 2, 3);
      frame("item_mars", oc::CR_UFO, 5.0f, 1, 0, 2, 2);
      frame("item_moon", oc::CR_UFO, 5.0f, 1, 0, 1);
      frame("item_sun", oc::CR_UFO, 5.0f, 1, 0, 0);
      frame("item_iss", oc::CR_UFO, 5.0f, 1, 0, 3);
      frame("item_star", oc::CR_UFO, 5.0f, 1, 0, 5);
      frame("item_const", oc::CR_UFO, 5.0f, 1, 0, 6);
      frame("item_cow", oc::CR_UFO, 7.0f, 1, 0, 7);
      frame("item_cow_beam", oc::CR_UFO, 5.4f, 1, 0, 7);
      frame("item_cow_walk", oc::CR_UFO, 0.9f, 1, 0, 7);
      frame("item_cow_graze", oc::CR_UFO, 2.6f, 1, 0, 7);
      {  // the cat's story on the map: arriving, a shot lands, the next, moving aside, charging, firing, the blast, the dark, coming back
        const float TS[12] = {1.0f, 2.4f, 3.12f, 4.3f, 5.0f, 6.0f, 6.9f, 7.4f, 9.3f, 11.0f, 13.0f, 14.0f};
        for (int i = 0; i < 12; i++) {
          char nm[32];
          snprintf(nm, sizeof(nm), "cat_s%d", i);
          frame(nm, oc::CR_CAT, TS[i], 1, 0);
        }
      }
      {  // UI-91 the axolotl: the poses and colours, on a dark water backdrop (the strip is made from these by make_axolotl_strip.py)
        static const float PH[4] = {0.0f, 1.6f, 3.1f, 4.7f};
        for (int v = 0; v < 4; v++)
          for (int k = 0; k < 4; k++) {
            for (int y = 0; y < 480; y++)
              for (int x = 0; x < 480; x++)
                buf[y * 480 + x] = oc::c565(0x0B1A2C + ((y * 12 / 480) << 8) + ((y * 18 / 480) << 0));
            const oc::Rz rz = {(uint8_t *) buf, 480 * 2, 0, 0, 479, 479};
            oc::paint_axolotl(rz, 240, 250, 2.3f, k == 3 ? -1.0f : 1.0f, PH[k], v, 0.0f);
            char path[160];
            snprintf(path, sizeof(path), OUT_DIR "/renders/axolotl_%d_%d.ppm", v, k);
            FILE *fp = fopen(path, "wb");
            fprintf(fp, "P6\n480 480\n255\n");
            for (int i = 0; i < 480 * 480; i++) {
              const uint16_t c = buf[i];
              fputc(((c >> 11) & 31) * 255 / 31, fp), fputc(((c >> 5) & 63) * 255 / 63, fp), fputc((c & 31) * 255 / 31, fp);
            }
            fclose(fp);
          }
      }
      if (getenv("CRITTER_GIF")) {  // the axolotl swimming: one tail wave in 24 frames, drifting a little (axolotl.gif)
        for (int i = 0; i < 24; i++) {
          for (int y = 0; y < 480; y++)
            for (int x = 0; x < 480; x++)
              buf[y * 480 + x] = oc::c565(0x0B1A2C + ((y * 12 / 480) << 8) + ((y * 18 / 480) << 0));
          const oc::Rz rz = {(uint8_t *) buf, 480 * 2, 0, 0, 479, 479};
          const float ph = i * 6.2832f / 24;
          oc::paint_axolotl(rz, 240 + 6 * std::sin(ph), 250 + 5 * std::sin(ph * 2), 2.3f, 1.0f, ph, 0, 0.0f);
          char path[160];
          snprintf(path, sizeof(path), OUT_DIR "/renders/axolotl_anim_%03d.ppm", i);
          FILE *fp = fopen(path, "wb");
          fprintf(fp, "P6\n480 480\n255\n");
          for (int q = 0; q < 480 * 480; q++) {
            const uint16_t c = buf[q];
            fputc(((c >> 11) & 31) * 255 / 31, fp), fputc(((c >> 5) & 63) * 255 / 63, fp), fputc((c & 31) * 255 / 31, fp);
          }
          fclose(fp);
        }
      }
      {  // UI-91 the axolotl's visit as the code plans it, on the real map (axolotl_visit_NNN.ppm at 10 fps with CRITTER_GIF; one frame of it always)
        oc::critter = oc::CR_AXO;
        oc::in_dx = -1, oc::in_dy = 1, oc::out_dx = 1, oc::out_dy = -1;
        oc::n_ctg = 3;
        oc::ctg[0] = {345, 140, 5, {nullptr, nullptr}, false, 4, 0};  // a satellite
        oc::ctg[1] = {150, 215, 4, {nullptr, nullptr}, false, 5, 0};  // a star
        oc::ctg[2] = {300, 335, 5, {nullptr, nullptr}, false, 3, 0};  // the ISS
        oc::axo_plan();
        oc::axo_lines();
        if (!rk::st.font)
          rk::st.font = &mono18;
        CHECK(oc::ap.t_end > 8 && oc::ap.t_end < 30, "the axolotl's visit takes %.1f s", oc::ap.t_end);
        for (int q = 0; q < 3; q++)
          CHECK(oc::ap.pull[q] > 1.0f && oc::ap.regrow[q] > oc::ap.pull[q] + 1.0f && oc::ap.regrow[q] < oc::ap.t_end, "target %d is gulped at %.1f and regrows at %.1f", q, oc::ap.pull[q], oc::ap.regrow[q]);
        for (int q = 0; q < 3; q++) {  // they return only once it has swum off (its middle is 150+ px outside the screen)
          float xe, ye, fe, de;
          oc::axo_pos(oc::ap.regrow[q], xe, ye, fe, de, true);
          CHECK(xe < -100 || xe > 580 || ye < -100 || ye > 580, "target %d regrows at %.1f with the axolotl still at (%.0f, %.0f)", q, oc::ap.regrow[q], xe, ye);
        }
        float mxx = 0;  // a smooth path: no jump between frames (px in 0.1 s)
        for (float t = 0.1f; t < oc::ap.t_end; t += 0.1f) {
          float xa, ya, fa, da, xb, yb, fb, db;
          oc::axo_pos(t - 0.1f, xa, ya, fa, da, true);
          oc::axo_pos(t, xb, yb, fb, db, true);
          mxx = std::max(mxx, std::hypot(xb - xa, yb - ya));
        }
        CHECK(mxx < 75, "the axolotl never jumps (%.0f px in 0.1 s at most)", mxx);
        const int NF = getenv("CRITTER_GIF") ? (int) (oc::ap.t_end * 10) + 6 : 0;
        for (int fr = 0; fr < NF; fr++) {
          const float t = fr * 0.1f;
          memcpy(buf, bgmap, sizeof(buf));
          const oc::Rz rz = {(uint8_t *) buf, 480 * 2, 0, 0, 479, 479};
          for (int i = 0; i < 3; i++) {  // what it eats: on the map till gulped, back when it regrows (the host cannot take it off the real map)
            if (t >= oc::ap.pull[i] && t < oc::ap.regrow[i])
              continue;
            oc::disc(rz, oc::ctg[i].x, oc::ctg[i].y, 6, oc::c565(0xDDE8FF), 8);
            oc::disc(rz, oc::ctg[i].x, oc::ctg[i].y, 3.2f, oc::c565(0xFFFFFF));
          }
          for (int i = 0; i < 3; i++)
            oc::ap.back[i] = t >= oc::ap.regrow[i];
          oc::paint_axo(rz, t);
          oc::st.t = t;
          oc::bubble_geom(t, oc::beat_at(t), oc::st.bx, oc::st.by, oc::st.bw, oc::st.bh);
          if (oc::st.bw > 0) {
            static lv_draw_buf_t db;
            static lv_obj_t *cv = nullptr;
            lv_draw_buf_init(&db, 480, 480, LV_COLOR_FORMAT_RGB565, 960, buf, sizeof(buf));
            if (!cv)
              cv = lv_canvas_create(lv_screen_active());
            lv_canvas_set_draw_buf(cv, &db);
            lv_layer_t layer;
            lv_canvas_init_layer(cv, &layer);
            oc::paint_bubble(&layer);
            lv_canvas_finish_layer(cv, &layer);
          }
          char path[160];
          snprintf(path, sizeof(path), OUT_DIR "/renders/axolotl_visit_%03d.ppm", fr);
          FILE *fp = fopen(path, "wb");
          fprintf(fp, "P6\n480 480\n255\n");
          for (int q = 0; q < 480 * 480; q++) {
            const uint16_t c = buf[q];
            fputc(((c >> 11) & 31) * 255 / 31, fp), fputc(((c >> 5) & 63) * 255 / 63, fp), fputc((c & 31) * 255 / 31, fp);
          }
          fclose(fp);
        }
        oc::critter = oc::CR_OCTO;
        oc::n_ctg = 0;
      }
      {  // UI-92 Audrey: poses on a dark backdrop (audrey_N.ppm), and a feeding scripted for the preview (audrey_anim_NNN.ppm with CRITTER_GIF)
        auto save = [&](const char *path) {
          FILE *fp = fopen(path, "wb");
          fprintf(fp, "P6\n480 480\n255\n");
          for (int q = 0; q < 480 * 480; q++) {
            const uint16_t c = buf[q];
            fputc(((c >> 11) & 31) * 255 / 31, fp), fputc(((c >> 5) & 63) * 255 / 63, fp), fputc((c & 31) * 255 / 31, fp);
          }
          fclose(fp);
        };
        auto bg = [&]() {
          for (int y = 0; y < 480; y++)
            for (int x = 0; x < 480; x++)
              buf[y * 480 + x] = oc::c565(0x0B1A2C + ((y * 12 / 480) << 8) + ((y * 18 / 480) << 0));
        };
        const oc::Rz rz = {(uint8_t *) buf, 480 * 2, 0, 0, 479, 479};
        struct P {
          float ex, ey, tilt, open, sway, fx;
        };
        const P PS[4] = {{275, 215, 0.25f, 0.1f, 0.0f, 1}, {290, 190, 0.2f, 1.0f, 1.0f, 1}, {360, 255, 0.5f, 0.5f, 2.0f, 1}, {190, 210, 0.3f, 0.8f, 3.0f, -1}};
        for (int i = 0; i < 4; i++) {
          bg();
          oc::paint_audrey(rz, 240, 420, 1.7f, PS[i].fx, PS[i].ex, PS[i].ey, PS[i].tilt, PS[i].open, PS[i].sway, -1);
          char path[160];
          snprintf(path, sizeof(path), OUT_DIR "/renders/audrey_%d.ppm", i);
          save(path);
        }
        if (getenv("CRITTER_GIF"))
          for (int i = 0; i < 70; i++) {
            const float t = i * 0.1f;
            bg();
            const float TX = 340, TY = 190, KK = 1.7f, DT = 120;  // the satellite it eats; how far the tongue reaches
            auto ez = [](float u) { u = std::min(1.0f, std::max(0.0f, u)); return u * u * (3 - 2 * u); };
            const float lean = ez((t - 0.8f) / 1.0f) * (1 - ez((t - 3.0f) / 1.0f));  // reaches for it, and comes back
            const float tilt = 0.25f + 0.2f * lean, ct = std::cos(tilt), st2 = std::sin(tilt), th = tilt + 0.09f;  // (th: the tongue's way, the middle of the open jaws)
            const float peakx = TX - (DT + 4 * KK) * std::cos(th) - KK * 14 * ct, peaky = TY - (DT + 4 * KK) * std::sin(th) - KK * 14 * st2;  // where the hinge is so the tongue's line reaches the satellite
            const float ex = 262 + (peakx - 262) * lean + 6 * std::sin(t * 1.3f), ey = 222 + (peaky - 222) * lean + 4 * std::sin(t * 1.9f);
            const float open = t < 1.4f ? 0.0f : t < 1.9f ? ez((t - 1.4f) / 0.5f) : t < 2.55f ? 1.0f : t < 2.7f ? 1 - ez((t - 2.55f) / 0.15f) : 0.0f;  // (open till the satellite is in)
            const float tongue = t < 1.6f ? 0.0f : t < 2.25f ? DT * ez((t - 1.6f) / 0.55f) : DT * (1 - ez((t - 2.25f) / 0.3f));  // slithers out, takes the satellite, reels it in
            const float lump = t >= 2.75f && t < 4.0f ? (t - 2.75f) / 1.25f : -1.0f;
            float tipx = TX, tipy = TY;
            const float tamp = t < 2.2f ? std::min(1.0f, std::max(0.0f, (2.2f - t) / 0.45f)) : std::min(1.0f, (t - 2.2f) / 0.15f);  // (the wave dies away as it reaches the satellite, and comes back as it reels it in)
            oc::paint_audrey(rz, 240, 420, 1.7f, 1, ex, ey, tilt, open, t * 1.6f, lump, tongue, t * 9.0f, &tipx, &tipy, tamp);
            if (t < 2.55f) {  // the satellite: where it is, then on the tongue's tip, shrinking as it is reeled in
              const float k = t < 2.2f ? 0.0f : 1.0f, px = TX + (tipx - TX) * k, py = TY + (tipy - TY) * k, rad = 4.5f * (1 - 0.8f * ez((t - 2.45f) / 0.1f));
              oc::disc(rz, px, py, rad + 3, oc::c565(0xDDE8FF), 8);
              oc::disc(rz, px, py, rad, oc::c565(0xFFFFFF));
            }
            if (t >= 5.2f)  // it regrows
              oc::ring_fill(rz, TX, TY, 5 + 20 * std::min(1.0f, (t - 5.2f) / 0.6f), 3 + 19 * std::min(1.0f, (t - 5.2f) / 0.6f), oc::c565(0xFFF0B0), (uint32_t) (22 * (1 - std::min(1.0f, (t - 5.2f) / 0.6f))));
            if (t >= 5.2f) {
              oc::disc(rz, TX, TY, 7.5f, oc::c565(0xDDE8FF), 8);
              oc::disc(rz, TX, TY, 4.5f, oc::c565(0xFFFFFF));
            }
            {  // what it says: "Feed me!" as it reaches, a line after the swallow
              const bool l0 = t >= 0.5f && t < 2.2f, l1 = t >= 3.0f && t < 5.0f;
              if (l0 || l1) {
                if (!rk::st.font)
                  rk::st.font = &mono18;
                oc::st.say[0] = "Feed me!";
                oc::st.say[1] = "Burp. Pardon me.";
                oc::st.t = l0 ? 3.0f : 6.0f;
                oc::is_meal = false;
                lv_point_t sz;
                lv_text_get_size(&sz, oc::st.say[l0 ? 0 : 1], rk::st.font, 0, 0, LV_COORD_MAX, LV_TEXT_FLAG_NONE);
                oc::st.bw = (float) sz.x + 28, oc::st.bh = (float) sz.y + 18;
                oc::st.bx = std::max(10.0f, std::min(480 - oc::st.bw - 10, ex - oc::st.bw / 2 + 20)), oc::st.by = std::max(10.0f, ey - oc::st.bh - 62);
                oc::spk_fixed = true, oc::spk_x = ex + 20, oc::spk_y = ey - 40;
                static lv_draw_buf_t db;
                static lv_obj_t *cv = nullptr;
                lv_draw_buf_init(&db, 480, 480, LV_COLOR_FORMAT_RGB565, 960, buf, sizeof(buf));
                if (!cv)
                  cv = lv_canvas_create(lv_screen_active());
                lv_canvas_set_draw_buf(cv, &db);
                lv_layer_t layer;
                lv_canvas_init_layer(cv, &layer);
                oc::paint_bubble(&layer);
                lv_canvas_finish_layer(cv, &layer);
                oc::spk_fixed = false;
              }
            }
            char path[160];
            snprintf(path, sizeof(path), OUT_DIR "/renders/audrey_anim_%03d.ppm", i);
            save(path);
          }
      }
      {  // the redraw box must hold everything a critter paints (anything outside it is clipped away and leaves smears): paint onto a marked buffer, count marks outside
        static uint16_t mk[480 * 480];
        const oc::Rz rz = {(uint8_t *) mk, 480 * 2, 0, 0, 479, 479};
        for (int who = oc::CR_AXO; who <= oc::CR_AUDREY; who++) {
          oc::critter = who;
          oc::in_dx = -1, oc::in_dy = 1, oc::out_dx = 1, oc::out_dy = -1;
          oc::n_ctg = 3;
          oc::ctg[0] = {345, 140, 5, {nullptr, nullptr}, false, 4, 0};
          oc::ctg[1] = {150, 215, 4, {nullptr, nullptr}, false, 5, 0};
          oc::ctg[2] = {300, 300, 5, {nullptr, nullptr}, false, 3, 0};
          if (who == oc::CR_AXO)
            oc::axo_plan();
          else
            oc::audrey_plan();
          const float te = who == oc::CR_AXO ? oc::ap.t_end : oc::pl.t_end;
          int worst = 0;
          float wt = 0;
          for (float t = 0; t < te; t += 0.1f) {
            for (int i = 0; i < 480 * 480; i++)
              mk[i] = 0x1234;
            for (int q = 0; q < oc::n_ctg; q++)
              oc::pl.back[q] = oc::ap.back[q] = t >= (who == oc::CR_AXO ? oc::ap.regrow[q] : oc::pl.regrow[q]);
            if (who == oc::CR_AXO)
              oc::paint_axo(rz, t);
            else
              oc::paint_audrey_visit(rz, t);
            int32_t bx1, by1, bx2, by2;
            oc::critter_box(t, bx1, by1, bx2, by2);
            int out = 0, ox = -1, oy = -1;
            for (int y = 0; y < 480; y++)
              for (int x = 0; x < 480; x++)
                if (mk[y * 480 + x] != 0x1234 && (x < bx1 || x > bx2 || y < by1 || y > by2))
                  out++, ox = x, oy = y;
            if (out > worst) {
              worst = out, wt = t;
              printf("  [box] t %.1f: %d px outside, last at %d,%d; box %d,%d..%d,%d\n", t, out, ox, oy, (int) bx1, (int) by1, (int) bx2, (int) by2);
            }
          }
          CHECK(worst == 0, "%s: everything painted is inside its redraw box (worst %d px outside, at %.1f s)", who == oc::CR_AXO ? "axolotl" : "Audrey", worst, wt);
        }
        oc::critter = oc::CR_OCTO;
        oc::n_ctg = 0;
      }
      frame("cat_a", oc::CR_CAT, 1.9f, 1, 0);
      frame("cat_b", oc::CR_CAT, 3.2f, 1, 0);
      frame("cat_c", oc::CR_CAT, 1.9f, -1, 1);
      frame("cat_d", oc::CR_CAT, 3.2f, -1, 1);
      if (getenv("CRITTER_GIF")) {  // the animations: frames at 8 fps, put together by make_critter_gif.py
        for (int i = 0; i < 80; i++) {
          char nm[32];
          snprintf(nm, sizeof(nm), "anim_ufo_%03d", i);
          frame(nm, oc::CR_UFO, i * 0.125f, 1, 0, 2, 4);
        }
        for (int i = 0; i < 113; i++) {
          char nm[32];
          snprintf(nm, sizeof(nm), "cat_sanim_%03d", i);
          frame(nm, oc::CR_CAT, i * 0.125f, 1, 0);
        }
      }
      oc::critter = oc::CR_OCTO;
      oc::in_dx = 1, oc::in_dy = 0, oc::out_dx = -1, oc::out_dy = 0;
      oc::hover_x = 260, oc::hover_y = 262;  // (the UFO frames moved it)
      oc::n_ctg = 0;
    }
    {  // UI-77b a greyscale JPEG (the ROM's decoder takes colour only): sky_gray decodes it
      const std::string g = slurp(HOST_DIR "/fixtures/gray_test.jpg");
      int gw = 0, gh = 0;
      CHECK(sat::net::jpeg_size((const uint8_t *) g.data(), g.size(), gw, gh) == -2 && gw == 330 && gh == 272, "a greyscale JPEG is told from a colour one (%dx%d)", gw, gh);
      std::vector<uint16_t> out(240 * 198, 0xF81F);
      int last_rows = 0;
      std::vector<uint8_t> gj(g.begin(), g.end());
      const char *ge = sky_gray_decode(gj.data(), gj.size(), out.data(), 240, 198, [](int d, void *c) { *(int *) c = d; }, &last_rows);
      auto lum = [&](int x, int y) { return (out[y * 240 + x] >> 11) * 255 / 31; };
      CHECK(ge == nullptr && last_rows == 198, "the greyscale JPEG decodes (%s, %d rows)", ge ? ge : "ok", last_rows);
      CHECK(lum(6, 20) < 40 && lum(233, 20) > 215 && lum(120, 20) > 100 && lum(120, 20) < 160, "its gradient comes out dark to bright (%d %d %d)", lum(6, 20), lum(120, 20), lum(233, 20));
      bool filled = true;
      for (int i = 0; i < 240 * 198; i++)
        filled = filled && out[i] != 0xF81F;
      CHECK(filled, "every pixel of the greyscale picture is written");
      {  // a real photo (Mariner 9's Ascraeus Mons): its header says 2x2 sampling for the one grey channel, which a plain TJpgDec reads as 4 blocks to the MCU
        const std::string g2 = slurp(HOST_DIR "/fixtures/gray_2x2.jpg");
        std::vector<uint8_t> gj2(g2.begin(), g2.end());
        std::vector<uint16_t> o2(240 * 198, 0);
        const char *e2 = sky_gray_decode(gj2.data(), gj2.size(), o2.data(), 240, 198, nullptr, nullptr);
        auto l2 = [&](int x, int y) { return (o2[y * 240 + x] >> 11) * 255 / 31; };
        const int want[6][3] = {{30, 100, 238}, {200, 40, 148}, {120, 150, 106}, {60, 185, 123}, {230, 120, 74}, {100, 20, 8}};
        bool same = true;
        for (const auto &q : want)
          same = same && std::abs(l2(q[0], q[1]) - q[2]) <= 25;
        CHECK(e2 == nullptr && same, "a grey JPEG with 2x2 sampling decodes as the picture it is (%s: %d %d %d %d %d %d)", e2 ? e2 : "ok", l2(30, 100), l2(200, 40), l2(120, 150),
              l2(60, 185), l2(230, 120), l2(100, 20));
      }
    }
    {  // UI-85 the octopus
      namespace oc = sat::octo;
      sat::live.events.clear();
      sat::live.launches.clear();
      rk::set_enabled(true);
      oc::set_enabled(true);
      // the timeline: in from the edge, on screen while it talks, out to the left
      oc::st.kind = 0;
      oc::in_dx = 1, oc::in_dy = 0, oc::out_dx = -1, oc::out_dy = 0;  // (a visit picks them at random)
      oc::Model m0;
      oc::build(0, m0);
      CHECK(m0.x0 > 479, "octopus starts off the screen, beyond the right edge (%.0f)", m0.x0);
      float xa, ya, xb, yb;
      oc::pos(0.3f, xa, ya);
      oc::pos(0.6f, xb, yb);
      float xc, yc, xd, yd;
      oc::pos(1.5f, xc, yc);
      oc::pos(1.8f, xd, yd);
      CHECK(xa - xb > 3 * (xc - xd) && std::fabs(xd - 260) < 8, "it arrives fast and slows down (%.0f px in 0.3 s at first, %.0f at the end)", xa - xb, xc - xd);
      bool inside = true;
      for (int kind = 0; kind < 2; kind++) {
        oc::st.kind = kind;
        for (float t = 2.0f; t <= 8.3f; t += 0.25f) {
          oc::Model m;
          oc::build(t, m);
          inside &= m.x0 > 0 && m.x1 < 480 && m.y0 > 0 && m.y1 < 480;
        }
      }
      CHECK(inside, "the octopus stays on the screen while it talks (lionfish, sea snake, ISS)");
      oc::Model mo;
      oc::build(9.99f, mo);
      CHECK(mo.x1 < 0, "it has left the screen by the end (%.0f)", mo.x1);
      // a visit plays over a frozen map, is the "animation playing" the tick waits for, ends and cleans up
      const bool gif = getenv("OCTO_GIF") != nullptr;
      if (gif)
        system("rm -rf " OUT_DIR "/ogif && mkdir -p " OUT_DIR "/ogif");
      sat::alert_override = nullptr;
      sat::draw_hud(sat_host_now);  // (no alert left over from the tests before)
      CHECK(oc::play_now() && oc::playing() && rk::active(), "the Play Octopus button plays");
      CHECK(oc::st.say[0] && oc::st.say[1] && oc::st.say[2], "each beat has its line");
      int frames = 0;
      for (int f = 0; oc::playing() && f < 500; f++) {
        sat_host_now += 0.033;
        lv_refr_now(disp);
        if (!oc::playing())
          break;
        frames++;
        if (gif) {
          char fn[80];
          snprintf(fn, sizeof(fn), OUT_DIR "/ogif/f%03d.ppm", f);
          save_ppm(fn);
        }
      }
      CHECK(!oc::playing() && !rk::active() && lv_obj_get_child_count(lv_layer_top()) == 0 && rk::st.snap == nullptr && frames > 150,
            "the visit ends and cleans up (%d frames)", frames);
      {  // UI-85d: a meal: the arms hold the constellation's figure and pull it into the beak
        const bool meal_gif = getenv("OCTO_EAT_GIF") != nullptr;
        CHECK(oc::pick_meal(-1) == oc::M_NONE, "no meal when none is wanted");
        auto meal_run = [&](const char *name, int meal, const char *dir, bool odds) {
          sat::Ui::NameTag *cn = nullptr;
          for (auto &nt : sat::ui.names)
            if (!strcmp(sat::sky::NAMES[nt.idx].text, name))
              cn = &nt;
          CHECK(cn != nullptr, "the %s name tag exists", name);
          if (!cn)
            return;
          int lo = 0;
          for (int j = 0; j < cn->idx; j++)
            lo += sat::sky::CFIG[sat::sky::CFIG_OFF[j]];
          const int hi = lo + sat::sky::CFIG[sat::sky::CFIG_OFF[cn->idx]];
          // a time at which the constellation is up and its figure is biggest on the map
          const double t_keep = sat_host_now;
          sat::ui.stars_shown = true;
          double t_best = t_keep;
          int best = 0;
          for (double dt = 0; dt < 86400; dt += 600) {
            sat_host_now = t_keep + dt;
            sat::ui.star_next = 0;
            sat::update_starmap(sat_host_now);
            int n = 0, x0 = 999, x1 = -999, y0 = 999, y1 = -999;
            for (const auto &g : sat::ui.star_segs)
              if (g.poly >= lo && g.poly < hi)
                n++, x0 = std::min<int>(x0, std::min(g.x0, g.x1)), x1 = std::max<int>(x1, std::max(g.x0, g.x1)), y0 = std::min<int>(y0, std::min(g.y0, g.y1)),
                y1 = std::max<int>(y1, std::max(g.y0, g.y1));
            if (cn->fits && n >= 4 && (x1 - x0) + (y1 - y0) > best)
              best = (x1 - x0) + (y1 - y0), t_best = sat_host_now;
          }
          sat_host_now = t_best;
          sat::ui.star_next = 0;
          sat::update_starmap(sat_host_now);
          if (cn->fits)
            sat::set_shown(cn->l, cn->shown, true);
          printf("%s: tag fits %d, figure %d px across\n", name, (int) cn->fits, best);
          CHECK(oc::pick_meal(meal) == meal && oc::st.eat_name == cn->idx, "%s is a meal", name);
          if (meal_gif)
            system((std::string("rm -rf " OUT_DIR "/") + dir + " && mkdir -p " OUT_DIR "/" + dir).c_str());
          CHECK(oc::play_eat(meal) && oc::st.meal == meal && oc::st.kind == oc::K_MEAL, "a %s meal plays", name);
          printf("meal lines: \"%s\" / \"%s\"\n", oc::st.say[0], oc::st.say[1]);
          const bool held = oc::fig.n >= 2 && oc::fig.n_anch >= 2 && sat::ui.const_eaten == cn->idx && !cn->shown;
          bool reached = false, pulled = false;
          for (int f = 0; oc::playing() && f < 500; f++) {
            sat_host_now += 0.033;
            lv_refr_now(disp);
            if (!oc::playing())
              break;
            if (oc::st.t > oc::REACH1 && oc::st.t < oc::PULL0 + 0.1f) {  // an arm tip is on the figure's point it holds
              oc::Model m;
              oc::build(oc::st.t, m);
              const int a = oc::fig.arm[0];
              float tx, ty;
              oc::fig_pt(oc::st.t, oc::fig.px[0], oc::fig.py[0], m.cx, m.cy + 6 * oc::SC, tx, ty);
              reached |= std::fabs(m.ax[a][oc::N] - tx) < 6 && std::fabs(m.ay[a][oc::N] - ty) < 6;
            }
            if (oc::st.t > oc::EAT_T - 0.1f && oc::st.t < oc::EAT_T) {  // the arm tip is at the beak
              oc::Model m;
              oc::build(oc::st.t, m);
              const int a = oc::fig.arm[0];
              pulled |= std::fabs(m.ax[a][oc::N] - m.cx) < 14 && std::fabs(m.ay[a][oc::N] - m.cy) < 16;
            }
            if (meal_gif) {
              char fn[80];
              snprintf(fn, sizeof(fn), OUT_DIR "/%s/f%03d.ppm", dir, f);
              save_ppm(fn);
            }
          }
          CHECK(held, "%s's figure is taken off the map and held by the octopus (%d lines, %d arms)", name, oc::fig.n, oc::fig.n_anch);
          CHECK(reached && pulled, "an arm reaches %s's point, holds it and pulls it to the beak (%d %d)", name, (int) reached, (int) pulled);
          CHECK(!oc::playing() && sat::ui.const_eaten < 0, "the figure is back when the visit ends");
          if (odds) {  // over many visits about a third are seafood meals when it is up
            int crab = 0, n = 3000;
            for (int i = 0; i < n; i++)
              crab += oc::pick_meal(-2) != oc::M_NONE;
            CHECK(crab > n / 3 - 150 && crab < n / 3 + 150, "about a third of the visits are a seafood meal when it is up (%d of %d)", crab, n);
          }
          sat_host_now = t_keep;
          sat::ui.star_next = 0;
          sat::update_starmap(sat_host_now);
        };
        meal_run("Cancer", oc::M_CRAB, "egif", true);
        meal_run("Taurus", oc::M_BULL, "tgif", false);
      }
      // the schedule: the first visit 8-15 min after the first check, then 15-35 min apart; it waits for a quiet map
      oc::st.next_ms = 0;
      oc::check();
      const uint32_t first = oc::st.next_ms - rk::now_ms();
      CHECK(first >= 8 * 60 * 1000u && first <= 15 * 60 * 1000u + 1000, "the first visit is 8-15 min away (%u s)", first / 1000);
      oc::min_idle_ms = 0;
      oc::st.next_ms = rk::now_ms() - 1;
      lv_obj_t *card = lv_obj_create(lv_layer_top());  // something open on the top layer: it waits
      oc::check();
      CHECK(!oc::playing(), "it waits while the top layer is occupied");
      lv_obj_delete(card);
      sat::net::EventRec e;
      snprintf(e.name, sizeof(e.name), "SpaceX CRS-35 Dragon Docking");
      snprintf(e.type, sizeof(e.type), "Docking");
      e.exact = true;
      e.iss = true;
      e.t = sat::clock_now() + 300;
      sat::live.events.push_back(e);
      oc::check();
      CHECK(!oc::playing(), "it waits while an ISS docking is near");
      sat::live.events.clear();
      for (int i = 0; i < 30 && !oc::playing(); i++) {  // (a visit in three is the dinosaur's walk, which the host does not have)
        oc::st.next_ms = rk::now_ms() - 1;
        oc::check();
      }
      CHECK(oc::playing(), "it plays when due and the map is quiet");
      const uint32_t gap = oc::st.next_ms - rk::now_ms();
      CHECK(gap >= 15 * 60 * 1000u && gap <= 35 * 60 * 1000u + 1000, "the next one is 15-35 min later (%u s)", gap / 1000);
      rk::play_scene(false, "Rocket launch");  // a launch takes over from it
      CHECK(!oc::playing() && rk::playing(), "a launch ends the octopus's visit");
      rk::stop();
      oc::set_enabled(false);
      oc::min_idle_ms = 20000;
      rk::set_enabled(false);
    }
    rk::set_enabled(false);
    sat::live.launches[0].net = sat::clock_now() - 5;
    snprintf(sat::live.launches[0].name, sizeof(sat::live.launches[0].name), "Electron | Test");
    rk::check();
    CHECK(!rk::playing(), "switch off: no animation");
    rk::set_enabled(true);
  }
  {  // UI-73..77: space weather, re-entries, the all-sky camera, the launch countdown, on this day
    namespace net = sat::net;
    const double save_now = sat_host_now;
    double t0 = 0;
    net::parse_epoch("2026-10-08T17:00:00", t0);  // the fixtures' day (an M6.7 flare at 15:48 UTC)
    sat_host_now = t0;
    lv_screen_load(page1);
    const auto st0 = sat::live.status;
    sat::live.status.error[0] = 0;
    sat::live.status.loaded = sat_host_now - 3600;
    auto shoot = [&](const char *name) {
      lv_obj_invalidate(lv_screen_active());
      lv_refr_now(disp);
      char fn[96];
      snprintf(fn, sizeof(fn), OUT_DIR "/renders/%s.ppm", name);
      save_ppm(fn);
    };
    // an alert of info type `info` on the status line, then its card
    auto alert_and_card = [&](uint8_t info, const char *a_name, const char *c_name, const char *want) {
      static sat::Alert al[sat::MAX_ALERTS];
      const int n = sat::collect_alerts(sat_host_now, al, sat::MAX_ALERTS);
      const sat::Alert *a = nullptr;
      for (int i = 0; i < n; i++)
        if (al[i].info == info) a = &al[i];
      CHECK(a != nullptr, "%s alert raised", a_name);
      if (!a) return;
      printf("%s: %s\n", a_name, a->text);
      sat::alert_override = a;
      sat::draw_hud(sat_host_now);
      shoot(a_name);
      lv_obj_send_event(sat::alert_zone, LV_EVENT_CLICKED, nullptr);
      sat::card_update(sat_host_now);
      printf("  card: %s\n%s\n", lv_label_get_text(sat::ui.card_title), lv_label_get_text(sat::ui.card_body));
      CHECK(sat::ui.sel_kind == sat::K_INFO && strstr(lv_label_get_text(sat::ui.card_body), want), "%s card (%s)", a_name, want);
      shoot(c_name);
      sat::deselect();
      sat::alert_override = nullptr;
      sat::draw_hud(sat_host_now);
    };
    {  // UI-41o: a data error on the status line has an icon, and a tap opens a card with the detail
      const double ok_time = sat::live.status.data_time;
      snprintf(sat::live.status.error, sizeof(sat::live.status.error), "CelesTrak ISS download failed (HTTP 503)");
      sat::live.status.next_try = sat_host_now + 600;
      sat::draw_hud(sat_host_now);
      shoot("r23_error_alert");
      CHECK(sat::shown_alert_ok && !lv_obj_has_flag(sat::ui.aurora_icon, LV_OBJ_FLAG_HIDDEN) &&
                !strcmp(lv_label_get_text(sat::ui.aurora_icon), ICON_WARN),
            "data warning: icon on the status line");
      lv_obj_send_event(sat::alert_zone, LV_EVENT_CLICKED, nullptr);
      sat::card_update(sat_host_now);
      printf("  card: %s\n%s\n", lv_label_get_text(sat::ui.card_title), lv_label_get_text(sat::ui.card_body));
      CHECK(sat::ui.sel_kind == sat::K_INFO && !strcmp(lv_label_get_text(sat::ui.card_title), "Data warning") &&
                strstr(lv_label_get_text(sat::ui.card_body), "busy or down"),
            "data warning: a tap opens its card");
      shoot("r23_error_card");
      sat::deselect();
      sat::live.status.error[0] = 0;
      sat::draw_hud(sat_host_now);
      CHECK(!strstr(lv_label_get_text(sat::ui.w.status), "HTTP 503"), "error gone: its line is gone");
      (void) ok_time;
    }
    {  // UI-48c: the full Moon alert opens a card that says what the name means
      sat::sev.full_next_at = sat_host_now + 1e6;
      sat::sev.full_t = sat_host_now + 0.6 * 86400.0;
      sat::sev.full_name = "Hunter's Moon";
      sat::sev.full_blood = sat::sev.full_blood_vis = false;
      sat::sev.full_super = true;
      sat::ui.lunar_alerts = true;
      alert_and_card(sat::AI_FULLMOON, "r23_fullmoon_alert", "r23_fullmoon_card", "hunters could track game");
      CHECK(!strcmp(lv_label_get_text(sat::ui.card_title), "Hunter's Moon") &&
                strstr(lv_label_get_text(sat::ui.card_body), "supermoon"),
            "full Moon card: its name and the supermoon note");
      CHECK(!lv_obj_has_flag(sat::ui.card_img_btn, LV_OBJ_FLAG_HIDDEN), "full Moon card: the Image button is shown");
      CHECK(strstr(sat::ev::full_moon_story("Blue Moon"), "second full Moon") && strstr(sat::ev::full_moon_story("Harvest Moon"), "autumn equinox"),
            "full Moon stories by name");
    }
    {  // UI-78: feed text the fonts can't draw is folded
      char t1[96] = "Andøya Spaceport \xE2\x80\x93 \xE2\x80\x9CTest\xE2\x80\x9D Łódź\xE2\x80\xA6 ~5\xC2\xB0 \xF0\x9F\x9A\x80";
      net::fold_text(t1);
      printf("fold: %s\n", t1);
      CHECK(!strcmp(t1, "Andoya Spaceport - \"Test\" Lodz... ~5\xC2\xB0 ?"), "feed text folded to the fonts (%s)", t1);
    }
    // ---- UI-73 space weather
    host_http_bodies["products/alerts.json"] = slurp(HOST_DIR "/fixtures/swpc_alerts.json");
    net::swx_next = 0;
    net::do_swx(sat_host_now);
    sat::tick();
    const net::SwxRec *fl = nullptr, *wa = nullptr;
    for (const auto &r : sat::live.swx) {
      if (r.kind == net::SWX_FLARE) fl = &r;
      if (r.kind == net::SWX_WATCH) wa = &r;
    }
    double oct9 = 0;
    net::parse_epoch("2026-10-09T00:00:00", oct9);
    CHECK(fl && !strcmp(fl->cls, "M6.7") && fl->level == 2 && wa && wa->level == 2 && fabs(wa->t - oct9) < 1 &&
              sat::live.swx.size() == 2,
          "space weather: the M6.7 flare (R2) and the G2 watch for Oct 9 (%zu current)", sat::live.swx.size());
    {
      net::SwxRec r;
      double it = 0;
      net::parse_epoch("2026-10-04T20:58:04", it);
      CHECK(net::swx_parse("Space Weather Message Code: ALTK06\r\nALERT: Geomagnetic K-index of 6 \nNoaa Scale: G2", it, r) &&
                r.kind == net::SWX_STORM && r.level == 6 && !net::swx_parse("Space Weather Message Code: ALTK04\r\n", it, r) &&
                !net::swx_parse("Space Weather Message Code: ALTEF3\r\n", it, r),
            "space weather: storm alerts from Kp 5 (K4 and electron flux not kept)");
    }
    sat::set_swx_alerts(true);
    alert_and_card(sat::AI_SWX, "r22_swx_alert", "r22_swx_card", "M6.7 solar flare");
    // ---- UI-74 re-entries
    host_http_bodies["SPECIAL=DECAYING"] = slurp(HOST_DIR "/fixtures/decaying.csv");
    net::decay_next = 0;
    net::status.next_try = 0;
    net::do_decay(sat_host_now);
    CHECK(net::decay_at_kept == sat_host_now, "re-entries: the download time is kept for a reboot (DATA-12b)");
    {  // a reboot soon after: no second download
      const double keep_next = net::decay_next;
      net::decay_next = 0;  // (a new boot)
      net::decay_at_kept = sat_host_now - 600;
      host_http_bodies.erase("SPECIAL=DECAYING");
      net::do_decay(sat_host_now);
      CHECK(net::decay_next == sat_host_now - 600 + net::DECAY_EVERY_S, "re-entries: not asked again after a reboot inside 6 h");
      host_http_bodies["SPECIAL=DECAYING"] = slurp(HOST_DIR "/fixtures/decaying.csv");
      net::decay_next = keep_next;
      net::decay_at_kept = sat_host_now;
    }
    sat::tick();
    bool sorted = true;
    for (size_t i = 1; i < sat::live.decays.size(); i++)
      sorted = sorted && sat::live.decays[i].est >= sat::live.decays[i - 1].est;
    for (const auto &d : sat::live.decays)
      printf("re-entry %-24s in %6.1f h +/-%4.1f %s%s over %.0f deg\n", d.name, (d.est - sat_host_now) / 3600, d.unc_h,
             d.rb ? "R/B" : d.deb ? "DEB" : "sat", "", d.over_el);
    CHECK(!sat::live.decays.empty() && sat::live.decays.size() <= (size_t) net::DECAY_KEEP && sorted &&
              sat::live.decays[0].est < sat_host_now + 48 * 3600.0,
          "re-entries: some within two days, soonest first (%zu)", sat::live.decays.size());
    sat::set_reentry_alerts(true);
    if (sat::reentry_top(sat_host_now)) {
      alert_and_card(sat::AI_REENTRY, "r23_reentry_alert", "r23_reentry_card", "Estimated from how fast");
      CHECK(lv_obj_get_height(sat::ui.card) <= sat::ui.size - 32 &&
                (lv_obj_get_scroll_bottom(sat::ui.card) > 0) == lv_obj_has_flag(sat::ui.card, LV_OBJ_FLAG_SCROLLABLE),
            "re-entry card: cut to the view, scrolls when the text is longer (h %d, view %d)",
            (int) lv_obj_get_height(sat::ui.card), (int) sat::ui.size);
      // the uncertainty is written with the plus-minus sign (U+00B1), which the text fonts hold, not "+/-"
      char line[96];
      net::DecayRec nd = *sat::reentry_top(sat_host_now);
      nd.over_el = -90;  // (the "over you" wording has no uncertainty; this is the other one)
      sat::reentry_text(nd, sat_host_now, line, sizeof(line));
      const char *body = lv_label_get_text(sat::ui.card_body);
      lv_font_glyph_dsc_t gd;
      CHECK(strstr(line, "\xC2\xB1") && !strstr(line, "+/-") && strstr(body, "\xC2\xB1") && !strstr(body, "+/-"),
            "re-entry: the alert line and the card use the plus-minus sign (%s)", line);
      CHECK(lv_font_get_glyph_dsc(&mono16, &gd, 0xB1, 0) && lv_font_get_glyph_dsc(&mono18, &gd, 0xB1, 0),
            "the plus-minus sign is in the mono16 and mono18 fonts");
    }
    {  // UI-79: the re-entry fireball: starts when the clock passes an estimate, once, never twice alike
      namespace fx = sat::reentry_fx;
      sat::set_reentry_alerts(true);
      float start_x[2] = {0, 0}, start_y[2] = {0, 0};
      bool played_ok = true;
      for (int run = 0; run < 2; run++) {
        net::DecayRec d = sat::live.decays.empty() ? net::DecayRec{} : sat::live.decays[0];
        d.id = 990001 + run;
        d.est = sat_host_now - 5;
        sat::live.decays.insert(sat::live.decays.begin(), d);
        sat::tick();
        played_ok = played_ok && fx::s.on;
        start_x[run] = fx::s.x0, start_y[run] = fx::s.y0;
        for (int f = 0; f < 150 && fx::s.on; f++) {
          sat_host_now += 0.04;
          fx::step();
          lv_refr_now(disp);
          if (run == 0 && getenv("REENTRY_GIF")) {  // the README animation, 25 fps
            if (f == 0)
              system("rm -rf " OUT_DIR "/fgif && mkdir -p " OUT_DIR "/fgif");
            char fn[80];
            snprintf(fn, sizeof(fn), OUT_DIR "/fgif/f%03d.ppm", f);
            save_ppm(fn);
          }
          if (run == 0 && f == 40)
            shoot("reentry_fx_a");
          if (run == 0 && f == 60)
            shoot("reentry_fx_b");
        }
        played_ok = played_ok && !fx::s.on;
        sat::tick();  // the same estimate again: not twice
        played_ok = played_ok && !fx::s.on;
      }
      CHECK(played_ok, "re-entry fx: plays once at the estimate and ends");
      CHECK(start_x[0] != start_x[1] || start_y[0] != start_y[1], "re-entry fx: each path is its own");
    }
    // ---- UI-75 the all-sky camera
    host_http_bodies["checkLive.php"] =
        "id: 1791479701\nretry: 60000\ndata: {\ndata: \"0\": \"images/poker-notdark.jpg\",\ndata: \"1\": \"images/poker-notdark.jpg\",\n"
        "data: \"2\": \"images/poker-notdark.jpg\"\ndata: }\n\n";
    host_http_bodies["images/poker-notdark.jpg"] = slurp(HOST_DIR "/fixtures/allsky_day.jpg");
    net::do_image(net::IMG_ALLSKY);
    sat::tick();
    CHECK(sat::live.img[net::IMG_ALLSKY].ok && sat::live.img_px[net::IMG_ALLSKY] && !strcmp(sat::live.img[net::IMG_ALLSKY].src, "day"),
          "all-sky: the camera's picture (by day, its card) (%s)", sat::live.img[net::IMG_ALLSKY].err);
    sat::img_view_open_now(net::IMG_ALLSKY);
    sat::img_view_update(sat_host_now);
    CHECK(sat::sv.tab[3] && strstr(lv_label_get_text(sat::sv.cap2), "Off until dark"), "all-sky view (%s)", lv_label_get_text(sat::sv.cap2));
    shoot("r20_allsky");
    sat::img_view_close();
    host_http_bodies["checkLive.php"] = "data: {\ndata: \"1\": \"images/PKR/latest.jpg\"\ndata: }\n";
    host_http_bodies["images/PKR/latest.jpg"] = slurp(HOST_DIR "/fixtures/allsky_big.jpg");
    net::do_image(net::IMG_ALLSKY);
    sat::tick();
    CHECK(sat::live.img[net::IMG_ALLSKY].ok && !strcmp(sat::live.img[net::IMG_ALLSKY].src, "UAF GI"),
          "all-sky: a 1028x1200 frame is halved first (%s)", sat::live.img[net::IMG_ALLSKY].err);
    // ---- UI-76 the launch countdown
    {
      namespace rk = sat::rocket;
      sat::live.launches.clear();
      net::LaunchRec l;
      snprintf(l.name, sizeof(l.name), "Falcon 9 Block 5 | Starlink Group 10-12");
      snprintf(l.rocket, sizeof(l.rocket), "Falcon 9 Block 5");
      snprintf(l.where, sizeof(l.where), "Cape Canaveral SFS, FL, USA");
      snprintf(l.status, sizeof(l.status), "Go");
      l.net = sat_host_now + 300;
      l.webcast = true;
      snprintf(l.watch, sizeof(l.watch), "https://www.youtube.com/watch?v=dQw4w9WgXcQ");
      sat::live.launches.push_back(l);
      rk::countdown_fonts(&mono24, &mono18, &mono16, &mono16);
      rk::set_countdown(true);
      rk::countdown_check();
      CHECK(rk::countdown_open() && !strcmp(rk::cd.text, "T-05:00") &&
                !strcmp(lv_label_get_text(rk::cd.status), "GO for launch") && !lv_obj_has_flag(rk::cd.badge, LV_OBJ_FLAG_HIDDEN),
            "countdown: T-05:00, GO, webcast live");
      CHECK(!lv_obj_has_flag(rk::cd.qr, LV_OBJ_FLAG_HIDDEN) && rk::cd.qr_ok, "countdown: the webcast's QR code (%d)",
            (int) rk::cd.qr_ok);
      {  // UI-80: centred, between the liftoff line and "Tap to close"
        lv_obj_update_layout(rk::cd.root);
        lv_area_t qa, wa;
        lv_obj_get_coords(rk::cd.qr, &qa);
        lv_obj_get_coords(rk::cd.when, &wa);
        const int mid = (qa.x1 + qa.x2) / 2;
        CHECK(std::abs(mid - 240) <= 2 && qa.y1 > wa.y2 && qa.y2 < 446,
              "countdown: the QR code is centred (%d) under the liftoff line (%d < %d) and over Tap to close (%d)", mid, wa.y2, qa.y1, qa.y2);
      }
      shoot("r21_countdown");
      snprintf(sat::live.launches[0].status, sizeof(l.status), "Hold");
      sat::live.launches[0].webcast = false;
      sat_host_now += 61;
      rk::cd_update();
      CHECK(!strcmp(rk::cd.text, "T-03:59") && !strcmp(lv_label_get_text(rk::cd.status), "HOLD") &&
                lv_obj_has_flag(rk::cd.badge, LV_OBJ_FLAG_HIDDEN) && !lv_obj_has_flag(rk::cd.qr, LV_OBJ_FLAG_HIDDEN),
            "countdown: a hold (no LIVE pill; the QR code stays while there is a link, UI-80c)");
      sat::live.launches[0].watch[0] = 0;
      rk::cd_update();
      CHECK(lv_obj_has_flag(rk::cd.qr, LV_OBJ_FLAG_HIDDEN), "countdown: no link, no QR code (UI-80c)");
      snprintf(sat::live.launches[0].watch, sizeof(l.watch), "https://www.youtube.com/watch?v=dQw4w9WgXcQ");
      rk::cd_update();
      shoot("r21_countdown_hold");
      sat_host_now = l.net + 0.5;
      rk::cd_update();
      CHECK(!rk::countdown_open(), "countdown: closes at T-0 (the launch animation takes over)");
      sat::live.launches[0].net = sat_host_now + 400;  // a slip back into the window: it comes back...
      rk::countdown_check();
      CHECK(rk::countdown_open(), "countdown: reopens for a slipped launch");
      lv_obj_send_event(rk::cd.root, LV_EVENT_CLICKED, nullptr);  // ...until it is tapped away
      rk::countdown_check();
      CHECK(!rk::countdown_open(), "countdown: a tap puts it away for that launch");
      sat::live.launches.clear();
    }
    // ---- UI-77 on this day
    {
      const sat::hist::Ev *ev[4];
      CHECK(sat::hist::on(7, 20, ev, 4) == 2 && ev[0]->y == 1969 && ev[1]->y == 1976 && sat::hist::on(10, 8, ev, 4) == 0,
            "on this day: Apollo 11 and Viking 1 on Jul 20");
      double t4 = 0;
      net::parse_epoch("2026-10-04T18:05:00", t4);  // Sputnik's day, in a "now and then" window
      sat_host_now = floor(t4 / 1800) * 1800 + 60;
      sat::set_history_alerts(true);
      auto fake_pic = [&](int mo, int d) {  // UI-77b: the picture as the net task leaves it (colour bars, 240 x 160)
        const sat::hist::Ev *e2[4];
        const int k = sat::hist::on(mo, d, e2, 4);
        const int idx = sat::hist::index_of(e2[(int64_t) (sat_host_now / 1800) % k]);
        auto &hp = net::hpic::px;
        uint16_t *buf = (uint16_t *) malloc(net::hpic::MAXW * net::hpic::MAXH * 2);
        for (int y = 0; y < net::hpic::MAXH; y++)
          for (int x = 0; x < net::hpic::MAXW; x++)
            buf[y * net::hpic::MAXW + x] = (uint16_t) (((x * 31 / net::hpic::MAXW) << 11) | ((y * 63 / net::hpic::MAXH) << 5) | 12);
        hp = buf;
        net::hpic::w = net::hpic::MAXW, net::hpic::h = net::hpic::MAXH;
        net::hpic::req = net::hpic::have = idx;
        net::hpic::state = 2;
        net::hpic::open = true;
      };
      fake_pic(10, 4);
      alert_and_card(sat::AI_HISTORY, "r24_history_alert", "r24_history_card", "Sputnik 1");
      CHECK(net::hpic::px.load() == nullptr && net::hpic::state == 0, "on this day: closing the card frees its picture");
      net::parse_epoch("2026-05-25T18:05:00", t4);  // three events: the tallest card
      sat_host_now = floor(t4 / 1800) * 1800 + 60;
      fake_pic(5, 25);
      alert_and_card(sat::AI_HISTORY, "r24_history3_alert", "r24_history3_card", "Kennedy");
      {  // Mariner 9's day (Nov 14) with its real picture, decoded the way the net task does (the card as it shows on the unit)
        net::parse_epoch("2026-11-14T18:05:00", t4);
        sat_host_now = floor(t4 / 1800) * 1800 + 60;
        const std::string mj = slurp(HOST_DIR "/fixtures/mariner9_card.jpg");
        int sw = 0, sh = 0;
        CHECK(net::jpeg_size((const uint8_t *) mj.data(), mj.size(), sw, sh) == 1, "the Mariner 9 picture is a colour baseline JPEG");
        int tw = net::hpic::MAXW, th = (int) ((int64_t) tw * sh / sw);
        if (th > net::hpic::MAXH)
          th = net::hpic::MAXH, tw = (int) ((int64_t) th * sw / sh);
        tw = std::max(tw & ~1, 16), th = std::max(th & ~1, 16);
        uint16_t *pb = (uint16_t *) calloc((size_t) net::hpic::MAXW * net::hpic::MAXH, 2);
        uint16_t *ac = (uint16_t *) calloc((size_t) net::hpic::MAXW * net::hpic::MAXH * 3, 2);
        net::JpgStream js;
        js.jpg = (const uint8_t *) mj.data(), js.work = pb, js.acc = ac, js.dim = tw, js.dimh = th;
        js.run(mj.size(), false);
        free(ac);
        const sat::hist::Ev *e2[4];
        const int k = sat::hist::on(11, 14, e2, 4);
        net::hpic::px = pb;
        net::hpic::w = tw, net::hpic::h = th;
        net::hpic::req = net::hpic::have = sat::hist::index_of(e2[(int64_t) (sat_host_now / 1800) % k]);
        net::hpic::state = 2;
        net::hpic::open = true;
        alert_and_card(sat::AI_HISTORY, "r24_history_mariner_alert", "r24_history_mariner_card", "Mariner 9");
      }
    }
    sat::live.status = st0;
    sat_host_now = save_now;
  }
  if (getenv("ALERT_ICONS")) {  // UI-41c review: alert icon placement, each mode, several alert kinds
    lv_screen_load(page1);
    sat::Alert al[6] = {};
    auto mk = [&](int i, const char *t, uint32_t c, const char *g, const lv_image_dsc_t *im) {
      snprintf(al[i].text, sizeof(al[i].text), "%s", t); al[i].col = c; al[i].glyph = g; al[i].img = im; };
    mk(0, "Falcon 9 launches in 1d 2h - Cape Canaveral SFS", sat::C_LAUNCH, "\xF3\xB1\x93\x9E", nullptr);
    mk(1, "SpaceX Crew-12 Crew Dragon Undocking in 2d 21h", sat::C_EVENT, "\xF3\xB1\x8E\x83", nullptr);
    mk(2, "Aurora possible tonight - Kp 5", sat::C_AURORA, "\xF3\xB1\xAE\xB9", nullptr);
    mk(3, "Venus visible - W, 12\xC2\xB0 up", sat::C_PLANET[sat::planets::VENUS], nullptr, sat::planet_dsc(sat::planets::VENUS, true));
    mk(4, "Comet C/2025 A1 visible - mag 5.2, NE 30\xC2\xB0 up", sat::C_COMET, sat::ICON_COMET, nullptr);
    mk(5, "ISS visible pass 06:44 in 2h 10m", sat::C_ISS, "\xF3\xB1\x8E\x83", nullptr);
    for (int mode = 0; mode < 4; mode++)
      for (int i = 0; i < 6; i++) {
        sat::alert_icon_align = mode;
        sat::alert_override = &al[i];
        sat::draw_hud(sat::clock_now());
        lv_obj_invalidate(lv_screen_active());
        lv_refr_now(disp);
        char fn[80];
        snprintf(fn, sizeof(fn), OUT_DIR "/ai_%d_%d.ppm", mode, i);
        save_ppm(fn);
      }
    sat::alert_override = nullptr;
    sat::alert_icon_align = 1;
  }
  printf("PSRAM allocations: %zu\n", host_psram_allocs);
  printf(failures ? "\n%d FAILURES\n" : "\nALL CHECKS PASSED\n", failures);
  return failures ? 1 : 0;
}
