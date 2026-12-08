#include <ESP8266WiFi.h>
#include <ESP8266HTTPClient.h>
#include <WiFiClientSecureBearSSL.h>
#include <ArduinoJson.h>
#include <Wire.h>
#include <Adafruit_GFX.h>
#include <Adafruit_SSD1306.h>
#include <time.h>


const char* SSID = "YOUR_WIFI_SSID";
const char* PASS = "YOUR_WIFI_PASSWORD";


const int BUTTON_PIN = D5; 


const long GMT_OFFSET_SEC = 19800; 
const int DAYLIGHT_OFFSET_SEC = 0;


#define SCREEN_WIDTH 128
#define SCREEN_HEIGHT 64
Adafruit_SSD1306 display(SCREEN_WIDTH, SCREEN_HEIGHT, &Wire, -1);


  const char* name;
  float temp;
  float wind;
  int code;
};

CityWeather cities[3] = {
  {"RATNAPURA WX", 0.0, 0.0, 0},
  {"GODAKAWELA WX", 0.0, 0.0, 0},
  {"EMBILIPITIYA WX", 0.0, 0.0, 0}
};

String issLat = "0.00";
String issLon = "0.00";
long btcUsd = 0;
 
unsigned long lastFetch = 0;
unsigned long lastPageSwitch = 0;
unsigned long lastTick = 0;

bool showColon = true;
bool autoCycle = true;


int lastButtonReading = HIGH;
int stableButtonState = HIGH;
unsigned long lastDebounceTime = 0;
unsigned long buttonPressStart = 0;
const unsigned long DEBOUNCE_DELAY = 50;
const unsigned long LONG_PRESS_MS = 800;


int currentPage = 0;
const int TOTAL_PAGES = 6;

const char* weekDays[7] = {"SUN", "MON", "TUE", "WED", "THU", "FRI", "SAT"};


String getWeatherCondition(int code) {
  if (code == 0) return "CLEAR SKY";
  if (code >= 1 && code <= 3) return "PARTLY CLOUDY";
  if (code == 45 || code == 48) return "FOGGY";
  if (code >= 51 && code <= 57) return "DRIZZLE";
  if (code >= 61 && code <= 67) return "RAIN";
  if (code >= 80 && code <= 82) return "RAIN SHOWERS";
  if (code >= 95) return "THUNDERSTORM";
  return "CLOUDY";
}

String getIssRegion(float lat, float lon) {

  if (lat >= 5.8 && lat <= 10.0 && lon >= 79.5 && lon <= 82.0) {
    return "ZONE: SRI LANKA";
  }

  if (lat >= 8.0 && lat <= 35.5 && lon >= 68.0 && lon <= 97.0) {
    return "ZONE: INDIA";
  }
 
  if (lat >= 20.0 && lat <= 50.0 && lon >= 74.0 && lon <= 134.0) {
    return "ZONE: CHINA";
  }
 
  if (lat >= 30.0 && lat <= 45.5 && lon >= 129.0 && lon <= 146.0) {
    return "ZONE: JAPAN";
  }
 
  if (lat >= 49.9 && lat <= 59.0 && lon >= -8.5 && lon <= 2.0) {
    return "ZONE: UK";
  }

  if (lat >= -35.0 && lat <= -22.0 && lon >= 16.0 && lon <= 33.0) {
    return "ZONE: SOUTH AFRICA";
  }
 
  if (lat >= -40.0 && lat <= -11.0 && lon >= 113.0 && lon <= 154.0) {
    return "ZONE: AUSTRALIA";
  }
 
  if (lat >= -33.0 && lat <= 5.0 && lon >= -73.0 && lon <= -35.0) {
    return "ZONE: BRAZIL";
  }
  
  if (lat >= 25.0 && lat <= 49.0 && lon >= -125.0 && lon <= -67.0) {
    return "ZONE: USA";
  }


  if (lat >= -50.0 && lat <= 25.0 && lon >= 35.0 && lon <= 115.0) {
    return "ZONE: INDIAN OCEAN";
  }
  if (lon >= 115.0 || lon <= -75.0) {
    return "ZONE: PACIFIC OCN";
  }
  if (lon > -75.0 && lon < 20.0) {
    return "ZONE: ATLANTIC OCN";
  }

  return "ZONE: EARTH ORBIT";
}

void drawHeader(const char* title) {
  display.clearDisplay();
  display.fillRect(0, 0, 128, 12, SSD1306_WHITE);
  display.setTextColor(SSD1306_BLACK);
  display.setTextSize(1);
  display.setCursor(3, 2);
  display.print(title);

  
  display.setCursor(116, 2);
  display.print(autoCycle ? "A" : "L");
  display.setTextColor(SSD1306_WHITE);
}

void drawPage(int page) {
 
    drawHeader("SL TIME");

    time_t now = time(nullptr);
    struct tm* t = localtime(&now);

    if (t->tm_year + 1900 < 2020) {
      display.setTextSize(1);
      display.setCursor(18, 32);
      display.println("SYNCING NTP...");
    } else {
      int hour12 = t->tm_hour % 12;
      if (hour12 == 0) hour12 = 12;
      const char* ampm = (t->tm_hour >= 12) ? "PM" : "AM";

      char hh[4], mm[4], ss[4];
      sprintf(hh, "%02d", hour12);
      sprintf(mm, "%02d", t->tm_min);
      sprintf(ss, "%02d", t->tm_sec);

      display.setTextSize(3);
      display.setCursor(6, 20);
      display.print(hh);
      display.print(showColon ? ":" : " ");
      display.print(mm);

      display.setTextSize(1);
      display.setCursor(100, 21);
      display.print(ampm);
      display.setCursor(100, 34);
      display.print(ss);

      char dateBuf[24];
      sprintf(dateBuf, "%04d-%02d-%02d | %s",
              t->tm_year + 1900, t->tm_mon + 1, t->tm_mday, weekDays[t->tm_wday]);
      display.setCursor(14, 52);
      display.print(dateBuf);
    }
  }

  else if (page >= 1 && page <= 3) {
    int idx = page - 1;
    drawHeader(cities[idx].name);

    display.setTextSize(2);
    display.setCursor(6, 18);
    display.print(cities[idx].temp, 1);
    display.println(" C");

    display.setTextSize(1);
    display.setCursor(6, 40);
    display.println(getWeatherCondition(cities[idx].code));

    display.setCursor(6, 53);
    display.print("WIND: ");
    display.print(cities[idx].wind, 1);
    display.println(" km/h");
  }
 
  else if (page == 4) {
    drawHeader("ISS ORBIT");
    float fLat = issLat.toFloat();
    float fLon = issLon.toFloat();

    display.setTextSize(1);
    display.setCursor(6, 17);
    display.println(getIssRegion(fLat, fLon));

    display.setCursor(6, 30);
    display.print("LAT: ");
    display.println(issLat);

    display.setCursor(6, 42);
    display.print("LON: ");
    display.println(issLon);

    display.setCursor(6, 54);
    display.println("ALT: ~408 km");
  }
  
  else if (page == 5) {
    drawHeader("CRYPTO TICKER");
    display.setTextSize(1);
    display.setCursor(6, 18);
    display.println("BTC / USD");

    display.setTextSize(2);
    display.setCursor(6, 34);
    display.print("$");
    display.println(btcUsd);
  }

  display.display();
}

void fetchAllTelemetry() {
  if (WiFi.status() != WL_CONNECTED) return;


    WiFiClient client;
    HTTPClient http;
    String url = "http://api.open-meteo.com/v1/forecast?"
                 "latitude=6.7056,6.5067,6.3422&"
                 "longitude=80.3847,80.6464,80.8489&"
                 "current_weather=true";
    http.begin(client, url);
    if (http.GET() == 200) {
      JsonDocument doc;
      if (!deserializeJson(doc, http.getString())) {
        for (int i = 0; i < 3; i++) {
          cities[i].temp = doc[i]["current_weather"]["temperature"];
          cities[i].wind = doc[i]["current_weather"]["windspeed"];
          cities[i].code = doc[i]["current_weather"]["weathercode"];
        }
      }
    }
    http.end();
  }

  
  {
    WiFiClient client;
    HTTPClient http;
    http.begin(client, "http://api.open-notify.org/iss-now.json");
    if (http.GET() == 200) {
      JsonDocument doc;
      if (!deserializeJson(doc, http.getString())) {
        issLat = doc["iss_position"]["latitude"].as<String>();
        issLon = doc["iss_position"]["longitude"].as<String>();
      }
    }
    http.end();
  }

  
  {
    std::unique_ptr<BearSSL::WiFiClientSecure> client(new BearSSL::WiFiClientSecure);
    client->setInsecure();
    HTTPClient http;
    http.begin(*client, "https://api.coingecko.com/api/v3/simple/price?ids=bitcoin&vs_currencies=usd");
    if (http.GET() == 200) {
      JsonDocument doc;
      if (!deserializeJson(doc, http.getString())) {
        btcUsd = doc["bitcoin"]["usd"];
      }
    }
    http.end();
  }

  drawPage(currentPage);
}

void handleButton(unsigned long now) {
  int reading = digitalRead(BUTTON_PIN);

  if (reading != lastButtonReading) {
    lastDebounceTime = now;
  }
  lastButtonReading = reading;

  if ((now - lastDebounceTime) > DEBOUNCE_DELAY) {
    if (reading != stableButtonState) {
      stableButtonState = reading;

      if (stableButtonState == LOW) {
        buttonPressStart = now;
      } else {
        unsigned long duration = now - buttonPressStart;
        if (duration >= LONG_PRESS_MS) {
          autoCycle = !autoCycle;
        } else {
          currentPage = (currentPage + 1) % TOTAL_PAGES;
        }
        lastPageSwitch = now;
        drawPage(currentPage);
      }
    }
  }
}

void setup() {
  Serial.begin(115200);
  pinMode(BUTTON_PIN, INPUT_PULLUP);
  Wire.begin(D2, D1); 

  if (!display.begin(SSD1306_SWITCHCAPVCC, 0x3C)) {
    Serial.println("OLED not found!");
    for (;;);
  }

  display.clearDisplay();
  display.setTextColor(SSD1306_WHITE);
  display.setTextSize(1);
  display.setCursor(8, 16);
  display.println("> CYBER-DECK OS");
  display.setCursor(8, 32);
  display.print("> WIFI LINKING");
  display.display();

  WiFi.begin(SSID, PASS);
  while (WiFi.status() != WL_CONNECTED) {
    delay(400);
    display.print(".");
    display.display();
  }

  configTime(GMT_OFFSET_SEC, DAYLIGHT_OFFSET_SEC, "pool.ntp.org", "time.nist.gov");

  display.setCursor(8, 48);
  display.println("> SYNCING DATA");
  display.display();

  fetchAllTelemetry();
}

void loop() {
  unsigned long now = millis();

  handleButton(now);

 
  if (now - lastFetch >= 60000) {
    lastFetch = now;
    fetchAllTelemetry();
  }

 
  if (autoCycle && (now - lastPageSwitch >= 5000)) {
    lastPageSwitch = now;
    currentPage = (currentPage + 1) % TOTAL_PAGES;
    drawPage(currentPage);
  }

 
  if (currentPage == 0 && (now - lastTick >= 500)) {
    lastTick = now;
    showColon = !showColon;
    drawPage(0);
  }
}
