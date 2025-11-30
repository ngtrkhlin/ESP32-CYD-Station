#include <Arduino.h>
#include <SPI.h>
#include <FS.h>
#include <SD.h>
#include <Wire.h>
#include <WiFi.h>
#include <HTTPClient.h>
#include <ArduinoJson.h>
#include <TFT_eSPI.h>
#include <XPT2046_Touchscreen.h>
#include <lvgl.h>
#include <Adafruit_Sensor.h>
#include <Adafruit_BME280.h>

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

// Sensors
#define I2C_SDA 27
#define I2C_SCL 22
TwoWire I2CBME = TwoWire(0);
Adafruit_BME280 bme;

// Analog Inputs
#define LDR_PIN 34
#define BAT_PIN 35 

// Touchscreen (XPT2046)
#define XPT_CS  21 
#define XPT_IRQ 36 
XPT2046_Touchscreen touchscreen(XPT_CS, XPT_IRQ);

// Display Resolution
#define SCREEN_WIDTH 240
#define SCREEN_HEIGHT 320

// LVGL Buffer
#define DRAW_BUF_SIZE (SCREEN_WIDTH * SCREEN_HEIGHT / 40 * (LV_COLOR_DEPTH / 8))
uint32_t draw_buf[DRAW_BUF_SIZE / 4];

// Drivers
TFT_eSPI tft = TFT_eSPI(); 

// --- STATE VARIABLES ---
unsigned long lastTime = 0;
unsigned long timerDelay = 1000; // 1Hz
bool isLogging = true;           
static lv_obj_t * table; 

// Fake Data for GPS
String current_date = "0000-00-00";
String current_time = "00:00:00";
String fakeLat = "52.2297"; 
String fakeLng = "21.0122";

// ---------------------------------------------------------
// 3. DRIVER FUNCTIONS (LVGL GLUE)
// ---------------------------------------------------------

// 1. Flush Callback: Sends pixels from LVGL to TFT_eSPI
void my_disp_flush(lv_display_t *disp, const lv_area_t *area, uint8_t *px_map) {
    uint32_t w = (area->x2 - area->x1 + 1);
    uint32_t h = (area->y2 - area->y1 + 1);

    tft.startWrite();
    tft.setAddrWindow(area->x1, area->y1, w, h);
    tft.pushColors((uint16_t *)px_map, w * h, true);
    tft.endWrite();

    lv_display_flush_ready(disp);
}

// 2. Read Callback: Gets coordinates from XPT2046
void my_touchpad_read(lv_indev_t * indev, lv_indev_data_t * data) {
    if(touchscreen.touched()) {
        TS_Point p = touchscreen.getPoint();
        
        // Calibration for typical CYD/TFT setups
        // Map raw values (approx 200-3800) to screen pixels (0-240/320)
        int tx = map(p.x, 200, 3800, 0, SCREEN_WIDTH);
        int ty = map(p.y, 200, 3800, 0, SCREEN_HEIGHT);
        
        data->state = LV_INDEV_STATE_PRESSED;
        data->point.x = tx;
        data->point.y = ty;
    } else {
        data->state = LV_INDEV_STATE_RELEASED;
    }
}

void log_print(lv_log_level_t level, const char * buf) {
    Serial.println(buf);
}

// ---------------------------------------------------------
// 4. HELPER LOGIC
// ---------------------------------------------------------

void logToSD(String dataString) {
    if(SD_CS > -1) {
        File file = SD.open("/log.txt", FILE_APPEND);
        if(file) {
            file.println(dataString);
            file.close();
        } 
    }
}

void sendDataToDatabase(float temp, float hum, float pres) {
    if(WiFi.status() == WL_CONNECTED){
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
        if (httpResponseCode > 0) Serial.print("HTTP Sent: ");
        else Serial.print("HTTP Error: ");
        Serial.println(httpResponseCode);
        http.end();
    }
}

void get_date_and_time() {
    if (WiFi.status() == WL_CONNECTED) {
        HTTPClient http;
        http.begin(String("http://worldtimeapi.org/api/timezone/") + timezone);
        int httpCode = http.GET();
        if (httpCode == 200) {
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

int getBatteryLevel() {
    return map(analogRead(BAT_PIN), 0, 4095, 0, 100);
}

// *** FIXED: LVGL 9 Message Box Logic ***
void show_error_popup(const char* title, const char* msg) {
    // In LVGL 9, we create the box first, then add components
    lv_obj_t * mbox1 = lv_msgbox_create(NULL); 
    lv_msgbox_add_title(mbox1, title);
    lv_msgbox_add_text(mbox1, msg);
    lv_msgbox_add_close_button(mbox1);
    lv_obj_center(mbox1);
}

// ---------------------------------------------------------
// 5. GUI & SYSTEM LOOP
// ---------------------------------------------------------

// *** FIXED: Added (lv_obj_t*) cast ***
static void switch_event_handler(lv_event_t * e) {
    lv_obj_t * obj = (lv_obj_t*)lv_event_get_target(e); 
    if(lv_obj_has_state(obj, LV_STATE_CHECKED)) {
        isLogging = true;
        Serial.println("LOGGING: ON");
    } else {
        isLogging = false;
        Serial.println("LOGGING: OFF");
    }
}

static void float_button_event_cb(lv_event_t * e) {
    Serial.println("Manual Refresh Triggered");
}

void create_gui() {
    // 1. Table
    table = lv_table_create(lv_screen_active());
    lv_obj_set_size(table, LV_PCT(95), 220);
    lv_obj_center(table);
    
    // Headers
    lv_table_set_cell_value(table, 0, 0, "Param");
    lv_table_set_cell_value(table, 0, 1, "Value");
    
    // Labels
    lv_table_set_cell_value(table, 1, 0, "Temp");
    lv_table_set_cell_value(table, 2, 0, "Hum");
    lv_table_set_cell_value(table, 3, 0, "Pres");
    lv_table_set_cell_value(table, 4, 0, "Light");
    lv_table_set_cell_value(table, 5, 0, "Bat");
    lv_table_set_cell_value(table, 6, 0, "Time");
    lv_table_set_cell_value(table, 7, 0, "IP");

    // 2. Switch
    lv_obj_t * sw = lv_switch_create(lv_screen_active());
    lv_obj_align(sw, LV_ALIGN_BOTTOM_LEFT, 20, -20);
    lv_obj_add_event_cb(sw, switch_event_handler, LV_EVENT_VALUE_CHANGED, NULL);
    lv_obj_add_state(sw, LV_STATE_CHECKED);
    
    lv_obj_t * label = lv_label_create(lv_screen_active());
    lv_label_set_text(label, "Logging");
    lv_obj_align_to(label, sw, LV_ALIGN_OUT_TOP_MID, 0, -5);

    // 3. Refresh Button
    lv_obj_t * btn = lv_button_create(lv_screen_active());
    lv_obj_set_size(btn, 50, 50);
    lv_obj_align(btn, LV_ALIGN_BOTTOM_RIGHT, -20, -20);
    lv_obj_set_style_radius(btn, LV_RADIUS_CIRCLE, 0);
    lv_obj_set_style_bg_color(btn, lv_palette_main(LV_PALETTE_GREEN), 0);
    lv_obj_add_event_cb(btn, float_button_event_cb, LV_EVENT_CLICKED, NULL);

    lv_obj_t * lbl = lv_label_create(btn);
    lv_label_set_text(lbl, LV_SYMBOL_REFRESH);
    lv_obj_center(lbl);
}

void update_system() {
    if (!isLogging) return;

    // Read Sensors
    float t = bme.readTemperature();
    float h = bme.readHumidity();
    float p = bme.readPressure() / 100.0F;
    int bat = getBatteryLevel();
    int light = analogRead(LDR_PIN);

    // Update GUI
    if(table) {
        lv_table_set_cell_value(table, 1, 1, (String(t, 1) + " C").c_str());
        lv_table_set_cell_value(table, 2, 1, (String(h, 0) + " %").c_str());
        lv_table_set_cell_value(table, 3, 1, (String(p, 0) + " hPa").c_str());
        lv_table_set_cell_value(table, 4, 1, String(light).c_str());
        lv_table_set_cell_value(table, 5, 1, (String(bat) + " %").c_str());
        lv_table_set_cell_value(table, 6, 1, current_time.c_str());
        lv_table_set_cell_value(table, 7, 1, WiFi.localIP().toString().c_str());
    }

    // SD Log
    String sdData = current_time + "," + String(t) + "," + String(h);
    logToSD(sdData);

    // HTTP
    sendDataToDatabase(t, h, p);
    
    // Sync Time
    get_date_and_time();
}

// ---------------------------------------------------------
// 6. SETUP & LOOP
// ---------------------------------------------------------

void setup() {
    Serial.begin(115200);
    
    // 1. Init Hardware
    I2CBME.begin(I2C_SDA, I2C_SCL, 100000);
    if (!bme.begin(0x76, &I2CBME)) {
        if (!bme.begin(0x77, &I2CBME)) Serial.println("BME280 Missing");
    }

    // 2. Init Display (TFT_eSPI)
    tft.begin();
    tft.setRotation(1); // Landscape

    // 3. Init Touch
    touchscreen.begin();
    touchscreen.setRotation(1); // Match TFT

    // 4. Init LVGL
    lv_init();
    lv_log_register_print_cb(log_print);
    
    // Create Display Driver in LVGL
    lv_display_t * disp = lv_display_create(SCREEN_WIDTH, SCREEN_HEIGHT);
    lv_display_set_flush_cb(disp, my_disp_flush);
    lv_display_set_buffers(disp, draw_buf, NULL, sizeof(draw_buf), LV_DISPLAY_RENDER_MODE_PARTIAL);

    // Create Input Driver in LVGL
    lv_indev_t * indev = lv_indev_create();
    lv_indev_set_type(indev, LV_INDEV_TYPE_POINTER);
    lv_indev_set_read_cb(indev, my_touchpad_read);

    // 5. Init GUI
    create_gui();

    // 6. Init SD
    if(!SD.begin(SD_CS)) {
        Serial.println("SD Fail");
        show_error_popup("Hardware", "SD Card Failed");
    } else {
        if (!SD.exists("/log.txt")) {
            File file = SD.open("/log.txt", FILE_WRITE);
            file.println("Time,Temp,Hum");
            file.close();
        }
    }

    // 7. Init WiFi
    WiFi.begin(ssid, password);
    // Non-blocking approach: we just let it connect in background
}

void loop() {
    lv_task_handler(); // Handle GUI
    delay(5);
    
    // Update ticks
    lv_tick_inc(5);

    // Logic Timer
    if ((millis() - lastTime) > timerDelay) {
        update_system();
        lastTime = millis();
    }
}