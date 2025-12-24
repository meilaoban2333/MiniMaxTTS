#ifndef MiniMaxTTS_h
#define MiniMaxTTS_h

#include <WiFi.h>
#include <HTTPClient.h>
#include <ArduinoJson.h>
#include <SPIFFS.h>
#include "Audio.h"

/**
 * @file MiniMaxTTS.h
 * @brief MiniMax文本转语音(TTS)独立库
 *
 * 简单易用的MiniMax TTS库，只需传入文本即可播放语音
 */

class MiniMaxTTS {
  public:
    /**
     * @brief 构造函数
     * @param apiKey MiniMax API密钥(Bearer Token)
     * @param groupId MiniMax Group ID
     * @param audio Audio对象指针,用于播放合成的音频
     */
    MiniMaxTTS(const char* apiKey, const char* groupId, Audio* audio);
    
    /**
     * @brief 析构函数
     */
    ~MiniMaxTTS();

    /**
     * @brief 设置API密钥
     * @param apiKey API密钥
     */
    void setApiKey(const char* apiKey);

    /**
     * @brief 设置Group ID
     * @param groupId Group ID
     */
    void setGroupId(const char* groupId);

    /**
     * @brief 设置音色ID
     * @param voiceId 音色ID,默认为"male-qn-qingse"
     * 可选音色:
     * - male-qn-qingse: 青年清澈音色
     * - male-qn-daxuesheng: 青年大学生音色
     * - female-tianmei: 甜美女性音色
     * - female-tianmei-jingpin: 甜美女性精品音色
     * - presenter_male: 男性主持人
     * - presenter_female: 女性主持人
     */
    void setVoiceId(const char* voiceId);

    /**
     * @brief 设置语速
     * @param speed 语速,取值范围[0.5, 2.0],默认1.0
     */
    void setSpeed(float speed);

    /**
     * @brief 设置音量
     * @param vol 音量,取值范围(0, 10],默认1.0
     */
    void setVolume(float vol);

    /**
     * @brief 设置音调
     * @param pitch 音调,取值范围[-12, 12],默认0
     */
    void setPitch(int pitch);

    /**
     * @brief 设置情绪
     * @param emotion 情绪,可选值:"happy","sad","angry","fearful","disgusted","surprised","calm","fluent","whisper"
     */
    void setEmotion(const char* emotion);

    /**
     * @brief 设置音频格式
     * @param format 音频格式,"mp3"或"pcm"或"flac",默认"mp3"
     */
    void setAudioFormat(const char* format);

    /**
     * @brief 设置采样率
     * @param sampleRate 采样率,可选值:8000,16000,22050,24000,32000,44100,默认32000
     */
    void setSampleRate(int sampleRate);

    /**
     * @brief 设置比特率
     * @param bitrate 比特率,可选值:32000,64000,128000,256000,默认128000
     */
    void setBitrate(int bitrate);

    /**
     * @brief 设置模型
     * @param model 模型名称,默认"speech-2.6-hd"
     */
    void setModel(const char* model);

    /**
     * @brief 播放文本语音 - 主要接口
     * @param text 要播放的文本
     * @return 是否成功启动播放
     */
    bool speak(const String& text);

    /**
     * @brief 检查是否正在播放
     * @return 是否正在播放
     */
    bool isPlaying();

    /**
     * @brief 停止播放
     */
    void stop();

    /**
     * @brief 循环处理函数，需要在loop()中调用
     */
    void loop();

  private:
    // API配置
    const char* _apiKey;
    const char* _groupId;
    const char* _url;

    // TTS参数
    const char* _model = "speech-2.6-hd";
    const char* _voiceId = "male-qn-qingse";
    float _speed = 1.0;
    float _volume = 1.0;
    int _pitch = 0;
    const char* _emotion = nullptr;
    const char* _audioFormat = "mp3";
    int _sampleRate = 32000;
    int _bitrate = 128000;
    int _channel = 1;

    // Audio播放器
    Audio* _audio;

    // 私有辅助方法
    bool synthesizeAndPlayFromURL(const String& text);
    bool saveAudioToFile(const String& text, const char* filepath);
    bool getAudioDataToPSRAM(const String& text, uint8_t** outBuffer, size_t* outSize);
    uint8_t hexCharToByte(char high, char low);
};

#endif
