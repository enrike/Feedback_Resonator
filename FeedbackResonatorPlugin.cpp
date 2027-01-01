// Plugin side (parameters, MIDI, audio callback). The sound is made in FeedbackResonatorDSP.hpp.

#include "DistrhoPlugin.hpp"
#include "extra/ScopedDenormalDisable.hpp"
#include "FeedbackResonatorDSP.hpp"

START_NAMESPACE_DISTRHO

// GuitarChords from Chords.sc (https://github.com/enrike/ehu), in semitones above "base". The names are right when base is 40 (E).
// They are in both notations, letters and solfege (in Spanish)
static const struct { const char* name; int notes[feedbackresonator::kStrings]; } kChords[] = {
    { "AM / LA mayor",        {  0,  5, 12, 17, 21, 24 } },
    { "Am / LA menor",        {  0,  5, 12, 17, 20, 24 } },
    { "A7 / LA 7",            {  0,  5, 12, 15, 21, 24 } },
    { "Am7 / LA menor 7",     {  0,  5, 12, 15, 20, 24 } },
    { "AM7 / LA mayor 7",     {  0,  5, 12, 16, 21, 24 } },
    { "BM / SI mayor",        {  2,  7, 14, 19, 23, 26 } },
    { "Bm / SI menor",        {  2,  7, 14, 19, 22, 26 } },
    { "B7 / SI 7",            {  0,  7, 11, 17, 19, 26 } },
    { "Bm7 / SI menor 7",     {  2,  7, 14, 17, 22, 26 } },
    { "BM7 / SI mayor 7",     {  2,  7, 14, 18, 23, 26 } },
    { "CM / DO mayor",        {  0,  8, 12, 15, 20, 24 } },
    { "Cm / DO menor",        {  3,  8, 15, 20, 23, 27 } },
    { "C7 / DO 7",            {  0,  8, 12, 18, 20, 24 } },
    { "Cm7 / DO menor 7",     {  3,  8, 15, 18, 23, 27 } },
    { "CM7 / DO mayor 7",     {  0,  8, 12, 15, 19, 24 } },
    { "DM / RE mayor",        {  0,  5, 10, 17, 22, 26 } },
    { "Dm / RE menor",        {  0,  5, 10, 17, 22, 25 } },
    { "D7 / RE 7",            {  0,  5, 10, 17, 20, 26 } },
    { "Dm7 / RE menor 7",     {  0,  5, 10, 17, 20, 25 } },
    { "DM7 / RE mayor 7",     {  0,  5, 10, 17, 21, 26 } },
    { "EM / MI mayor",        {  0,  7, 12, 16, 19, 24 } },
    { "Em / MI menor",        {  0,  7, 12, 15, 19, 24 } },
    { "E7 / MI 7",            {  0,  7, 10, 16, 19, 24 } },
    { "Em7 / MI menor 7",     {  0,  7, 10, 15, 19, 24 } },
    { "EM7 / MI mayor 7",     {  0,  7, 12, 19, 23, 28 } },
    { "FM / FA mayor",        {  1,  8, 13, 17, 20, 25 } },
    { "Fm / FA menor",        {  1,  8, 13, 16, 20, 25 } },
    { "F7 / FA 7",            {  1,  8, 11, 17, 20, 25 } },
    { "Fm7 / FA menor 7",     {  1,  8, 11, 16, 20, 25 } },
    { "FM7 / FA mayor 7",     {  0,  5, 13, 17, 20, 24 } },
    { "GM / SOL mayor",       {  3,  7, 10, 15, 19, 27 } },
    { "Gm / SOL menor",       {  3, 10, 15, 18, 22, 27 } },
    { "G7 / SOL 7",           {  3,  7, 10, 15, 19, 25 } },
    { "Gm7 / SOL menor 7",    {  3, 10, 13, 18, 22, 27 } },
    { "GM7 / SOL mayor 7",    {  0,  5, 15, 19, 22, 26 } },
};
constexpr int kChordCount = sizeof(kChords) / sizeof(kChords[0]);

// The same scales as Shell and the other ixi apps (PitchGrid.h in https://github.com/enrike/Shell): name, number of notes
// and semitones above the root, which here is "base". New ones go at the end
static const struct { const char* name; int count; float steps[12]; } kScales[] = {
    { "Chromatic",        12, { 0, 1, 2, 3, 4, 5, 6, 7, 8, 9, 10, 11 } },
    { "Major",             7, { 0, 2, 4, 5, 7, 9, 11 } },
    { "Minor",             7, { 0, 2, 3, 5, 7, 8, 10 } },
    { "Dorian",            7, { 0, 2, 3, 5, 7, 9, 10 } },
    { "Lydian",            7, { 0, 2, 4, 6, 7, 9, 11 } },
    { "Pentatonic",        5, { 0, 2, 4, 7, 9 } },
    { "Minor pentatonic",  5, { 0, 3, 5, 7, 10 } },
    { "Hirajoshi",         5, { 0, 2, 3, 7, 8 } },
    { "Whole tone",        6, { 0, 2, 4, 6, 8, 10 } },
    { "Phrygian",          7, { 0, 1, 3, 5, 7, 8, 10 } },
    { "Spanish",           7, { 0, 1, 4, 5, 7, 8, 10 } },
    { "Harmonic minor",    7, { 0, 2, 3, 5, 7, 8, 11 } },
    { "Pelog",             5, { 0, 1.2f, 2.7f, 6.7f, 7.85f } },
    { "Iwato",             5, { 0, 1, 5, 6, 10 } },
    { "Bhairav",           7, { 0, 1, 4, 5, 7, 8, 11 } },
    { "Diminished",        8, { 0, 1, 3, 4, 6, 7, 9, 10 } },
};
constexpr int kScaleCount = sizeof(kScales) / sizeof(kScales[0]);

// How far "detune" takes each string, all different so that no two move together
static const float kDetune[feedbackresonator::kStrings] = { -0.55f, 1.f, -0.2f, 0.4f, -1.f, 0.7f };

// The first ones have the same names, ranges and defaults as the sliders in Feedback1.sc.
// Only the default of "gain in" is different (0 there), so that the plugin processes its input from the start.
// Projects and automation use the position in this list: add new ones only at the end.
enum {
    kGainIn, kFeedback, kAmp, kDelTime, kDamp, kMod, kVol, kMix, kTame, kNotch,
    kChord,
    kString1,                              // one for each string, read only: the note it is playing
    kBase = kString1 + feedbackresonator::kStrings, kDetuneAmount, kScramble,
    kNote1,                               // one for each string
    kBend1 = kNote1 + feedbackresonator::kStrings, // the same
    kScale = kBend1 + feedbackresonator::kStrings,
    kCount
};

// Hosts that know about groups show each one separately. Some sort them by symbol, hence the numbers
enum { kGroupFeedback, kGroupChord, kGroupNotes, kGroupBends };
static const struct { const char *name, *symbol; } kGroups[] = {
    { "Feedback", "group1_feedback" }, { "Chord", "group2_chord" }, { "Notes", "group3_notes" }, { "Bends", "group4_bends" },
};

static const struct { const char *name, *symbol, *unit; float min, max, def; uint32_t hints; } kParams[kCount] = {
    { "gain in",  "gainin",   "",   0.f,    4.f,     1.f,    0 },
    { "feedback", "feedback", "",   0.f,    0.5f,    0.02f,  0 },
    { "amp",      "amp",      "",   0.f,    1.f,     0.6f,   0 },
    { "deltime",  "deltime",  "Hz", 10.f,   500.f,   75.f,   0 },
    { "damp",     "damp",     "Hz", 200.f,  10000.f, 1360.f, 0 },
    { "mod",      "mod",      "",   0.85f,  1.15f,   1.f,    0 },
    { "vol",      "vol",      "",   0.f,    2.f,     0.9f,   0 },
    { "dry/wet",  "mix",      "",   0.f,    1.f,     1.f,    0 },
    { "tame",     "tame",     "",   0.f,    1.f,     0.f,    0 },
    { "notch",    "notch",    "",   0.f,    1.f,     0.f,    kParameterIsBoolean },
    { "chord",    "chord",    "",   0.f,    kChordCount, 0.f, kParameterIsInteger }, // 0 is custom
    { "string 1", "string1",  "",   0.f,    127.f,   40.f,   kParameterIsInteger | kParameterIsOutput },
    { "string 2", "string2",  "",   0.f,    127.f,   47.f,   kParameterIsInteger | kParameterIsOutput },
    { "string 3", "string3",  "",   0.f,    127.f,   52.f,   kParameterIsInteger | kParameterIsOutput },
    { "string 4", "string4",  "",   0.f,    127.f,   55.f,   kParameterIsInteger | kParameterIsOutput },
    { "string 5", "string5",  "",   0.f,    127.f,   59.f,   kParameterIsInteger | kParameterIsOutput },
    { "string 6", "string6",  "",   0.f,    127.f,   64.f,   kParameterIsInteger | kParameterIsOutput },
    { "base",     "base",     "",   0.f,    100.f,   40.f,   kParameterIsInteger },
    { "detune",   "detune",   "st", 0.f,    0.9f,    0.f,    0 },
    { "scramble", "scramble", "",   0.f,    1.f,     0.f,    kParameterIsBoolean },
    { "note 1",   "note1",    "st", -24.f,  48.f,    0.f,    kParameterIsInteger },
    { "note 2",   "note2",    "st", -24.f,  48.f,    7.f,    kParameterIsInteger },
    { "note 3",   "note3",    "st", -24.f,  48.f,    12.f,   kParameterIsInteger },
    { "note 4",   "note4",    "st", -24.f,  48.f,    15.f,   kParameterIsInteger },
    { "note 5",   "note5",    "st", -24.f,  48.f,    19.f,   kParameterIsInteger },
    { "note 6",   "note6",    "st", -24.f,  48.f,    24.f,   kParameterIsInteger },
    { "bend 1",   "bend1",    "st", -0.9f,  0.9f,    0.f,    0 },
    { "bend 2",   "bend2",    "st", -0.9f,  0.9f,    0.f,    0 },
    { "bend 3",   "bend3",    "st", -0.9f,  0.9f,    0.f,    0 },
    { "bend 4",   "bend4",    "st", -0.9f,  0.9f,    0.f,    0 },
    { "bend 5",   "bend5",    "st", -0.9f,  0.9f,    0.f,    0 },
    { "bend 6",   "bend6",    "st", -0.9f,  0.9f,    0.f,    0 },
    { "scale",    "scale",    "",   0.f,    kScaleCount, 0.f, kParameterIsInteger }, // 0 is off
};

class FeedbackResonatorPlugin : public Plugin {
public:
    FeedbackResonatorPlugin() : Plugin(kCount, 0, 0) {
        for (uint32_t i = 0; i < kCount; ++i) setParameterValue(i, kParams[i].def);
        engine.init(float(getSampleRate()));
    }

protected:
    const char* getLabel() const override { return "FeedbackResonator"; }
    const char* getDescription() const override { return "Feedback system with six resonant strings, from the SuperCollider class Feedback1"; }
    const char* getMaker() const override { return "ixi-audio.net"; }
    const char* getHomePage() const override { return "https://github.com/enrike/feedback_resonator"; }
    const char* getLicense() const override { return "GPL-3.0-or-later"; }
    uint32_t getVersion() const override { return d_version(1, 0, 0); }

    void initParameter(uint32_t i, Parameter& p) override {
        const bool isString = i >= kString1 && i < kBase;
        p.hints = kParams[i].hints | (isString ? 0 : kParameterIsAutomatable);
        p.name = kParams[i].name;
        p.symbol = kParams[i].symbol;
        p.unit = kParams[i].unit;
        p.ranges = ParameterRanges(kParams[i].def, kParams[i].min, kParams[i].max);
        p.groupId = i < kChord ? kGroupFeedback : i < kNote1 || i == kScale ? kGroupChord : i < kBend1 ? kGroupNotes : kGroupBends;
        if (i == kChord || i == kScale) { // shown as a menu
            const int count = 1 + (i == kChord ? kChordCount : kScaleCount);
            ParameterEnumerationValue* const names = new ParameterEnumerationValue[count];
            names[0] = ParameterEnumerationValue(0.f, i == kChord ? "custom" : "off");
            for (int n = 1; n < count; ++n)
                names[n] = ParameterEnumerationValue(float(n), i == kChord ? kChords[n - 1].name : kScales[n - 1].name);
            p.enumValues.values = names; // DPF deletes it
            p.enumValues.count = uint8_t(count);
            p.enumValues.restrictedMode = true;
        }
        if (isString) { // shown as note names
            static const char* const kNames[12] = { "C", "C#", "D", "D#", "E", "F", "F#", "G", "G#", "A", "A#", "B" };
            static const char* const kSolfege[12] = { "DO", "DO#", "RE", "RE#", "MI", "FA", "FA#", "SOL", "SOL#", "LA", "LA#", "SI" };
            ParameterEnumerationValue* const names = new ParameterEnumerationValue[128];
            for (int n = 0; n < 128; ++n) {
                const String octave(n / 12 - 1);
                names[n] = ParameterEnumerationValue(float(n), String(kNames[n % 12]) + octave + " / " + kSolfege[n % 12] + octave);
            }
            p.enumValues.values = names;
            p.enumValues.count = 128;
            p.enumValues.restrictedMode = true;
        }
    }

    void initPortGroup(uint32_t i, PortGroup& group) override {
        if (i > kGroupBends) return Plugin::initPortGroup(i, group); // the audio ports
        group.name = kGroups[i].name;
        group.symbol = kGroups[i].symbol;
    }

    float getParameterValue(uint32_t i) const override {
        if (i >= kString1 && i < kBase) return std::round(std::min(engine.note(i - kString1), 127.f));
        return values[i];
    }

    void setParameterValue(uint32_t i, float v) override {
        const float previous = values[i];
        values[i] = v;
        feedbackresonator::Params& p = engine.params;
        switch (i) {
        case kGainIn:   p.gainin = v; break;
        case kFeedback: p.feedback = v; break;
        case kAmp:      p.amp = v; break;
        case kDelTime:  p.deltime = v; break;
        case kDamp:     p.damp = v; break;
        case kMod:      p.mod = v; break;
        case kVol:      p.vol = v; break;
        case kMix:      p.mix = v; break;
        case kNotch:    p.notch = v > 0.5f; break;
        case kScramble: if ((v > 0.5f) != (previous > 0.5f)) engine.scramble(); break; // on and off: not all the hosts release it
        case kBase:     p.base = std::round(v); break;
        case kTame:     p.tame = v; break;
        default:        updateChord(); break; // chord, scale, detune, notes and bends
        }
    }

    void activate() override { engine.init(float(getSampleRate())); }
    void sampleRateChanged(double rate) override { engine.init(float(rate)); }

    void run(const float** in, float** out, uint32_t frames, const MidiEvent* midi, uint32_t midiCount) override {
        const ScopedDenormalDisable sdd;
        uint32_t done = 0;
        const auto runUntil = [&](uint32_t end) {
            if (end <= done) return;
            const float* const i[2] = { in[0] + done, in[1] + done };
            float* const o[2] = { out[0] + done, out[1] + done };
            engine.process(i, o, end - done);
            done = end;
        };
        for (uint32_t e = 0; e < midiCount; ++e) {
            if (midi[e].size != 3 || (midi[e].data[0] & 0xF0) != 0x90 || midi[e].data[2] == 0) continue;
            runUntil(std::min(midi[e].frame, frames));
            // a note transposes the chord, as in Feedback1.sc, until another note or a change of "base".
            // With a scale it is the root, whatever the chord, so that it chooses the key
            engine.params.base = midi[e].data[1] - (values[kScale] > 0.5f ? 0.f : note(0));
        }
        runUntil(frames);
    }

private:
    feedbackresonator::Engine engine;
    float values[kCount] = {};

    // nearest note of the scale, the upper one if there are two
    static float snap(float note, int scale) {
        float best = -1000.f;
        for (int octave = int(std::floor(note / 12.f)) - 1, last = octave + 2; octave <= last; ++octave)
            for (int k = 0; k < kScales[scale].count; ++k) {
                const float candidate = octave * 12.f + kScales[scale].steps[k];
                if (std::abs(candidate - note) <= std::abs(best - note)) best = candidate;
            }
        return best;
    }
    // semitones above base, without bend: from the chord menu or, if it is in custom, from the sliders
    float note(int string) const {
        const int chord = int(std::lround(values[kChord])), scale = int(std::lround(values[kScale]));
        const float n = chord > 0 && chord <= kChordCount ? float(kChords[chord - 1].notes[string]) : std::round(values[kNote1 + string]);
        return scale > 0 && scale <= kScaleCount ? snap(n, scale - 1) : n;
    }
    void updateChord() {
        for (int s = 0; s < feedbackresonator::kStrings; ++s)
            engine.params.chord[s] = note(s) + values[kBend1 + s] + values[kDetuneAmount] * kDetune[s];
    }

    DISTRHO_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR(FeedbackResonatorPlugin)
};

Plugin* createPlugin() { return new FeedbackResonatorPlugin(); }

END_NAMESPACE_DISTRHO
