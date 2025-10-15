#ifndef ADS1115_MONITOR_H
#define ADS1115_MONITOR_H

#include <Adafruit_ADS1X15.h>
#include "common.h"
#include <IoTesp8266Framework.h> ///< Only HTTPServerManager/HTTPServerManager.h, Logger/Logger.h and Sensor/Sensor.h are used 
#include <ArduinoJson.h>
#include <vector>


#if !defined(SDA_PIN)
  #define SDA_PIN 4  ///< Default SDA pin for I2C communication.
#endif
#if !defined(SCL_PIN)
  #define SCL_PIN 5  ///< Default SCL pin for I2C communication.
#endif


/**
 * @struct adsMetrics
 * @brief Structure to hold analog metrics, that are: battery voltage, 
 *        solar panel voltage, LDR, UV
 */
struct adsMetrics {
    String time;          ///< Time of the measurement (format: YYYY-mm-dd HH:ii:ss).
    int16_t adc0, adc1, adc2, adc3;
    float volts0, volts1, volts2, volts3;

    void toJson(JsonDocument& doc) const {
        doc["time"]       = time;
        if(isValid()){
          doc["adc0"] = adc0;
          doc["adc1"] = adc1;
          doc["adc2"] = adc2;
          doc["adc3"] = adc3;
          doc["volts0"] = volts0;
          doc["volts1"] = volts1;
          doc["volts2"] = volts2;
          doc["volts3"] = volts3;
        }
    }
    bool isValid() const {
        return (adc0>0);
    }
};

/**
 * @class ADS1115Monitor
 * @brief Class to monitor analog sensors via ADS1115 IC.
 */
class ADS1115Monitor : public Sensor<adsMetrics>{
public:
    /**
     * @brief Constructor for ADS1115Monitor.
     * @param serverManager Reference to the HTTPServerManager instance.
     * @param logger Pointer to the Logger instance.
     */
    ADS1115Monitor(HTTPServerManager& serverManager, Logger* logger);

    /**
     * @brief Initializes the ADS1115Monitor
     */
    void begin(uint8_t address = 0x48);

    /**
     * @brief Detect if the ADS1115 is present.
     */
    bool isADSConnected();

    /**
     * @brief Reads the current metrics from the ADS1115 sensor.
     * @return The read metrics.
     */
    adsMetrics read() override;

    /**
     * @brief Checks if the metrics are valid.
     * @param metric The metrics to check.
     * @return True if the metrics are valid, false otherwise.
     */
    bool checkMetrics(const adsMetrics& metric) override;

    /**
     * @brief Logs the metrics to the logger.
     * @param metric The metrics to log.
     */
    void logMetrics(const adsMetrics& metric)  override;

    
private:
    Adafruit_ADS1115 _ads;  ///< Use this for the 16-bit version (1 bit = 0.1875mV).
    uint8_t _address = ADS1X15_ADDRESS; ///< 0x48 = 1001 000 (ADDR = GND)

};

#endif