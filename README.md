# MiniMaxTTS

[![Arduino Library](https://img.shields.io/badge/Arduino-Library-blue)](https://www.arduino.cc/reference/en/libraries/)
[![ESP32](https://img.shields.io/badge/ESP32-Supported-green)](https://www.espressif.com/)
[![License: MIT](https://img.shields.io/badge/License-MIT-yellow.svg)](https://opensource.org/licenses/MIT)

ESP32 MiniMax 文本转语音库 - 简单易用，一行代码即可让你的 ESP32 开口说话！

## ✨ 功能特点

- **极简 API**：只需调用 `speak(text)` 即可播放语音
- **丰富音色**：支持多种男声、女声音色选择
- **灵活配置**：可调节语速、音量、音调、情绪等参数
- **高质量音频**：支持 MP3 格式，采样率最高 44.1kHz
- **流式播放**：边下载边播放，响应快速

## 📦 硬件要求

- **开发板**：ESP32-S3（推荐带 PSRAM）
- **音频输出**：I2S DAC 模块 + 扬声器/功放
- **网络**：WiFi 连接

## 🔌 引脚配置

默认 I2S 引脚配置（可自定义）：

| 引脚 | GPIO | 说明 |
|------|------|------|
| I2S_DOUT | 47 | 数据输出 |
| I2S_BCLK | 48 | 位时钟 |
| I2S_LRC | 45 | 左右声道时钟 |

## 🔧 Arduino IDE 配置

使用本库前，请确保 Arduino IDE 配置正确：

| 设置项 | 推荐值 |
|--------|--------|
| Board | ESP32S3 Dev Module |
| Partition Scheme | Huge APP (3MB No OTA/1MB SPIFFS) |
| PSRAM | OPI PSRAM|

## 🚀 快速开始

```cpp
#include <WiFi.h>
#include <MiniMaxTTS.h>
#include <Audio.h>

// WiFi 配置
const char* ssid = "your-wifi-ssid";
const char* password = "your-wifi-password";

// MiniMax API 配置（从 MiniMax 开放平台获取）
const char* apiKey = "your-api-key";
const char* groupId = "your-group-id";

// I2S 引脚定义
#define I2S_DOUT 47
#define I2S_BCLK 48
#define I2S_LRC 45

// 使用指针，在 setup() 中初始化
Audio* audio = nullptr;
MiniMaxTTS* tts = nullptr;

void setup() {
  Serial.begin(115200);
  delay(1000);
  
  // 创建对象（必须在 setup 中，不能作为全局对象）
  audio = new Audio();
  tts = new MiniMaxTTS(apiKey, groupId, audio);
  
  // 连接 WiFi
  WiFi.begin(ssid, password);
  while (WiFi.status() != WL_CONNECTED) {
    delay(500);
    Serial.print(".");
  }
  Serial.println("\nWiFi 已连接");
  
  // 初始化音频输出
  audio->setPinout(I2S_BCLK, I2S_LRC, I2S_DOUT);
  audio->setVolume(20);  // 音量 0-21
  
  // 配置 TTS 参数（可选）
  tts->setVoiceId("male-qn-qingse");
  tts->setSpeed(1.2);
  
  // 播放语音
  tts->speak("你好，我是 MiniMax 语音助手！");
}

void loop() {
  tts->loop();  // 必须在 loop 中调用
}
```


## 📖 API 参考

### 构造函数

```cpp
MiniMaxTTS(const char* apiKey, const char* groupId, Audio* audio);
```

### 主要方法

| 方法 | 说明 |
|------|------|
| `speak(text)` | 播放文本语音，返回 true 表示成功 |
| `isPlaying()` | 检查是否正在播放 |
| `stop()` | 停止当前播放 |
| `loop()` | 循环处理，**必须在 loop() 中调用** |

### 配置方法

| 方法 | 说明 | 默认值 |
|------|------|--------|
| `setVoiceId(id)` | 设置音色 | "male-qn-qingse" |
| `setSpeed(speed)` | 设置语速 [0.5-2.0] | 1.0 |
| `setVolume(vol)` | 设置音量 (0-10] | 1.0 |
| `setPitch(pitch)` | 设置音调 [-12, 12] | 0 |
| `setEmotion(emotion)` | 设置情绪 | null |
| `setModel(model)` | 设置模型 | "speech-2.6-hd" |
| `setAudioFormat(format)` | 设置格式 | "mp3" |
| `setSampleRate(rate)` | 设置采样率 | 32000 |
| `setBitrate(bitrate)` | 设置比特率 | 128000 |

### 🎭 可用音色

| 音色 ID | 说明 |
|---------|------|
| `male-qn-qingse` | 青年男声 - 清澈 |
| `male-qn-daxuesheng` | 青年男声 - 大学生 |
| `female-tianmei` | 女声 - 甜美 |
| `female-tianmei-jingpin` | 女声 - 甜美精品 |
| `presenter_male` | 男性主持人 |
| `presenter_female` | 女性主持人 |



## 🔑 获取 API Key

1. 访问 [MiniMax 开放平台](https://www.minimaxi.com/)
2. 注册并登录账号
3. 创建应用，获取 API Key 和 Group ID
4. 将凭据填入代码中

## 📋 依赖库

- ArduinoJson（自动安装）
- WiFi（ESP32 内置）

## ❓ 常见问题

### Q: 编译提示 "Sketch too big"
A: 请将分区方案改为 **Huge APP (3MB No OTA/1MB SPIFFS)**


### Q: 没有声音
A: 请检查 I2S 引脚接线是否正确，音量是否设置

## 📄 许可证

MIT License

## 🙏 致谢

- [ESP32-audioI2S](https://github.com/schreibfaul1/ESP32-audioI2S) - 音频播放库
- [MiniMax](https://www.minimaxi.com/) - TTS API 服务
