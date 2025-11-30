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
// 2. CYD HARDWARE DEFINITIONS
// ---------------------------------------------------------

#define CYD_LED_PIN 21

// Touchscreen
#define XPT_CS   33
#define XPT_IRQ  36
#define XPT_MOSI 32
#define XPT_MISO 39
#define XPT_CLK  25
SPIClass touchSPI(HSPI);
XPT2046_Touchscreen touchscreen(XPT_CS, XPT_IRQ);

// BME280
#define I2C_SDA 27
#define I2C_SCL 22
TwoWire I2CBME = TwoWire(0);
Adafruit_BME280 bme;

// SD Card
#define SD_CS 5
#define SD_MOSI 23
#define SD_MISO 19
#define SD_SCK 18

// Analog Inputs
#define LDR_PIN 34
#define BAT_PIN 35

// ---------------------------------------------------------
// 3. DISPLAY CONFIG
// ---------------------------------------------------------

#define SCREEN_WIDTH 320
#define SCREEN_HEIGHT 240
#define DRAW_BUF_SIZE (SCREEN_WIDTH * SCREEN_HEIGHT / 20 * (LV_COLOR_DEPTH / 8))
uint32_t draw_buf[DRAW_BUF_SIZE / 4];

TFT_eSPI tft = TFT_eSPI();

// ---------------------------------------------------------
// 4. STATE VARIABLES
// ---------------------------------------------------------

unsigned long lastTime = 0;
unsigned long timerDelay = 1000;
bool isLogging = true;
bool sdAvailable = false;
static lv_obj_t * table;

String current_date = "0000-00-00";
String current_time = "00:00:00";

// ---------------------------------------------------------
// 5. LVGL DRIVER FUNCTIONS
// ---------------------------------------------------------

void my_disp_flush(lv_display_t *disp, const lv_area_t *area, uint8_t *px_map) {
    uint32_t w = area->x2 - area->x1 + 1;
    uint32_t h = area->y2 - area->y1 + 1;

    tft.startWrite();
    tft.setAddrWindow(area->x1, area->y1, w, h);
    tft.pushColors((uint16_t*)px_map, w * h, true);
    tft.endWrite();

    lv_display_flush_ready(disp);
}

void my_touchpad_read(lv_indev_t * indev, lv_indev_data_t * data) {
    if (touchscreen.touched()) {
        TS_Point p = touchscreen.getPoint();
        int tx = map(p.x, 200, 3700, 0, SCREEN_WIDTH);
        int ty = map(p.y, 240, 3800, 0, SCREEN_HEIGHT);
        tx = constrain(tx, 0, SCREEN_WIDTH - 1);
        ty = constrain(ty, 0, SCREEN_HEIGHT - 1);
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
// 6. HELPER FUNCTIONS
// ---------------------------------------------------------

void logToSD(String dataString) {
    if(sdAvailable) {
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
        String httpRequestData = "api_key=" + apiKeyValue + "&sensor=" + sensorName +
                                 "&location=" + sensorLocation + "&value1=" + String(temp) +
                                 "&value2=" + String(hum) + "&value3=" + String(pres);
        int code = http.POST(httpRequestData);
        if(code > 0) Serial.println("HTTP: Sent");
        else Serial.printf("HTTP Failed: %s\n", http.errorToString(code).c_str());
        http.end();
    }
}

void get_date_and_time() {
    if (WiFi.status() == WL_CONNECTED) {
        HTTPClient http;
        http.begin(String("http://worldtimeapi.org/api/timezone/") + timezone);
        int httpCode = http.GET();
        if (httpCode == 200) {
            StaticJsonDocument<512> doc;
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

void show_error_popup(const char* title, const char* msg) {
    lv_obj_t * mbox1 = lv_msgbox_create(NULL);
    lv_msgbox_add_title(mbox1, title);
    lv_msgbox_add_text(mbox1, msg);
    lv_msgbox_add_close_button(mbox1);
    lv_obj_center(mbox1);
}

// ---------------------------------------------------------
// 7. GUI HANDLERS
// ---------------------------------------------------------

static void switch_event_handler(lv_event_t * e) {
    lv_obj_t * obj = (lv_obj_t*)lv_event_get_target(e);
    isLogging = lv_obj_has_state(obj, LV_STATE_CHECKED);
}

static void float_button_event_cb(lv_event_t * e) {
    Serial.println("Refresh Clicked");
}

void create_gui() {
    table = lv_table_create(lv_screen_active());
    lv_obj_set_size(table, 300, 180);
    lv_obj_align(table, LV_ALIGN_TOP_MID, 0, 10);

    lv_table_set_cell_value(table, 0, 0, "Param");
    lv_table_set_cell_value(table, 0, 1, "Value");
    lv_table_set_cell_value(table, 1, 0, "Temp");
    lv_table_set_cell_value(table, 2, 0, "Hum");
    lv_table_set_cell_value(table, 3, 0, "Pres");
    lv_table_set_cell_value(table, 4, 0, "Light");
    lv_table_set_cell_value(table, 5, 0, "Bat");
    lv_table_set_cell_value(table, 6, 0, "Time");
    lv_table_set_cell_value(table, 7, 0, "IP");

    lv_obj_t * sw = lv_switch_create(lv_screen_active());
    lv_obj_align(sw, LV_ALIGN_BOTTOM_LEFT, 20, -10);
    lv_obj_add_event_cb(sw, switch_event_handler, LV_EVENT_VALUE_CHANGED, NULL);
    lv_obj_add_state(sw, LV_STATE_CHECKED);

    lv_obj_t * label = lv_label_create(lv_screen_active());
    lv_label_set_text(label, "Log");
    lv_obj_align_to(label, sw, LV_ALIGN_OUT_TOP_MID, 0, -5);

    lv_obj_t * btn = lv_button_create(lv_screen_active());
    lv_obj_set_size(btn, 40, 40);
    lv_obj_align(btn, LV_ALIGN_BOTTOM_RIGHT, -20, -10);
    lv_obj_set_style_radius(btn, LV_RADIUS_CIRCLE, 0);
    lv_obj_set_style_bg_color(btn, lv_palette_main(LV_PALETTE_GREEN), 0);
    lv_obj_add_event_cb(btn, float_button_event_cb, LV_EVENT_CLICKED, NULL);

    lv_obj_t * lbl = lv_label_create(btn);
    lv_label_set_text(lbl, LV_SYMBOL_REFRESH);
    lv_obj_center(lbl);
}

// ---------------------------------------------------------
// 8. UPDATE LOOP
// ---------------------------------------------------------

void update_system() {
    if(!isLogging) return;

    float t = bme.readTemperature();
    float h = bme.readHumidity();
    float p = bme.readPressure() / 100.0F;
    int bat = getBatteryLevel();
    int light = analogRead(LDR_PIN);

    if(table) {
        lv_table_set_cell_value(table, 1, 1, (String(t,1) + " C").c_str());
        lv_table_set_cell_value(table, 2, 1, (String(h,0) + " %").c_str());
        lv_table_set_cell_value(table, 3, 1, (String(p,0) + " hPa").c_str());
        lv_table_set_cell_value(table, 4, 1, String(light).c_str());
        lv_table_set_cell_value(table, 5, 1, (String(bat) + " %").c_str());
        lv_table_set_cell_value(table, 6, 1, current_time.c_str());
        lv_table_set_cell_value(table, 7, 1, WiFi.localIP().toString().c_str());
    }

    logToSD(current_time + "," + String(t) + "," + String(h) + "," + String(p));
    sendDataToDatabase(t,h,p);
    get_date_and_time();
}

// ---------------------------------------------------------
// 9. SETUP
// ---------------------------------------------------------

void setup() {
    Serial.begin(115200);

    // Backlight
    pinMode(CYD_LED_PIN, OUTPUT);
    digitalWrite(CYD_LED_PIN, HIGH);

    // Init BME
    I2CBME.begin(I2C_SDA, I2C_SCL, 100000);
    if(!bme.begin(0x76, &I2CBME)) bme.begin(0x77, &I2CBME);

    // TFT Display
    tft.begin();
    tft.setRotation(1);
    tft.setSwapBytes(true); // Fixes static/noise

    // Touch
    touchSPI.begin(XPT_CLK,XPT_MISO,XPT_MOSI,XPT_CS);
    touchscreen.begin(touchSPI);
    touchscreen.setRotation(1);

    // LVGL
    lv_init();
    lv_log_register_print_cb(log_print);
    lv_display_t * disp = lv_display_create(SCREEN_WIDTH, SCREEN_HEIGHT);
    lv_display_set_flush_cb(disp, my_disp_flush);
    lv_display_set_buffers(disp, draw_buf, NULL, sizeof(draw_buf), LV_DISPLAY_RENDER_MODE_PARTIAL);
    lv_indev_t * indev = lv_indev_create();
    lv_indev_set_type(indev, LV_INDEV_TYPE_POINTER);
    lv_indev_set_read_cb(indev, my_touchpad_read);

    create_gui();

    // SD Safe Mode
    SPI.begin(SD_SCK, SD_MISO, SD_MOSI, SD_CS);
    if(SD.begin(SD_CS)) {
        sdAvailable = true;
        Serial.println("SD Mounted");
        if(!SD.exists("/log.txt")){
            File file = SD.open("/log.txt", FILE_WRITE);
            file.println("Time,Temp,Hum,Pres");
            file.close();
        }
    }

    // WiFi
    WiFi.begin(ssid,password);
}

// ---------------------------------------------------------
// 10. LOOP
// ---------------------------------------------------------

void loop() {
    lv_task_handler();
    delay(5);
    lv_tick_inc(5);

    if((millis() - lastTime) > timerDelay){
        update_system();
        lastTime = millis();
    }
}
