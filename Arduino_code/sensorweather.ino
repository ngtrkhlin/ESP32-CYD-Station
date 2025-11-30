/*  
    COMBINED CODE: LVGL DISPLAY + HTTP POST TO DATABASE 
    Based on Random Nerd Tutorials & Your Project Requirements
*/

#include <lvgl.h>
#include <TFT_eSPI.h>
#include <XPT2046_Touchscreen.h>
#include <WiFi.h>
#include <HTTPClient.h>
#include <ArduinoJson.h>
#include <Wire.h>
#include <Adafruit_Sensor.h>
#include <Adafruit_BME280.h>

// ---------------------------------------------------------
// 1. NETWORK & SERVER CONFIGURATION
// ---------------------------------------------------------

// Credentials
const char* ssid = "PLAY3788543";
const char* password = "pEHzksye7e7p";

// Server Details (Added for your Project)
const char* serverName = "http://192.168.0.38/sensor_project/post-esp-data.php";
String apiKeyValue = "tPmAT5Ab3j7F9";
String sensorName = "BME280";
String sensorLocation = "Home";

// Timezone
const char* timezone = "Europe/Warsaw";

// ---------------------------------------------------------
// 2. HARDWARE DEFINITIONS
// ---------------------------------------------------------

// Store date and time
String current_date;
String current_time;

// BME280 I2C Pins
#define I2C_SDA 27
#define I2C_SCL 22
#define SEALEVELPRESSURE_HPA (1013.25)
TwoWire I2CBME = TwoWire(0);
Adafruit_BME280 bme;

// Settings
#define TEMP_CELSIUS 1    
#define LDR_PIN 34

// Touchscreen pins
#define XPT2046_IRQ 36
#define XPT2046_MOSI 32
#define XPT2046_MISO 39
#define XPT2046_CLK 25
#define XPT2046_CS 33

SPIClass touchscreenSPI = SPIClass(VSPI);
XPT2046_Touchscreen touchscreen(XPT2046_CS, XPT2046_IRQ);

#define SCREEN_WIDTH 240
#define SCREEN_HEIGHT 320

// Touchscreen coordinates
int x, y, z;

#define DRAW_BUF_SIZE (SCREEN_WIDTH * SCREEN_HEIGHT / 10 * (LV_COLOR_DEPTH / 8))
uint32_t draw_buf[DRAW_BUF_SIZE / 4];

// Timer variables for auto-sending
unsigned long lastTime = 0;
unsigned long timerDelay = 30000; // Send data every 30 seconds

// Forward declaration
void sendDataToDatabase(float temp, float hum, float pres);

// ---------------------------------------------------------
// 3. LVGL & DISPLAY FUNCTIONS
// ---------------------------------------------------------

void log_print(lv_log_level_t level, const char * buf) {
  LV_UNUSED(level);
  Serial.println(buf);
  Serial.flush();
}

void touchscreen_read(lv_indev_t * indev, lv_indev_data_t * data) {
  if(touchscreen.tirqTouched() && touchscreen.touched()) {
    TS_Point p = touchscreen.getPoint();

    // Calibration (From your code)
    float alpha_x, beta_x, alpha_y, beta_y, delta_x, delta_y;
    alpha_x = -0.000;
    beta_x = 0.090;
    delta_x = -33.771;
    alpha_y = 0.066;
    beta_y = 0.000;
    delta_y = -14.632;

    x = alpha_y * p.x + beta_y * p.y + delta_y;
    x = max(0, x);
    x = min(SCREEN_WIDTH - 1, x);

    y = alpha_x * p.x + beta_x * p.y + delta_x;
    y = max(0, y);
    y = min(SCREEN_HEIGHT - 1, y);

    z = p.z;
    data->state = LV_INDEV_STATE_PRESSED;
    data->point.x = x;
    data->point.y = y;
  }
  else {
    data->state = LV_INDEV_STATE_RELEASED;
  }
}

static void update_table_values(void); // Forward declaration

static void float_button_event_cb(lv_event_t * e) {
  Serial.println("Button Pressed - Updating and Sending Data...");
  update_table_values(); // This will now update screen AND send to server
}

static lv_obj_t * table;

// ---------------------------------------------------------
// 4. MAIN LOGIC (UPDATE & SEND)
// ---------------------------------------------------------

static void update_table_values(void) {
  // A. READ SENSORS
  float bme_temp_raw = bme.readTemperature();
  float bme_hum_raw = bme.readHumidity();
  float bme_pres_raw = bme.readPressure() / 100.0F;
  
  // Format for Display
  #if TEMP_CELSIUS
    float bme_temp = bme_temp_raw;
    const char degree_symbol[] = "\u00B0C";
  #else
    float bme_temp = 1.8 * bme_temp_raw + 32;
    const char degree_symbol[] = "\u00B0F";
  #endif
  
  String bme_temp_value = String(bme_temp) + degree_symbol;
  String bme_humi_value = String(bme_hum_raw) + "%";
  String bme_press_value = String(bme_pres_raw) + " hPa";
  String ldr_value = String(analogRead(LDR_PIN));
  
  // B. GET TIME
  get_date_and_time();

  // C. UPDATE LVGL TABLE (Visual)
  lv_table_set_cell_value(table, 0, 0, "Data");
  lv_table_set_cell_value(table, 1, 0, "Temperature");
  lv_table_set_cell_value(table, 2, 0, "Humidity");
  lv_table_set_cell_value(table, 3, 0, "Pressure");
  lv_table_set_cell_value(table, 4, 0, "Luminosity");
  lv_table_set_cell_value(table, 5, 0, "Date");
  lv_table_set_cell_value(table, 6, 0, "Time");
  lv_table_set_cell_value(table, 7, 0, "IP Address");

  lv_table_set_cell_value(table, 0, 1, "Value");
  lv_table_set_cell_value(table, 1, 1, bme_temp_value.c_str());
  lv_table_set_cell_value(table, 2, 1, bme_humi_value.c_str());
  lv_table_set_cell_value(table, 3, 1, bme_press_value.c_str());
  lv_table_set_cell_value(table, 4, 1, ldr_value.c_str());
  lv_table_set_cell_value(table, 5, 1, current_date.c_str());
  lv_table_set_cell_value(table, 6, 1, current_time.c_str());
  lv_table_set_cell_value(table, 7, 1, WiFi.localIP().toString().c_str());

  // D. SEND TO SERVER (Database)
  // I added this line to connect the Visuals with the Backend
  sendDataToDatabase(bme_temp, bme_hum_raw, bme_pres_raw);
}

// *** NEW FUNCTION: SENDS DATA TO YOUR DEBIAN SERVER ***
void sendDataToDatabase(float temp, float hum, float pres) {
  if(WiFi.status() == WL_CONNECTED){
    HTTPClient http;
    
    // Connect to your server
    http.begin(serverName);
    http.addHeader("Content-Type", "application/x-www-form-urlencoded");
    
    // Prepare Data
    String httpRequestData = "api_key=" + apiKeyValue + 
                             "&sensor=" + sensorName + 
                             "&location=" + sensorLocation + 
                             "&value1=" + String(temp) + 
                             "&value2=" + String(hum) + 
                             "&value3=" + String(pres) + "";
    
    Serial.println("Sending to DB: " + httpRequestData);
    
    // Send POST
    int httpResponseCode = http.POST(httpRequestData);
     
    if (httpResponseCode > 0) {
      Serial.print("HTTP Response code: ");
      Serial.println(httpResponseCode);
    }
    else {
      Serial.print("Error code: ");
      Serial.println(httpResponseCode);
    }
    http.end();
  }
  else {
    Serial.println("WiFi Disconnected - Cannot send to DB");
  }
}

static void draw_event_cb(lv_event_t * e) {
  lv_draw_task_t * draw_task = lv_event_get_draw_task(e);
  lv_draw_dsc_base_t * base_dsc = (lv_draw_dsc_base_t*) draw_task->draw_dsc;
  if(base_dsc->part == LV_PART_ITEMS) {
    uint32_t row = base_dsc->id1;
    uint32_t col = base_dsc->id2;

    if(row == 0) {
      lv_draw_label_dsc_t * label_draw_dsc = lv_draw_task_get_label_dsc(draw_task);
      if(label_draw_dsc) label_draw_dsc->align = LV_TEXT_ALIGN_CENTER;
      lv_draw_fill_dsc_t * fill_draw_dsc = lv_draw_task_get_fill_dsc(draw_task);
      if(fill_draw_dsc) {
        fill_draw_dsc->color = lv_color_mix(lv_palette_main(LV_PALETTE_BLUE), fill_draw_dsc->color, LV_OPA_20);
        fill_draw_dsc->opa = LV_OPA_COVER;
      }
    }
    else if(col == 0) {
      lv_draw_label_dsc_t * label_draw_dsc = lv_draw_task_get_label_dsc(draw_task);
      if(label_draw_dsc) label_draw_dsc->align = LV_TEXT_ALIGN_RIGHT;
    }
    if((row != 0 && row % 2) == 0) {
      lv_draw_fill_dsc_t * fill_draw_dsc = lv_draw_task_get_fill_dsc(draw_task);
      if(fill_draw_dsc) {
        fill_draw_dsc->color = lv_color_mix(lv_palette_main(LV_PALETTE_GREY), fill_draw_dsc->color, LV_OPA_10);
        fill_draw_dsc->opa = LV_OPA_COVER;
      }
    }
  }
}

void lv_create_main_gui(void) {
  table = lv_table_create(lv_screen_active());
  
  // Set a smaller height to the table
  lv_obj_set_height(table, 200);
  lv_obj_center(table);

  lv_obj_add_event_cb(table, draw_event_cb, LV_EVENT_DRAW_TASK_ADDED, NULL);
  lv_obj_add_flag(table, LV_OBJ_FLAG_SEND_DRAW_TASK_EVENTS);

  // Floating Button
  lv_obj_t * float_button = lv_button_create(lv_screen_active());
  lv_obj_set_size(float_button, 50, 50);
  lv_obj_add_flag(float_button, LV_OBJ_FLAG_FLOATING);
  lv_obj_align(float_button, LV_ALIGN_BOTTOM_RIGHT, -15, -15);
  lv_obj_add_event_cb(float_button, float_button_event_cb, LV_EVENT_CLICKED, NULL);
  lv_obj_set_style_radius(float_button, LV_RADIUS_CIRCLE, 0);
  lv_obj_set_style_bg_image_src(float_button, LV_SYMBOL_REFRESH, 0);
  lv_obj_set_style_bg_color(float_button, lv_palette_main(LV_PALETTE_GREEN), LV_PART_MAIN);
  
  // Initial Update
  update_table_values();
}

void get_date_and_time() {
  if (WiFi.status() == WL_CONNECTED) {
    HTTPClient http;
    String url = String("http://worldtimeapi.org/api/timezone/") + timezone;
    http.begin(url);
    int httpCode = http.GET();

    if (httpCode == HTTP_CODE_OK) {
        String payload = http.getString();
        JsonDocument doc;
        DeserializationError error = deserializeJson(doc, payload);

        if (!error) {
          const char* datetime = doc["datetime"];
          String datetimeStr = String(datetime);
          int splitIndex = datetimeStr.indexOf('T');
          current_date = datetimeStr.substring(0, splitIndex);
          current_time = datetimeStr.substring(splitIndex + 1, splitIndex + 9); 
        } 
    }
    http.end();
  }
}

void setup() {
  Serial.begin(115200);
  analogReadResolution(12);

  WiFi.begin(ssid, password);
  Serial.print("Connecting");
  while (WiFi.status() != WL_CONNECTED) {
    delay(500);
    Serial.print(".");
  }
  Serial.println("\nWiFi Connected");

  I2CBME.begin(I2C_SDA, I2C_SCL, 100000);
  bool status = bme.begin(0x76, &I2CBME);
  if (!status) {
    status = bme.begin(0x77, &I2CBME);
  }
  if (!status) {
    Serial.println("Could not find a valid BME280 sensor!");
    // while (1); // Removed so it doesn't freeze the screen if sensor is loose
  }
  
  lv_init();
  lv_log_register_print_cb(log_print);

  touchscreenSPI.begin(XPT2046_CLK, XPT2046_MISO, XPT2046_MOSI, XPT2046_CS);
  touchscreen.begin(touchscreenSPI);
  touchscreen.setRotation(2);

  lv_display_t * disp;
  disp = lv_tft_espi_create(SCREEN_WIDTH, SCREEN_HEIGHT, draw_buf, sizeof(draw_buf));
  lv_display_set_rotation(disp, LV_DISPLAY_ROTATION_270);
  
  lv_indev_t * indev = lv_indev_create();
  lv_indev_set_type(indev, LV_INDEV_TYPE_POINTER);
  lv_indev_set_read_cb(indev, touchscreen_read);

  lv_create_main_gui();
}

void loop() {
  lv_task_handler();
  lv_tick_inc(5);
  delay(5);
  
  // AUTOMATIC SEND TIMER (Added by me)
  // This ensures data is sent every 30 seconds even if you don't touch the screen
  if ((millis() - lastTime) > timerDelay) {
    Serial.println("Timer triggered - Updating and Sending...");
    update_table_values();
    lastTime = millis();
  }
}