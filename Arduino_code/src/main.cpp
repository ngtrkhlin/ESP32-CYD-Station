/*  
    FINAL ROVER CODE: 
    - LVGL GUI (Table + Switches + Popups)
    - SD Card Logging (1Hz)
    - HTTP Data Upload
    - Battery Monitoring
    - Start/Stop Logic
*/

#include <Arduino.h>
#include <lvgl.h>
#include <TFT_eSPI.h>
#include <XPT2046_Touchscreen.h>
#include <WiFi.h>
#include <HTTPClient.h>
#include <ArduinoJson.h>
#include <Wire.h>
#include <Adafruit_Sensor.h>
#include <Adafruit_BME280.h>
#include "FS.h"
#include "SD.h"
#include "SPI.h"

// ---------------------------------------------------------
// 1. CONFIGURATION
// ---------------------------------------------------------

const char* ssid = "PLAY3788543";
const char* password = "pEHzksye7e7p";

const char* serverName = "http://192.168.0.38/sensor_project/post-esp-data.php";
String apiKeyValue = "tPmAT5Ab3j7F9";
String sensorName = "BME280";
String sensorLocation = "Home";
const char* timezone = "Europe/Warsaw";

// ---------------------------------------------------------
// 2. HARDWARE DEFINITIONS
// ---------------------------------------------------------

// SD Card
#define SD_CS 5

// Simulated Data
String current_date = "0000-00-00";
String current_time = "00:00:00";
String fakeLat = "52.2297"; 
String fakeLng = "21.0122";

// Sensors
#define I2C_SDA 27
#define I2C_SCL 22
TwoWire I2CBME = TwoWire(0);
Adafruit_BME280 bme;
#define TEMP_CELSIUS 1    

// Pins for CYD Sensors
#define LDR_PIN 34
#define BAT_PIN 35  // Standard CYD Battery Pin (might need calibration)

// Touchscreen
#define XPT2046_IRQ 36
#define XPT2046_MOSI 32
#define XPT2046_MISO 39
#define XPT2046_CLK 25
#define XPT2046_CS 33
SPIClass touchscreenSPI = SPIClass(VSPI);
XPT2046_Touchscreen touchscreen(XPT2046_CS, XPT2046_IRQ);

#define SCREEN_WIDTH 240
#define SCREEN_HEIGHT 320
int x, y, z;
#define DRAW_BUF_SIZE (SCREEN_WIDTH * SCREEN_HEIGHT / 10 * (LV_COLOR_DEPTH / 8))
uint32_t draw_buf[DRAW_BUF_SIZE / 4];

// --- STATE VARIABLES ---
unsigned long lastTime = 0;
unsigned long timerDelay = 1000; // 1Hz
bool isLogging = true;           // Master switch for logging

// ---------------------------------------------------------
// 3. UI HELPER FUNCTIONS
// ---------------------------------------------------------

void log_print(lv_log_level_t level, const char * buf) {
  LV_UNUSED(level);
  Serial.println(buf);
  Serial.flush();
}

void touchscreen_read(lv_indev_t * indev, lv_indev_data_t * data) {
  if(touchscreen.tirqTouched() && touchscreen.touched()) {
    TS_Point p = touchscreen.getPoint();
    // Calibration (Rotate 270 logic)
    float alpha_x = -0.000, beta_x = 0.090, delta_x = -33.771;
    float alpha_y = 0.066, beta_y = 0.000, delta_y = -14.632;
    x = alpha_y * p.x + beta_y * p.y + delta_y;
    x = max(0, min(SCREEN_WIDTH - 1, x));
    y = alpha_x * p.x + beta_x * p.y + delta_x;
    y = max(0, min(SCREEN_HEIGHT - 1, y));
    z = p.z;
    data->state = LV_INDEV_STATE_PRESSED;
    data->point.x = x;
    data->point.y = y;
  } else {
    data->state = LV_INDEV_STATE_RELEASED;
  }
}

// Function to read Battery Percentage
int getBatteryLevel() {
    int raw = analogRead(BAT_PIN);
    // Simple mapping: 0 to 4095 mapped to 0-100% 
    // (This is an approximation, real battery curves are complex)
    int pct = map(raw, 0, 4095, 0, 100); 
    return pct;
}

// Function to Show Error Popup
void show_error_popup(const char* title, const char* msg) {
    lv_obj_t * mbox1 = lv_msgbox_create(NULL);
    lv_msgbox_add_title(mbox1, title);
    lv_msgbox_add_text(mbox1, msg);
    lv_msgbox_add_close_button(mbox1);
}

// ---------------------------------------------------------
// 4. CORE LOGIC
// ---------------------------------------------------------

static lv_obj_t * table;

// Forward declarations
void logToSD(String dataString);
void sendDataToDatabase(float temp, float hum, float pres);
void get_date_and_time();

// Button Event: Manual Refresh
static void float_button_event_cb(lv_event_t * e) {
    // Only refresh if logging is allowed, or force it
    Serial.println("Manual Refresh");
}

// Switch Event: Toggle Logging
static void switch_event_handler(lv_event_t * e) {
    lv_obj_t * obj = lv_event_get_target(e);
    if(lv_obj_has_state(obj, LV_STATE_CHECKED)) {
        isLogging = true;
        Serial.println("Logging STARTED");
    } else {
        isLogging = false;
        Serial.println("Logging PAUSED");
    }
}

static void update_system(void) {
  // If Logging is PAUSED by the switch, stop here.
  if (!isLogging) return;

  // A. READ SENSORS
  float t = bme.readTemperature();
  float h = bme.readHumidity();
  float p = bme.readPressure() / 100.0F;
  int bat = getBatteryLevel();
  int light = analogRead(LDR_PIN);

  // B. UPDATE DISPLAY TABLE
  String tempVal = String(t) + (TEMP_CELSIUS ? "C" : "F");
  
  lv_table_set_cell_value(table, 0, 1, "Value");
  lv_table_set_cell_value(table, 1, 1, tempVal.c_str());
  lv_table_set_cell_value(table, 2, 1, (String(h) + "%").c_str());
  lv_table_set_cell_value(table, 3, 1, (String(p) + " hPa").c_str());
  lv_table_set_cell_value(table, 4, 1, String(light).c_str());
  lv_table_set_cell_value(table, 5, 1, (String(bat) + "%").c_str()); // Battery Row
  lv_table_set_cell_value(table, 8, 1, WiFi.localIP().toString().c_str());
  
  // C. SD CARD LOGGING
  // Format: Time, Temp, Hum, Pres, Light, Bat, Lat, Lng
  String sdData = current_time + "," + String(t) + "," + String(h) + "," + String(p) + "," + String(light) + "," + String(bat) + "," + fakeLat + "," + fakeLng;
  logToSD(sdData);

  // D. SEND TO SERVER
  if(WiFi.status() == WL_CONNECTED){
      sendDataToDatabase(t, h, p);
      get_date_and_time(); // Sync time occasionally
  } else {
      // REQUIREMENT: Error/Warning message
      // Note: We don't want a popup every second, so only print to Serial or status bar
      Serial.println("Warning: WiFi Lost!"); 
  }
}

// --- SD CARD WRITE ---
void logToSD(String dataString) {
    File file = SD.open("/log.txt", FILE_APPEND);
    if(!file) {
        Serial.println("SD Write Failed");
        return;
    }
    file.println(dataString);
    file.close();
}

// --- HTTP POST ---
void sendDataToDatabase(float temp, float hum, float pres) {
    HTTPClient http;
    http.begin(serverName);
    http.addHeader("Content-Type", "application/x-www-form-urlencoded");
    
    String httpRequestData = "api_key=" + apiKeyValue + 
                             "&sensor=" + sensorName + 
                             "&location=" + sensorLocation + 
                             "&value1=" + String(temp) + 
                             "&value2=" + String(hum) + 
                             "&value3=" + String(pres) + 
                             "&lat=" + fakeLat + 
                             "&lng=" + fakeLng;
    
    int httpResponseCode = http.POST(httpRequestData);
    if (httpResponseCode > 0) Serial.println("Sent to Server: 200 OK");
    else Serial.println("Server Error: " + String(httpResponseCode));
    http.end();
}

static void draw_event_cb(lv_event_t * e) {
  lv_draw_task_t * draw_task = lv_event_get_draw_task(e);
  lv_draw_dsc_base_t * base_dsc = (lv_draw_dsc_base_t*) draw_task->draw_dsc;
  if(base_dsc->part == LV_PART_ITEMS) {
    uint32_t row = base_dsc->id1;
    if(row == 0) {
      lv_draw_fill_dsc_t * fill_draw_dsc = lv_draw_task_get_fill_dsc(draw_task);
      if(fill_draw_dsc) {
        fill_draw_dsc->color = lv_color_mix(lv_palette_main(LV_PALETTE_BLUE), fill_draw_dsc->color, LV_OPA_20);
        fill_draw_dsc->opa = LV_OPA_COVER;
      }
    }
  }
}

void lv_create_main_gui(void) {
  table = lv_table_create(lv_screen_active());
  lv_obj_set_height(table, 220); // Make table slightly taller
  lv_obj_center(table);
  lv_obj_add_event_cb(table, draw_event_cb, LV_EVENT_DRAW_TASK_ADDED, NULL);
  lv_obj_add_flag(table, LV_OBJ_FLAG_SEND_DRAW_TASK_EVENTS);
  
  // Define Rows
  lv_table_set_cell_value(table, 0, 0, "Data");
  lv_table_set_cell_value(table, 1, 0, "Temp");
  lv_table_set_cell_value(table, 2, 0, "Humidity");
  lv_table_set_cell_value(table, 3, 0, "Pressure");
  lv_table_set_cell_value(table, 4, 0, "Light");
  lv_table_set_cell_value(table, 5, 0, "Battery"); // New Row
  lv_table_set_cell_value(table, 6, 0, "Date");
  lv_table_set_cell_value(table, 7, 0, "Time");
  lv_table_set_cell_value(table, 8, 0, "IP");
  
  lv_table_set_cell_value(table, 0, 1, "Value");

  // 1. REFRESH BUTTON (Bottom Right)
  lv_obj_t * float_button = lv_button_create(lv_screen_active());
  lv_obj_set_size(float_button, 50, 50);
  lv_obj_add_flag(float_button, LV_OBJ_FLAG_FLOATING);
  lv_obj_align(float_button, LV_ALIGN_BOTTOM_RIGHT, -15, -15);
  lv_obj_add_event_cb(float_button, float_button_event_cb, LV_EVENT_CLICKED, NULL);
  lv_obj_set_style_radius(float_button, LV_RADIUS_CIRCLE, 0);
  lv_obj_set_style_bg_image_src(float_button, LV_SYMBOL_REFRESH, 0);
  lv_obj_set_style_bg_color(float_button, lv_palette_main(LV_PALETTE_GREEN), LV_PART_MAIN);

  // 2. TOGGLE SWITCH (Bottom Left) - REQUIREMENT: Start/Stop
  lv_obj_t * sw = lv_switch_create(lv_screen_active());
  lv_obj_align(sw, LV_ALIGN_BOTTOM_LEFT, 15, -15);
  lv_obj_add_event_cb(sw, switch_event_handler, LV_EVENT_VALUE_CHANGED, NULL);
  lv_obj_add_state(sw, LV_STATE_CHECKED); // Default ON
  
  // Add label for switch
  lv_obj_t * label = lv_label_create(lv_screen_active());
  lv_label_set_text(label, "Log:");
  lv_obj_align_to(label, sw, LV_ALIGN_OUT_TOP_MID, 0, -5);

  update_system();
}

void get_date_and_time() {
  if (WiFi.status() == WL_CONNECTED) {
    HTTPClient http;
    http.begin(String("http://worldtimeapi.org/api/timezone/") + timezone);
    int httpCode = http.GET();
    if (httpCode == HTTP_CODE_OK) {
        JsonDocument doc;
        deserializeJson(doc, http.getString());
        String datetimeStr = String((const char*)doc["datetime"]);
        int splitIndex = datetimeStr.indexOf('T');
        current_date = datetimeStr.substring(0, splitIndex);
        current_time = datetimeStr.substring(splitIndex + 1, splitIndex + 9); 
    }
    http.end();
  }
}

void setup() {
  Serial.begin(115200);
  
  // Init Hardware
  I2CBME.begin(I2C_SDA, I2C_SCL, 100000);
  if (!bme.begin(0x76, &I2CBME)) bme.begin(0x77, &I2CBME);

  // Init SPI & Display
  lv_init();
  lv_log_register_print_cb(log_print);
  touchscreenSPI.begin(XPT2046_CLK, XPT2046_MISO, XPT2046_MOSI, XPT2046_CS);
  touchscreen.begin(touchscreenSPI);
  touchscreen.setRotation(2);
  
  lv_display_t * disp = lv_tft_espi_create(SCREEN_WIDTH, SCREEN_HEIGHT, draw_buf, sizeof(draw_buf));
  lv_display_set_rotation(disp, LV_DISPLAY_ROTATION_270);
  lv_indev_t * indev = lv_indev_create();
  lv_indev_set_type(indev, LV_INDEV_TYPE_POINTER);
  lv_indev_set_read_cb(indev, touchscreen_read);
  
  // Build GUI
  lv_create_main_gui();

  // Init SD Card
  SPI.begin(18, 19, 23, 5);
  if(!SD.begin(SD_CS)) {
      Serial.println("Card Mount Failed");
      // REQUIREMENT: Error Warning
      show_error_popup("Hardware Error", "SD Card not found!\nLogging disabled.");
  } else {
      if (!SD.exists("/log.txt")) {
          File file = SD.open("/log.txt", FILE_WRITE);
          file.println("Time,Temp,Hum,Pres,Light,Bat,Lat,Lng");
          file.close();
      }
  }

  // Init WiFi
  WiFi.begin(ssid, password);
  // Note: We don't block code here with 'while', so GUI can load instantly
}

void loop() {
  lv_task_handler();
  lv_tick_inc(5);
  delay(5);
  
  // 1Hz Timer
  if ((millis() - lastTime) > timerDelay) {
    update_system();
    lastTime = millis();
  }
}

