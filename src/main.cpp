#include <WiFi.h>
#include <HTTPClient.h>
#include <ArduinoJson.h>
#include <Adafruit_GFX.h>
#include <Adafruit_SSD1306.h>

// ====== CONFIG ======
#define SCREEN_WIDTH 128
#define SCREEN_HEIGHT 64
#define OLED_RESET -1

Adafruit_SSD1306 display(SCREEN_WIDTH, SCREEN_HEIGHT, &Wire, OLED_RESET);

const char* ssid = "Galaxzaa";
const char* password = "noeyknn17";

const char* currentPriceAPI = "https://api.coingecko.com/api/v3/simple/price?ids=bitcoin&vs_currencies=usd";
const char* historyAPI = "https://api.coingecko.com/api/v3/coins/bitcoin/market_chart?vs_currency=usd&days=2";

// ====== PRICE HISTORY ======
#define MAX_PRICES 300
float historicalPrices[MAX_PRICES];
int historicalPricesCount = 0;

// ====== DATA VARS ======
float currentPrice = 0.0;
float ema12 = 0.0;
float ema26 = 0.0;

// ====== TIMERS ======
unsigned long lastFetchTime = 0;
const unsigned long FETCH_INTERVAL = 60000;      // 1 minute

// ====== FUNCTION DECLARATIONS ======
void fetchData();
float calculateEMA(float prices[], int length, int period);
const char* getTrendDirection(float emaShort, float emaLong);
void printCenter(const char* text, int y);

// ====== PRINT CENTER ======
void printCenter(const char* text, int y) {
  int16_t x1, y1;
  uint16_t w, h;
  display.getTextBounds(text, 0, y, &x1, &y1, &w, &h);
  display.setCursor((SCREEN_WIDTH - w) / 2, y);
  display.setTextSize(1);
  display.setTextColor(SSD1306_WHITE);
  display.println(text);
}


// ====== SETUP ======
void setup() {
  Serial.begin(115200);

  Wire.begin(22, 21);

  if (!display.begin(SSD1306_SWITCHCAPVCC, 0x3C)) {
    Serial.println("SSD1306 allocation failed");
    for (;;);
  }

  display.clearDisplay();
  display.setTextSize(1);
  display.setTextColor(SSD1306_WHITE);
  display.setCursor(0, 20);
  display.println("Connecting WiFi...");
  display.display();

  WiFi.begin(ssid, password);
  int retry = 0;
  while (WiFi.status() != WL_CONNECTED && retry < 20) {
    delay(500);
    retry++;
    Serial.print(".");
  }
  Serial.println();

  display.clearDisplay();
  if (WiFi.status() == WL_CONNECTED) {
    display.setCursor(0, 20);
    display.println("WiFi Connected");
  } else {
    display.setCursor(0, 20);
    display.println("WiFi Failed");
  }
  display.display();
  delay(1000);

  if (WiFi.status() == WL_CONNECTED) {
    fetchData(); // Fetch data for the first time after connecting
  }
}

// ====== LOOP ======
void loop() {
  if (WiFi.status() == WL_CONNECTED) {
    unsigned long now = millis();

    if (now - lastFetchTime >= FETCH_INTERVAL) {
      lastFetchTime = now;
      fetchData();

      // เคลียร์จอ OLED
      display.clearDisplay();

      // ตรวจว่ามีข้อมูลพอคำนวณ EMA
      if (currentPrice > 0 && historicalPricesCount >= 26) {
        char priceStr[20];
        snprintf(priceStr, sizeof(priceStr), "$%.2f", currentPrice);

        const char* trend = getTrendDirection(ema12, ema26);

        // แสดงบน OLED
        printCenter(priceStr, 10);
        printCenter(trend, 40);
        display.display();

        // แสดงบน Serial Monitor
        Serial.print("Price: ");
        Serial.print(priceStr);
        Serial.print("  |  Trend: ");
        Serial.println(trend);

      } else {
        printCenter("Fetching data...", 20);
        display.display();

        Serial.println("Fetching data...");
      }
    }
  } else {
    Serial.println("WiFi disconnected, reconnecting...");
    WiFi.reconnect();
    delay(2000);
  }
}


// ====== FETCH DATA (รวม 2 ฟังก์ชัน) ======
void fetchData() {
    // Fetch current price
    HTTPClient httpCurrent;
    httpCurrent.begin(currentPriceAPI);
    int httpCodeCurrent = httpCurrent.GET();
    if (httpCodeCurrent == HTTP_CODE_OK) {
        String payload = httpCurrent.getString();
        StaticJsonDocument<256> doc;
        DeserializationError error = deserializeJson(doc, payload);
        if (!error && doc.containsKey("bitcoin") && doc["bitcoin"].containsKey("usd")) {
            currentPrice = doc["bitcoin"]["usd"];
            Serial.printf("Current BTC Price: $%.2f\n", currentPrice);
        } else {
            Serial.println("Current price JSON error");
        }
    } else {
        Serial.printf("Current price HTTP error: %d\n", httpCodeCurrent);
    }
    httpCurrent.end();

    delay(1000); // Small delay to prevent hitting API rate limit

    // Fetch historical data
    HTTPClient httpHistory;
    httpHistory.begin(historyAPI);
    int httpCodeHistory = httpHistory.GET();
    if (httpCodeHistory == HTTP_CODE_OK) {
        String payload = httpHistory.getString();
        DynamicJsonDocument doc(8192);
        DeserializationError error = deserializeJson(doc, payload);
        if (!error && doc.containsKey("prices")) {
            JsonArray prices = doc["prices"];
            historicalPricesCount = 0;
            for (JsonArray pricePoint : prices) {
                if (historicalPricesCount < MAX_PRICES) {
                    historicalPrices[historicalPricesCount++] = pricePoint[1];
                }
            }
            if (historicalPricesCount >= 26) {
                ema12 = calculateEMA(historicalPrices, historicalPricesCount, 12);
                ema26 = calculateEMA(historicalPrices, historicalPricesCount, 26);
            }
            Serial.printf("Fetched %d historical prices.\n", historicalPricesCount);
        } else {
            Serial.println("Historical Data JSON Error");
        }
    } else {
        Serial.printf("Historical HTTP error: %d\n", httpCodeHistory);
    }
    httpHistory.end();
}


// ====== CALCULATE EMA ======
float calculateEMA(float prices[], int length, int period) {
  if (length < period) {
    return 0.0;
  }

  float k = 2.0 / (period + 1.0);
  float ema = prices[length - period]; // Use first value of the period as initial EMA

  for (int i = length - period + 1; i < length; i++) {
    ema = (prices[i] * k) + (ema * (1.0 - k));
  }

  return ema;
}

// ====== GET TREND DIRECTION ======
const char* getTrendDirection(float emaShort, float emaLong) {
  if (emaShort > emaLong) return "UPTREND";
  else if (emaShort < emaLong) return "DOWNTREND";
  else return "SIDEWAYS";
}