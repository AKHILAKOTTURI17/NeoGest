#include <WiFi.h>  // Include the WiFi library for ESP32

// WiFi credentials
const char* ssid = "NEOGEST";  
const char* password = "12345678";  

// Server and pin definitions
WiFiServer server(80);
#define LIGHT_RELAY_PIN 13  // Relay pin for light
#define FAN_RELAY_PIN 14    // Relay pin for fan
bool lightState = false;  // Track light state
bool fanState = false;    // Track fan state

void setup() {
    Serial.begin(115200);

    // Initialize relay pins
    pinMode(LIGHT_RELAY_PIN, OUTPUT);
    pinMode(FAN_RELAY_PIN, OUTPUT);
    digitalWrite(LIGHT_RELAY_PIN, HIGH); // Light OFF (active low relay)
    digitalWrite(FAN_RELAY_PIN, HIGH);   // Fan OFF (active low relay)

    // Set up ESP32 as an Access Point with improved error handling
    Serial.println("Setting up Access Point...");
    if(!WiFi.softAP(ssid, password)) {
        Serial.println("Failed to initialize Access Point!");
        delay(1000);
        ESP.restart();  // Restart ESP32 if AP setup fails
    }
    
    Serial.print("ESP32 IP Address: ");
    Serial.println(WiFi.softAPIP());  // Should print 192.168.4.1
    Serial.print("SSID: ");
    Serial.println(ssid);

    server.begin();
    Serial.println("HTTP server started");
}

void loop() {
    WiFiClient client = server.accept();  // Use accept() for better client handling
    if (!client) {
        delay(10);  // Prevent tight loop
        return;
    }

    Serial.println("Client connected");

    // Wait for client data with timeout
    unsigned long timeout = millis() + 3000;
    while (client.connected() && !client.available()) {
        if (millis() > timeout) {
            Serial.println("Client timeout");
            client.stop();
            return;
        }
        delay(1);
    }

    // Read the first line of the request
    String request = client.readStringUntil('\r');
    Serial.println("Request: " + request);
    client.flush();

    // Add CORS headers to all responses
    client.println("HTTP/1.1 200 OK");
    client.println("Access-Control-Allow-Origin: *");
    client.println("Access-Control-Allow-Methods: GET, POST, OPTIONS");
    client.println("Access-Control-Allow-Headers: Content-Type");

    // Handle OPTIONS request (CORS preflight)
    if (request.indexOf("OPTIONS") != -1) {
        client.println("Content-Type: text/plain");
        client.println("Connection: close");
        client.println();
        client.stop();
        return;
    }

    // Handle status endpoint
    if (request.indexOf("GET /status") != -1) {
        String response = "{\"connected\":true}";
        sendJsonResponse(client, response);
    }
    // Handle health check
    else if (request.indexOf("GET /health") != -1) {
        String response = "{\"status\":\"success\",\"devices\":{\"light\":" + String(lightState ? "true" : "false") + ",\"fan\":" + String(fanState ? "true" : "false") + "}}";
        sendJsonResponse(client, response);
    }
    // Handle commands (active low relay logic)
    else if (request.indexOf("GET /command/light_on") != -1) {
        digitalWrite(LIGHT_RELAY_PIN, LOW);  // ON
        lightState = true;
        sendCommandResponse(client);
    } 
    else if (request.indexOf("GET /command/light_off") != -1) {
        digitalWrite(LIGHT_RELAY_PIN, HIGH); // OFF
        lightState = false;
        sendCommandResponse(client);
    }
    else if (request.indexOf("GET /command/fan_on") != -1) {
        digitalWrite(FAN_RELAY_PIN, LOW);    // ON
        fanState = true;
        sendCommandResponse(client);
    } 
    else if (request.indexOf("GET /command/fan_off") != -1) {
        digitalWrite(FAN_RELAY_PIN, HIGH);   // OFF
        fanState = false;
        sendCommandResponse(client);
    }
    // Serve HTML for root
    else if (request.indexOf("GET / ") != -1) {
        sendHtmlResponse(client);
    }
    // Add 404 handler for unknown routes
    else {
        // Send 404 response
        client.println("HTTP/1.1 404 Not Found");
        client.println("Content-Type: application/json");
        client.println("Connection: close");
        client.println();
        client.println("{\"error\":\"Not Found\",\"message\":\"The requested resource was not found\"}");
    }

    client.stop();
    Serial.println("Client disconnected");
}

// Send JSON response for commands and health
void sendJsonResponse(WiFiClient& client, String response) {
    // Headers are already sent in the main loop
    client.println("Content-Type: application/json");
    client.println("Connection: close");
    client.println();
    client.println(response);
}

// Send JSON response for command endpoints
void sendCommandResponse(WiFiClient& client) {
    String response = "{\"status\":\"success\",\"devices\":{\"light\":" + String(lightState ? "true" : "false") + ",\"fan\":" + String(fanState ? "true" : "false") + "}}";
    sendJsonResponse(client, response);
}

// Send HTML response for manual control
void sendHtmlResponse(WiFiClient& client) {
    // Headers are already sent in the main loop
    client.println("Content-Type: text/html");
    client.println("Connection: close");
    client.println();

    // HTML with Tailwind CSS
    client.println("<!DOCTYPE html><html lang='en'>");
    client.println("<head><meta charset='UTF-8'>");
    client.println("<meta name='viewport' content='width=device-width, initial-scale=1.0'>");
    client.println("<title>NeoGest Control Panel</title>");
    client.println("<script src='https://cdn.tailwindcss.com'></script>");
    client.println("<link rel='stylesheet' href='https://cdnjs.cloudflare.com/ajax/libs/font-awesome/6.4.2/css/all.min.css'>");
    client.println("</head>");
    
    client.println("<body class='bg-gradient-to-br from-indigo-900 to-blue-700 min-h-screen'>");
    
    // Navigation Bar
    client.println("<nav class='bg-white/10 backdrop-blur-md border-b border-white/20 fixed w-full top-0 z-50'>");
    client.println("<div class='max-w-7xl mx-auto px-4 sm:px-6 lg:px-8'>");
    client.println("<div class='flex justify-between h-16'>");
    client.println("<div class='flex items-center'>");
    client.println("<span class='text-white text-xl font-bold'>NeoGest Control Panel</span>");
    client.println("</div>");
    client.println("<div class='flex items-center space-x-4'>");
    client.println("<span class='text-green-400 text-sm'><i class='fas fa-wifi mr-2'></i>Connected</span>");
    client.println("</div>");
    client.println("</div>");
    client.println("</div>");
    client.println("</nav>");

    // Main Content
    client.println("<div class='pt-20 pb-8 px-4 sm:px-6 lg:px-8'>");
    client.println("<div class='max-w-3xl mx-auto'>");
    
    // Status Card
    client.println("<div class='bg-white/10 backdrop-blur-md rounded-xl p-6 mb-6 border border-white/20'>");
    client.println("<h2 class='text-xl font-semibold text-white mb-4'>System Status</h2>");
    client.println("<div class='grid grid-cols-2 gap-4'>");
    client.println("<div class='bg-white/5 rounded-lg p-4 border border-white/10'>");
    client.println("<p class='text-white/60 text-sm'>IP Address</p>");
    client.println("<p class='text-white font-medium'>192.168.4.1</p>");
    client.println("</div>");
    client.println("<div class='bg-white/5 rounded-lg p-4 border border-white/10'>");
    client.println("<p class='text-white/60 text-sm'>Network Name</p>");
    client.println("<p class='text-white font-medium'>NEOGEST</p>");
    client.println("</div>");
    client.println("</div>");
    client.println("</div>");

    // Controls Card
    client.println("<div class='bg-white/10 backdrop-blur-md rounded-xl p-6 border border-white/20'>");
    client.println("<h2 class='text-xl font-semibold text-white mb-6'>Device Controls</h2>");
    
    // Light Control
    client.println("<div class='mb-8'>");
    client.println("<div class='flex items-center justify-between mb-4'>");
    client.println("<div class='flex items-center'>");
    client.println("<i class='fas fa-lightbulb text-2xl text-yellow-400 mr-3'></i>");
    client.println("<div>");
    client.println("<h3 class='text-white font-medium'>Light Control</h3>");
    client.println("<p class='text-white/60 text-sm' id='lightStatus'>Status: " + String(lightState ? "ON" : "OFF") + "</p>");
    client.println("</div>");
    client.println("</div>");
    client.println("<button id='lightBtn' class='px-4 py-2 rounded-lg " + String(lightState ? "bg-green-500 hover:bg-green-600" : "bg-red-500 hover:bg-red-600") + " text-white font-medium transition-colors'>");
    client.println(String(lightState ? "Turn OFF" : "Turn ON"));
    client.println("</button>");
    client.println("</div>");
    
    // Fan Control
    client.println("<div class='mb-4'>");
    client.println("<div class='flex items-center justify-between'>");
    client.println("<div class='flex items-center'>");
    client.println("<i class='fas fa-fan text-2xl text-blue-400 mr-3'></i>");
    client.println("<div>");
    client.println("<h3 class='text-white font-medium'>Fan Control</h3>");
    client.println("<p class='text-white/60 text-sm' id='fanStatus'>Status: " + String(fanState ? "ON" : "OFF") + "</p>");
    client.println("</div>");
    client.println("</div>");
    client.println("<button id='fanBtn' class='px-4 py-2 rounded-lg " + String(fanState ? "bg-green-500 hover:bg-green-600" : "bg-red-500 hover:bg-red-600") + " text-white font-medium transition-colors'>");
    client.println(String(fanState ? "Turn OFF" : "Turn ON"));
    client.println("</button>");
    client.println("</div>");
    client.println("</div>");
    
    // Help Text
    client.println("<div class='mt-6 bg-white/5 rounded-lg p-4 border border-white/10'>");
    client.println("<p class='text-white/60 text-sm'><i class='fas fa-info-circle mr-2'></i>You can access this control panel anytime by visiting <span class='text-white font-medium'>http://192.168.4.1</span></p>");
    client.println("</div>");
    
    client.println("</div>");
    client.println("</div>");
    client.println("</div>");

    // JavaScript for device control
    client.println("<script>");
    client.println("let authenticated = false;");
    client.println("function toggleDevice(device, button, status) {");
    client.println("  if (!authenticated) {");
    client.println("    let pwd = prompt('Enter Password to Control Devices');");
    client.println("    if (pwd !== 'admin') {");
    client.println("      alert('Incorrect Password!');");
    client.println("      return;");
    client.println("    }");
    client.println("    authenticated = true;");
    client.println("  }");
    
    client.println("  const isCurrentlyOn = button.classList.contains('bg-green-500');");
    client.println("  const action = isCurrentlyOn ? 'off' : 'on';");
    client.println("  const statusText = document.getElementById(device + 'Status');");
    
    client.println("  fetch(`/command/${device}_${action}`)");
    client.println("    .then(response => response.json())");
    client.println("    .then(data => {");
    client.println("      const isOn = data.devices[device];");
    client.println("      button.textContent = isOn ? 'Turn OFF' : 'Turn ON';");
    client.println("      button.classList.remove('bg-green-500', 'bg-red-500', 'hover:bg-green-600', 'hover:bg-red-600');");
    client.println("      button.classList.add(isOn ? 'bg-green-500' : 'bg-red-500', isOn ? 'hover:bg-green-600' : 'hover:bg-red-600');");
    client.println("      statusText.textContent = 'Status: ' + (isOn ? 'ON' : 'OFF');");
    client.println("    })");
    client.println("    .catch(error => {");
    client.println("      console.error('Error:', error);");
    client.println("      alert('Failed to control device. Please try again.');");
    client.println("    });");
    client.println("}");
    
    client.println("document.getElementById('lightBtn').onclick = () => toggleDevice('light', document.getElementById('lightBtn'));");
    client.println("document.getElementById('fanBtn').onclick = () => toggleDevice('fan', document.getElementById('fanBtn'));");
    client.println("</script>");

    client.println("</body></html>");
}

// Add WiFi connection status check
bool isWiFiActive() {
    return WiFi.softAPgetStationNum() > 0;
} 