#include "ADS1115Monitor.h"
#include <ESP8266WiFi.h>
#include <ESP8266HTTPClient.h>

ADS1115Monitor::ADS1115Monitor(HTTPServerManager& serverManager, Logger* logger) 
        : Sensor<adsMetrics>("ADS1115", serverManager, logger)
        {}

void ADS1115Monitor::begin(uint8_t address) {
    _address = address;
    if (!_ads.begin(_address)) {
        if (_logger != nullptr) {
            _logger->logf("Failed to initialize ADS.\n");
        }      
    }
    Sensor::begin(); // call parent to register endpoints
    this->_lastTime = -1000000;
}

bool ADS1115Monitor::isADSConnected() {
  Wire.beginTransmission(_address);
  return (Wire.endTransmission() == 0);  // 0 = success (ACK received)
}

const int NUM_READINGS = 5;
const unsigned long READ_DELAY_MS = 20;

adsMetrics ADS1115Monitor::read(){
    adsMetrics toret;

    int32_t adc0Sum=0, adc1Sum=0, adc2Sum=0, adc3Sum=0;
    float volts0Sum=0, volts1Sum=0, volts2Sum=0, volts3Sum=0;
    int validCount = 0;
    
    for (int i = 0; i < NUM_READINGS; i++) {
      int16_t adc0, adc1, adc2, adc3;
      float volts0, volts1, volts2, volts3;

      if (isADSConnected()) { 
        adc0 = _ads.readADC_SingleEnded(0);
        adc1 = _ads.readADC_SingleEnded(1);
        adc2 = _ads.readADC_SingleEnded(2);
        adc3 = _ads.readADC_SingleEnded(3);

        volts0 = _ads.computeVolts(adc0);
        volts1 = _ads.computeVolts(adc1);
        volts2 = _ads.computeVolts(adc2);
        volts3 = _ads.computeVolts(adc3);

        adc0Sum += adc0;
        adc1Sum += adc1;
        adc2Sum += adc2;
        adc3Sum += adc3;
        volts0Sum += volts0;
        volts1Sum += volts1;
        volts2Sum += volts2;
        volts3Sum += volts3;
        validCount++;
      }
      delay(READ_DELAY_MS);
    }
    
    if(validCount>0){
      toret.adc0 = adc0Sum / validCount;;
      toret.adc1 = adc1Sum / validCount;;
      toret.adc2 = adc2Sum / validCount;;
      toret.adc3 = adc3Sum / validCount;;
      toret.volts0 = volts0Sum / validCount;
      toret.volts1 = volts1Sum / validCount;
      toret.volts2 = volts2Sum / validCount;
      toret.volts3 = volts3Sum / validCount;
    }
    else {
      if (isADSConnected()) {    
        toret.adc0 = _ads.readADC_SingleEnded(0);
        toret.adc1 = _ads.readADC_SingleEnded(1);
        toret.adc2 = _ads.readADC_SingleEnded(2);
        toret.adc3 = _ads.readADC_SingleEnded(3);

        toret.volts0 = _ads.computeVolts(toret.adc0);
        toret.volts1 = _ads.computeVolts(toret.adc1);
        toret.volts2 = _ads.computeVolts(toret.adc2);
        toret.volts3 = _ads.computeVolts(toret.adc3);
      }
      else {
        if (_logger != nullptr) _logger->log("ADS1115Monitor::read() ADS1115 not detected!\n");
        toret.adc0 = toret.adc1 = toret.adc2 = toret.adc3 = 0;
        toret.volts0 = toret.volts1 = toret.volts2 = toret.volts3 = NAN;

        if (!_ads.begin(_address)) {
          if (_logger != nullptr)  _logger->logf("Failed to initialize ADS from read.\n");
        }
      }
    }

    toret.time = Logger::timeToString();

    return toret;
}

bool ADS1115Monitor::checkMetrics(const adsMetrics& metrics){
    return metrics.isValid();
}

void ADS1115Monitor::logMetrics(const adsMetrics& metrics){
    if(checkMetrics(metrics) && _logger != nullptr){
        _logger->log("Sensor: "+_sensorName+". Time: "+  metrics.time+"\n");
        _logger->log("\tADC0: "+ String(metrics.adc0)+" — Volts0: "+String(metrics.volts0, 2)+" V\n");
        _logger->log("\tADC1: "+ String(metrics.adc1)+" — Volts1: "+String(metrics.volts1, 2)+" V\n");
        _logger->log("\tADC2: "+ String(metrics.adc2)+" — Volts2: "+String(metrics.volts2, 2)+" V\n");
        _logger->log("\tADC3: "+ String(metrics.adc3)+" — Volts3: "+String(metrics.volts3, 2)+" V\n");
    }
}

