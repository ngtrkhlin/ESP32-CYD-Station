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
const char* timezone = "Europe/Warsagit w";

// ---------------------------------------------------------
// 2. HARDWARE PINS (Standard CYD)
// ---------------------------------------------------------
#define CYD_LED_PIN 21
#define XPT_CS 33 
#define XPT_MOSI 32
#define XPT_MISO 39
#define XPT_CLK 25

// Initialize Touch in Polling Mode (No IRQ)
XPT2046_Touchscreen touchscreen(XPT_CS); 
SPIClass touchSPI(HSPI);

#define I2C_SDA 27
#define I2C_SCL 22
TwoWire I2CBME = TwoWire(0);
Adafruit_BME280 bme;

#define SD_CS 5
#define SD_MOSI 23
#define SD_MISO 19
#define SD_SCK 18

#define LDR_PIN 34
#define BAT_PIN 35

String fakeLat = "52.2297";
String fakeLng = "21.0122";
float pm1_0 = 0, pm2_5 = 0, pm4_0 = 0, pm10 = 0;

// ---------------------------------------------------------
// 3. LVGL & TFT SETUP
// ---------------------------------------------------------
#define SCREEN_WIDTH 320
#define SCREEN_HEIGHT 240
#define DRAW_BUF_SIZE (SCREEN_WIDTH * SCREEN_HEIGHT / 10 * (LV_COLOR_DEPTH / 8))
uint32_t draw_buf[DRAW_BUF_SIZE / 4];
TFT_eSPI tft = TFT_eSPI();

// ---------------------------------------------------------
// 4. GLOBAL UI HANDLES
// ---------------------------------------------------------
lv_obj_t * label_status;
lv_obj_t * label_weather;
lv_obj_t * label_air;
lv_obj_t * label_sys;

unsigned long lastTime = 0;
unsigned long timerDelay = 15000; // 15 seconds
String current_date = "-";
String current_time = "-";
bool sdAvailable = false;

// ---------------------------------------------------------
// 5. TOUCHPAD DRIVER (With Debug Cursor)
// ---------------------------------------------------------
void my_touchpad_read(lv_indev_t * indev, lv_indev_data_t * data) {
    if(touchscreen.touched()) {
        TS_Point p = touchscreen.getPoint();
        
        // --- CALIBRATION --- 
        // 1. If cursor moves LEFT when you move RIGHT: Swap 200 and 3700.
        // 2. If cursor moves UP when you move DOWN: Swap 240 and 3800.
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

void my_disp_flush(lv_display_t *disp, const lv_area_t *area, uint8_t *px_map) {
    uint32_t w = area->x2 - area->x1 + 1;
    uint32_t h = area->y2 - area->y1 + 1;
    tft.startWrite();
    tft.setAddrWindow(area->x1, area->y1, w, h);
    tft.pushColors((uint16_t*)px_map, w*h, true);
    tft.endWrite();
    lv_display_flush_ready(disp);
}

void log_print(lv_log_level_t level, const char * buf) { Serial.println(buf); }

// ---------------------------------------------------------
// 6. LOGIC & API
// ---------------------------------------------------------
void get_date_and_time() {
    if(WiFi.status()==WL_CONNECTED) {
        HTTPClient http;
        http.begin(String("http://worldtimeapi.org/api/timezone/") + timezone);
        if(http.GET()==200){
            JsonDocument doc; deserializeJson(doc, http.getString());
            String dt = String((const char*)doc["datetime"]);
            int split = dt.indexOf('T');
            current_date = dt.substring(0, split);
            current_time = dt.substring(split+1, split+6);
        }
        http.end();
    }
}

void get_air_quality() {
    if(WiFi.status() == WL_CONNECTED) {
        HTTPClient http;
        String url = "https://air-quality-api.open-meteo.com/v1/air-quality?latitude=" + fakeLat + 
                     "&longitude=" + fakeLng + "&current=pm10,pm2_5&timezone=auto";
        http.begin(url);
        if (http.GET() == 200) {
            JsonDocument doc; deserializeJson(doc, http.getString());
            pm10  = doc["current"]["pm10"];
            pm2_5 = doc["current"]["pm2_5"];
            pm1_0 = pm2_5 * 0.6; pm4_0 = pm2_5 * 1.2; 
        }
        http.end();
    }
}

void sendDataToDatabase(float t, float h, float p){
    if(WiFi.status()==WL_CONNECTED){
        HTTPClient http;
        http.begin(serverName);
        http.addHeader("Content-Type","application/x-www-form-urlencoded");
        String data = "api_key="+apiKeyValue+"&sensor="+sensorName+"&location="+sensorLocation+
                      "&value1="+String(t)+"&value2="+String(h)+"&value3="+String(p)+
                      "&pm1="+String(pm1_0)+"&pm2_5="+String(pm2_5)+"&pm4="+String(pm4_0)+"&pm10="+String(pm10)+
                      "&lat="+fakeLat+"&lng="+fakeLng;
        http.POST(data);
        http.end();
    }
}

void logToSD(String s){
    if(sdAvailable){ File f = SD.open("/log.txt", FILE_APPEND); if(f){ f.println(s); f.close(); }}
}

// ---------------------------------------------------------
// 7. SIMPLE GUI (TAB VIEW)
// ---------------------------------------------------------
void create_gui() {
    // 1. Create a Tabview
    lv_obj_t * tabview = lv_tabview_create(lv_screen_active());
    lv_tabview_set_tab_bar_position(tabview, LV_DIR_TOP);
    
    // --- FIX FOR LVGL 9 ---
    // Instead of lv_tabview_set_tab_bar_height, we use generic sizing:
    lv_obj_set_height(lv_tabview_get_tab_bar(tabview), 50);

    // 2. Add Tabs
    lv_obj_t * t1 = lv_tabview_add_tab(tabview, "Weather");
    lv_obj_t * t2 = lv_tabview_add_tab(tabview, "Air Qual");
    lv_obj_t * t3 = lv_tabview_add_tab(tabview, "System");

    // 3. Status Bar (Floating at bottom)
    label_status = lv_label_create(lv_screen_active());
    lv_label_set_text(label_status, "Status: Init...");
    lv_obj_align(label_status, LV_ALIGN_BOTTOM_MID, 0, -5);

    // 4. Tab 1 Content: Weather
    label_weather = lv_label_create(t1);
    lv_label_set_text(label_weather, "Loading Sensors...");
    lv_obj_center(label_weather);

    // 5. Tab 2 Content: Air
    label_air = lv_label_create(t2);
    lv_label_set_text(label_air, "Loading API...");
    lv_obj_center(label_air);

    // 6. Tab 3 Content: System
    label_sys = lv_label_create(t3);
    lv_label_set_text(label_sys, "Loading Info...");
    lv_obj_center(label_sys);

    // 7. ENABLE CURSOR (Visual Touch Debugging)
    // In LVGL 9, use lv_image_create instead of lv_img_create
    lv_obj_t * cursor_obj = lv_image_create(lv_screen_active());
    lv_image_set_src(cursor_obj, LV_SYMBOL_GPS); 
    lv_indev_t * indev = lv_indev_get_next(NULL);
    if(indev) lv_indev_set_cursor(indev, cursor_obj);
}
void update_system() {
    float t = bme.readTemperature();
    float h = bme.readHumidity();
    float p = bme.readPressure() / 100.0F;
    int bat = map(analogRead(BAT_PIN), 0, 4095, 0, 100);

    get_date_and_time();
    get_air_quality();

    // --- Update Weather Tab ---
    String w_txt = "Temperature: " + String(t, 1) + " C\n\n" +
                   "Humidity: " + String(h, 0) + " %\n\n" +
                   "Pressure: " + String(p, 0) + " hPa";
    lv_label_set_text(label_weather, w_txt.c_str());

    // --- Update Air Tab (ALL PM VALUES) ---
    // Added PM 1.0 and PM 4.0
    String a_txt = "PM 1.0: " + String(pm1_0, 1) + "\n" +
                   "PM 2.5: " + String(pm2_5, 1) + "\n" +
                   "PM 4.0: " + String(pm4_0, 1) + "\n" +
                   "PM 10:  " + String(pm10, 1) + "\n\n" +
                   "Quality: " + (pm2_5 < 25 ? "Good" : "Poor");
    lv_label_set_text(label_air, a_txt.c_str());

    // --- Update System Tab ---
    String s_txt = "IP: " + WiFi.localIP().toString() + "\n\n" +
                   "Bat: " + String(bat) + "%\n\n" +
                   "Lat: " + fakeLat + "\n" + 
                   "Long: " + fakeLng;
    lv_label_set_text(label_sys, s_txt.c_str());

    // --- Update Status Bar ---
    String wifi_stat = (WiFi.status() == WL_CONNECTED) ? "Connected" : "Not connected";
    String stat = current_date + " " + current_time + " | " + wifi_stat;
    lv_label_set_text(label_status, stat.c_str());

    sendDataToDatabase(t, h, p);
    logToSD(current_time + "," + String(t));
}
// ---------------------------------------------------------
// 8. SETUP & LOOP
// ---------------------------------------------------------
void setup(){
    Serial.begin(115200);
    pinMode(CYD_LED_PIN,OUTPUT); digitalWrite(CYD_LED_PIN,HIGH);

    I2CBME.begin(I2C_SDA,I2C_SCL,100000);
    if(!bme.begin(0x76,&I2CBME)) bme.begin(0x77,&I2CBME);

    tft.begin();
    tft.setRotation(1);
    tft.setSwapBytes(true);

    touchSPI.begin(XPT_CLK,XPT_MISO,XPT_MOSI,XPT_CS);
    touchscreen.begin(touchSPI);
    touchscreen.setRotation(1);

    lv_init();
    lv_log_register_print_cb(log_print);
    lv_display_t * disp = lv_display_create(SCREEN_WIDTH,SCREEN_HEIGHT);
    lv_display_set_flush_cb(disp,my_disp_flush);
    lv_display_set_buffers(disp,draw_buf,NULL,sizeof(draw_buf),LV_DISPLAY_RENDER_MODE_PARTIAL);
    
    lv_indev_t * indev = lv_indev_create();
    lv_indev_set_type(indev,LV_INDEV_TYPE_POINTER);
    lv_indev_set_read_cb(indev,my_touchpad_read);

    create_gui();

    SPI.begin(SD_SCK,SD_MISO,SD_MOSI,SD_CS);
    if(SD.begin(SD_CS)) sdAvailable=true; 

    WiFi.begin(ssid,password);
    
    // Initial fetch
    if(WiFi.status() == WL_CONNECTED) update_system();
}

void loop(){
    lv_task_handler();
    lv_tick_inc(5);
    delay(5);

    if((millis()-lastTime)>timerDelay){
        update_system();
        lastTime=millis();
    }
}