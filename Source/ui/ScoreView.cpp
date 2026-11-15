#include "ScoreView.h"
#include "Text.h"
#include <algorithm>
#include <array>
#include <cmath>

namespace
{
    const juce::Colour bg          { 0xff121417 };
    const juce::Colour paper       { 0xff181b21 };
    const juce::Colour ink         { 0xffe7e9ee };
    const juce::Colour dimInk      { 0xff9aa0a6 };
    const juce::Colour faintInk    { 0x557e8590 };
    const juce::Colour accent      { 0xff37b24d };
    const juce::Colour blue        { 0xff5b9bff };
    const juce::Colour chordBlue   { 0xff8ec5ff };
    const juce::Colour currentBar  { 0x1a5b9bff };

    const juce::Colour stringColour[] = {
        juce::Colour (0xffe8433f), juce::Colour (0xfff2c12e), juce::Colour (0xff3d8ff0),
        juce::Colour (0xfff07f2a), juce::Colour (0xff37b24d), juce::Colour (0xffa65be8),
        juce::Colour (0xff9aa0a6), juce::Colour (0xff7d8590)
    };

    juce::String stringLetter (int midi)
    {
        static const char* names[] = { "C", "C#", "D", "D#", "E", "F", "F#", "G", "G#", "A", "A#", "B" };
        return names[((midi % 12) + 12) % 12];
    }

    int durationIndex (double beats)
    {
        if (beats >= 3.5) return 4;      // whole
        if (beats >= 1.75) return 3;     // half
        if (beats >= 0.875) return 2;    // quarter
        if (beats >= 0.4375) return 1;   // eighth
        return 0;                        // 16th
    }

    juce::Colour accuracyColour (float a)
    {
        return a < 0.5f ? juce::Colour (0xffff4d4d).interpolatedWith (juce::Colour (0xffffc94d), a * 2.0f)
                        : juce::Colour (0xffffc94d).interpolatedWith (juce::Colour (0xff4ccf6b), (a - 0.5f) * 2.0f);
    }

    // 调号里每个字母（C D E F G A B）的升降
    std::array<int, 7> keyAccidentals (int fifths)
    {
        std::array<int, 7> acc {};
        static const int sharpOrder[] = { 3, 0, 4, 1, 5, 2, 6 };   // F C G D A E B
        static const int flatOrder[]  = { 6, 2, 5, 1, 4, 0, 3 };   // B E A D G C F
        const int n = juce::jlimit (0, 7, std::abs (fifths));
        for (int i = 0; i < n; ++i)
            acc[(size_t) (fifths >= 0 ? sharpOrder[i] : flatOrder[i])] = fifths >= 0 ? 1 : -1;
        return acc;
    }

    int letterStepFor (int midi, bool flats, int& accidental)
    {
        int octave = midi / 12 - 1;
        int pc = ((midi % 12) + 12) % 12;
        static const int sharpLetter[] = { 0, 0, 1, 1, 2, 3, 3, 4, 4, 5, 5, 6 };
        static const int flatLetter[]  = { 0, 1, 1, 2, 2, 3, 3, 4, 4, 5, 5, 6 };
        static const int sharpAcc[]    = { 0, 1, 0, 1, 0, 0, 1, 0, 1, 0, 1, 0 };
        static const int flatAcc[]     = { 0,-1, 0,-1, 0, 0,-1, 0,-1, 0,-1, 0 };
        const int letter = flats ? flatLetter[pc] : sharpLetter[pc];
        accidental = flats ? flatAcc[pc] : sharpAcc[pc];
        return octave * 7 + letter;
    }
}

ScoreView::ScoreView (TabPlayer& p) : player (p)
{
    setOpaque (true);
    followButton.setButtonText (TR ("Following", "跟随播放"));
    followButton.setTooltip (TR ("Keep the current bar on screen while playing", "播放时自动把当前小节滚到可见位置"));
    followButton.onClick = [this] { setFollowing (! following); };
    addAndMakeVisible (followButton);

    zoomInButton.setButtonText ("A+");
    zoomInButton.setTooltip (TR ("Bigger notes (fewer bars per line)", "放大（每行更少小节）"));
    zoomInButton.onClick = [this] { setBarsPerSystem (barsPerSystem - 1); };
    addAndMakeVisible (zoomInButton);

    zoomOutButton.setButtonText ("A-");
    zoomOutButton.setTooltip (TR ("Smaller notes (more bars per line)", "缩小（每行更多小节）"));
    zoomOutButton.onClick = [this] { setBarsPerSystem (barsPerSystem + 1); };
    addAndMakeVisible (zoomOutButton);

    judgeButton.setButtonText (TR ("Judge", "判定"));
    judgeButton.setTooltip (TR ("Judge your playing (Perfect / Good / wrong / miss)", "弹奏判定（Perfect / Good / 错音 / Miss）"));
    judgeButton.onClick = [this] { if (onToggleJudge) onToggleJudge(); };
    addAndMakeVisible (judgeButton);
    setJudgeEnabled (true);

    updateZoomButtons();
    startTimerHz (30);
}

ScoreView::~ScoreView() = default;

void ScoreView::setSong (std::shared_ptr<const Song> s, int trackIndex)
{
    song = std::move (s);
    track = trackIndex;
    scrollY = 0;
    lastFollowSystem = -1;
    barAccuracy.clear();
    setFollowing (true);
    rebuildLayout();
    repaint();
}

void ScoreView::setTrack (int trackIndex)
{
    track = trackIndex;
    barAccuracy.clear();
    rebuildLayout();
    repaint();
}

void ScoreView::setFrozenPosition (double beat)
{
    frozenBeat = beat;
    if (song != nullptr && ! systems.empty())
    {
        const int sys = systemForBeat (beat);
        if (sys >= 0)
            scrollY = juce::jlimit (0, juce::jmax (0, contentHeight - scoreBounds.getHeight()),
                                    systems[(size_t) sys].y - 8);
    }
    repaint();
}

void ScoreView::setBarsPerSystem (int bars)
{
    const int next = juce::jlimit (1, 4, bars);
    if (next == barsPerSystem)
    {
        updateZoomButtons();
        return;
    }
    barsPerSystem = next;
    rebuildLayout();
    updateZoomButtons();
    if (onBarsPerSystemChanged != nullptr)
        onBarsPerSystemChanged (barsPerSystem);
    repaint();
}

void ScoreView::updateZoomButtons()
{
    zoomInButton.setEnabled (barsPerSystem > 1);
    zoomOutButton.setEnabled (barsPerSystem < 4);
}

void ScoreView::setJudgeSession (std::shared_ptr<JudgeSession> session, bool wait)
{
    judge = std::move (session);
    waitMode = wait;
    barAccuracy.clear();
    repaint();
}

void ScoreView::setJudgeVisible (bool visible)
{
    judgeVisible = visible;
    if (! visible) barAccuracy.clear();
    judgeButton.setButtonText (visible ? TR ("Judge on", "判定开") : TR ("Judge off", "判定关"));
    judgeButton.setColour (juce::TextButton::buttonColourId,
                           visible ? accent.darker (0.35f) : juce::Colour (0xff30343b));
    repaint();
}

void ScoreView::setJudgeEnabled (bool enabled)
{
    setJudgeVisible (enabled);
}

void ScoreView::setFollowing (bool shouldFollow)
{
    following = shouldFollow;
    lastFollowSystem = -1;
    followButton.setButtonText (following ? TR ("Following", "跟随播放") : TR ("Follow", "跟随"));
    followButton.setColour (juce::TextButton::buttonColourId, following ? accent.darker (0.35f) : juce::Colour (0xff30343b));
    repaint();
}

void ScoreView::resized()
{
    auto area = getLocalBounds();
    const int panelW = juce::jlimit (210, 300, area.getWidth() / 3);
    panelBounds = area.removeFromRight (panelW).reduced (8, 0);
    scoreBounds = area.reduced (8, 0);

    const int buttonY = panelBounds.getBottom() - 30;
    zoomOutButton.setBounds (panelBounds.getRight() - 68, buttonY, 30, 24);
    zoomInButton.setBounds (panelBounds.getRight() - 34, buttonY, 30, 24);
    judgeButton.setBounds (panelBounds.getRight() - 138, buttonY, 66, 24);
    followButton.setBounds (panelBounds.getX(), buttonY, panelBounds.getWidth() - 146, 24);
    rebuildLayout();
}

void ScoreView::rebuildLayout()
{
    systems.clear();
    contentHeight = 0;
    if (song == nullptr || song->bars.empty())
    {
        scrollY = 0;
        return;
    }

    const int strings = (juce::isPositiveAndBelow (track, (int) song->tracks.size()))
                          ? juce::jmax (1, song->tracks[(size_t) track].stringCount()) : 6;
    const int tabSpacing = strings > 7 ? 11 : 13;
    const int sysH = 106 + (strings - 1) * tabSpacing + 18 + 46;

    int i = 0;
    int y = 0;
    while (i < (int) song->bars.size())
    {
        int end = juce::jmin ((int) song->bars.size(), i + barsPerSystem);
        // 段落开头尽量另起一行
        for (int k = i + 1; k < end; ++k)
            if (song->bars[(size_t) k].section.isNotEmpty())
            {
                end = k;
                break;
            }
        Sys s;
        s.firstBar = i;
        s.lastBar = end - 1;
        s.y = y;
        s.height = sysH;
        systems.push_back (s);
        y += sysH;
        i = end;
    }
    contentHeight = y;
    scrollY = juce::jlimit (0, juce::jmax (0, contentHeight - scoreBounds.getHeight()), scrollY);
}

double ScoreView::currentBeat() const
{
    return frozenBeat >= 0.0 ? frozenBeat : player.getPosition();
}

int ScoreView::systemAt (int yInContent) const
{
    for (int i = 0; i < (int) systems.size(); ++i)
        if (yInContent >= systems[(size_t) i].y && yInContent < systems[(size_t) i].y + systems[(size_t) i].height)
            return i;
    return -1;
}

int ScoreView::systemForBeat (double beat) const
{
    if (song == nullptr || song->bars.empty()) return -1;
    const int bar = juce::jlimit (0, (int) song->bars.size() - 1, song->barIndexAt (beat));
    for (int i = 0; i < (int) systems.size(); ++i)
        if (bar >= systems[(size_t) i].firstBar && bar <= systems[(size_t) i].lastBar)
            return i;
    return -1;
}

juce::Rectangle<int> ScoreView::scoreArea() const  { return scoreBounds; }
juce::Rectangle<int> ScoreView::panelArea() const  { return panelBounds; }

void ScoreView::timerCallback()
{
    if (frozenBeat >= 0.0) return;

    const bool playing = player.isPlaying() || player.isCountingIn();
    if (judge != nullptr && judgeVisible)
    {
        if (++framesSinceAccuracy > 10 || barAccuracy.size() != (song != nullptr ? song->bars.size() : 0))
        {
            barAccuracy = judge->perBarAccuracy();
            framesSinceAccuracy = 0;
        }
    }

    if (! playing)
        return;

    if (following)
    {
        // 进入下一行（下一“页”）时整行翻过去，而不是等播放头跑到屏幕底下
        const int sys = systemForBeat (currentBeat());
        if (sys >= 0 && sys != lastFollowSystem)
        {
            const auto& s = systems[(size_t) sys];
            const int viewH = juce::jmax (1, scoreBounds.getHeight());
            scrollY = juce::jlimit (0, juce::jmax (0, contentHeight - viewH), s.y - 8);
            lastFollowSystem = sys;
            repaint();
        }
    }
    repaint();
}

void ScoreView::paint (juce::Graphics& g)
{
    g.fillAll (bg);
    g.setColour (paper);
    g.fillRoundedRectangle (scoreBounds.toFloat(), 8.0f);
    g.fillRoundedRectangle (panelBounds.toFloat(), 8.0f);

    if (song == nullptr || ! juce::isPositiveAndBelow (track, (int) song->tracks.size()))
    {
        g.setColour (ink.withAlpha (0.55f));
        g.setFont (juce::FontOptions (17.0f));
        g.drawText (TR ("Open a tab to see the score", "打开一个谱子就能看到五线谱和六线谱"),
                    scoreBounds, juce::Justification::centred);
        return;
    }

    paintScore (g);
    paintPanel (g);
}

void ScoreView::paintScore (juce::Graphics& g)
{
    juce::Graphics::ScopedSaveState save (g);
    g.reduceClipRegion (scoreBounds);

    const int viewTop = scoreBounds.getY();
    const int viewBottom = scoreBounds.getBottom();
    for (const auto& s : systems)
    {
        const int top = viewTop + s.y - scrollY;
        if (top + s.height < viewTop || top > viewBottom)
            continue;
        paintSystem (g, s);
    }

    // 滚动条
    if (contentHeight > scoreBounds.getHeight())
    {
        const float frac = (float) scrollY / (float) juce::jmax (1, contentHeight);
        const float visible = (float) scoreBounds.getHeight() / (float) juce::jmax (1, contentHeight);
        const int trackH = juce::jmax (18, (int) (visible * scoreBounds.getHeight()));
        const int trackY = scoreBounds.getY() + (int) (frac * (scoreBounds.getHeight() - trackH));
        g.setColour (juce::Colours::white.withAlpha (0.12f));
        g.fillRoundedRectangle ((float) scoreBounds.getRight() - 5.0f, (float) trackY, 3.0f, (float) trackH, 1.5f);
    }
}

void ScoreView::paintSystem (juce::Graphics& g, const Sys& sys)
{
    const int y = scoreBounds.getY() + sys.y - scrollY;
    const int left = scoreBounds.getX() + 56;
    const int right = scoreBounds.getRight() - 10;
    const int barCount = sys.lastBar - sys.firstBar + 1;
    if (barCount <= 0 || right <= left) return;

    const float barW = (float) (right - left) / (float) barCount;
    const auto& tr = song->tracks[(size_t) track];
    const int strings = juce::jmax (1, tr.stringCount());
    const int tabSpacing = strings > 7 ? 11 : 13;

    const int notationBottom = y + 86;
    const float notationSpacing = 11.0f;
    const int tabTop = y + 106;
    const int lyricTop = tabTop + (strings - 1) * tabSpacing + 18;

    // ---- 段落 / 谱号 / 调号 / 拍号 -------------------------------------------
    const auto& firstBar = song->bars[(size_t) sys.firstBar];
    if (firstBar.section.isNotEmpty())
    {
        g.setColour (blue.withAlpha (0.95f));
        g.setFont (juce::FontOptions (14.0f, juce::Font::bold));
        g.drawText (firstBar.section, scoreBounds.getX() + 8, y + 1, 170, 18, juce::Justification::centredLeft);
    }
    else if (sys.firstBar == 0)
    {
        g.setColour (dimInk);
        g.setFont (juce::FontOptions (14.0f));
        g.drawText (song->title, scoreBounds.getX() + 8, y + 1, 220, 18, juce::Justification::centredLeft);
    }

    paintTrebleClef (g, (float) scoreBounds.getX() + 8.0f, (float) notationBottom, 50.0f);
    paintKeySignature (g, (float) scoreBounds.getX() + 32.0f, (float) notationBottom, notationSpacing);
    paintTimeSignature (g, (float) scoreBounds.getX() + 47.0f, (float) notationBottom,
                        firstBar.numerator, firstBar.denominator);

    // 弦名（左边）：传统六线谱写法 e B G D A E，不用游戏式的彩色圆球
    for (int s = 0; s < strings; ++s)
    {
        const float sy = (float) (tabTop + s * tabSpacing);
        const auto c = stringColour[juce::jlimit (0, 7, s)];
        g.setColour (c.withAlpha (0.8f));
        g.fillEllipse ((float) scoreBounds.getX() + 8.0f, sy - 3.0f, 6.0f, 6.0f);
        if (s < (int) tr.tuning.size())
        {
            const auto letter = stringLetter (tr.tuning[(size_t) s]);
            g.setColour (ink.withAlpha (0.8f));
            g.setFont (juce::FontOptions (12.0f, juce::Font::bold));
            g.drawText (s == 0 ? letter.toLowerCase() : letter, scoreBounds.getX() + 18, (int) sy - 10, 24, 20,
                        juce::Justification::centredLeft);
        }
    }
    if (tr.capo > 0)
    {
        g.setColour (dimInk.withAlpha (0.75f));
        g.setFont (juce::FontOptions (11.0f));
        g.drawText (TR ("Capo ", "变调夹 ") + juce::String (tr.capo), scoreBounds.getX() + 2, tabTop + strings * tabSpacing, 62, 16,
                    juce::Justification::centredLeft);
    }

    // ---- 五线谱 / 六线谱的横线 ------------------------------------------------
    const int scoreRight = right;
    for (int line = 0; line < 5; ++line)
    {
        const float ly = (float) notationBottom - (float) line * notationSpacing;
        g.setColour (faintInk);
        g.fillRect ((float) scoreBounds.getX() + 54.0f, ly, (float) scoreRight - (float) scoreBounds.getX() - 54.0f, 1.0f);
    }
    for (int s = 0; s < strings; ++s)
    {
        const float ly = (float) (tabTop + s * tabSpacing);
        g.setColour (faintInk.withAlpha (0.8f));
        g.fillRect ((float) scoreBounds.getX() + 46.0f, ly, (float) scoreRight - (float) scoreBounds.getX() - 46.0f, 1.0f);
    }

    // ---- 当前小节底色 / A-B 循环 -----------------------------------------------
    const double loopA = player.getLoopA(), loopB = player.getLoopB();
    const bool looping = player.isLooping();
    const double nowBeat = currentBeat();

    for (int b = sys.firstBar; b <= sys.lastBar; ++b)
    {
        const auto& bar = song->bars[(size_t) b];
        const float bx = (float) left + (float) (b - sys.firstBar) * barW;
        const auto barRect = juce::Rectangle<float> (bx, (float) y + 24.0f, barW - 1.0f, (float) (lyricTop - y - 24));

        if (bar.start <= nowBeat && nowBeat < bar.start + bar.length)
        {
            g.setColour (currentBar);
            g.fillRoundedRectangle (barRect, 3.0f);
        }

        if (looping && loopB > loopA)
        {
            const double a = juce::jmax (loopA, bar.start);
            const double bEnd = juce::jmin (loopB, bar.start + bar.length);
            if (bEnd > a)
            {
                const float x0 = bx + (float) ((a - bar.start) / bar.length) * barW;
                const float x1 = bx + (float) ((bEnd - bar.start) / bar.length) * barW;
                g.setColour (accent.withAlpha (0.10f));
                g.fillRect (juce::Rectangle<float> (x0, (float) y + 24.0f, x1 - x0, (float) (lyricTop - y - 24)));
            }
        }

        // 小节线和编号
        g.setColour (ink.withAlpha (0.30f));
        g.fillRect (bx + barW - 1.0f, (float) y + 26.0f, 1.0f, (float) (tabTop + (strings - 1) * tabSpacing - y - 26 + 6));
        g.setColour (dimInk.withAlpha (0.75f));
        g.setFont (juce::FontOptions (11.0f));
        g.drawText (juce::String (bar.sourceIndex + 1), (int) bx + 3, y + 23, 40, 14, juce::Justification::centredLeft);

        // 命中率色带：只显示当前小节附近，避免整页都是红色
        const int currentBarForAccuracy = song->barIndexAt (nowBeat);
        if (judgeVisible && ! barAccuracy.empty() && b < (int) barAccuracy.size()
            && barAccuracy[(size_t) b] >= 0.0f
            && currentBarForAccuracy >= 0 && std::abs (b - currentBarForAccuracy) <= 3)
        {
            g.setColour (accuracyColour (barAccuracy[(size_t) b]).withAlpha (0.55f));
            g.fillRect (bx, (float) y + 20.0f, barW - 1.0f, 2.0f);
        }

        paintChords (g, sys, juce::Rectangle<int> ((int) bx, y, (int) barW, sys.height), bar, b, track);
        paintNotation (g, sys, juce::Rectangle<int> ((int) bx, y, (int) barW, sys.height), bar, b, track);
        paintTab (g, sys, juce::Rectangle<int> ((int) bx, y, (int) barW, sys.height), bar, b, track);
    }

    // 五线谱两端的小节线要一直画到谱表底
    g.setColour (ink.withAlpha (0.35f));
    g.fillRect ((float) left, (float) notationBottom - 4.0f * notationSpacing, 1.0f,
                (float) (tabTop + (strings - 1) * tabSpacing) - ((float) notationBottom - 4.0f * notationSpacing) + 2.0f);

    // 播放头
    if (nowBeat >= song->bars[(size_t) sys.firstBar].start
        && nowBeat <= song->bars[(size_t) sys.lastBar].start + song->bars[(size_t) sys.lastBar].length)
    {
        const int barIdx = song->barIndexAt (nowBeat);
        if (barIdx >= sys.firstBar && barIdx <= sys.lastBar)
        {
            const auto& bar = song->bars[(size_t) barIdx];
            const float bx = (float) left + (float) (barIdx - sys.firstBar) * barW
                             + (float) ((nowBeat - bar.start) / juce::jmax (1.0e-9, bar.length)) * barW;
            g.setColour (juce::Colours::white.withAlpha (0.9f));
            g.fillRect (bx - 1.0f, (float) y + 24.0f, 2.0f, (float) (tabTop + (strings - 1) * tabSpacing - y - 20));
            juce::Path tri;
            tri.addTriangle (bx - 5.0f, (float) y + 22.0f, bx + 5.0f, (float) y + 22.0f, bx, (float) y + 29.0f);
            g.fillPath (tri);
        }
    }

    paintLyrics (g, sys);
}

void ScoreView::paintChords (juce::Graphics& g, const Sys& sys, juce::Rectangle<int> barArea,
                             const SongBar& bar, int barIndex, int trackIndex)
{
    juce::ignoreUnused (sys, barIndex);
    const auto& tr = song->tracks[(size_t) trackIndex];
    float lastX = -1000.0f;
    for (const auto& c : tr.chords)
    {
        if (c.start < bar.start || c.start >= bar.start + bar.length)
            continue;
        const float frac = (float) ((c.start - bar.start) / juce::jmax (1.0e-9, bar.length));
        const float x = (float) barArea.getX() + frac * (float) barArea.getWidth();

        g.setColour (chordBlue.withAlpha (0.95f));
        g.setFont (juce::FontOptions (13.5f, juce::Font::bold));
        const int nameW = juce::GlyphArrangement::getStringWidthInt (g.getCurrentFont(), c.name);

        if (x - 2.0f < lastX + 18.0f)
            continue;
        g.drawText (c.name, (int) x + 2, barArea.getY() + 2, juce::jmax (48, nameW + 10), 20,
                    juce::Justification::centredLeft);
        g.setColour (chordBlue.withAlpha (0.25f));
        g.fillRect (x + 1.0f, (float) barArea.getY() + 22.0f, 1.0f, 6.0f);
        lastX = x + (float) nameW;
    }
}

void ScoreView::paintNotation (juce::Graphics& g, const Sys& sys, juce::Rectangle<int> barArea,
                               const SongBar& bar, int barIndex, int trackIndex)
{
    juce::ignoreUnused (sys, barIndex);
    const auto& tr = song->tracks[(size_t) trackIndex];
    const auto& notes = tr.notes;
    if (notes.empty()) return;

    const float staffBottom = (float) (scoreBounds.getY() + sys.y - scrollY + 86);
    const float spacing = 11.0f;
    const bool flats = isFlatsKey();

    const auto begin = std::lower_bound (notes.begin(), notes.end(), bar.start,
                                         [] (const SongNote& n, double b) { return n.start < b; });
    auto end = begin;
    while (end != notes.end() && end->start < bar.start + bar.length - 1.0e-6) ++end;

    // 每小节重置临时升降号
    std::array<int, 7> lastAcc = keyAccidentals (song->keyFifths);

    for (auto it = begin; it != end; )
    {
        const double start = it->start;
        auto groupEnd = it;
        while (groupEnd != end && std::abs (groupEnd->start - start) < 1.0e-6) ++groupEnd;

        const float frac = (float) ((start - bar.start) / juce::jmax (1.0e-9, bar.length));
        const float x = (float) barArea.getX() + 7.0f + frac * juce::jmax (8.0f, (float) barArea.getWidth() - 14.0f);

        struct Head { int step; int acc; int midi; int noteIndex; };
        std::vector<Head> heads;
        for (auto n = it; n != groupEnd; ++n)
        {
            int acc = 0;
            const int step = letterStepFor (n->midi + 12, flats, acc);
            heads.push_back ({ step, acc, n->midi + 12, (int) std::distance (notes.begin(), n) });
        }
        if (heads.empty()) { it = groupEnd; continue; }

        std::sort (heads.begin(), heads.end(), [] (const Head& a, const Head& b) { return a.step < b.step; });
        const int lo = heads.front().step, hi = heads.back().step;
        const float avg = (float) (lo + hi) * 0.5f;
        const bool stemUp = avg < 34.0f;
        const double beats = juce::jmax (0.0625, it->length);
        const int dur = durationIndex (beats);

        // 符干（全音符没有符干）
        const float stemX = x + 5.3f;
        const float hiY = staffYForStep (staffBottom, spacing, hi);
        const float loY = staffYForStep (staffBottom, spacing, lo);
        const float stemEndY = stemUp ? hiY - 3.0f * spacing : loY + 3.0f * spacing;
        const float stemStartY = stemUp ? loY : hiY;

        if (dur < 4)
        {
            g.setColour (ink.withAlpha (0.9f));
            g.fillRect (stemX, juce::jmin (stemStartY, stemEndY), 1.1f, std::abs (stemEndY - stemStartY));
        }

        // 符尾
        if (dur <= 1)
        {
            const float flagY = stemEndY;
            for (int f = 0; f <= (dur == 0 ? 1 : 0); ++f)
            {
                juce::Path flag;
                const float dir = stemUp ? 1.0f : -1.0f;
                const float fy = flagY + dir * (float) f * 4.0f;
                flag.startNewSubPath (stemX, fy);
                flag.cubicTo (stemX + 6.0f, fy + 1.0f, stemX + 7.0f, fy + 5.0f, stemX + 2.0f, fy + 8.0f);
                g.setColour (ink.withAlpha (0.9f));
                g.strokePath (flag, juce::PathStrokeType (1.2f));
            }
        }

        // 符头 / 升号降号 / 加线
        for (const auto& h : heads)
        {
            const float hy = staffYForStep (staffBottom, spacing, h.step);
            drawLedgerLines (g, x, staffBottom, spacing, h.step);

            const int letter = ((h.step % 7) + 7) % 7;
            if (h.acc != lastAcc[(size_t) letter])
            {
                drawAccidental (g, x - 9.0f, hy, h.acc);
                lastAcc[(size_t) letter] = h.acc;
            }

            const float w = 11.0f, hh = 7.6f;
            if (dur >= 3)
            {
                g.setColour (ink.withAlpha (0.95f));
                g.drawEllipse (x - w * 0.5f, hy - hh * 0.5f, w, hh, 1.3f);
            }
            else
            {
                g.setColour (ink.withAlpha (0.95f));
                g.fillEllipse (x - w * 0.5f, hy - hh * 0.5f, w, hh);
            }
        }
        it = groupEnd;
    }
}

void ScoreView::paintTab (juce::Graphics& g, const Sys& sys, juce::Rectangle<int> barArea,
                          const SongBar& bar, int barIndex, int trackIndex)
{
    juce::ignoreUnused (barIndex);
    const auto& tr = song->tracks[(size_t) trackIndex];
    const auto& notes = tr.notes;
    if (notes.empty()) return;

    const int strings = juce::jmax (1, tr.stringCount());
    const int tabSpacing = strings > 7 ? 11 : 13;
    const int tabTop = scoreBounds.getY() + sys.y - scrollY + 106;

    const auto begin = std::lower_bound (notes.begin(), notes.end(), bar.start,
                                         [] (const SongNote& n, double b) { return n.start < b; });
    auto end = begin;
    while (end != notes.end() && end->start < bar.start + bar.length - 1.0e-6) ++end;

    for (auto it = begin; it != end; )
    {
        const double start = it->start;
        auto groupEnd = it;
        while (groupEnd != end && std::abs (groupEnd->start - start) < 1.0e-6) ++groupEnd;

        const float frac = (float) ((start - bar.start) / juce::jmax (1.0e-9, bar.length));
        const float x = (float) barArea.getX() + 7.0f + frac * juce::jmax (8.0f, (float) barArea.getWidth() - 14.0f);

        for (auto n = it; n != groupEnd; ++n)
        {
            if (! juce::isPositiveAndBelow (n->string, strings))
                continue;
            const float y = (float) (tabTop + n->string * tabSpacing);
            const juce::String label = n->dead ? juce::String::fromUTF8 ("\xc3\x97") : juce::String (n->fret);
            const float boxW = juce::jmax (20.0f, 10.0f + 9.0f * (float) label.length());

            // 音的时值：一条淡淡的横线
            if (n->length > 0.9 && (groupEnd == end || groupEnd->start > start + 0.9))
            {
                const float xEnd = (float) barArea.getX() + 7.0f
                                   + (float) ((juce::jmin (start + n->length, bar.start + bar.length) - bar.start)
                                              / juce::jmax (1.0e-9, bar.length)) * juce::jmax (8.0f, (float) barArea.getWidth() - 14.0f);
                g.setColour (ink.withAlpha (0.16f));
                g.fillRect (x + boxW * 0.5f, y - 1.0f, juce::jmax (0.0f, xEnd - x - boxW * 0.5f), 2.0f);
            }

            auto box = juce::Rectangle<float> (x - boxW * 0.5f, y - 9.0f, boxW, 18.0f);
            g.setColour (bg.withAlpha (0.94f));
            g.fillRoundedRectangle (box, 4.0f);
            g.setColour (ink.withAlpha (0.28f));
            g.drawRoundedRectangle (box, 4.0f, 0.8f);
            g.setColour (ink);
            g.setFont (juce::FontOptions (13.0f, juce::Font::bold));
            g.drawText (label, box, juce::Justification::centred);

            // 判定结果：只在正在弹的小节里画一个小圆点，过去的红框太吵
            if (judge != nullptr && judgeVisible)
            {
                const int currentBar = song->barIndexAt (currentBeat());
                if (currentBar >= 0 && song->barIndexAt (n->start) == currentBar)
                {
                    const int ni = (int) std::distance (notes.begin(), n);
                    if (ni < (int) judge->noteToEvent.size() && judge->noteToEvent[(size_t) ni] >= 0)
                    {
                        const auto v = judge->verdictOf (judge->noteToEvent[(size_t) ni]);
                        if (v == Verdict::miss || v == Verdict::wrongNote)
                        {
                            const auto vc = v == Verdict::miss ? juce::Colour (0xffff4d4d) : juce::Colour (0xffff8a3d);
                            g.setColour (vc.withAlpha (0.95f));
                            g.fillEllipse (box.getRight() - 5.0f, box.getY() - 2.0f, 7.0f, 7.0f);
                            g.fillRect (box.getX(), box.getBottom() - 1.0f, box.getWidth(), 1.5f);
                        }
                        else if (v == Verdict::perfect || v == Verdict::good)
                        {
                            g.setColour ((v == Verdict::perfect ? juce::Colour (0xffffd34d) : juce::Colour (0xff5dd879)).withAlpha (0.85f));
                            g.fillEllipse (box.getRight() - 5.0f, box.getY() - 2.0f, 6.0f, 6.0f);
                        }
                    }
                }
            }

            // 技巧
            juce::String tag;
            if (n->hammerPull) tag << "H";
            if (n->palmMute) tag << "PM";
            if (n->slideIn) tag << "/";
            if (n->vibrato) tag << "~";
            if (tag.isNotEmpty())
            {
                g.setColour (dimInk);
                g.setFont (juce::FontOptions (10.0f, juce::Font::bold));
                g.drawText (tag, (int) x - 20, (int) y - 22, 40, 12, juce::Justification::centred);
            }
        }
        it = groupEnd;
    }
}

void ScoreView::paintLyrics (juce::Graphics& g, const Sys& sys)
{
    if (song->lyrics.empty()) return;

    const int left = scoreBounds.getX() + 56;
    const int right = scoreBounds.getRight() - 10;
    const int barCount = sys.lastBar - sys.firstBar + 1;
    if (barCount <= 0 || right <= left) return;
    const float barW = (float) (right - left) / (float) barCount;

    const int strings = (juce::isPositiveAndBelow (track, (int) song->tracks.size()))
                          ? juce::jmax (1, song->tracks[(size_t) track].stringCount()) : 6;
    const int tabSpacing = strings > 7 ? 11 : 13;
    const int lyricTop = scoreBounds.getY() + sys.y - scrollY + 106 + (strings - 1) * tabSpacing + 18;

    const double sysStart = song->bars[(size_t) sys.firstBar].start;
    const auto& lastBar = song->bars[(size_t) sys.lastBar];
    const double sysEnd = lastBar.start + lastBar.length;

    std::vector<float> rowRight;
    const double now = currentBeat();

    for (const auto& line : song->lyrics)
    {
        if (line.start < sysStart || line.start >= sysEnd)
            continue;

        const int barIdx = song->barIndexAt (line.start);
        if (barIdx < sys.firstBar || barIdx > sys.lastBar)
            continue;
        const auto& bar = song->bars[(size_t) barIdx];
        const float x = (float) left + (float) (barIdx - sys.firstBar) * barW
                        + (float) ((line.start - bar.start) / juce::jmax (1.0e-9, bar.length)) * barW;

        int row = 0;
        while (row < (int) rowRight.size() && x < rowRight[(size_t) row] + 18.0f) ++row;
        if (row >= 2) continue;
        if (row == (int) rowRight.size()) rowRight.push_back (-1000.0f);

        const int lineY = lyricTop + row * 20;
        const bool isNow = line.start <= now && now < line.end;

        // 和弦名（像截图里一样写在歌词上方）
        for (const auto& c : line.chords)
        {
            const double at = line.start + c.offset;
            if (at < sysStart || at > sysEnd) continue;
            const int cb = song->barIndexAt (at);
            if (cb < sys.firstBar || cb > sys.lastBar) continue;
            const auto& cbar = song->bars[(size_t) cb];
            const float cx = (float) left + (float) (cb - sys.firstBar) * barW
                             + (float) ((at - cbar.start) / juce::jmax (1.0e-9, cbar.length)) * barW;
            g.setColour (isNow ? chordBlue : chordBlue.withAlpha (0.55f));
            g.setFont (juce::FontOptions (11.5f, juce::Font::bold));
            g.drawText (c.name, (int) cx, lineY - 16, 90, 14, juce::Justification::centredLeft);
        }

        g.setColour (isNow ? ink : dimInk.withAlpha (0.85f));
        g.setFont (juce::FontOptions (14.5f, isNow ? juce::Font::bold : juce::Font::plain));
        const int avail = juce::jmax (20, right - (int) x - 4);
        g.drawText (line.text, (int) x, lineY, avail, 18, juce::Justification::centredLeft, true);
        rowRight[(size_t) row] = x + (float) avail;
    }
}

void ScoreView::paintPanel (juce::Graphics& g)
{
    juce::Graphics::ScopedSaveState save (g);
    g.reduceClipRegion (panelBounds);
    auto area = panelBounds.reduced (10, 10);
    const double now = currentBeat();
    const auto& tr = song->tracks[(size_t) track];
    const int barIdx = song->barIndexAt (now);

    // 段落 / 小节
    g.setColour (dimInk);
    g.setFont (juce::FontOptions (11.5f, juce::Font::bold));
    g.drawText (TR ("SECTION", "段落"), area.getX(), area.getY(), area.getWidth(), 14, juce::Justification::centredLeft);
    g.setColour (ink);
    g.setFont (juce::FontOptions (16.0f, juce::Font::bold));
    juce::String section;
    for (int i = barIdx; i >= 0; --i)
        if (song->bars[(size_t) i].section.isNotEmpty())
        {
            section = song->bars[(size_t) i].section;
            break;
        }
    g.drawText (section.isNotEmpty() ? section : TR ("—", "—"), area.getX(), area.getY() + 14, area.getWidth(), 18,
                juce::Justification::centredLeft);
    g.setColour (dimInk);
    g.setFont (juce::FontOptions (12.0f));
    g.drawText (TR ("Bar ", "第 ") + juce::String (barIdx >= 0 ? song->bars[(size_t) barIdx].sourceIndex + 1 : 0)
                    + " / " + juce::String (song->bars.empty() ? 0 : song->bars.back().sourceIndex + 1),
                area.getX(), area.getY() + 32, area.getWidth(), 14, juce::Justification::centredLeft);

    // 当前 Guitar Pro 和弦
    int y = area.getY() + 50;
    const auto* active = (const SongChord*) nullptr;
    for (const auto& c : tr.chords)
        if (c.start <= now + 1.0e-6) active = &c;
        else break;
    if (active != nullptr && now < active->start + active->length + 1.0e-6)
    {
        g.setColour (dimInk);
        g.setFont (juce::FontOptions (11.5f, juce::Font::bold));
        g.drawText (TR ("TAB CHORD", "谱面和弦"), area.getX(), y, area.getWidth(), 14, juce::Justification::centredLeft);
        g.setColour (chordBlue);
        g.setFont (juce::FontOptions (27.0f, juce::Font::bold));
        g.drawText (active->name, area.getX(), y + 11, area.getWidth(), 26, juce::Justification::centredLeft);
        paintChordDiagram (g, { area.getX(), y + 42, area.getWidth(), 80 }, active->frets, active->hasShape, chordBlue);
        y += 124;
    }
    else
    {
        g.setColour (dimInk);
        g.setFont (juce::FontOptions (11.5f, juce::Font::bold));
        g.drawText (TR ("TAB CHORD", "谱面和弦"), area.getX(), y, area.getWidth(), 14, juce::Justification::centredLeft);
        g.setColour (dimInk.withAlpha (0.6f));
        g.setFont (juce::FontOptions (15.0f));
        g.drawText (TR ("—", "—"), area.getX(), y + 13, area.getWidth(), 20, juce::Justification::centredLeft);
        y += 42;
    }

    // 当前歌词行 / 歌词里写的和弦
    const SongLyricLine* lyric = nullptr;
    const SongLyricLine* nextLyric = nullptr;
    for (const auto& l : song->lyrics)
    {
        if (l.start <= now && now < l.end) lyric = &l;
        if (l.start > now && nextLyric == nullptr) nextLyric = &l;
    }

    if (lyric != nullptr)
    {
        const LyricChord* chartChord = nullptr;
        for (const auto& c : lyric->chords)
            if (lyric->start + c.offset <= now + 1.0e-6) chartChord = &c;
            else break;

        if (chartChord != nullptr)
        {
            g.setColour (dimInk);
            g.setFont (juce::FontOptions (11.5f, juce::Font::bold));
            g.drawText (TR ("CHORD IN YOUR CHART", "你谱子上的和弦"), area.getX(), y, area.getWidth(), 14,
                        juce::Justification::centredLeft);
            g.setColour (accent);
            g.setFont (juce::FontOptions (23.0f, juce::Font::bold));
            g.drawText (chartChord->name, area.getX(), y + 11, area.getWidth(), 23, juce::Justification::centredLeft);
            paintChordDiagram (g, { area.getX(), y + 38, area.getWidth(), 72 }, chartChord->frets,
                               ! chartChord->frets.empty(), accent);
            y += 114;
        }
    }

    // 歌词
    if (lyric != nullptr)
    {
        g.setColour (dimInk);
        g.setFont (juce::FontOptions (11.5f, juce::Font::bold));
        g.drawText (TR ("LYRICS", "歌词"), area.getX(), y, area.getWidth(), 14, juce::Justification::centredLeft);
        g.setColour (ink);
        g.setFont (juce::FontOptions (16.0f, juce::Font::bold));
        const int lyricsH = juce::jlimit (20, 70, area.getBottom() - y - 52);
        g.drawFittedText (lyric->text, area.getX(), y + 13, area.getWidth(), lyricsH,
                          juce::Justification::topLeft, 4, 1.0f);
        y += lyricsH + 18;
    }
    else
    {
        g.setColour (dimInk);
        g.setFont (juce::FontOptions (11.5f, juce::Font::bold));
        g.drawText (TR ("LYRICS", "歌词"), area.getX(), y, area.getWidth(), 14, juce::Justification::centredLeft);
        g.setColour (dimInk.withAlpha (0.6f));
        g.setFont (juce::FontOptions (12.5f));
        g.drawText (TR ("(no synced lyrics for this bar)", "（这一小节没有同步歌词）"), area.getX(), y + 14,
                    area.getWidth(), 18, juce::Justification::centredLeft);
        y += 36;
    }

    if (nextLyric != nullptr && y < area.getBottom() - 46)
    {
        g.setColour (dimInk.withAlpha (0.6f));
        g.setFont (juce::FontOptions (12.5f));
        g.drawText (TR ("Next: ", "下一句：") + nextLyric->text, area.getX(), y, area.getWidth(),
                    juce::jmax (18, area.getBottom() - y - 32), juce::Justification::topLeft, true);
    }
}

void ScoreView::paintChordDiagram (juce::Graphics& g, juce::Rectangle<int> area, const std::vector<int>& frets,
                                   bool valid, juce::Colour accentColour)
{
    if (! valid || frets.empty())
    {
        g.setColour (dimInk.withAlpha (0.55f));
        g.setFont (juce::FontOptions (12.5f));
        g.drawText (TR ("no diagram", "没有指型"), area, juce::Justification::centred);
        return;
    }

    const int strings = (int) frets.size();
    const int rows = 5;
    auto r = area.reduced (10, 6).toFloat();
    const float gridW = juce::jmin (r.getWidth(), 150.0f);
    const float gridH = juce::jmin (r.getHeight(), 100.0f);
    const float x0 = r.getCentreX() - gridW * 0.5f;
    const float y0 = r.getCentreY() - gridH * 0.5f;

    g.setColour (ink.withAlpha (0.5f));
    for (int i = 0; i < strings; ++i)
    {
        const float x = x0 + gridW * (float) i / (float) juce::jmax (1, strings - 1);
        g.drawLine (x, y0, x, y0 + gridH, 1.0f);
    }
    for (int i = 0; i <= rows; ++i)
    {
        const float yy = y0 + gridH * (float) i / (float) rows;
        g.drawLine (x0, yy, x0 + gridW, yy, i == 0 ? 1.8f : 0.8f);
    }

    int maxFret = 0;
    for (int f : frets) if (f > maxFret) maxFret = f;
    const int base = maxFret > rows ? juce::jmax (1, maxFret - rows + 1) : 1;
    if (base > 1)
    {
        g.setColour (dimInk);
        g.setFont (juce::FontOptions (11.0f));
        g.drawText (juce::String (base) + "fr", (int) x0 - 28, (int) y0, 26, 12, juce::Justification::centredRight);
    }

    g.setFont (juce::FontOptions (12.5f, juce::Font::bold));
    for (int i = 0; i < strings; ++i)
    {
        const int fret = frets[(size_t) (strings - 1 - i)];   // 左低右高
        const float x = x0 + gridW * (float) i / (float) juce::jmax (1, strings - 1);
        if (fret < 0)
        {
            g.setColour (dimInk);
            g.drawText ("x", (int) x - 8, (int) y0 - 18, 16, 16, juce::Justification::centred);
        }
        else if (fret == 0)
        {
            g.setColour (accentColour);
            g.drawText ("o", (int) x - 8, (int) y0 - 18, 16, 16, juce::Justification::centred);
        }
        else
        {
            const int rel = juce::jlimit (1, rows, fret - base + 1);
            const float yy = y0 + gridH * ((float) rel - 0.5f) / (float) rows;
            g.setColour (accentColour);
            g.fillEllipse (x - 6.5f, yy - 6.5f, 13.0f, 13.0f);
        }
    }
}

void ScoreView::paintTrebleClef (juce::Graphics& g, float x, float bottomY, float height)
{
    // 用文字画高音谱号；如果系统字体没有这个字形，再退回一个简单的 G 形。
    const auto glyph = juce::String::fromUTF8 ("\xF0\x9D\x84\x9E");
    g.setColour (ink.withAlpha (0.85f));
    g.setFont (juce::FontOptions (height * 1.25f));
    if (juce::GlyphArrangement::getStringWidthInt (g.getCurrentFont(), glyph) > 4)
    {
        g.drawText (glyph, (int) x - 6, (int) (bottomY - height * 1.1f), 40, (int) (height * 1.4f),
                    juce::Justification::centred);
        return;
    }

    juce::Path p;
    const float cx = x + 10.0f;
    const float top = bottomY - height;
    p.startNewSubPath (cx, bottomY);
    p.cubicTo (cx - 10.0f, bottomY - 7.0f, cx - 1.0f, bottomY - 17.0f, cx + 7.0f, bottomY - 24.0f);
    p.cubicTo (cx + 14.0f, bottomY - 31.0f, cx + 8.0f, bottomY - 39.0f, cx + 1.0f, bottomY - 35.0f);
    p.cubicTo (cx - 6.0f, bottomY - 31.0f, cx - 2.0f, bottomY - 22.0f, cx + 4.0f, bottomY - 17.0f);
    p.cubicTo (cx + 10.0f, bottomY - 12.0f, cx + 13.0f, bottomY - 2.0f, cx + 4.0f, bottomY + 1.0f);
    p.cubicTo (cx - 2.0f, bottomY + 3.0f, cx - 7.0f, bottomY - 1.0f, cx - 4.0f, bottomY - 5.0f);
    p.startNewSubPath (cx + 7.0f, bottomY - 24.0f);
    p.lineTo (cx + 5.0f, top);
    g.setColour (ink.withAlpha (0.85f));
    g.strokePath (p, juce::PathStrokeType (1.5f, juce::PathStrokeType::curved));
}

void ScoreView::paintKeySignature (juce::Graphics& g, float x, float bottomY, float spacing)
{
    const int fifths = juce::jlimit (-7, 7, song->keyFifths);
    if (fifths == 0) return;

    // 高音谱号上的标准位置（全音阶序号）
    static const int sharpSteps[] = { 38, 35, 39, 36, 33, 37, 34 };  // F C G D A E B
    static const int flatSteps[]  = { 34, 37, 33, 36, 32, 35, 31 };  // B E A D G C F
    const int n = std::abs (fifths);
    g.setFont (juce::FontOptions (15.0f, juce::Font::bold));
    for (int i = 0; i < n; ++i)
    {
        const int step = fifths > 0 ? sharpSteps[i] : flatSteps[i];
        const float y = staffYForStep (bottomY, spacing, step);
        g.setColour (ink.withAlpha (0.8f));
        g.drawText (fifths > 0 ? juce::String::fromUTF8 ("\xE2\x99\xAF") : juce::String::fromUTF8 ("\xE2\x99\xAD"),
                    (int) x + i * 8, (int) y - 9, 14, 18, juce::Justification::centred);
    }
}

void ScoreView::paintTimeSignature (juce::Graphics& g, float x, float bottomY, int numerator, int denominator)
{
    g.setColour (ink.withAlpha (0.85f));
    g.setFont (juce::FontOptions (14.0f, juce::Font::bold));
    g.drawText (juce::String (numerator), (int) x, (int) bottomY - 30, 18, 14, juce::Justification::centred);
    g.drawText (juce::String (denominator), (int) x, (int) bottomY - 15, 18, 14, juce::Justification::centred);
}

float ScoreView::staffYForStep (float staffBottomY, float spacing, int step) const
{
    return staffBottomY - (float) (step - 30) * (spacing * 0.5f);
}

void ScoreView::drawLedgerLines (juce::Graphics& g, float x, float staffBottomY, float spacing, int step) const
{
    g.setColour (ink.withAlpha (0.65f));
    if (step < 30)
        for (int s = 28; s >= step; s -= 2)
            g.fillRect (x - 8.0f, staffYForStep (staffBottomY, spacing, s) - 0.5f, 16.0f, 1.0f);
    else if (step > 38)
        for (int s = 40; s <= step; s += 2)
            g.fillRect (x - 8.0f, staffYForStep (staffBottomY, spacing, s) - 0.5f, 16.0f, 1.0f);
}

void ScoreView::drawAccidental (juce::Graphics& g, float x, float y, int accidental)
{
    if (accidental == 0)
    {
        g.setColour (ink.withAlpha (0.85f));
        g.setFont (juce::FontOptions (14.0f, juce::Font::bold));
        g.drawText (juce::String::fromUTF8 ("\xE2\x99\xAE"), (int) x - 7, (int) y - 9, 14, 18, juce::Justification::centred);
        return;
    }
    g.setColour (ink.withAlpha (0.85f));
    g.setFont (juce::FontOptions (14.0f, juce::Font::bold));
    g.drawText (accidental > 0 ? juce::String::fromUTF8 ("\xE2\x99\xAF") : juce::String::fromUTF8 ("\xE2\x99\xAD"),
                (int) x - 7, (int) y - 9, 14, 18, juce::Justification::centred);
}

bool ScoreView::isFlatsKey() const
{
    return song != nullptr && song->keyFifths < 0;
}

void ScoreView::mouseDown (const juce::MouseEvent& e)
{
    if (song == nullptr || ! scoreBounds.contains (e.getPosition()))
        return;

    const int contentY = e.y - scoreBounds.getY() + scrollY;
    const int sys = systemAt (contentY);
    if (sys < 0) return;

    const int left = scoreBounds.getX() + 56;
    const int right = scoreBounds.getRight() - 10;
    const int barCount = systems[(size_t) sys].lastBar - systems[(size_t) sys].firstBar + 1;
    if (barCount <= 0 || right <= left) return;

    const float barW = (float) (right - left) / (float) barCount;
    const int rel = juce::jlimit (0, barCount - 1, (int) ((e.x - left) / barW));
    const int barIdx = systems[(size_t) sys].firstBar + rel;
    if (! juce::isPositiveAndBelow (barIdx, (int) song->bars.size())) return;

    const auto& bar = song->bars[(size_t) barIdx];
    const float frac = juce::jlimit (0.0f, 0.999f, ((float) e.x - (float) left - (float) rel * barW) / barW);
    player.seek (bar.start + (double) frac * bar.length);
    setFollowing (true);
    repaint();
}

void ScoreView::mouseWheelMove (const juce::MouseEvent& e, const juce::MouseWheelDetails& w)
{
    if (! scoreBounds.contains (e.getPosition()))
        return;

    if (e.mods.isCtrlDown() || e.mods.isCommandDown())
    {
        setBarsPerSystem (barsPerSystem + (w.deltaY > 0.0f ? -1 : 1));
        return;
    }

    const int maxScroll = juce::jmax (0, contentHeight - scoreBounds.getHeight());
    scrollY = juce::jlimit (0, maxScroll, scrollY - (int) (w.deltaY * 180.0f));
    if (w.deltaY != 0.0f)
        setFollowing (false);
    repaint();
}
