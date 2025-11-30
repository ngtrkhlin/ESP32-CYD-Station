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
// 1. NETWORK & SERVER CONFIG
// ---------------------------------------------------------
const char* ssid = "PLAY3788543";
const char* password = "pEHzksye7e7p";
const char* serverName = "http://192.168.0.38/sensor_project/post-esp-data.php";
String apiKeyValue = "tPmAT5Ab3j7F9";
String sensorName = "BME280";
String sensorLocation = "Home";
const char* timezone = "Europe/Warsaw";

// ---------------------------------------------------------
// 2. HARDWARE
// ---------------------------------------------------------
#define CYD_LED_PIN 21

// Touchscreen
#define XPT_CS 33
#define XPT_IRQ 36
#define XPT_MOSI 32
#define XPT_MISO 39
#define XPT_CLK 25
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

// Analog Sensors
#define LDR_PIN 34
#define BAT_PIN 35

// Coordinates (Warsaw based on your timezone)
String fakeLat = "52.2297";
String fakeLng = "21.0122";

// PM Sensor variables
float pm1_0 = 0;
float pm2_5 = 0;
float pm4_0 = 0;
float pm10  = 0;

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
unsigned long timerDelay = 30000; // Increased to 30s to be polite to APIs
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
    tft.pushColors((uint16_t*)px_map, w*h, true);
    tft.endWrite();
    lv_display_flush_ready(disp);
}

void my_touchpad_read(lv_indev_t * indev, lv_indev_data_t * data) {
    if(touchscreen.touched()) {
        TS_Point p = touchscreen.getPoint();
        // Calibration for CYD 2.8 inch (Adjust if touches are inverted)
        int tx = map(p.x, 200, 3700, 0, SCREEN_WIDTH);
        int ty = map(p.y, 240, 3800, 0, SCREEN_HEIGHT);
        tx = constrain(tx, 0, SCREEN_WIDTH-1);
        ty = constrain(ty, 0, SCREEN_HEIGHT-1);
        data->state = LV_INDEV_STATE_PRESSED;
        data->point.x = tx;
        data->point.y = ty;
    } else data->state = LV_INDEV_STATE_RELEASED;
}

void log_print(lv_log_level_t level, const char * buf) {
    Serial.println(buf);
}

// ---------------------------------------------------------
// 6. HELPERS & API
// ---------------------------------------------------------

// FIXED: Using JsonDocument for ArduinoJson v7
void get_date_and_time() {
    if(WiFi.status()==WL_CONNECTED) {
        HTTPClient http;
        // Using worldtimeapi
        http.begin(String("http://worldtimeapi.org/api/timezone/") + timezone);
        int code = http.GET();
        if(code==200){
            String payload = http.getString();
            JsonDocument doc; 
            DeserializationError error = deserializeJson(doc, payload);

            if (!error) {
                String datetimeStr = String((const char*)doc["datetime"]);
                int split = datetimeStr.indexOf('T');
                current_date = datetimeStr.substring(0, split);
                current_time = datetimeStr.substring(split+1, split+9);
            }
        }
        http.end();
    }
}

// NEW: Fetch Air Quality from Open-Meteo
void get_air_quality() {
    if(WiFi.status() == WL_CONNECTED) {
        HTTPClient http;
        // URL for PM10 and PM2.5 based on Lat/Lon
        String url = "https://air-quality-api.open-meteo.com/v1/air-quality?latitude=" + fakeLat + 
                     "&longitude=" + fakeLng + 
                     "&current=pm10,pm2_5&timezone=auto";
        
        http.begin(url);
        int code = http.GET();
        
        if (code == 200) {
            String payload = http.getString();
            JsonDocument doc;
            DeserializationError error = deserializeJson(doc, payload);

            if (!error) {
                // Open-Meteo returns units in "current_units" and values in "current"
                pm10  = doc["current"]["pm10"];
                pm2_5 = doc["current"]["pm2_5"];
                // Note: OpenMeteo standard free tier doesn't easily give PM1.0/4.0
                // We will simulate them roughly based on standard ratios for display
                pm1_0 = pm2_5 * 0.6; 
                pm4_0 = pm2_5 * 1.2; 
                
                Serial.println("Updated Air Quality: PM2.5=" + String(pm2_5) + " PM10=" + String(pm10));
            } else {
                Serial.print("JSON Error: "); Serial.println(error.c_str());
            }
        } else {
            Serial.print("Air Quality HTTP Error: "); Serial.println(code);
        }
        http.end();
    }
}

int getBatteryLevel() { 
    // Basic mapping for generic ESP32 pin - calibrate as needed
    return map(analogRead(BAT_PIN), 0, 4095, 0, 100); 
}

void logToSD(String dataString){
    if(sdAvailable){
        File file = SD.open("/log.txt", FILE_APPEND);
        if(file){ 
            file.println(dataString); 
            file.close(); 
        } else {
            Serial.println("Failed to write to SD");
        }
    }
}

// ---------------------------------------------------------
// 7. SEND DATA TO SERVER
// ---------------------------------------------------------
void sendDataToDatabase(float temp, float hum, float pres){
    if(WiFi.status()==WL_CONNECTED){
        HTTPClient http;
        http.begin(serverName);
        http.addHeader("Content-Type","application/x-www-form-urlencoded");
        
        String httpRequestData = "api_key="+apiKeyValue+
                                 "&sensor="+sensorName+
                                 "&location="+sensorLocation+
                                 "&value1="+String(temp)+
                                 "&value2="+String(hum)+
                                 "&value3="+String(pres)+
                                 "&pm1="+String(pm1_0)+
                                 "&pm2_5="+String(pm2_5)+
                                 "&pm4="+String(pm4_0)+
                                 "&pm10="+String(pm10)+
                                 "&lat="+fakeLat+
                                 "&lng="+fakeLng;
        
        // Debugging: Print what we are sending
        Serial.println("Posting Data: " + httpRequestData);
        
        int code = http.POST(httpRequestData);
        Serial.print("Database HTTP Code: "); Serial.println(code);
        
        if (code != 200) {
            String response = http.getString();
            Serial.println("Server Response: " + response);
        }
        
        http.end();
    } else {
        Serial.println("WiFi Disconnected. Cannot send data.");
    }
}

// ---------------------------------------------------------
// 8. GUI & UPDATE
// ---------------------------------------------------------
void update_system() {
    if(!isLogging) return;

    // 1. Fetch Local Sensor Data
    float t = bme.readTemperature();
    float h = bme.readHumidity();
    float p = bme.readPressure()/100.0F;
    int bat = getBatteryLevel();
    int light = analogRead(LDR_PIN);

    // 2. Fetch Internet Data (Time & Air Quality)
    get_date_and_time();
    get_air_quality(); // This updates the global PM variables

    // 3. Update LVGL Table
    if(table){
        // Ensure we create fresh Strings and pass c_str() immediately
        // Note: Using individual calls to avoid long blocking
        lv_table_set_cell_value(table,0,0,"Param");   lv_table_set_cell_value(table,0,1,"Value");
        
        lv_table_set_cell_value(table,1,0,"Temp");    lv_table_set_cell_value(table,1,1,(String(t,1)+" C").c_str());
        lv_table_set_cell_value(table,2,0,"Hum");     lv_table_set_cell_value(table,2,1,(String(h,0)+" %").c_str());
        lv_table_set_cell_value(table,3,0,"Pres");    lv_table_set_cell_value(table,3,1,(String(p,0)+" hPa").c_str());
        lv_table_set_cell_value(table,4,0,"Light");   lv_table_set_cell_value(table,4,1,String(light).c_str());
        lv_table_set_cell_value(table,5,0,"Bat");     lv_table_set_cell_value(table,5,1,(String(bat)+" %").c_str());
        lv_table_set_cell_value(table,6,0,"Time");    lv_table_set_cell_value(table,6,1,current_time.c_str());
        lv_table_set_cell_value(table,7,0,"IP");      lv_table_set_cell_value(table,7,1,WiFi.localIP().toString().c_str());
        
        // PM & GPS
        lv_table_set_cell_value(table,8,0,"PM1.0");   lv_table_set_cell_value(table,8,1,String(pm1_0, 1).c_str());
        lv_table_set_cell_value(table,9,0,"PM2.5");   lv_table_set_cell_value(table,9,1,String(pm2_5, 1).c_str());
        lv_table_set_cell_value(table,10,0,"PM4.0");  lv_table_set_cell_value(table,10,1,String(pm4_0, 1).c_str());
        lv_table_set_cell_value(table,11,0,"PM10");   lv_table_set_cell_value(table,11,1,String(pm10, 1).c_str());
        
        lv_table_set_cell_value(table,12,0,"Lat");    lv_table_set_cell_value(table,12,1,fakeLat.c_str());
        lv_table_set_cell_value(table,13,0,"Lng");    lv_table_set_cell_value(table,13,1,fakeLng.c_str());
    }

    // 4. Log & Send
    logToSD(current_time+","+String(t)+","+String(h)+","+String(p));
    sendDataToDatabase(t,h,p);
}

// ---------------------------------------------------------
// 9. GUI CREATION
// ---------------------------------------------------------
static void float_button_event_cb(lv_event_t * e){
    Serial.println("Manual Update Triggered");
    update_system();
}

void create_gui(){
    table = lv_table_create(lv_screen_active());
    lv_obj_set_size(table,300,200);
    lv_obj_align(table,LV_ALIGN_TOP_MID,0,10);
    // Force column width to ensure data fits
    lv_table_set_col_width(table, 0, 100);
    lv_table_set_col_width(table, 1, 180);

    lv_obj_t * btn = lv_button_create(lv_screen_active());
    lv_obj_set_size(btn,50,50);
    lv_obj_align(btn,LV_ALIGN_BOTTOM_RIGHT,-20,-10);
    lv_obj_add_event_cb(btn,float_button_event_cb,LV_EVENT_CLICKED,NULL);

    lv_obj_t * lbl = lv_label_create(btn);
    lv_label_set_text(lbl,LV_SYMBOL_REFRESH);
    lv_obj_center(lbl);
}

// ---------------------------------------------------------
// 10. SETUP
// ---------------------------------------------------------
void setup(){
    Serial.begin(115200);
    
    // Init Hardware
    pinMode(CYD_LED_PIN,OUTPUT);
    digitalWrite(CYD_LED_PIN,HIGH); // Turn off LED (inverted on some boards) or ON depending on logic

    // Init I2C for BME280
    I2CBME.begin(I2C_SDA,I2C_SCL,100000);
    if(!bme.begin(0x76,&I2CBME)) {
        if(!bme.begin(0x77,&I2CBME)) {
            Serial.println("Could not find BME280 sensor!");
        }
    }

    // Init TFT
    tft.begin();
    tft.setRotation(1); // Landscape
    tft.setSwapBytes(true);

    // Init Touch
    touchSPI.begin(XPT_CLK,XPT_MISO,XPT_MOSI,XPT_CS);
    touchscreen.begin(touchSPI);
    touchscreen.setRotation(1); // Match TFT rotation

    // Init LVGL
    lv_init();
    lv_log_register_print_cb(log_print);
    lv_display_t * disp = lv_display_create(SCREEN_WIDTH,SCREEN_HEIGHT);
    lv_display_set_flush_cb(disp,my_disp_flush);
    lv_display_set_buffers(disp,draw_buf,NULL,sizeof(draw_buf),LV_DISPLAY_RENDER_MODE_PARTIAL);
    
    lv_indev_t * indev = lv_indev_create();
    lv_indev_set_type(indev,LV_INDEV_TYPE_POINTER);
    lv_indev_set_read_cb(indev,my_touchpad_read);

    // Init GUI
    create_gui();

    // Init SD
    SPI.begin(SD_SCK,SD_MISO,SD_MOSI,SD_CS);
    if(SD.begin(SD_CS)){ 
        sdAvailable=true; 
        Serial.println("SD Card mounted.");
    } else {
        Serial.println("SD Card Mount Failed");
    }

    // Init WiFi
    Serial.print("Connecting to WiFi");
    WiFi.begin(ssid,password);
    while(WiFi.status() != WL_CONNECTED) {
        delay(500);
        Serial.print(".");
    }
    Serial.println("\nWiFi Connected: " + WiFi.localIP().toString());
    
    // Initial Data Fetch
    update_system();
}

// ---------------------------------------------------------
// 11. LOOP
// ---------------------------------------------------------
void loop(){
    lv_task_handler();
    lv_tick_inc(5);
    delay(5);

    if((millis()-lastTime)>timerDelay){
        update_system();
        lastTime=millis();
    }
}