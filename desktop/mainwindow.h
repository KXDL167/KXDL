#pragma once

#include <QList>
#include <QMainWindow>
#include <QSettings>
#include <QTextToSpeech>
#include <QTimer>
#include <QVoice>

class QCloseEvent;
class QComboBox;
class QLabel;
class QPlainTextEdit;
class QPushButton;
class QSlider;

class MainWindow final : public QMainWindow
{
public:
  explicit MainWindow(QWidget *parent = nullptr);

protected:
  void closeEvent(QCloseEvent *event) override;

private:
  enum class SpeechPurpose {
    None,
    Reading,
    Preview
  };

  void buildUi();
  void setupSpeech();
  void loadSettings();
  void saveSettings();
  void refreshVoices();
  void updateCharacterCount();
  void updateSpeechParameters();
  void applyLineSpacing();
  void applyTheme(const QString &theme);
  void applyFont(const QString &fontName);
  void applyVoicePreset(const QString &preset);
  void startSpeech(const QString &text, SpeechPurpose purpose);
  void stopSpeech();
  void updateReadingFocus(qsizetype start, qsizetype length);
  void clearReadingFocus();
  void setStatus(const QString &message, bool isError = false);
  bool speechIsActive() const;
  double sliderValueToSpeechValue(int value) const;
  QString selectedVoiceKey() const;

  QSettings m_settings;
  QTimer m_draftSaveTimer;
  QTextToSpeech *m_speech = nullptr;
  QList<QVoice> m_voices;
  QString m_spokenText;
  QString m_theme = QStringLiteral("light");
  SpeechPurpose m_speechPurpose = SpeechPurpose::None;
  bool m_speechAvailable = false;
  bool m_wordProgressAvailable = false;
  bool m_applyingVoicePreset = false;
  bool m_trimmingText = false;

  QPlainTextEdit *m_editor = nullptr;
  QComboBox *m_voiceCombo = nullptr;
  QComboBox *m_themeCombo = nullptr;
  QComboBox *m_fontCombo = nullptr;
  QComboBox *m_voicePresetCombo = nullptr;
  QComboBox *m_focusModeCombo = nullptr;
  QSlider *m_rateSlider = nullptr;
  QSlider *m_pitchSlider = nullptr;
  QSlider *m_fontSizeSlider = nullptr;
  QSlider *m_lineSpacingSlider = nullptr;
  QLabel *m_characterCount = nullptr;
  QLabel *m_readingTime = nullptr;
  QLabel *m_rateValue = nullptr;
  QLabel *m_pitchValue = nullptr;
  QLabel *m_fontSizeValue = nullptr;
  QLabel *m_lineSpacingValue = nullptr;
  QPushButton *m_speakButton = nullptr;
  QPushButton *m_pauseButton = nullptr;
  QPushButton *m_previewButton = nullptr;
  QPushButton *m_exportButton = nullptr;
};
