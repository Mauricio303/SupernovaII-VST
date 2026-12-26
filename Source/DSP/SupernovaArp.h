#pragma once

#include "SupernovaParams.h"
#include <algorithm>
#include <array>
#include <vector>

namespace supernova
{

// Authentic Novation Supernova II Arpeggiator with classic Trance & Tech Trance patterns
class SupernovaArpeggiator
{
public:
    struct Event
    {
        int  note = 60;
        int  velocity = 100;
        bool isNoteOn = false;
    };

    void prepare(double sampleRate) noexcept
    {
        sr = sampleRate;
        reset();
    }

    void reset() noexcept
    {
        heldNotes.clear();
        latchedNotes.clear();
        stepIndex = 0;
        samplesUntilNextStep = 0.0;
        gateSamplesRemaining = 0;
        activeArpNote = -1;
    }

    void noteOn(int note, int velocity, const ArpParams& p)
    {
        if (p.latch && heldNotes.empty())
            latchedNotes.clear();

        auto it = std::find_if(heldNotes.begin(), heldNotes.end(), [note](const HeldNote& h) { return h.note == note; });
        if (it == heldNotes.end())
            heldNotes.push_back({note, velocity});
        else
            it->velocity = velocity;

        if (p.latch)
        {
            auto lit = std::find_if(latchedNotes.begin(), latchedNotes.end(), [note](const HeldNote& h) { return h.note == note; });
            if (lit == latchedNotes.end())
                latchedNotes.push_back({note, velocity});
        }

        if (p.keysync && heldNotes.size() == 1)
        {
            stepIndex = 0;
            samplesUntilNextStep = 0.0;
        }
    }

    void noteOff(int note, const ArpParams& p)
    {
        heldNotes.erase(std::remove_if(heldNotes.begin(), heldNotes.end(),
            [note](const HeldNote& h) { return h.note == note; }), heldNotes.end());

        if (!p.latch)
            latchedNotes = heldNotes;
    }

    bool hasActiveNotes(const ArpParams& p) const noexcept
    {
        return p.latch ? !latchedNotes.empty() : !heldNotes.empty();
    }

    void advanceSample(const ArpParams& p, double hostBpm, std::vector<Event>& outEvents)
    {
        if (!p.enabled)
        {
            if (activeArpNote >= 0)
            {
                outEvents.push_back({activeArpNote, 0, false});
                activeArpNote = -1;
            }
            return;
        }

        // Gate off check
        if (activeArpNote >= 0 && gateSamplesRemaining > 0)
        {
            if (--gateSamplesRemaining == 0)
            {
                outEvents.push_back({activeArpNote, 0, false});
                activeArpNote = -1;
            }
        }

        const auto& pool = p.latch ? latchedNotes : heldNotes;
        if (pool.empty())
            return;

        if (samplesUntilNextStep <= 0.0)
        {
            // Determine BPM: use internal Arp speed (64..191 BPM) or host BPM
            const double bpm = (hostBpm > 20.0) ? hostBpm : static_cast<double>(64 + p.speed);
            // ArpSync index 0..33 maps cleanly to syncIndexToBeats(sync + 1)
            const double stepBeats = syncIndexToBeats(static_cast<uint8_t>(std::min<int>(p.sync + 1, 34)));
            const double stepSamples = std::max(64.0, stepBeats * (60.0 / bpm) * sr);
            samplesUntilNextStep += stepSamples;

            // Trance / Tech Trance 16-step accent & gate patterns
            // 0 = rest, 1 = normal, 2 = accent, 3 = octave jump accent
            static constexpr uint8_t patterns[8][16] = {
                {2,1,1,1, 2,1,1,1, 2,1,1,1, 2,1,1,1}, // 0: Classic Straight 16ths
                {2,0,1,2, 0,1,2,0, 1,2,0,1, 2,1,3,1}, // 1: Ferry/Uplifting Trance Gate
                {2,1,0,2, 1,0,2,1, 2,0,1,3, 1,0,2,1}, // 2: Tech Trance Rolling Acid
                {2,0,3,0, 1,2,0,1, 2,0,3,1, 0,2,1,0}, // 3: Binary Finary Syncopated
                {2,1,2,0, 1,3,1,0, 2,1,2,0, 3,1,2,1}, // 4: Euphoric Octave Bounce
                {2,0,0,2, 0,0,2,0, 2,0,1,0, 2,1,0,1}, // 5: Progressive Pluck Groove
                {2,2,1,0, 2,1,3,1, 2,2,1,0, 2,3,1,2}, // 6: Hard Trance 140 Drive
                {2,1,3,1, 2,1,3,1, 2,1,3,1, 2,3,1,3}  // 7: Octave Saw Machine
            };

            const uint8_t patVal = patterns[p.patternSelect & 7][stepIndex & 15];

            if (!p.mute && patVal > 0)
            {
                // Build ordered note sequence across octaveRange (1..4 octaves)
                std::vector<HeldNote> ordered = pool;
                const uint8_t orderMode = p.noteOrdering % 6;
                if (orderMode == 0 || orderMode == 1) // Up
                    std::sort(ordered.begin(), ordered.end(), [](const HeldNote& a, const HeldNote& b) { return a.note < b.note; });
                else if (orderMode == 2 || orderMode == 3) // Down
                    std::sort(ordered.begin(), ordered.end(), [](const HeldNote& a, const HeldNote& b) { return a.note > b.note; });

                const int octaves = static_cast<int>(p.octaveRange & 3) + 1;
                const int totalSteps = static_cast<int>(ordered.size()) * octaves;
                const int pos = stepIndex % std::max(1, totalSteps);
                const int noteIdx = pos % static_cast<int>(ordered.size());
                const int octShift = (pos / static_cast<int>(ordered.size())) * 12;

                int playNote = ordered[static_cast<size_t>(noteIdx)].note + octShift + (patVal == 3 ? 12 : 0);
                playNote = std::clamp(playNote, 0, 127);

                int vel = ordered[static_cast<size_t>(noteIdx)].velocity;
                if (p.velocityMode == 1) vel = 120;
                else if (p.velocityMode == 2) vel = 72;
                if (patVal >= 2) vel = std::min(127, vel + 18);

                if (activeArpNote >= 0)
                    outEvents.push_back({activeArpNote, 0, false});

                outEvents.push_back({playNote, vel, true});
                activeArpNote = playNote;

                const float gateFrac = std::clamp(0.08f + unipolarToFloat(p.gateTime) * 0.88f, 0.08f, 0.96f);
                gateSamplesRemaining = std::max(16, static_cast<int>(stepSamples * gateFrac));
            }

            ++stepIndex;
        }

        samplesUntilNextStep -= 1.0;
    }

private:
    struct HeldNote { int note; int velocity; };

    double sr = 44100.0;
    std::vector<HeldNote> heldNotes;
    std::vector<HeldNote> latchedNotes;
    int stepIndex = 0;
    double samplesUntilNextStep = 0.0;
    int gateSamplesRemaining = 0;
    int activeArpNote = -1;
};

} // namespace supernova
