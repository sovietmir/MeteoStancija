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
}

bool ADS1115Monitor::isADSConnected() {
  Wire.beginTransmission(_address);
  return (Wire.endTransmission() == 0);  // 0 = success (ACK received)
}

adsMetrics ADS1115Monitor::read(){
    adsMetrics toret;
    toret.time = Logger::timeToString();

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
    }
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

