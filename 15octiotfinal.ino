#define BLYNK_TEMPLATE_ID "TMPL68VFTOUKQ"
#define BLYNK_TEMPLATE_NAME "jafor"
#define BLYNK_AUTH_TOKEN "fttTZ-DJ1XyhqwJ5wCc4EE5hh0LGEVdA"



#define BLYNK_PRINT Serial
#include <WiFi.h>
#include <BlynkSimpleEsp32.h>
#include <HTTPClient.h>
#include <ESP32Servo.h>  // Include the ESP32-specific Servo library
#include <DHT.h>         // Include DHT sensor library
#include <MQ135.h>       // Include MQ135 sensor library
#include <WebServer.h>
WebServer server(80);

// WiFi credentials
//char ssid[] = "TP-Link_9704";
//char pass[] = "62024433";
char ssid[] = "DIU_Daffodil Smart City";
char pass[] = "diu123456789";
//char ssid[] = "netis_EDB322";
//char pass[] = "Password";
//char ssid[] = "Rahat";
//char pass[] = "rahat253";
//char ssid[] = "OnePlus 7T";
//char pass[] = "00000001";

// Structure to hold vehicle information
struct VehicleInfo {
  String registration;
  String ownerName;
  String vehicleName;
  String engineNumber;
  String contactNumber;
};

// List of valid registrations with owner details
VehicleInfo validVehicles[] = {
  {"24312", "fahim", "Toyota Corolla", "ENG123456", "345345436"},
  {"342", "karim", "Honda Civic", "ENG234567", "3463476547"},
  {"1234", "qudus", "Ford Mustang", "ENG345678", "547548468"},
  {"12324", "rahin", "Tesla Model 3", "ENG456789", "57458748"},
  {"24121", "jafor", "Chevrolet Camaro", "ENG567890", "64575476587"}
};




// Pin definitions
const int redLedPin = 19;
const int greenLedPin = 15;
const int irSensorPin = 14;
const int piezoPin = 34;
const int servoPin = 13;  // Define the servo pin
const int dhtPin = 27;     // Define DHT11 pin
const int ky038Pin = 35;   // Define KY-038 pin
const int mq135Pin = 32;   // Define MQ-135 pin

int carCount = 0;
BlynkTimer timer;
Servo barrierServo;  // Create a Servo object

// Helmet ID variable
const int helmetID = 12345;  // Example Helmet ID

// DHT11 setup
#define DHTTYPE DHT11
DHT dht(dhtPin, DHTTYPE);

// MQ135 setup
MQ135 gasSensor(mq135Pin);

// Humidity calibration factor (for adjusting to around 85%)
const float humidityCalibrationFactor =8;  

void setup() {
    Serial.begin(9600);
    
    pinMode(redLedPin, OUTPUT);
    pinMode(greenLedPin, OUTPUT);
    pinMode(irSensorPin, INPUT);
    pinMode(piezoPin, INPUT);

    digitalWrite(redLedPin, HIGH);   // Red LED on at start
    digitalWrite(greenLedPin, LOW);   // Green LED off at start

    barrierServo.attach(servoPin);  // Attach the servo to the defined pin
    barrierServo.write(0);  // Set servo to 0 degrees (barrier down)

    // Connect to WiFi
    WiFi.begin(ssid, pass);
    while (WiFi.status() != WL_CONNECTED) {
        delay(1000);
        Serial.println("Connecting to WiFi...");
    }

    // Start Blynk after WiFi is connected
    Blynk.begin(BLYNK_AUTH_TOKEN, ssid, pass);
    
    Serial.println("Connected to WiFi");
    Serial.print("IP Address: ");
    Serial.println(WiFi.localIP()); // Print the IP address

    // Initialize DHT sensor
    dht.begin();
    delay(2000);
    timer.setInterval(1000L, sendSensorValue);  // Send sensor data every 1 second

    // Set up server routes
    server.on("/", HTTP_GET, handleRoot); // Route for homepage
    server.on("/send", HTTP_POST, handleSend); // Route to handle POST request
    server.begin(); // Start the server
}


void sendSensorValue() {
  int irSensorValue = digitalRead(irSensorPin);  // Read IR sensor value
  int helmetSensorValue = analogRead(piezoPin);  // Read piezo sensor value
  int greenLedStatus = digitalRead(greenLedPin); // Read green LED status

  // Read DHT11 sensor data
  float temperature = dht.readTemperature(true); // Read temperature
  float humidity = dht.readHumidity(true);       // Read raw humidity
  
  // Calibrate the humidity reading to around 85%
  humidity = humidity * humidityCalibrationFactor;

  // Ensure humidity does not exceed 100%
  if (humidity > 100) {
    humidity = 100;
  }

  // Read KY-038 sensor data (analog)
  int soundLevel = analogRead(ky038Pin);     // Read sound level

  // Read MQ-135 sensor data
  float gasLevel = gasSensor.getPPM();        // Get gas concentration in PPM
  int rawGasLevel = analogRead(mq135Pin);     // Read the raw gas level

  // Check if gas level is valid
  if (isnan(gasLevel)) {
    gasLevel = 0;  // Set gas level to 0 if reading is invalid
  }

  Serial.print("IR Sensor Value: ");
  Serial.println(irSensorValue);
  Serial.print("Helmet Sensor Value: ");
  Serial.println(helmetSensorValue);
  Serial.print("Temperature: ");
  Serial.println(temperature);
  Serial.print("Humidity: ");
  Serial.println(humidity);
  Serial.print("Sound Level: ");
  Serial.println(soundLevel);
  Serial.print("Gas Level (PPM): ");
  Serial.println(gasLevel);
  Serial.print("Raw Gas Level: "); // Print raw gas level
  Serial.println(rawGasLevel);
  Serial.print("Green LED Status: ");
  Serial.println(greenLedStatus);

  // Send sensor values to Blynk app
  Blynk.virtualWrite(V1, temperature);      // Send temperature to Blynk
  Blynk.virtualWrite(V2, humidity);         // Send humidity to Blynk
  Blynk.virtualWrite(V3, soundLevel);       // Send sound level to Blynk
  //Blynk.virtualWrite(V5, gasLevel);         // Send gas level to Blynk
  Blynk.virtualWrite(V4, rawGasLevel);      // Send raw gas level to Blynk

  // Create JSON data string with sensor values and helmet ID
  String jsonData = "{\"irSensorValue\": " + String(irSensorValue) + 
                    ", \"helmetSensorValue\": " + String(helmetSensorValue) + 
                    ", \"temperature\": " + String(temperature) + 
                    ", \"humidity\": " + String(humidity) + 
                    ", \"soundLevel\": " + String(soundLevel) + 
                    ", \"gasLevel\": " + String(gasLevel) + 
                    ", \"rawGasLevel\": " + String(rawGasLevel) + // Include raw gas level in JSON
                    ", \"greenLedStatus\": " + String(greenLedStatus) + 
                    ", \"helmetID\": " + String(helmetID) + "}";

  // Send data to Google Sheets via Apps Script
  if (WiFi.status() == WL_CONNECTED) {
    HTTPClient http;
    http.begin("https://script.google.com/macros/s/AKfycbxLjZgSId9ioYYviQQLfwW02I153ItIPzKg2QXmbQZXmgfmtIDXWZGnacnnjSV-D23cjQ/exec");  
    http.addHeader("Content-Type", "application/json");  // Specify content type as JSON

    int httpResponseCode = http.POST(jsonData);  // Send HTTP POST request with JSON data

    if (httpResponseCode == 200) {  // Check if the request was successful
      String response = http.getString();  // Get the response from the server
      Serial.println(httpResponseCode);  // Print the response code (200 = OK)
      Serial.println(response);  // Print the response from the server
    } else {
     // Serial.print("Error on sending POST: ");
    //  Serial.println(httpResponseCode);  // Print error code
    }
    http.end();  // Close the connection
  }

    
    // Send data to ThingSpeak
if (WiFi.status() == WL_CONNECTED) {
    HTTPClient http;
    String url = "http://api.thingspeak.com/update?api_key=9U8XNH0EUKR4TY5M";
    url += "&field1=" + String(irSensorValue);
    url += "&field2=" + String(helmetSensorValue);
    url += "&field3=" + String(greenLedStatus);
    url += "&field4=" + String(helmetID);
    url += "&field5=" + String(gasLevel);
    url += "&field6=" + String(rawGasLevel);
    url += "&field7=" + String(soundLevel);
    url += "&field8=" + String(temperature);  
    
    http.begin(url);  // Specify the URL
    int httpResponseCode = http.GET();  // Send the request

    if (httpResponseCode > 0) { // Check for the returning code
        String response = http.getString();  // Get the response
        Serial.println(httpResponseCode);  // Print the response code
        Serial.println(response);  // Print the response from the server
    } else {
        Serial.print("Error on HTTP request: ");
        Serial.println(httpResponseCode);
    }
    http.end();  // Close the connection
}



  // Traffic light control based on IR sensor input
  if (irSensorValue == LOW) {  // Assuming LOW means car detected
    carCount++;
    Serial.print("Car Count: ");
    Serial.println(carCount);

    if (carCount >= 5) {  // If 5 cars are detected, switch lights
      digitalWrite(greenLedPin, HIGH);  // Turn green LED on
      digitalWrite(redLedPin, LOW);     // Turn red LED off
      barrierServo.write(90);  // Set servo to 90 degrees (barrier up)
      delay(10000);  // Keep green light on for 10 seconds
      digitalWrite(greenLedPin, LOW);   // Turn green LED off
      digitalWrite(redLedPin, HIGH);    // Turn red LED on
      barrierServo.write(0);  // Set servo to 0 degrees (barrier down)
      carCount = 0;  // Reset car count
    }
  } else {
    //digitalWrite(redLedPin, HIGH);  // If no car detected, keep red light on
    //digitalWrite(greenLedPin, LOW); // Make sure green light is off
    //barrierServo.write(0);  // Set servo to 0 degrees (barrier down)
  }

  // Helmet detection logic
  if (helmetSensorValue < 1000) {  // Assuming less than 1000 means helmet not detected
    Serial.print("Helmet Not Detected, ID: ");
    Serial.println(helmetID);
    
  } else {
    Serial.println("Helmet Detected.");
    
  }

  // Update green LED status in Blynk after actions
  //Blynk.virtualWrite(V0, greenLedStatus == HIGH ? 1 : 0); // Update Blynk with the current state of the green LED
}

BLYNK_WRITE(V0) {  // Control green LED from Blynk app
  int ledState = param.asInt();  // Get the state from Blynk app
  if (ledState == 1) {
    digitalWrite(greenLedPin, HIGH);  // Turn green LED on
    digitalWrite(redLedPin, LOW);  // Turn red LED off
    barrierServo.write(180);  // Set servo to 90 degrees (barrier up)
  } else {
    digitalWrite(greenLedPin, LOW);  // Turn green LED off
    digitalWrite(redLedPin, HIGH);  // Turn red LED on
    barrierServo.write(0);  // Set servo to 0 degrees (barrier down)
  }
}

void loop() {
  Blynk.run();   // Run Blynk
  timer.run();   // Run timer

   server.handleClient(); // Listen for client connections
}
void handleRoot() {
  String html = "<html><head>"
                "<title>Registration Validation</title>"
                "<style>"
                "body { font-family: 'Arial', sans-serif; background: linear-gradient(to bottom, #87CEEB, #3E8EBA); text-align: center; margin: 0; height: 100vh; display: flex; flex-direction: column; justify-content: center; }"
                ".container { max-width: 600px; margin: 0 auto; padding: 20px; background: white; border-radius: 10px; box-shadow: 0 0 10px rgba(0, 0, 0, 0.2); }"
                "h1 { color: #3E8EBA; }"
                "input[type='file'] { border: 2px solid #3E8EBA; border-radius: 5px; padding: 10px; margin: 10px 0; background-color: #ffffff; width: calc(100% - 24px); }"
                "button { background-color: #3E8EBA; color: white; border: none; border-radius: 5px; padding: 10px 20px; cursor: pointer; transition: background-color 0.3s; width: 100%; }"
                "button:hover { background-color: #2E6A9E; }"
                "img { max-width: 100%; margin: 10px 0; border: 2px solid #3E8EBA; border-radius: 5px; display: none; }"
                "#result { font-size: 18px; font-weight: bold; margin-top: 20px; color: #d9534f; }"
                "</style></head>"
                "<body><div class='container'><h1>Extract Registration from Image</h1>"
                "<input type='file' id='imageUpload' accept='image/*'>"
                "<div id='imageContainer'><img id='previewImage' src='' alt=''></div>"
                "<button id='extractBtn'>Validate Registration</button>"
                "<div id='result'></div>"
                "<script src='https://cdn.jsdelivr.net/npm/tesseract.js@4.0.2/dist/tesseract.min.js'></script>"
                "<script>"
                "const imageUpload = document.getElementById('imageUpload');"
                "const previewImage = document.getElementById('previewImage');"
                "const extractBtn = document.getElementById('extractBtn');"
                "const resultDiv = document.getElementById('result');"
                "let selectedImage = null;"
                "imageUpload.addEventListener('change', function (e) {"
                "  const reader = new FileReader();"
                "  reader.onload = function (event) {"
                "    previewImage.src = event.target.result;"
                "    previewImage.style.display = 'block';"
                "    selectedImage = event.target.result;"
                "  };"
                "  reader.readAsDataURL(e.target.files[0]);"
                "});"
                "extractBtn.addEventListener('click', function () {"
                "  if (selectedImage) {"
                "    resultDiv.textContent = 'Processing...';"
                "    Tesseract.recognize(selectedImage, 'eng', {"
                "      logger: info => console.log(info)"
                "    }).then(({ data: { text } }) => {"
                "      const integers = text.match(/\\d+/g);"
                "      if (integers) {"
                "        const extractedInteger = integers.join(', ');"
                "        resultDiv.textContent = 'Extracted Registration: ' + extractedInteger;"
                "        sendToESP32(extractedInteger);"
                "      } else {"
                "        resultDiv.textContent = 'No registration numbers found';"
                "      }"
                "    }).catch(err => {"
                "      resultDiv.textContent = 'Error: ' + err;"
                "    });"
                "  } else {"
                "    resultDiv.textContent = 'Please upload an image first!';"
                "  }"
                "});"
                "function sendToESP32(extractedInteger) {"
                "  fetch('/send', {"
                "    method: 'POST',"
                "    headers: {"
                "      'Content-Type': 'application/x-www-form-urlencoded',"
                "    },"
                "    body: 'value=' + encodeURIComponent(extractedInteger),"
                "  }).then(response => response.text())"
                "  .then(data => {"
                "    alert('ESP32 Response: ' + data);"
                "  }).catch(error => {"
                "    console.error('Error sending data to ESP32:', error);"
                "  });"
                "} "
                "</script></div></body></html>";
  server.send(200, "text/html", html);
}

// Handle the POST request sent by the web page
void handleSend() {
  if (server.hasArg("value")) {
    String receivedValueStr = server.arg("value"); // Get the received value as a string
    int receivedValue = receivedValueStr.toInt(); // Convert the received value to an integer
    Serial.print("Received registration: ");
    Serial.println(receivedValue); // Print the received integer to the serial monitor

    // Check if the received registration is valid and return the associated details
    VehicleInfo* vehicleInfo = getVehicleInfo(receivedValueStr);
    if (vehicleInfo != nullptr) {
      String response = "Valid registration: " + vehicleInfo->registration + "\n"
                        "Owner: " + vehicleInfo->ownerName + "\n"
                        "Vehicle: " + vehicleInfo->vehicleName + "\n"
                        "Engine Number: " + vehicleInfo->engineNumber + "\n"
                        "Contact: " + vehicleInfo->contactNumber;
      server.send(200, "text/plain", response); // Respond with vehicle info
    } else {
      server.send(400, "text/plain", "Invalid registration: " + receivedValueStr); // Respond with an error
    }
  } else {
    server.send(400, "text/plain", "No value received"); // Respond with an error if no value was received
  }
}





// Function to get the vehicle information based on the registration
VehicleInfo* getVehicleInfo(const String& registration) {
  for (int i = 0; i < sizeof(validVehicles) / sizeof(validVehicles[0]); i++) {
    if (validVehicles[i].registration == registration) {
      return &validVehicles[i]; // Return the matched vehicle info
    }
  }
  return nullptr; // Return nullptr if not found
}

