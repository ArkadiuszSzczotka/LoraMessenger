#include "webserver.h"

WebServerHandler* WebServerHandler::instance = nullptr;

WebServerHandler::WebServerHandler() : server(80), ws("/ws") {
  instance = this;
}

void WebServerHandler::onEvent(AsyncWebSocket *server, AsyncWebSocketClient *client,
                               AwsEventType type, void *arg, uint8_t *data, size_t len) {
  if (instance && type == WS_EVT_DATA) {
    instance->handleMessage(arg, data, len);
  }
}

void WebServerHandler::begin(LoRaHandler* lora, TimeUtil* time, Preferences* preferences) {
  loraHandler = lora;
  timeUtil = time;
  prefs = preferences;
  sleepMinutes = prefs->getUInt("sleep_min", 0);
  
  // Setup WebSocket
  ws.onEvent(onEvent);
  server.addHandler(&ws);
  
  // Serve main page with complete HTML
  server.on("/", [](AsyncWebServerRequest *request) {
    request->send(200, "text/html", R"rawliteral(
<!DOCTYPE html>
<html>
<head>
  <meta charset='UTF-8'>
  <meta name="viewport" content="width=device-width, initial-scale=1.0">
  <title>📡 LoRa Messenger</title>
  <style>
    * { box-sizing: border-box; margin: 0; padding: 0; }
    body { 
      font-family: -apple-system, BlinkMacSystemFont, 'Segoe UI', Roboto, sans-serif;
      background: linear-gradient(135deg, #667eea 0%, #764ba2 100%);
      min-height: 100vh;
      padding: 10px;
    }
    .container { 
      max-width: 800px; 
      margin: 0 auto; 
      background: rgba(255,255,255,0.95);
      border-radius: 15px;
      box-shadow: 0 8px 32px rgba(0,0,0,0.1);
      overflow: hidden;
    }
    .header {
      background: linear-gradient(45deg, #2196F3, #21CBF3);
      color: white;
      padding: 20px;
      text-align: center;
      position: relative;
    }
    .status {
      position: absolute;
      right: 20px;
      top: 50%;
      transform: translateY(-50%);
      font-size: 0.9em;
      text-align: right;
    }
    .status div { margin: 2px 0; }
    .chat-container {
      height: 400px;
      overflow-y: auto;
      padding: 20px;
      background: #f8f9fa;
    }
    .message {
      background: white;
      margin: 8px 0;
      padding: 12px 16px;
      border-radius: 12px;
      border-left: 4px solid #2196F3;
      box-shadow: 0 2px 8px rgba(0,0,0,0.05);
      word-wrap: break-word;
    }
    .message-time {
      font-size: 0.8em;
      color: #666;
      margin-bottom: 4px;
    }
    .input-area {
      padding: 20px;
      background: white;
      display: flex;
      gap: 10px;
    }
    #messageInput {
      flex: 1;
      padding: 12px 16px;
      border: 2px solid #e0e0e0;
      border-radius: 25px;
      font-size: 16px;
      outline: none;
      transition: border-color 0.3s;
    }
    #messageInput:focus { border-color: #2196F3; }
    .btn {
      padding: 12px 24px;
      border: none;
      border-radius: 25px;
      cursor: pointer;
      font-weight: 500;
      transition: all 0.3s;
      font-size: 14px;
    }
    .btn-primary {
      background: linear-gradient(45deg, #2196F3, #21CBF3);
      color: white;
    }
    .btn-primary:hover { transform: translateY(-2px); box-shadow: 0 4px 12px rgba(33,150,243,0.3); }
    .btn-secondary {
      background: #f0f0f0;
      color: #333;
    }
    .settings {
      padding: 20px;
      background: #f8f9fa;
      border-top: 1px solid #e0e0e0;
    }
    .settings-grid {
      display: grid;
      grid-template-columns: repeat(auto-fit, minmax(150px, 1fr));
      gap: 15px;
      margin-bottom: 15px;
    }
    .form-group {
      display: flex;
      flex-direction: column;
    }
    .form-group label {
      font-size: 0.9em;
      color: #666;
      margin-bottom: 5px;
    }
    .form-group input, .form-group select {
      padding: 8px 12px;
      border: 1px solid #ddd;
      border-radius: 6px;
      font-size: 14px;
    }
    .connection-status {
      display: inline-block;
      width: 8px;
      height: 8px;
      border-radius: 50%;
      margin-right: 5px;
    }
    .connected { background: #4CAF50; }
    .disconnected { background: #f44336; }
    @media (max-width: 600px) {
      .container { margin: 5px; border-radius: 10px; }
      .header { padding: 15px; }
      .status { position: static; text-align: center; margin-top: 10px; }
      .chat-container { height: 300px; padding: 15px; }
    }
  </style>
</head>
<body>
  <div class="container">
    <div class="header">
      <h1>📡 LoRa Messenger</h1>
      <div class="status">
        <div><span id="connectionStatus" class="connection-status disconnected"></span>WebSocket</div>
        <div>RSSI: <span id="rssi">-</span> dBm</div>
        <div>SNR: <span id="snr">-</span> dB</div>
        <div>Time: <span id="currentTime">--:--:--</span></div>
      </div>
    </div>
    
    <div class="chat-container" id="chatContainer"></div>
    
    <div class="input-area">
      <input type="text" id="messageInput" placeholder="Wpisz wiadomość..." maxlength="250">
      <button class="btn btn-primary" onclick="sendMessage()">Wyślij</button>
      <button class="btn btn-secondary" onclick="toggleSettings()">⚙️</button>
    </div>
    
    <div class="settings" id="settingsPanel" style="display: none;">
      <h3 style="margin-bottom: 15px;">🔧 Ustawienia LoRa</h3>
      <div class="settings-grid">
        <div class="form-group">
          <label>Częstotliwość (MHz)</label>
          <input type="number" id="frequency" step="0.1" min="433" max="434" value="433.0">
        </div>
        <div class="form-group">
          <label>Spreading Factor</label>
          <select id="spreadingFactor">
            <option value="6">SF6</option>
            <option value="7">SF7</option>
            <option value="8">SF8</option>
            <option value="9">SF9</option>
            <option value="10">SF10</option>
            <option value="11">SF11</option>
            <option value="12" selected>SF12</option>
          </select>
        </div>
        <div class="form-group">
          <label>Bandwidth (kHz)</label>
          <select id="bandwidth">
            <option value="7.8">7.8</option>
            <option value="10.4">10.4</option>
            <option value="15.6">15.6</option>
            <option value="20.8">20.8</option>
            <option value="31.25">31.25</option>
            <option value="41.7">41.7</option>
            <option value="62.5">62.5</option>
            <option value="125" selected>125</option>
            <option value="250">250</option>
            <option value="500">500</option>
          </select>
        </div>
        <div class="form-group">
          <label>Coding Rate</label>
          <select id="codingRate">
            <option value="5" selected>4/5</option>
            <option value="6">4/6</option>
            <option value="7">4/7</option>
            <option value="8">4/8</option>
          </select>
        </div>
        <div class="form-group">
          <label>TX Power (dBm)</label>
          <input type="number" id="txPower" min="2" max="17" value="17">
        </div>
        <div class="form-group">
          <label>Uśpienie (min, 0=wyłączone)</label>
          <input type="number" id="sleepMinutes" min="0" max="1440" value="0">
        </div>
      </div>
      <button class="btn btn-primary" onclick="saveSettings()">💾 Zapisz ustawienia</button>
      <button class="btn btn-secondary" onclick="syncTime()">🕐 Synchronizuj czas</button>
    </div>
  </div>

  <script>
    let ws = null;
    let reconnectAttempts = 0;
    const maxReconnectAttempts = 5;
    
    function connectWebSocket() {
      ws = new WebSocket('ws://' + location.host + '/ws');
      
      ws.onopen = function() {
        console.log('WebSocket Connected');
        document.getElementById('connectionStatus').className = 'connection-status connected';
        reconnectAttempts = 0;
        syncTime();
        requestCurrentSettings();
      };
      
      ws.onmessage = function(event) {
        console.log('📨 WebSocket raw message:', event.data);
        try {
          const data = JSON.parse(event.data);
          console.log('✅ Parsed JSON:', data);
          handleMessage(data);
        } catch (e) {
          console.error('❌ JSON parse error:', e, 'Raw data:', event.data);
          addMessage('RAW: ' + event.data, Date.now(), -999, 0);
        }
      };
      
      ws.onclose = function() {
        console.log('WebSocket Disconnected');
        document.getElementById('connectionStatus').className = 'connection-status disconnected';
        
        if (reconnectAttempts < maxReconnectAttempts) {
          setTimeout(() => {
            reconnectAttempts++;
            connectWebSocket();
          }, 2000);
        }
      };
      
      ws.onerror = function(error) {
        console.error('WebSocket Error:', error);
      };
    }
    
    function handleMessage(data) {
      console.log('🔄 Handling message type:', data.type, data);
      
      if (data.type === 'chat') {
        console.log('💬 Processing chat message:', data.message);
        addMessage(data.message, data.timestamp, data.rssi, data.snr);
        document.getElementById('rssi').textContent = data.rssi;
        document.getElementById('snr').textContent = data.snr.toFixed(1);
      } else if (data.type === 'settings') {
        console.log('⚙️ Processing settings update');
        updateSettingsUI(data.settings);
        document.getElementById('sleepMinutes').value = data.sleepMinutes || 0;
      } else if (data.type === 'send_status') {
        console.log('📤 Processing send status:', data.success);
        if (!data.success) {
          alert('❌ Błąd wysyłania: ' + data.message);
        }
      } else {
        console.log('❓ Unknown message type:', data.type);
      }
    }
    
    function addMessage(message, timestamp, rssi, snr) {
      console.log('➕ Adding message to UI:', message, 'RSSI:', rssi, 'SNR:', snr);
      
      const container = document.getElementById('chatContainer');
      if (!container) {
        console.error('❌ Chat container not found!');
        return;
      }
      
      const messageDiv = document.createElement('div');
      messageDiv.className = 'message';
      
      const timeStr = new Date(timestamp).toLocaleTimeString();
      messageDiv.innerHTML = `
        <div class="message-time">${timeStr} | RSSI: ${rssi}dBm | SNR: ${snr.toFixed(1)}dB</div>
        <div>${escapeHtml(message)}</div>
      `;
      
      container.appendChild(messageDiv);
      container.scrollTop = container.scrollHeight;
      
      console.log('✅ Message added to UI, total messages:', container.children.length);
    }
    
    function sendMessage() {
      const input = document.getElementById('messageInput');
      const message = input.value.trim();
      
      if (message && ws && ws.readyState === WebSocket.OPEN) {
        ws.send(JSON.stringify({
          type: 'message',
          message: message,
          timestamp: Date.now()
        }));
        input.value = '';
      }
    }
    
    function saveSettings() {
      const settings = {
        frequency: parseFloat(document.getElementById('frequency').value),
        spreadingFactor: parseInt(document.getElementById('spreadingFactor').value),
        bandwidth: parseFloat(document.getElementById('bandwidth').value),
        codingRate: parseInt(document.getElementById('codingRate').value),
        txPower: parseInt(document.getElementById('txPower').value)
      };
      
      const sleepMinutes = parseInt(document.getElementById('sleepMinutes').value);
      
      if (ws && ws.readyState === WebSocket.OPEN) {
        ws.send(JSON.stringify({
          type: 'lora_settings',
          settings: settings,
          sleepMinutes: sleepMinutes
        }));
      }
      
      alert('Ustawienia zapisane!');
    }
    
    function syncTime() {
      if (ws && ws.readyState === WebSocket.OPEN) {
        ws.send(JSON.stringify({
          type: 'sync_time',
          timestamp: Date.now()
        }));
      }
    }
    
    function toggleSettings() {
      const panel = document.getElementById('settingsPanel');
      panel.style.display = panel.style.display === 'none' ? 'block' : 'none';
    }
    
    function requestCurrentSettings() {
      if (ws && ws.readyState === WebSocket.OPEN) {
        ws.send(JSON.stringify({
          type: 'get_settings'
        }));
      }
    }
    
    function updateSettingsUI(settings) {
      document.getElementById('frequency').value = settings.frequency;
      document.getElementById('spreadingFactor').value = settings.spreadingFactor;
      document.getElementById('bandwidth').value = settings.bandwidth;
      document.getElementById('codingRate').value = settings.codingRate;
      document.getElementById('txPower').value = settings.txPower;
    }
    
    function escapeHtml(text) {
      const div = document.createElement('div');
      div.textContent = text;
      return div.innerHTML;
    }
    
    function updateTime() {
      const now = new Date();
      document.getElementById('currentTime').textContent = now.toLocaleTimeString();
    }
    
    document.addEventListener('DOMContentLoaded', function() {
      document.getElementById('messageInput').addEventListener('keypress', function(e) {
        if (e.key === 'Enter') {
          sendMessage();
        }
      });
    });
    
    setInterval(updateTime, 1000);
    updateTime();
    
    connectWebSocket();
  </script>
</body>
</html>
    )rawliteral");
  });
  
  server.begin();
  Serial.println("🌐 Web server started");
}

void WebServerHandler::handle() {
  static unsigned long lastCleanup = 0;
  
  // Cleanup WebSocket clients every 30 seconds
  if (millis() - lastCleanup > 30000) {
    ws.cleanupClients();
    lastCleanup = millis();
  }
}

void WebServerHandler::handleMessage(void *arg, uint8_t *data, size_t len) {
  AwsFrameInfo *info = (AwsFrameInfo*)arg;
  if (info->final && info->index == 0 && info->len == len && info->opcode == WS_TEXT) {
    
    DynamicJsonDocument doc(1024);
    DeserializationError error = deserializeJson(doc, data, len);
    
    if (error) {
      Serial.printf("❌ JSON parse error: %s\n", error.c_str());
      return;
    }
    
    String type = doc["type"].as<String>();
    activityFlag = true;
    
    Serial.printf("🔄 WebSocket message type: %s\n", type.c_str());
    
    if (type == "sync_time") {
      uint64_t timestamp = doc["timestamp"].as<uint64_t>();
      if (timeUtil) {
        TimeUtil::syncTime(timestamp);
        Serial.printf("🕐 Time synchronized: %llu\n", timestamp);
      }
      
    } else if (type == "message") {
      String message = doc["message"].as<String>();
      Serial.printf("🌐 WebSocket received message: '%s'\n", message.c_str());
      
      if (loraHandler && message.length() > 0) {
        // Validate message length
        if (message.length() > 250) {
          Serial.println("❌ Message too long (>250 chars)");
          
          DynamicJsonDocument response(512);
          response["type"] = "send_status";
          response["success"] = false;
          response["error"] = "Message too long";
          response["message"] = message.substring(0, 50) + "...";
          
          String responseStr;
          serializeJson(response, responseStr);
          ws.textAll(responseStr);
          return;
        }
        
        bool sent = loraHandler->sendMessage(message);
        Serial.printf("📡 LoRa send result: %s\n", sent ? "SUCCESS" : "FAILED");
        
        // Send confirmation back to web client
        DynamicJsonDocument response(512);
        response["type"] = "send_status";
        response["success"] = sent;
        response["message"] = message;
        response["timestamp"] = timeUtil ? TimeUtil::getCurrentTime() : millis();
        
        String responseStr;
        serializeJson(response, responseStr);
        ws.textAll(responseStr);
        
      } else {
        Serial.println("❌ No LoRa handler or empty message!");
      }
      
    } else if (type == "lora_settings") {
      if (!doc.containsKey("settings")) {
        Serial.println("❌ Missing settings in LoRa config");
        return;
      }
      
      LoRaSettings settings;
      JsonObject settingsObj = doc["settings"];
      
      // Validate and constrain settings
      settings.frequency = constrain(settingsObj["frequency"].as<float>(), 433.0, 434.0);
      settings.spreadingFactor = constrain(settingsObj["spreadingFactor"].as<uint8_t>(), 6, 12);
      settings.bandwidth = settingsObj["bandwidth"].as<float>();
      settings.codingRate = constrain(settingsObj["codingRate"].as<uint8_t>(), 5, 8);
      settings.txPower = constrain(settingsObj["txPower"].as<uint8_t>(), 2, 20);
      
      Serial.printf("⚙️ Updating LoRa settings: %.1fMHz, SF%d, BW%.1f, CR%d, %ddBm\n",
                    settings.frequency, settings.spreadingFactor, settings.bandwidth, 
                    settings.codingRate, settings.txPower);
      
      if (loraHandler) {
        loraHandler->updateSettings(settings);
        
        // Send confirmation back to client
        sendCurrentSettings();
      }
      
      // Save settings to preferences
      if (prefs) {
        prefs->putFloat("lora_freq", settings.frequency);
        prefs->putUInt("lora_sf", settings.spreadingFactor);
        prefs->putFloat("lora_bw", settings.bandwidth);
        prefs->putUInt("lora_cr", settings.codingRate);
        prefs->putUInt("lora_power", settings.txPower);
      }
      
      // Handle sleep settings
      if (doc.containsKey("sleepMinutes")) {
        uint32_t newSleepMinutes = doc["sleepMinutes"].as<uint32_t>();
        sleepMinutes = constrain(newSleepMinutes, 0, 1440); // Max 24 hours
        
        if (prefs) {
          prefs->putUInt("sleep_min", sleepMinutes);
        }
        Serial.printf("💤 Sleep setting updated: %d minutes\n", sleepMinutes);
      }
      
    } else if (type == "get_settings") {
      sendCurrentSettings();
      
    } else if (type == "ping") {
      // Heartbeat/ping-pong for connection testing
      DynamicJsonDocument response(256);
      response["type"] = "pong";
      response["timestamp"] = timeUtil ? TimeUtil::getCurrentTime() : millis();
      
      String responseStr;
      serializeJson(response, responseStr);
      ws.textAll(responseStr);
      
    } else {
      Serial.printf("❓ Unknown WebSocket message type: %s\n", type.c_str());
    }
  }
}

void WebServerHandler::sendCurrentSettings() {
  DynamicJsonDocument response(1024);
  response["type"] = "settings";
  
  if (loraHandler) {
    LoRaSettings current = loraHandler->getSettings();
    response["settings"]["frequency"] = current.frequency;
    response["settings"]["spreadingFactor"] = current.spreadingFactor;
    response["settings"]["bandwidth"] = current.bandwidth;
    response["settings"]["codingRate"] = current.codingRate;
    response["settings"]["txPower"] = current.txPower;
  }
  
  response["sleepMinutes"] = sleepMinutes;
  response["timestamp"] = timeUtil ? TimeUtil::getCurrentTime() : millis();
  
  String responseStr;
  serializeJson(response, responseStr);
  ws.textAll(responseStr);
  
  Serial.println("📤 Current settings sent to WebSocket clients");
}

void WebServerHandler::broadcastMessage(const String& message, int rssi, float snr, uint64_t timestamp) {
  DynamicJsonDocument doc(512);
  doc["type"] = "chat";
  doc["message"] = message;
  doc["rssi"] = rssi;
  doc["snr"] = snr;
  doc["timestamp"] = timestamp;
  doc["direction"] = "received";
  
  String output;
  serializeJson(doc, output);
  ws.textAll(output);
  
  activityFlag = true;
  
  Serial.printf("📢 Broadcasting LoRa message to %d WebSocket clients\n", ws.count());
}

void WebServerHandler::broadcastSentMessage(const String& message, bool success) {
  DynamicJsonDocument doc(512);
  doc["type"] = "chat";
  doc["message"] = message;
  doc["timestamp"] = timeUtil ? TimeUtil::getCurrentTime() : millis();
  doc["direction"] = "sent";
  doc["success"] = success;
  
  String output;
  serializeJson(doc, output);
  ws.textAll(output);
  
  activityFlag = true;
}

bool WebServerHandler::hasActivity() {
  bool activity = activityFlag;
  activityFlag = false;
  return activity;
}

uint32_t WebServerHandler::getClientCount() {
  return ws.count();
}

uint32_t WebServerHandler::getSleepMinutes() {
  return sleepMinutes;
}