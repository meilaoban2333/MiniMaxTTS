/*
 * ============================================================================
 * MiniMax TTS 简单示例
 * ============================================================================
 * 功能：演示如何使用MiniMaxTTS库将文本转换为语音播放
 * 
 * 硬件要求：
 * - ESP32开发板
 * - I2S音频输出设备(扬声器/功放)
 * 
 * 使用方法：
 * 1. 修改WiFi配置
 * 2. 修改MiniMax API配置
 * 3. 上传程序
 * 4. 按下BOOT按钮播放语音
 * ============================================================================
 */

#include <WiFi.h>
#include <MiniMaxTTS.h>
#include <Audio.h>

// ============================================================================
// 硬件引脚定义
// ============================================================================

// I2S音频输出引脚 (用于TTS语音播放)
#define I2S_DOUT 47  // 数据输出引脚
#define I2S_BCLK 48  // 位时钟引脚
#define I2S_LRC 45   // 左右声道时钟引脚

// BOOT按钮引脚
#define BOOT_BUTTON_PIN 0

// ============================================================================
// 网络和API配置
// ============================================================================

// WiFi设置
const char* ssid     = "YOUR_WIFI_SSID";
const char* password = "YOUR_WIFI_PASSWORD";

// MiniMax TTS API配置
const char* minimax_apiKey = "YOUR_MINIMAX_API_KEY";
const char* minimax_groupId = "YOUR_MINIMAX_GROUP_ID";

// TTS参数配置
const char* tts_voice_id = "male-qn-qingse";  // 音色ID
// 可选音色:
// - male-qn-qingse: 青年清澈音色
// - male-qn-daxuesheng: 青年大学生音色
// - female-tianmei: 甜美女性音色
// - female-tianmei-jingpin: 甜美女性精品音色
// - presenter_male: 男性主持人
// - presenter_female: 女性主持人

const float tts_speed = 1.5;                   // 语速 [0.5-2.0]
const float tts_volume = 1.0;                  // 音量 (0-10]
const char* tts_model = "speech-2.6-hd";       // 模型版本
const char* tts_audio_format = "mp3";          // 音频格式: mp3/wav/pcm/flac
const int tts_sample_rate = 32000;             // 采样率: 8000/16000/22050/24000/32000/44100
const int tts_bitrate = 128000;                // 比特率: 32000/64000/128000/256000

// ============================================================================
// 全局对象实例
// ============================================================================

// Audio音频播放对象 (使用指针，在setup中初始化)
Audio* audio = nullptr;

// MiniMax TTS对象 (使用指针，在setup中初始化)
MiniMaxTTS* tts = nullptr;

// ============================================================================
// 状态变量
// ============================================================================

bool buttonPressed = false;
bool wasButtonPressed = false;

// ============================================================================
// 初始化函数
// ============================================================================

void setup() {
  Serial.begin(115200);
  delay(1000);

  Serial.println("\n\n----- MiniMax TTS 示例程序启动 -----");

  // 在setup中创建Audio和TTS对象，避免全局初始化问题
  audio = new Audio();
  tts = new MiniMaxTTS(minimax_apiKey, minimax_groupId, audio);

  // 初始化BOOT按钮
  pinMode(BOOT_BUTTON_PIN, INPUT_PULLUP);

  // ========== WiFi连接 ==========
  WiFi.mode(WIFI_STA);
  WiFi.begin(ssid, password);
  Serial.println("正在连接WiFi...");

  int attempt = 0;
  while (WiFi.status() != WL_CONNECTED && attempt < 20) {
    Serial.print('.');
    delay(1000);
    attempt++;
  }

  if (WiFi.status() == WL_CONNECTED) {
    Serial.println("\nWiFi连接成功！");
    Serial.print("IP地址: ");
    Serial.println(WiFi.localIP());
    Serial.print("可用堆内存: ");
    Serial.print(ESP.getFreeHeap());
    Serial.println(" 字节");

    // ========== Audio音频输出初始化 ==========
    audio->setPinout(I2S_BCLK, I2S_LRC, I2S_DOUT);
    audio->setVolume(20);  // 0...21
    Serial.println("Audio播放器初始化成功");

    // ========== MiniMax TTS初始化 ==========
    tts->setVoiceId(tts_voice_id);
    tts->setSpeed(tts_speed);
    tts->setVolume(tts_volume);
    tts->setModel(tts_model);
    tts->setAudioFormat(tts_audio_format);
    tts->setSampleRate(tts_sample_rate);
    tts->setBitrate(tts_bitrate);
    
    Serial.printf("[MiniMax TTS] 配置: 音色=%s, 格式=%s, 采样率=%d\n",
                  tts_voice_id, tts_audio_format, tts_sample_rate);

    Serial.println("\n----- 系统就绪 -----");
    Serial.println("按下BOOT按钮播放语音");
  } else {
    Serial.println("\nWiFi连接失败。请检查网络凭据后重试。");
  }
}

// ============================================================================
// 主循环函数
// ============================================================================

void loop() {
  // ========== 处理TTS循环 ==========
  if (tts) tts->loop();

  // ========== 处理BOOT按钮 ==========
  buttonPressed = (digitalRead(BOOT_BUTTON_PIN) == LOW);

  if (buttonPressed && !wasButtonPressed) {
    wasButtonPressed = true;

    // 检查是否正在播放
    if (tts && !tts->isPlaying()) {
      Serial.println("\n按钮按下，开始播放语音...");
      
      // 播放文本
      String text = "你好，我是MiniMax语音助手。很高兴认识你！";
      
      if (tts->speak(text)) {
        Serial.println("语音合成成功，正在播放...");
      } else {
        Serial.println("语音合成失败");
      }
    } else if (tts) {
      Serial.println("正在播放中，请等待...");
    }
  } else if (!buttonPressed && wasButtonPressed) {
    wasButtonPressed = false;
  }

  // ========== 循环延迟控制 ==========
  delay(10);
}
