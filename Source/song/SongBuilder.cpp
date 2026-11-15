#include "Song.h"
#include "Text.h"
#include <algorithm>
#include <map>

// =============================================================================
double Song::tempoAt (double beat) const
{
    if (tempos.empty())
        return 120.0;
    auto it = std::upper_bound (tempos.begin(), tempos.end(), beat,
                                [] (double b, const TempoPoint& t) { return b < t.beat; });
    return it == tempos.begin() ? tempos.front().bpm : std::prev (it)->bpm;
}

double Song::beatToSeconds (double beat) const
{
    if (tempos.empty())
        return beat * 0.5;
    auto it = std::upper_bound (tempos.begin(), tempos.end(), beat,
                                [] (double b, const TempoPoint& t) { return b < t.beat; });
    const size_t i = it == tempos.begin() ? 0 : (size_t) (std::distance (tempos.begin(), it) - 1);
    return tempoStartSeconds[i] + (beat - tempos[i].beat) * 60.0 / tempos[i].bpm;
}

double Song::secondsToBeat (double seconds) const
{
    if (tempos.empty())
        return seconds * 2.0;
    auto it = std::upper_bound (tempoStartSeconds.begin(), tempoStartSeconds.end(), seconds);
    const size_t i = it == tempoStartSeconds.begin() ? 0 : (size_t) (std::distance (tempoStartSeconds.begin(), it) - 1);
    return tempos[i].beat + (seconds - tempoStartSeconds[i]) * tempos[i].bpm / 60.0;
}

int Song::barIndexAt (double beat) const
{
    if (bars.empty())
        return -1;
    auto it = std::upper_bound (bars.begin(), bars.end(), beat,
                                [] (double b, const SongBar& bar) { return b < bar.start; });
    return it == bars.begin() ? 0 : (int) std::distance (bars.begin(), it) - 1;
}

int Song::defaultTrack() const
{
    int fallback = -1;
    for (int i = 0; i < (int) tracks.size(); ++i)
    {
        const auto& t = tracks[(size_t) i];
        if (t.percussion || t.notes.empty())
            continue;
        if (fallback < 0)
            fallback = i;
        if (! t.isBass() && t.stringCount() >= 6)
            return i;
    }
    return fallback < 0 ? 0 : fallback;
}

// =============================================================================
namespace
{
    // 按演奏顺序展开反复记号和多房子（1. 2. 结尾）
    std::vector<int> unrollRepeats (const std::vector<RawMasterBar>& mbs)
    {
        std::vector<int> order;
        const int n = (int) mbs.size();
        std::map<int, int> jumpsDone;
        int repeatStart = 0, pass = 1, i = 0;
        bool arrivedByJump = false;

        while (i < n && (int) order.size() < 20000)
        {
            const auto& mb = mbs[(size_t) i];

            if (mb.repeatStart && ! arrivedByJump)
            {
                repeatStart = i;
                pass = 1;
            }
            arrivedByJump = false;

            // 多房子：这一遍不该弹的结尾跳过
            if (mb.alternateEndings != 0 && (mb.alternateEndings & (1 << juce::jlimit (0, 30, pass - 1))) == 0)
            {
                ++i;
                continue;
            }

            order.push_back (i);

            if (mb.repeatCount > 1)
            {
                int& done = jumpsDone[i];
                if (done < mb.repeatCount - 1)
                {
                    ++done;
                    ++pass;
                    i = repeatStart;
                    arrivedByJump = true;
                    continue;
                }
                done = 0;
            }
            ++i;
        }
        return order;
    }
}

std::unique_ptr<Song> buildSong (const RawScore& raw)
{
    auto song = std::make_unique<Song>();
    song->title = raw.title;
    song->artist = raw.artist;
    song->sourceFormat = raw.format;
    song->keyFifths = raw.keyFifths;
    song->keyMinor = raw.keyMinor;

    const auto order = unrollRepeats (raw.masterBars);

    // ---- 小节和速度 --------------------------------------------------------
    double t = 0.0;
    song->tempos.push_back ({ 0.0, raw.initialTempo > 0 ? raw.initialTempo : 120.0 });
    juce::String lastSection;

    for (int src : order)
    {
        const auto& mb = raw.masterBars[(size_t) src];
        SongBar bar;
        bar.start = t;
        bar.numerator = juce::jmax (1, mb.numerator);
        bar.denominator = juce::jmax (1, mb.denominator);
        bar.length = 4.0 * bar.numerator / bar.denominator;
        bar.sourceIndex = src;
        bar.section = mb.section;
        song->bars.push_back (bar);

        for (auto& tp : mb.tempos)
            if (tp.bpm > 1.0)
                song->tempos.push_back ({ t + juce::jlimit (0.0, 1.0, tp.ratio) * bar.length, tp.bpm });

        t += bar.length;
    }
    song->lengthBeats = t;

    std::stable_sort (song->tempos.begin(), song->tempos.end(),
                      [] (const TempoPoint& a, const TempoPoint& b) { return a.beat < b.beat; });
    // 同一位置的多个速度只保留最后一个，相邻相同速度合并
    std::vector<TempoPoint> cleaned;
    for (auto& tp : song->tempos)
    {
        if (! cleaned.empty() && std::abs (cleaned.back().beat - tp.beat) < 1.0e-9)
            cleaned.back() = tp;
        else if (cleaned.empty() || std::abs (cleaned.back().bpm - tp.bpm) > 1.0e-6)
            cleaned.push_back (tp);
    }
    song->tempos = cleaned;
    song->tempoStartSeconds.resize (song->tempos.size());
    double secs = 0.0;
    for (size_t k = 0; k < song->tempos.size(); ++k)
    {
        if (k > 0)
            secs += (song->tempos[k].beat - song->tempos[k - 1].beat) * 60.0 / song->tempos[k - 1].bpm;
        song->tempoStartSeconds[k] = secs;
    }

    // ---- 音符 --------------------------------------------------------------
    for (const auto& rt : raw.tracks)
    {
        SongTrack track;
        track.name = rt.name.trim();
        track.percussion = rt.percussion;
        track.tuning = rt.tuning;
        track.capo = rt.capo;
        track.program = rt.program;

        std::map<int, size_t> lastOnString;   // 弦 -> 最近一个音在 notes 里的下标（处理连音线）

        for (size_t k = 0; k < order.size(); ++k)
        {
            const int src = order[k];
            if (src >= (int) rt.bars.size())
                continue;

            const auto& bar = rt.bars[(size_t) src];
            const double barStart = song->bars[k].start;

            int voiceIndex = 0;
            for (const auto& voice : bar.voices)
            {
                double cursor = barStart;
                for (const auto& beat : voice.beats)
                {
                    if (beat.grace)
                        continue;

                    // 和弦标记只取第一声部（Guitar Pro 也是把和弦写在这里）
                    if (voiceIndex == 0 && beat.chord.isNotEmpty())
                        track.chords.push_back ({ cursor, 0.0, beat.chord, {}, false });

                    for (const auto& rn : beat.notes)
                    {
                        if (rn.tieDestination && ! track.percussion)
                        {
                            if (auto it = lastOnString.find (rn.string); it != lastOnString.end())
                            {
                                auto& prev = track.notes[it->second];
                                prev.length = juce::jmax (prev.length, cursor + beat.duration - prev.start);
                                prev.vibrato = prev.vibrato || rn.vibrato;
                                prev.bend = juce::jmax (prev.bend, rn.bend);
                                continue;
                            }
                        }

                        SongNote n;
                        n.start = cursor;
                        n.length = beat.duration;
                        n.string = rn.string;
                        n.fret = rn.fret;
                        if (track.percussion)
                            n.midi = rn.fret;
                        else if (juce::isPositiveAndBelow (rn.string, (int) track.tuning.size()))
                            n.midi = track.tuning[(size_t) rn.string] + rn.fret + track.capo;
                        else
                            continue;   // 弦号超出范围：坏数据，跳过
                        n.bend = rn.bend;
                        n.hammerPull = rn.hammerPull;
                        n.slideOut = rn.slideOut;
                        n.slideIn = rn.slideIn;
                        n.palmMute = rn.palmMute;
                        n.dead = rn.dead;
                        n.harmonic = rn.harmonic;
                        n.vibrato = rn.vibrato;
                        n.letRing = rn.letRing;
                        n.accent = rn.accent;
                        track.notes.push_back (n);
                        lastOnString[rn.string] = track.notes.size() - 1;
                    }
                    cursor += beat.duration;
                }
                ++voiceIndex;
            }
        }

        // ---- 和弦：合并同名相邻标记，算好长度和指型 --------------------------
        std::stable_sort (track.chords.begin(), track.chords.end(),
                          [] (const SongChord& a, const SongChord& b) { return a.start < b.start; });
        std::vector<SongChord> mergedChords;
        for (auto& c : track.chords)
        {
            if (c.name.isEmpty()) continue;
            if (! mergedChords.empty() && mergedChords.back().name == c.name)
                continue;   // 同一个和弦连续标记：合并
            if (! mergedChords.empty())
                mergedChords.back().length = juce::jmax (0.0, c.start - mergedChords.back().start);
            mergedChords.push_back (c);
        }
        if (! mergedChords.empty())
            mergedChords.back().length = juce::jmax (0.0, song->lengthBeats - mergedChords.back().start);
        track.chords = std::move (mergedChords);

        // 指型：按和弦名统计整首歌里每条弦最常出现的品位
        if (! track.chords.empty())
        {
            const int strings = juce::jlimit (0, 16, track.stringCount());
            std::map<juce::String, std::vector<std::map<int, int>>> stats;
            for (const auto& n : track.notes)
            {
                if (! juce::isPositiveAndBelow (n.string, strings)) continue;
                auto it = std::upper_bound (track.chords.begin(), track.chords.end(), n.start,
                                            [] (double beat, const SongChord& c) { return beat < c.start; });
                if (it == track.chords.begin()) continue;
                --it;
                auto& perString = stats[it->name];
                if (perString.size() < (size_t) strings)
                    perString.resize ((size_t) strings);
                ++perString[(size_t) n.string][n.fret];
            }

            for (auto& c : track.chords)
            {
                auto s = stats.find (c.name);
                if (s == stats.end()) continue;
                c.frets.assign ((size_t) strings, -1);
                for (int str = 0; str < strings; ++str)
                {
                    const auto& m = s->second[(size_t) str];
                    if (m.empty()) continue;
                    int best = -1, bestCount = 0;
                    for (const auto& [fret, count] : m)
                        if (count > bestCount || (count == bestCount && fret < best))
                        {
                            best = fret;
                            bestCount = count;
                        }
                    c.frets[(size_t) str] = best;
                }
                c.hasShape = true;
            }
        }

        // 击弦 / 勾弦：GP 标在“起点”音上，这里改成标在被弹出来的下一个音上，方便判定和显示
        std::vector<size_t> idx (track.notes.size());
        for (size_t q = 0; q < idx.size(); ++q) idx[q] = q;
        std::stable_sort (idx.begin(), idx.end(), [&] (size_t a, size_t b)
        {
            const auto& na = track.notes[a];
            const auto& nb = track.notes[b];
            if (std::abs (na.start - nb.start) > 1.0e-9) return na.start < nb.start;
            return na.string < nb.string;
        });
        std::vector<SongNote> sorted;
        sorted.reserve (idx.size());
        for (auto q : idx) sorted.push_back (track.notes[q]);
        track.notes = std::move (sorted);

        std::vector<bool> hopoOrigin (track.notes.size());
        for (size_t q = 0; q < track.notes.size(); ++q)
        {
            hopoOrigin[q] = track.notes[q].hammerPull;
            track.notes[q].hammerPull = false;
        }
        for (size_t q = 0; q < track.notes.size(); ++q)
        {
            if (! hopoOrigin[q])
                continue;
            for (size_t r = q + 1; r < track.notes.size(); ++r)
            {
                if (track.notes[r].start > track.notes[q].start + track.notes[q].length + 1.0e-6)
                    break;
                if (track.notes[r].string == track.notes[q].string && track.notes[r].start > track.notes[q].start)
                {
                    track.notes[r].hammerPull = true;
                    break;
                }
            }
        }

        song->tracks.push_back (std::move (track));
    }

    return song;
}

// =============================================================================
// 同步歌词：<谱子>.lyrics.json
//   "lines": [ { "bar": 9, "beat": 0, "endBar": 11, "text": "...",
//                "chords": [ {"name":"D", "at":0, "shape":"xx0232"} ] } ]
// bar / endBar 是演奏顺序里的第几小节（从 1 开始），at 是相对这一行开头的拍。
// =============================================================================
juce::File lyricSidecarFile (const juce::File& scoreFile)
{
    return scoreFile.getSiblingFile (scoreFile.getFileName() + ".lyrics.json");
}

namespace
{
    std::vector<int> parseChordShape (const juce::String& text)
    {
        // "xx0232"：从最粗的弦写到最细的弦；返回 [0] = 最细的弦
        juce::StringArray parts;
        for (auto ch : text.trim())
            parts.add (juce::String::charToString (ch));
        if (parts.size() < 2 || parts.size() > 8) return {};

        std::vector<int> frets;
        frets.reserve (parts.size());
        for (auto& p : parts)
        {
            if (p.equalsIgnoreCase ("x") || p == "-") frets.push_back (-1);
            else if (p == "0") frets.push_back (0);
            else if (p.getIntValue() > 0) frets.push_back (p.getIntValue());
            else return {};
        }
        std::reverse (frets.begin(), frets.end());
        return frets;
    }

    juce::String chordShapeText (const std::vector<int>& frets)
    {
        juce::String s;
        for (auto it = frets.rbegin(); it != frets.rend(); ++it)
            s << (*it < 0 ? juce::String ("x") : juce::String (*it));
        return s;
    }
}

void loadLyricSidecar (Song& song)
{
    if (! song.file.existsAsFile()) return;
    const auto file = lyricSidecarFile (song.file);
    if (! file.existsAsFile()) return;

    const auto parsed = juce::JSON::parse (file.loadFileAsString());
    auto* root = parsed.getDynamicObject();
    if (root == nullptr) return;

    std::vector<SongLyricLine> lines;
    if (auto* array = root->getProperty ("lines").getArray())
        for (const auto& v : *array)
        {
            auto* o = v.getDynamicObject();
            if (o == nullptr) continue;

            SongLyricLine line;
            line.text = o->getProperty ("text").toString();
            line.section = o->getProperty ("section").toString();
            if (line.text.isEmpty()) continue;

            const int bar = (int) o->getProperty ("bar");
            if (bar > 0 && bar <= (int) song.bars.size())
                line.start = song.bars[(size_t) bar - 1].start + (double) o->getProperty ("beat");
            else if (o->hasProperty ("at"))
                line.start = (double) o->getProperty ("at");
            else
                continue;

            const int endBar = (int) o->getProperty ("endBar");
            if (endBar > 0 && endBar <= (int) song.bars.size())
                line.end = song.bars[(size_t) endBar - 1].start + (double) o->getProperty ("endBeat");
            else if (o->hasProperty ("end"))
                line.end = (double) o->getProperty ("end");

            if (auto* chords = o->getProperty ("chords").getArray())
                for (const auto& cv : *chords)
                {
                    auto* co = cv.getDynamicObject();
                    if (co == nullptr) continue;
                    LyricChord c;
                    c.name = co->getProperty ("name").toString();
                    c.offset = (double) co->getProperty ("at");
                    c.frets = parseChordShape (co->getProperty ("shape").toString());
                    if (c.name.isNotEmpty()) line.chords.push_back (std::move (c));
                }

            lines.push_back (std::move (line));
        }

    if (lines.empty()) return;
    std::stable_sort (lines.begin(), lines.end(),
                      [] (const SongLyricLine& a, const SongLyricLine& b) { return a.start < b.start; });
    for (size_t i = 0; i < lines.size(); ++i)
    {
        const double naturalEnd = i + 1 < lines.size() ? lines[i + 1].start : song.lengthBeats;
        if (lines[i].end <= lines[i].start || lines[i].end > song.lengthBeats)
            lines[i].end = naturalEnd;
    }
    song.lyrics = std::move (lines);
}

bool saveLyricSidecar (const Song& song, juce::String& error)
{
    if (! song.file.existsAsFile())
    {
        error = TR ("The score has no file path.", "这个谱子没有文件路径。");
        return false;
    }

    juce::Array<juce::var> lines;
    for (const auto& line : song.lyrics)
    {
        auto* o = new juce::DynamicObject();
        o->setProperty ("text", line.text);
        o->setProperty ("section", line.section);

        const int bar = song.barIndexAt (line.start);
        if (bar >= 0 && bar < (int) song.bars.size())
        {
            o->setProperty ("bar", bar + 1);
            o->setProperty ("beat", line.start - song.bars[(size_t) bar].start);
        }
        else
        {
            o->setProperty ("at", line.start);
        }

        const int endBar = song.barIndexAt (juce::jmax (line.start, line.end - 1.0e-6));
        if (endBar >= 0 && endBar < (int) song.bars.size())
        {
            o->setProperty ("endBar", endBar + 1);
            o->setProperty ("endBeat", line.end - song.bars[(size_t) endBar].start);
        }

        juce::Array<juce::var> chords;
        for (const auto& c : line.chords)
        {
            auto* co = new juce::DynamicObject();
            co->setProperty ("name", c.name);
            co->setProperty ("at", c.offset);
            if (! c.frets.empty()) co->setProperty ("shape", chordShapeText (c.frets));
            chords.add (juce::var (co));
        }
        o->setProperty ("chords", chords);
        lines.add (juce::var (o));
    }

    auto* root = new juce::DynamicObject();
    root->setProperty ("version", 1);
    root->setProperty ("title", song.title);
    root->setProperty ("artist", song.artist);
    root->setProperty ("lines", lines);

    const auto json = juce::JSON::toString (juce::var (root), false);
    const auto file = lyricSidecarFile (song.file);
    if (! file.replaceWithText (json))
    {
        error = TR ("Could not write ", "写不了 ") + file.getFullPathName();
        return false;
    }
    return true;
}
