#ifndef INFORMER_H
#define INFORMER_H

#include "common.h"
#include <IoTesp8266Framework.h> ///< Only HTTPServerManager/HTTPServerManager.h, Logger/Logger.h and Sensor/Sensor.h are used 
#include <ArduinoJson.h>
#include <vector>
#include <ESP8266WiFi.h>
#include <ESP8266HTTPClient.h>


/**
 * @class Informer
 * @brief This class implements the following two use cases (UC): The first UC 
 * is to register meteo station in the setiings.inform_host. The second UC is to 
 * send data to the inform host.
 */
template <typename T>
class Informer: public Sensor<T> {
public:
    /**
     * @brief Constructor for Informer.
     * @param serverManager Reference to the HTTPServerManager instance.
     * @param logger Pointer to the Logger instance.
     */
    Informer(HTTPServerManager& serverManager, Logger* logger) : 
        Sensor<T>("", serverManager, logger)
        {};

    /**
     * @brief Initializes the Informer with the given URL and device name.
     * @param URL The URL to send metrics to.
     * @param deviceName The name of the device that will be associated with the sent metrics.
     */
    void begin(String URL, String deviceName, int periodicity=10000);

    /**
     * @brief Main loop tto read and report metrics periodically.
     */
     void loop(T& metrics);


    // Implement read() to satisfy pure virtual
    T read() override {
        return this->_lastMetrics; 
    }

    /**
     * @brief Sends data to the host via an HTTP GET request.
     * @param data The data to send, serialized into a string
     * @return True if the request was successful, false otherwise.
     */
    bool makeHTTPGETRequest(T& metrics);

    bool checkFlag(); 

private:
    String _URL = "";  ///< URL to send metrics to.
    String _deviceName="";
    //const char* _URL=""; ///< URL to send metrics to.
    //const char* _deviceName=""; ///< Name of the device that will be associated with the sent metrics.

    
    /**
     * @brief URL encodes the given string.
     * @param str The string to encode.
     * @return The encoded string.
     */
    String urlencode(const String& str);
};





template <typename T>
void Informer<T>::begin(String URL, String deviceName, int periodicity) {
    _URL = URL;
    _deviceName = deviceName;
    this->_periodicity = periodicity;
    this->_lastTime = -1000000;
    //this->setPeriodicity(periodicity);
    if (this->_logger != nullptr) {
       this->_logger->log("Informer.begin() URL: "+_URL+"\n");
       this->_logger->log("Informer.begin() deviceName: "+_deviceName+"\n");
    }
    Sensor<T>::begin(); // call parent to register endpoints
}


template <typename T>
void Informer<T>::loop(T& metrics) {
    long currentTime = millis();
    if (currentTime - this->_lastTime > this->_periodicity && metrics.isValid()) {
        this->_lastTime = currentTime;
        this->_lastMetrics = metrics;        
        if(!makeHTTPGETRequest(this->_lastMetrics)){
        
        }
        this->reportMetrics(this->_lastMetrics);
        this->broadcastMetrics(this->_lastMetrics);
    }
}


template <typename T>
String Informer<T>::urlencode(const String& str) {
    String encoded = "";
    char c;
    for (size_t i = 0; i < str.length(); i++) {
        c = str.charAt(i);
        if (isalnum(c) || c == '-' || c == '_' || c == '.' || c == '~') {
            encoded += c;  // Keep alphanumeric and some other characters unencoded
        } else {
            //encoded += "%" + String(c, HEX);  // Encode other characters as hex
            char buf[4];
            sprintf(buf, "%%%02X", c); // always 2-digit uppercase hex
            encoded += buf;
        }
    }
    return encoded;
}


template <typename T>
bool Informer<T>::makeHTTPGETRequest(T& metrics) {
    if (_URL=="") {
        return false;
    }
    bool toret = true;
    WiFiClient client;
    HTTPClient http;

    String data = this->serializeMetrics(metrics);    // Serialize structure to JSON
    String encodedData =this->urlencode(data); // URL encode the JSON string

    String URL = _URL + "/observation/set?action=observation&data="+encodedData+"&ip="+WiFi.localIP().toString();

    //if (_logger != nullptr) _logger->logf("Request URL: %s\n", URL.c_str());
    http.begin(client, URL); // Initialize HTTP client
    int httpCode = http.GET(); // Send HTTP GET request

    if (httpCode > 0) { // Check the returning code
        String payload = http.getString(); // Get response payload
        if (this->_logger != nullptr){
            this->_logger->logf("HTTP GET request response code: %d\n", httpCode);
            this->_logger->log("Response: ");
            this->_logger->log(payload+"\n");
        }
    } else {
        if (this->_logger != nullptr) this->_logger->logf("GET request failed, error: %s\n", http.errorToString(httpCode).c_str());
        toret = false;
    }

    http.end(); // Free resources
    return toret;
}


template <typename T>
bool Informer<T>::checkFlag() {
    bool toret = false;
    if (_URL=="") {
        return toret;
    }    
    WiFiClient client;
    HTTPClient http;

    String URL = _URL + "/flag/get?flag=mark";

    //if (_logger != nullptr) _logger->logf("Request URL: %s\n", URL.c_str());
    http.begin(client, URL); // Initialize HTTP client
    int httpCode = http.GET(); // Send HTTP GET request

    if (httpCode > 0) { // Check the returning code
        String payload = http.getString(); // Get response payload
        if (this->_logger != nullptr){
            this->_logger->logf("HTTP GET request response code: %d\n", httpCode);
            this->_logger->log("Response: ");
            this->_logger->log(payload+"\n");
        }
        if(payload=="true") {
          toret=true;
        }
    } else {
        if (this->_logger != nullptr) this->_logger->logf("GET request failed, error: %s\n", http.errorToString(httpCode).c_str());
        toret = false;
    }

    http.end(); // Free resources
    return toret;
}



#endif