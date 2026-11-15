#pragma once

#include <juce_gui_basics/juce_gui_basics.h>
#include <memory>
#include <vector>
#include "song/Song.h"
#include "practice/TabPlayer.h"
#include "practice/Judge.h"

// 传统 Guitar Pro 式谱面：
//   - 上面一行五线谱（高音谱号，吉他记谱高八度），下面六线谱
//   - 小节按行排开，播放时自动滚动
//   - 谱表上方是 Guitar Pro 的和弦名，谱表下方是同步歌词
//   - 右侧面板显示正在弹的和弦指型、歌词里写的和弦指型、当前歌词
class ScoreView : public juce::Component,
                  private juce::Timer
{
public:
    explicit ScoreView (TabPlayer& playerToUse);
    ~ScoreView() override;

    void setSong (std::shared_ptr<const Song> song, int trackIndex);
    void setTrack (int trackIndex);
    void setBarsPerSystem (int bars);
    int getBarsPerSystem() const { return barsPerSystem; }

    void setFrozenPosition (double beat);
    void setJudgeSession (std::shared_ptr<JudgeSession> session, bool wait);
    void setJudgeVisible (bool visible);

    void setFollowing (bool shouldFollow);
    bool isFollowing() const { return following; }
    void setJudgeEnabled (bool enabled);

    std::function<void (int)> onBarsPerSystemChanged;
    std::function<void()> onToggleJudge;

    void paint (juce::Graphics&) override;
    void resized() override;
    void mouseDown (const juce::MouseEvent&) override;
    void mouseWheelMove (const juce::MouseEvent&, const juce::MouseWheelDetails&) override;

private:
    struct Sys
    {
        int firstBar = 0, lastBar = -1;
        int y = 0, height = 0;
    };

    void timerCallback() override;
    void rebuildLayout();
    double currentBeat() const;
    int systemAt (int yInContent) const;
    int systemForBeat (double beat) const;
    juce::Rectangle<int> scoreArea() const;
    juce::Rectangle<int> panelArea() const;

    void paintScore (juce::Graphics&);
    void paintSystem (juce::Graphics&, const Sys&);
    void paintNotation (juce::Graphics&, const Sys&, juce::Rectangle<int> barArea,
                        const SongBar&, int barIndex, int trackIndex);
    void paintTab (juce::Graphics&, const Sys&, juce::Rectangle<int> barArea,
                   const SongBar&, int barIndex, int trackIndex);
    void paintChords (juce::Graphics&, const Sys&, juce::Rectangle<int> barArea,
                      const SongBar&, int barIndex, int trackIndex);
    void paintLyrics (juce::Graphics&, const Sys&);
    void paintPanel (juce::Graphics&);
    void paintChordDiagram (juce::Graphics&, juce::Rectangle<int> area, const std::vector<int>& frets,
                            bool valid, juce::Colour accentColour);
    void paintTrebleClef (juce::Graphics&, float x, float bottomY, float height);
    void paintKeySignature (juce::Graphics&, float x, float bottomY, float spacing);
    void paintTimeSignature (juce::Graphics&, float x, float bottomY, int numerator, int denominator);

    float staffYForStep (float staffBottomY, float spacing, int step) const;
    void drawLedgerLines (juce::Graphics&, float x, float staffBottomY, float spacing, int step) const;
    void drawAccidental (juce::Graphics&, float x, float y, int accidental);

    bool isFlatsKey() const;

    TabPlayer& player;
    std::shared_ptr<const Song> song;
    int track = 0;
    int barsPerSystem = 2;
    double frozenBeat = -1.0;

    std::vector<Sys> systems;
    int contentHeight = 0;
    int scrollY = 0;
    bool following = true;
    int lastFollowSystem = -1;

    juce::Rectangle<int> scoreBounds, panelBounds;
    juce::TextButton followButton, zoomInButton, zoomOutButton, judgeButton;
    void updateZoomButtons();

    std::shared_ptr<JudgeSession> judge;
    bool judgeVisible = true, waitMode = false;
    std::vector<float> barAccuracy;
    int framesSinceAccuracy = 0;

    juce::String cachedLyricNow, cachedLyricNext;

    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR (ScoreView)
};
