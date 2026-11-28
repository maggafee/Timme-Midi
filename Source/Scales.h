#pragma once
#include <array>
#include <cmath>
#include <vector>

// Scale definitions: semitone steps (relative to root) that belong to the scale.
struct ScaleDef
{
    const char* name;
    std::vector<int> steps;
};

inline const std::vector<ScaleDef>& allScales()
{
    static const std::vector<ScaleDef> s {
        { "Chromatisch (alle Toene)", { 0,1,2,3,4,5,6,7,8,9,10,11 } },
        { "Dur (Ionisch)",            { 0,2,4,5,7,9,11 } },
        { "Moll (Aeolisch)",          { 0,2,3,5,7,8,10 } },
        { "Harmonisch Moll",          { 0,2,3,5,7,8,11 } },
        { "Melodisch Moll",           { 0,2,3,5,7,9,11 } },
        { "Dorisch",                  { 0,2,3,5,7,9,10 } },
        { "Phrygisch",                { 0,1,3,5,7,8,10 } },
        { "Lydisch",                  { 0,2,4,6,7,9,11 } },
        { "Mixolydisch",              { 0,2,4,5,7,9,10 } },
        { "Lokrisch",                 { 0,1,3,5,6,8,10 } },
        { "Pentatonik Dur",           { 0,2,4,7,9 } },
        { "Pentatonik Moll",          { 0,3,5,7,10 } },
        { "Blues",                    { 0,3,5,6,7,10 } },
        { "Ganzton",                  { 0,2,4,6,8,10 } },
        { "Phrygisch Dominant",       { 0,1,4,5,7,8,10 } },
        { "Ungarisch Moll",           { 0,2,3,6,7,8,11 } },
        { "Japanisch (Hirajoshi)",    { 0,2,3,7,8 } },
        { "Arabisch (Doppelharm.)",   { 0,1,4,5,7,8,11 } },
        { "Nur Grundton + Quinte",    { 0,7 } },
        { "Nur Grundton (Oktaven)",   { 0 } },
    };
    return s;
}

// Fast lookup of a scale in a given key.
struct ScaleMask
{
    std::array<bool, 12> on {};
    std::vector<int> pcs;   // allowed pitch classes, ascending from root
    int root = 0;

    void set (int keyIndex, int scaleIndex)
    {
        const auto& sc = allScales()[(size_t) juce_clampIndex (scaleIndex)];
        root = keyIndex;
        on.fill (false);
        pcs.clear();
        for (int st : sc.steps)
        {
            on[(size_t) ((st + keyIndex) % 12)] = true;
            pcs.push_back (st);
        }
    }

    static int juce_clampIndex (int i)
    {
        const int n = (int) allScales().size();
        return i < 0 ? 0 : (i >= n ? n - 1 : i);
    }

    bool contains (int midiNote) const { return on[(size_t) (((midiNote % 12) + 12) % 12)]; }

    // Nearest note (integer) of this scale to a fractional MIDI pitch.
    int nearest (float pitch) const
    {
        const int c = (int) std::lround (pitch);
        int best = c; float bestD = 1.0e9f;
        for (int d = -6; d <= 6; ++d)
        {
            const int n = c + d;
            if (! contains (n)) continue;
            const float dist = std::abs (pitch - (float) n);
            if (dist < bestD) { bestD = dist; best = n; }
        }
        return best;
    }

    // Nearest scale note, but stay on `current` unless the pitch is
    // clearly closer to another note (hysteresis in semitones).
    int nearestWithHysteresis (float pitch, int current, float hyst) const
    {
        const int cand = nearest (pitch);
        if (current < 0 || cand == current || ! contains (current))
            return cand;
        const float dCur  = std::abs (pitch - (float) current);
        const float dCand = std::abs (pitch - (float) cand);
        return (dCur - dCand > hyst) ? cand : current;
    }

    // Move `note` by `degrees` scale steps (diatonic interval).
    int addDegrees (int note, int degrees) const
    {
        if (pcs.empty()) return note;
        int n = note;
        if (! contains (n)) n = nearest ((float) n);
        int step = degrees > 0 ? 1 : -1;
        int count = std::abs (degrees);
        while (count > 0)
        {
            n += step;
            if (contains (n)) --count;
        }
        return n;
    }
};
