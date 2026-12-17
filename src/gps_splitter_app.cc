// The GTE GPS Splitter's Application Service. A minimal one so far: it names
// the Instrument and its version, and shows both on one Application page, so
// that an Update can be seen to have worked. None of the Instrument's own
// functions (GNSS Receiver, Frequency Counter, ...) are here yet.
#include <lvgl.h>

#include "generated/instrument_version.h"
#include "gte/application_service.h"
#include "gte/display_service.h"
#include "gte/gte.h"

namespace {

constexpr char kName[] = "GTE GPS Splitter";

class VersionPage : public gte::ApplicationPage {
 public:
  const char *Title() const override { return kName; }
  void Create(lv_obj_t *screen) override {
    lv_obj_t *name = lv_label_create(screen);
    lv_obj_set_style_text_color(name, gte::ColourOrange(), LV_PART_MAIN);
    lv_obj_set_style_text_font(name, &lv_font_montserrat_16, LV_PART_MAIN);
    lv_label_set_text(name, kName);
    lv_obj_align(name, LV_ALIGN_CENTER, 0, -14);
    lv_obj_t *version = lv_label_create(screen);
    lv_obj_set_style_text_color(version, lv_color_white(), LV_PART_MAIN);
    lv_obj_set_style_text_font(version, &lv_font_montserrat_16, LV_PART_MAIN);
    lv_label_set_text(version, INSTRUMENT_VERSION);
    lv_obj_align(version, LV_ALIGN_CENTER, 0, 14);
  }
};

VersionPage g_version_page;

class GpsSplitterApp : public gte::ApplicationService {
 public:
  GpsSplitterApp()
      : ApplicationService(gte::ServiceId::kApplicationGnssSplitter) {}
  const char *DisplayName() const override { return "GPS Splitter"; }
  const char *instrument_name() const override { return kName; }
  const char *instrument_version() const override { return INSTRUMENT_VERSION; }
  void DeclarePages(gte::PageList *pages) override {
    pages->Add(&g_version_page);
  }

 protected:
  void Initialise() override {}
};

GpsSplitterApp g_app;

}  // namespace

gte::ApplicationService *GteApplication() { return &g_app; }
