/**
 * @file MiniMaxTTS.cpp
 * @brief MiniMax文本转语音(TTS)类实现
 * @details 通过HTTP REST API实现长文本语音合成和播放
 */

#include "MiniMaxTTS.h"

/**
 * @brief 构造函数 - 初始化MiniMax TTS客户端
 */
MiniMaxTTS::MiniMaxTTS(const char* apiKey, const char* groupId, Audio* audio) {
  _apiKey = apiKey;
  _groupId = groupId;
  _audio = audio;
  _url = "https://api.minimaxi.com/v1/t2a_v2";
}

/**
 * @brief 析构函数
 */
MiniMaxTTS::~MiniMaxTTS() {
}

void MiniMaxTTS::setApiKey(const char* apiKey) {
  _apiKey = apiKey;
}

void MiniMaxTTS::setGroupId(const char* groupId) {
  _groupId = groupId;
}

void MiniMaxTTS::setVoiceId(const char* voiceId) {
  _voiceId = voiceId;
}

void MiniMaxTTS::setSpeed(float speed) {
  if (speed >= 0.5 && speed <= 2.0) {
    _speed = speed;
  }
}

void MiniMaxTTS::setVolume(float vol) {
  if (vol > 0 && vol <= 10.0) {
    _volume = vol;
  }
}

void MiniMaxTTS::setPitch(int pitch) {
  if (pitch >= -12 && pitch <= 12) {
    _pitch = pitch;
  }
}

void MiniMaxTTS::setEmotion(const char* emotion) {
  _emotion = emotion;
}

void MiniMaxTTS::setAudioFormat(const char* format) {
  _audioFormat = format;
}

void MiniMaxTTS::setSampleRate(int sampleRate) {
  _sampleRate = sampleRate;
}

void MiniMaxTTS::setBitrate(int bitrate) {
  _bitrate = bitrate;
}

void MiniMaxTTS::setModel(const char* model) {
  _model = model;
}

bool MiniMaxTTS::isPlaying() {
  return _audio && _audio->isRunning();
}

void MiniMaxTTS::stop() {
  if (_audio) {
    _audio->stopSong();
  }
}

void MiniMaxTTS::loop() {
  if (_audio) {
    _audio->loop();
  }
}

/**
 * @brief 播放文本语音 - 主要接口
 */
bool MiniMaxTTS::speak(const String& text) {
  if (!_audio) {
    Serial.println("[MiniMaxTTS] Audio对象未设置");
    return false;
  }

  if (text.length() == 0) {
    Serial.println("[MiniMaxTTS] 文本为空");
    return false;
  }

  Serial.println("[MiniMaxTTS] 开始合成语音...");
  Serial.printf("[MiniMaxTTS] 文本: %s\n", text.c_str());

  // 优先使用URL模式（最快，无需解码）
  Serial.println("[MiniMaxTTS] 尝试URL模式");
  if (synthesizeAndPlayFromURL(text)) {
    return true;
  }
  
  // URL模式失败，使用备用方案
  Serial.println("[MiniMaxTTS] URL模式失败，切换到备用方案");
  
  // 初始化SPIFFS
  if (!SPIFFS.begin(true)) {
    Serial.println("[MiniMaxTTS] SPIFFS初始化失败");
    return false;
  }

  const char* tempFile = "/tts_temp.mp3";
  
  // 检查是否有PSRAM并尝试使用
  if (psramFound()) {
    Serial.printf("[MiniMaxTTS] 检测到PSRAM，可用: %d 字节\n", ESP.getFreePsram());
    
    uint8_t* audioBuffer = nullptr;
    size_t audioSize = 0;
    
    if (getAudioDataToPSRAM(text, &audioBuffer, &audioSize)) {
      File file = SPIFFS.open(tempFile, FILE_WRITE);
      if (file) {
        size_t written = file.write(audioBuffer, audioSize);
        file.close();
        free(audioBuffer);

        if (written == audioSize) {
          Serial.printf("[MiniMaxTTS] 音频已保存到: %s\n", tempFile);
          
          Serial.println("[MiniMaxTTS] 开始播放音频...");
          bool success = _audio->connecttoFS(SPIFFS, tempFile);
          
          if (success) {
            Serial.println("[MiniMaxTTS] 音频播放启动成功");
            return true;
          } else {
            Serial.println("[MiniMaxTTS] 音频播放启动失败");
            SPIFFS.remove(tempFile);
            return false;
          }
        } else {
          free(audioBuffer);
        }
      } else {
        free(audioBuffer);
      }
    }
    
    Serial.println("[MiniMaxTTS] PSRAM方法失败，切换到流式方法");
  }
  
  // 使用流式方法
  if (!saveAudioToFile(text, tempFile)) {
    Serial.println("[MiniMaxTTS] 保存音频文件失败");
    return false;
  }

  Serial.printf("[MiniMaxTTS] 音频已保存到: %s\n", tempFile);

  Serial.println("[MiniMaxTTS] 开始播放音频...");
  bool success = _audio->connecttoFS(SPIFFS, tempFile);
  
  if (success) {
    Serial.println("[MiniMaxTTS] 音频播放启动成功");
    return true;
  } else {
    Serial.println("[MiniMaxTTS] 音频播放启动失败");
    SPIFFS.remove(tempFile);
    return false;
  }
}

/**
 * @brief 使用URL模式合成并播放
 */
bool MiniMaxTTS::synthesizeAndPlayFromURL(const String& text) {
  HTTPClient http;
  http.setTimeout(30000);
  
  String urlWithParams = String(_url) + "?GroupId=" + _groupId;
  http.begin(urlWithParams);
  http.addHeader("Content-Type", "application/json");
  
  String token_key = String("Bearer ") + _apiKey;
  http.addHeader("Authorization", token_key);

  DynamicJsonDocument doc(1024);
  doc["model"] = _model;
  doc["text"] = text;
  doc["stream"] = false;
  doc["output_format"] = "url";
  
  JsonObject voice_setting = doc.createNestedObject("voice_setting");
  voice_setting["voice_id"] = _voiceId;
  voice_setting["speed"] = _speed;
  voice_setting["vol"] = _volume;
  voice_setting["pitch"] = _pitch;
  if (_emotion != nullptr && strlen(_emotion) > 0) {
    voice_setting["emotion"] = _emotion;
  }
  
  JsonObject audio_setting = doc.createNestedObject("audio_setting");
  audio_setting["sample_rate"] = _sampleRate;
  audio_setting["bitrate"] = _bitrate;
  audio_setting["format"] = _audioFormat;
  audio_setting["channel"] = _channel;

  String jsonString;
  serializeJson(doc, jsonString);
  
  Serial.println("[MiniMaxTTS] 发送请求");

  int httpResponseCode = http.POST(jsonString);

  if (httpResponseCode != 200) {
    Serial.printf("[MiniMaxTTS] HTTP请求失败: %d\n", httpResponseCode);
    if (http.connected()) {
      String errorResponse = http.getString();
      Serial.println("[MiniMaxTTS] 错误响应:");
      Serial.println(errorResponse);
    }
    http.end();
    return false;
  }

  String response = http.getString();
  http.end();
  
  Serial.println("[MiniMaxTTS] 收到响应，解析URL...");
  
  DynamicJsonDocument responseDoc(2048);
  DeserializationError error = deserializeJson(responseDoc, response);
  
  if (error) {
    Serial.print("[MiniMaxTTS] JSON解析失败: ");
    Serial.println(error.c_str());
    return false;
  }
  
  int statusCode = responseDoc["base_resp"]["status_code"];
  if (statusCode != 0) {
    Serial.printf("[MiniMaxTTS] API错误: %d - %s\n",
                  statusCode,
                  responseDoc["base_resp"]["status_msg"].as<const char*>());
    return false;
  }
  
  const char* audioUrl = responseDoc["data"]["audio"];
  if (!audioUrl || strlen(audioUrl) == 0) {
    Serial.println("[MiniMaxTTS] 未找到音频URL");
    return false;
  }
  
  Serial.printf("[MiniMaxTTS] 音频URL: %s\n", audioUrl);
  Serial.println("[MiniMaxTTS] 直接从URL播放音频...");
  
  bool success = _audio->connecttohost(audioUrl);
  
  if (success) {
    Serial.println("[MiniMaxTTS] 音频播放启动成功");
    return true;
  } else {
    Serial.println("[MiniMaxTTS] 音频播放启动失败");
    return false;
  }
}

/**
 * @brief 直接将音频数据保存到文件
 */
bool MiniMaxTTS::saveAudioToFile(const String& text, const char* filepath) {
  HTTPClient http;
  http.setTimeout(30000);
  
  String urlWithParams = String(_url) + "?GroupId=" + _groupId;
  http.begin(urlWithParams);
  http.addHeader("Content-Type", "application/json");
  
  String token_key = String("Bearer ") + _apiKey;
  http.addHeader("Authorization", token_key);

  DynamicJsonDocument doc(1024);
  doc["model"] = _model;
  doc["text"] = text;
  doc["stream"] = false;
  
  JsonObject voice_setting = doc.createNestedObject("voice_setting");
  voice_setting["voice_id"] = _voiceId;
  voice_setting["speed"] = _speed;
  voice_setting["vol"] = _volume;
  voice_setting["pitch"] = _pitch;
  if (_emotion != nullptr && strlen(_emotion) > 0) {
    voice_setting["emotion"] = _emotion;
  }
  
  JsonObject audio_setting = doc.createNestedObject("audio_setting");
  audio_setting["sample_rate"] = _sampleRate;
  audio_setting["bitrate"] = _bitrate;
  audio_setting["format"] = _audioFormat;
  audio_setting["channel"] = _channel;

  String jsonString;
  serializeJson(doc, jsonString);
  
  Serial.println("[MiniMaxTTS] 发送请求:");
  Serial.println(jsonString);

  int httpResponseCode = http.POST(jsonString);

  if (httpResponseCode != 200) {
    Serial.println("[MiniMaxTTS] HTTP请求失败");
    Serial.printf("[MiniMaxTTS] 响应码: %d\n", httpResponseCode);
    if (http.connected()) {
      String errorResponse = http.getString();
      Serial.println("[MiniMaxTTS] 错误响应:");
      Serial.println(errorResponse);
    }
    http.end();
    return false;
  }

  WiFiClient* stream = http.getStreamPtr();
  
  File file = SPIFFS.open(filepath, FILE_WRITE);
  if (!file) {
    Serial.println("[MiniMaxTTS] 无法创建文件");
    http.end();
    return false;
  }

  Serial.println("[MiniMaxTTS] 开始接收和解析响应...");
  
  String buffer = "";
  bool foundAudio = false;
  int bytesRead = 0;
  
  while (http.connected() && bytesRead < 10000) {
    if (stream->available()) {
      char c = stream->read();
      buffer += c;
      bytesRead++;
      
      int pos = buffer.indexOf("\"audio\":\"");
      if (pos >= 0) {
        foundAudio = true;
        buffer = buffer.substring(pos + 9);
        break;
      }
      
      if (buffer.length() > 1000) {
        buffer = buffer.substring(buffer.length() - 500);
      }
    }
  }

  if (!foundAudio) {
    Serial.println("[MiniMaxTTS] 未找到audio字段");
    file.close();
    http.end();
    return false;
  }

  Serial.println("[MiniMaxTTS] 找到audio数据，开始解码并写入文件...");
  
  size_t totalDecoded = 0;
  uint8_t hexPair[2];
  int hexIndex = 0;
  
  for (size_t i = 0; i < buffer.length(); i++) {
    char c = buffer[i];
    if (c == '"') break;
    
    if (isxdigit(c)) {
      hexPair[hexIndex++] = c;
      if (hexIndex == 2) {
        uint8_t byte = hexCharToByte(hexPair[0], hexPair[1]);
        file.write(byte);
        totalDecoded++;
        hexIndex = 0;
      }
    }
  }
  
  while (http.connected() || stream->available()) {
    if (stream->available()) {
      char c = stream->read();
      
      if (c == '"') break;
      
      if (isxdigit(c)) {
        hexPair[hexIndex++] = c;
        if (hexIndex == 2) {
          uint8_t byte = hexCharToByte(hexPair[0], hexPair[1]);
          file.write(byte);
          totalDecoded++;
          hexIndex = 0;
          
          if (totalDecoded % 1024 == 0) {
            Serial.printf("[MiniMaxTTS] 已解码: %d 字节\r", totalDecoded);
          }
        }
      }
    }
  }
  
  file.close();
  http.end();
  
  Serial.printf("\n[MiniMaxTTS] 解码完成，总共: %d 字节\n", totalDecoded);
  
  return totalDecoded > 0;
}

/**
 * @brief 将hex字符转换为字节
 */
uint8_t MiniMaxTTS::hexCharToByte(char high, char low) {
  uint8_t high_val = (high >= '0' && high <= '9') ? (high - '0') :
                     (high >= 'a' && high <= 'f') ? (high - 'a' + 10) :
                     (high >= 'A' && high <= 'F') ? (high - 'A' + 10) : 0;
  
  uint8_t low_val = (low >= '0' && low <= '9') ? (low - '0') :
                    (low >= 'a' && low <= 'f') ? (low - 'a' + 10) :
                    (low >= 'A' && low <= 'F') ? (low - 'A' + 10) : 0;
  
  return (high_val << 4) | low_val;
}

/**
 * @brief 使用PSRAM获取音频数据
 */
bool MiniMaxTTS::getAudioDataToPSRAM(const String& text, uint8_t** outBuffer, size_t* outSize) {
  HTTPClient http;
  http.setTimeout(30000);
  
  String urlWithParams = String(_url) + "?GroupId=" + _groupId;
  http.begin(urlWithParams);
  http.addHeader("Content-Type", "application/json");
  
  String token_key = String("Bearer ") + _apiKey;
  http.addHeader("Authorization", token_key);

  DynamicJsonDocument doc(1024);
  doc["model"] = _model;
  doc["text"] = text;
  doc["stream"] = false;
  
  JsonObject voice_setting = doc.createNestedObject("voice_setting");
  voice_setting["voice_id"] = _voiceId;
  voice_setting["speed"] = _speed;
  voice_setting["vol"] = _volume;
  voice_setting["pitch"] = _pitch;
  if (_emotion != nullptr && strlen(_emotion) > 0) {
    voice_setting["emotion"] = _emotion;
  }
  
  JsonObject audio_setting = doc.createNestedObject("audio_setting");
  audio_setting["sample_rate"] = _sampleRate;
  audio_setting["bitrate"] = _bitrate;
  audio_setting["format"] = _audioFormat;
  audio_setting["channel"] = _channel;

  String jsonString;
  serializeJson(doc, jsonString);
  
  Serial.println("[MiniMaxTTS] 发送请求 (PSRAM模式)");

  int httpResponseCode = http.POST(jsonString);

  if (httpResponseCode != 200) {
    Serial.printf("[MiniMaxTTS] HTTP请求失败: %d\n", httpResponseCode);
    http.end();
    return false;
  }

  WiFiClient* stream = http.getStreamPtr();
  
  size_t maxSize = 500 * 1024;
  uint8_t* psramBuffer = (uint8_t*)ps_malloc(maxSize);
  if (!psramBuffer) {
    Serial.println("[MiniMaxTTS] PSRAM分配失败");
    http.end();
    return false;
  }

  Serial.println("[MiniMaxTTS] 开始接收数据到PSRAM...");
  
  String buffer = "";
  bool foundAudio = false;
  int bytesRead = 0;
  
  while (http.connected() && bytesRead < 10000) {
    if (stream->available()) {
      char c = stream->read();
      buffer += c;
      bytesRead++;
      
      int pos = buffer.indexOf("\"audio\":\"");
      if (pos >= 0) {
        foundAudio = true;
        buffer = buffer.substring(pos + 9);
        break;
      }
      
      if (buffer.length() > 1000) {
        buffer = buffer.substring(buffer.length() - 500);
      }
    }
  }

  if (!foundAudio) {
    Serial.println("[MiniMaxTTS] 未找到audio字段");
    free(psramBuffer);
    http.end();
    return false;
  }

  Serial.println("[MiniMaxTTS] 找到audio数据，解码到PSRAM...");
  
  size_t totalDecoded = 0;
  uint8_t hexPair[2];
  int hexIndex = 0;
  
  for (size_t i = 0; i < buffer.length() && totalDecoded < maxSize; i++) {
    char c = buffer[i];
    if (c == '"') break;
    
    if (isxdigit(c)) {
      hexPair[hexIndex++] = c;
      if (hexIndex == 2) {
        psramBuffer[totalDecoded++] = hexCharToByte(hexPair[0], hexPair[1]);
        hexIndex = 0;
      }
    }
  }
  
  while ((http.connected() || stream->available()) && totalDecoded < maxSize) {
    if (stream->available()) {
      char c = stream->read();
      
      if (c == '"') break;
      
      if (isxdigit(c)) {
        hexPair[hexIndex++] = c;
        if (hexIndex == 2) {
          psramBuffer[totalDecoded++] = hexCharToByte(hexPair[0], hexPair[1]);
          hexIndex = 0;
          
          if (totalDecoded % 10240 == 0) {
            Serial.printf("[MiniMaxTTS] 已解码: %d KB\r", totalDecoded / 1024);
          }
        }
      }
    }
  }
  
  http.end();
  
  Serial.printf("\n[MiniMaxTTS] 解码完成: %d 字节\n", totalDecoded);
  
  *outBuffer = psramBuffer;
  *outSize = totalDecoded;
  
  return totalDecoded > 0;
}
