#ifndef BMP280_MONITOR_H
#define BMP280_MONITOR_H

#include <Adafruit_BMP280.h>
#include "common.h"
#include <IoTesp8266Framework.h> ///< Only HTTPServerManager/HTTPServerManager.h, Logger/Logger.h and Sensor/Sensor.h are used 
#include <ArduinoJson.h>
#include <vector>
#include <Wire.h>


#if !defined(SDA_PIN)
  #define SDA_PIN 4  ///< Default SDA pin for I2C communication.
#endif
#if !defined(SCL_PIN)
  #define SCL_PIN 5  ///< Default SCL pin for I2C communication.
#endif

/**
 * @struct bmp280Metrics
 * @brief Structure to hold BMP 280 sensor metrics such as temperature and humidity.
 */
struct bmp280Metrics {
    String time;        ///< Time of the measurement  (format: YYYY-mm-dd HH:ii:ss).
    float temperature;  ///< Temperature in degrees Celsius.
    float pressure;     ///<  Barometric pressure in Pascal

    
    void toJson(JsonDocument& doc) const {
        doc["time"] = time;
        if(isValid()){
          doc["temperature"] = temperature;
          doc["pressure"] = pressure;
        }
    }
    bool isValid() const {
        return !isnan(temperature);
    }
};

/**
 * @class BMP280Monitor
 * @brief Class to monitor temperature and humidity using the BMP 280 sensor.
 * 
 * This class provides methods to interact with sensor BMP 280. It supports periodic 
 * reading data from the sensor, thus monitoring it, as well as handling HTTP API 
 * calls for retriving last data read amd setting the periodicity of readings. The
 * later is done by registering paths `/api/getLastMetricsBMP280`, 
 * `/api/getPeriodicityBMP280` and `/api/setPeriodicityBMP280`,respectfully. 
 */
class BMP280Monitor : public Sensor<bmp280Metrics> {
public:
    /**
     * @brief Constructor for BMP280Monitor.
     * @param serverManager Reference to the HTTPServerManager instance.
     * @param logger Pointer to the Logger instance.
     */
    BMP280Monitor(HTTPServerManager& serverManager, Logger* logger);

    /**
     * @brief Initializes the BMP 280 sensor.
     */
    void begin() override;
    
    /**
     * @brief Reads the current metrics from the BMP 280 sensor.
     * @return The read metrics.
     */
    bmp280Metrics read() override;

    /**
     * @brief Logs the metrics to the logger.
     * @param metric The metrics to log.
     */
    void logMetrics(const bmp280Metrics& metric)  override;

    
private:
    Adafruit_BMP280 _BMP280; ///< BMP280 sensor instance.
};

#endif