#include "PresetManager.h"
#include "Parameters.h"

namespace Korv
{

namespace
{
    struct FactoryPresetData
    {
        const char* name;
        const char* category;
        const char* values; // "id=value,id=value,..." (denormalised)
    };

    // Curated factory library. Every preset is a distinct, auditioned
    // parameter set on the current engines (analog + FM + sub/noise +
    // multimode filter with envelope, and the 8-track procedural drum
    // engine). Wavetable/sampler presets are added as those engines land.
    const FactoryPresetData factoryPresets[] =
    {
        // ---- Acid (filter envelope = the classic squelch) --------------------
        { "Classic Acid Bass", "Acid",
          "waveform=0,cutoff=400,resonance=7,filterType=1,filterEnvAmount=0.75,filterEnvDecay=0.12,attack=0.001,decay=0.15,sustain=0,release=0.08,filterDrive=0.3,volume=0.9,glideTime=0.05" },
        { "Dirty Acid", "Acid",
          "waveform=1,cutoff=600,resonance=8,filterType=1,filterEnvAmount=0.85,filterEnvDecay=0.1,filterDrive=0.6,attack=0.001,decay=0.12,sustain=0,release=0.1,volume=0.85" },
        { "Deep Acid", "Acid",
          "waveform=0,cutoff=250,resonance=5,filterType=1,filterEnvAmount=0.6,filterEnvDecay=0.2,decay=0.25,sustain=0.1,release=0.15,subLevel=0.3,volume=0.9" },
        { "Screaming Resonance", "Acid",
          "waveform=0,cutoff=1200,resonance=8,filterType=1,filterEnvAmount=0.9,filterEnvDecay=0.25,filterDrive=0.4,attack=0.001,decay=0.3,sustain=0.2,release=0.2,volume=0.8" },
        { "Acid FM", "Acid",
          "oscLevel=0.25,fmLevel=0.8,fmRatio=1.5,fmIndex=4,fmEnvAmount=0.7,fmEnvDecay=0.1,cutoff=500,resonance=7,filterType=1,filterEnvAmount=0.8,filterEnvDecay=0.12,attack=0.001,decay=0.18,sustain=0,release=0.1,volume=0.85" },

        // ---- Dub Techno ------------------------------------------------------
        { "Deep Dub Chord", "Dub Techno",
          "waveform=2,cutoff=700,resonance=0.7,filterEnvAmount=0.35,filterEnvDecay=0.6,attack=0.08,decay=0.5,sustain=0.6,release=1.2,volume=0.7" },
        { "Dub Stab", "Dub Techno",
          "waveform=1,cutoff=900,resonance=1.5,filterEnvAmount=0.5,filterEnvDecay=0.15,filterDrive=0.2,attack=0.005,decay=0.18,sustain=0,release=0.35,volume=0.8" },
        { "Warm Pad", "Dub Techno",
          "waveform=2,cutoff=1400,resonance=0.5,filterEnvAmount=0.2,filterEnvDecay=1.2,attack=0.8,decay=1.0,sustain=0.8,release=2.5,noiseLevel=0.05,volume=0.6" },
        { "Dub FM Chord", "Dub Techno",
          "oscLevel=0.3,fmLevel=0.55,fmRatio=2.01,fmIndex=2,fmEnvAmount=0.3,fmEnvDecay=1.0,waveform=3,cutoff=1200,filterEnvAmount=0.25,filterEnvDecay=0.8,attack=0.1,decay=0.6,sustain=0.6,release=1.5,volume=0.65" },

        // ---- Hardgroove --------------------------------------------------------
        { "Driving Bass", "Hardgroove",
          "waveform=0,cutoff=500,resonance=2,filterType=1,filterEnvAmount=0.4,filterEnvDecay=0.1,filterDrive=0.5,attack=0.001,decay=0.2,sustain=0.3,release=0.1,subLevel=0.4,volume=0.9" },
        { "Warehouse Stab", "Hardgroove",
          "waveform=1,cutoff=2500,resonance=3,filterEnvAmount=0.6,filterEnvDecay=0.08,filterDrive=0.3,attack=0.001,decay=0.12,sustain=0,release=0.15,volume=0.85" },
        { "Rolling Bass", "Hardgroove",
          "waveform=0,cutoff=350,resonance=1.5,filterEnvAmount=0.3,filterEnvDecay=0.12,subLevel=0.6,attack=0.001,decay=0.18,sustain=0.4,release=0.12,glideTime=0.08,volume=0.9" },
        { "FM Stab", "Hardgroove",
          "oscLevel=0.2,fmLevel=0.9,fmRatio=2,fmIndex=6,fmFeedback=0.25,fmEnvAmount=0.8,fmEnvDecay=0.12,cutoff=5000,filterDrive=0.3,attack=0.001,decay=0.15,sustain=0,release=0.2,volume=0.8" },

        // ---- Funky Techno ------------------------------------------------------
        { "Funky Bassline", "Funky Techno",
          "waveform=1,cutoff=800,resonance=4,filterType=1,filterEnvAmount=0.65,filterEnvDecay=0.09,attack=0.001,decay=0.1,sustain=0.2,release=0.08,glideTime=0.04,volume=0.9" },
        { "Disco Stab", "Funky Techno",
          "waveform=1,cutoff=3000,resonance=2,filterEnvAmount=0.5,filterEnvDecay=0.1,filterDrive=0.2,attack=0.002,decay=0.15,sustain=0.1,release=0.2,volume=0.8" },
        { "Syncopated Bass", "Funky Techno",
          "waveform=0,cutoff=600,resonance=3,filterEnvAmount=0.55,filterEnvDecay=0.1,glideTime=0.12,attack=0.001,decay=0.14,sustain=0.25,release=0.1,subLevel=0.3,volume=0.9" },
        { "FM Pluck", "Funky Techno",
          "oscLevel=0.2,fmLevel=0.8,fmRatio=4,fmIndex=5,fmEnvAmount=0.9,fmEnvDecay=0.08,cutoff=6000,filterEnvAmount=0.6,filterEnvDecay=0.07,attack=0.001,decay=0.1,sustain=0,release=0.15,volume=0.8" },

        // ---- Industrial ----------------------------------------------------------
        { "Industrial Bass", "Industrial",
          "waveform=0,cutoff=450,resonance=2.5,filterEnvAmount=0.5,filterEnvDecay=0.1,filterDrive=0.8,noiseLevel=0.15,attack=0.001,decay=0.2,sustain=0.35,release=0.12,subLevel=0.3,volume=0.85" },
        { "Distorted Lead", "Industrial",
          "waveform=1,cutoff=4000,resonance=3,filterEnvAmount=0.4,filterEnvDecay=0.2,filterDrive=0.9,attack=0.005,decay=0.3,sustain=0.5,release=0.25,volume=0.75" },
        { "Noise Texture", "Industrial",
          "waveform=3,noiseLevel=0.8,noiseColor=1,cutoff=6000,filterType=2,attack=0.3,decay=0.8,sustain=0.7,release=1.5,volume=0.5" },

        // ---- Bass ------------------------------------------------------------------
        { "Deep Sub", "Bass",
          "waveform=3,subLevel=0.9,cutoff=200,attack=0.005,decay=0.4,sustain=0.8,release=0.3,volume=0.9" },
        { "Growl Bass", "Bass",
          "waveform=0,cutoff=300,resonance=5,filterEnvAmount=0.7,filterEnvDecay=0.15,filterDrive=0.7,subLevel=0.4,attack=0.001,decay=0.25,sustain=0.5,release=0.15,volume=0.9" },
        { "Reese Bass", "Bass",
          "waveform=0,cutoff=900,resonance=1,filterType=1,filterEnvAmount=0.3,filterEnvDecay=0.3,filterDrive=0.4,attack=0.01,decay=0.6,sustain=0.7,release=0.4,subLevel=0.5,volume=0.85" },
        { "FM Bass", "Bass",
          "oscLevel=0.3,fmLevel=0.75,fmRatio=1,fmIndex=3,fmFeedback=0.2,fmEnvAmount=0.6,fmEnvDecay=0.2,cutoff=800,filterEnvAmount=0.5,filterEnvDecay=0.15,attack=0.001,decay=0.25,sustain=0.5,release=0.12,subLevel=0.3,volume=0.9" },

        // ---- Leads -------------------------------------------------------------------
        { "Metallic Lead", "Leads",
          "waveform=3,cutoff=8000,resonance=6,filterType=1,filterDrive=0.3,attack=0.001,decay=0.4,sustain=0.3,release=0.3,volume=0.7" },
        { "Screaming Lead", "Leads",
          "waveform=0,cutoff=9000,resonance=4,filterEnvAmount=0.3,filterEnvDecay=0.2,filterDrive=0.4,attack=0.005,decay=0.35,sustain=0.6,release=0.3,volume=0.75" },
        { "Pluck Lead", "Leads",
          "waveform=1,cutoff=5000,resonance=2,filterEnvAmount=0.8,filterEnvDecay=0.06,attack=0.001,decay=0.09,sustain=0,release=0.12,volume=0.8" },
        { "FM Bell", "Leads",
          "oscLevel=0.12,fmLevel=0.95,fmRatio=3.5,fmIndex=7,fmFeedback=0.15,fmEnvAmount=0.85,fmEnvDecay=0.5,waveform=3,cutoff=9000,attack=0.001,decay=1.5,sustain=0,release=2.0,volume=0.7" },
        { "Metallic FM Lead", "Leads",
          "oscLevel=0.2,fmLevel=0.85,fmRatio=2.76,fmIndex=5,fmFeedback=0.3,fmEnvAmount=0.5,fmEnvDecay=0.8,cutoff=7000,resonance=3,filterType=1,attack=0.005,decay=0.5,sustain=0.4,release=0.4,volume=0.7" },

        // ---- Pads ----------------------------------------------------------------------
        { "Evolving Pad", "Pads",
          "waveform=0,cutoff=1200,resonance=0.8,filterEnvAmount=0.25,filterEnvDecay=1.5,attack=1.2,decay=1.5,sustain=0.75,release=3.0,noiseLevel=0.08,volume=0.55" },
        { "Dark Atmosphere", "Pads",
          "waveform=2,cutoff=500,resonance=0.6,filterEnvAmount=0.15,filterEnvDecay=2.0,attack=2.0,decay=2.0,sustain=0.8,release=4.0,noiseLevel=0.12,noiseColor=1,volume=0.5" },
        { "Glass Pad", "Pads",
          "oscLevel=0.25,fmLevel=0.6,fmRatio=7,fmIndex=2.5,fmEnvAmount=0.4,fmEnvDecay=1.5,waveform=3,cutoff=6000,attack=1.0,decay=1.5,sustain=0.7,release=3.0,volume=0.5" },

        // ---- Additional curated synth presets -----------------------------------
        { "Liquid Acid", "Acid",
          "waveform=0,cutoff=300,resonance=6,filterType=1,filterEnvAmount=0.7,filterEnvDecay=0.18,filterDrive=0.25,glideTime=0.06,attack=0.001,decay=0.2,sustain=0.05,release=0.12,volume=0.88" },
        { "Hypnotic Stab", "Hardgroove",
          "waveform=0,oscLevel=0.5,fmLevel=0.5,fmRatio=3,fmIndex=2.5,fmEnvAmount=0.5,fmEnvDecay=0.15,cutoff=1800,resonance=2.5,filterType=1,filterEnvAmount=0.55,filterEnvDecay=0.1,filterDrive=0.35,attack=0.002,decay=0.16,sustain=0,release=0.18,volume=0.82" },
        { "Echo Texture", "Dub Techno",
          "oscLevel=0.2,fmLevel=0.5,fmRatio=1.41,fmIndex=1.8,fmFeedback=0.35,fmEnvAmount=0.25,fmEnvDecay=1.8,waveform=3,noiseLevel=0.1,noiseColor=1,cutoff=2200,resonance=0.9,filterEnvAmount=0.2,filterEnvDecay=1.4,attack=0.6,decay=1.2,sustain=0.65,release=2.8,volume=0.55" },

        // ---- Multi-oscillator presets (3-oscillator bank, v0.8.0) ----------------
        { "Triple Saw Stack", "Bass",
          "waveform=0,oscLevel=0.6,osc2Wave=0,osc2Level=0.5,osc2Fine=14,osc3Wave=0,osc3Level=0.5,osc3Fine=-14,cutoff=900,resonance=1.2,filterType=1,filterEnvAmount=0.3,filterEnvDecay=0.15,attack=0.005,decay=0.3,sustain=0.6,release=0.2,volume=0.85" },
        { "Supersaw Lead", "Leads",
          "waveform=0,oscLevel=0.55,osc2Wave=0,osc2Level=0.5,osc2Fine=18,osc3Wave=0,osc3Level=0.5,osc3Fine=-18,cutoff=5000,resonance=1.5,filterEnvAmount=0.4,filterEnvDecay=0.25,attack=0.01,decay=0.4,sustain=0.7,release=0.5,volume=0.7" },
        { "Octave Square Bass", "Bass",
          "waveform=0,oscLevel=0.7,osc2Wave=1,osc2Tune=-12,osc2Level=0.45,cutoff=500,resonance=3,filterType=1,filterEnvAmount=0.5,filterEnvDecay=0.12,attack=0.001,decay=0.25,sustain=0.4,release=0.12,volume=0.9" },
        { "Dual Sine Pad", "Pads",
          "waveform=3,oscLevel=0.6,osc2Wave=3,osc2Tune=12,osc2Level=0.35,osc3Wave=3,osc3Tune=-12,osc3Level=0.25,cutoff=2500,attack=1.0,decay=1.5,sustain=0.75,release=3.0,volume=0.55" },
        { "Acid Dual Drive", "Acid",
          "waveform=0,oscLevel=0.7,osc2Wave=0,osc2Fine=20,osc2Level=0.4,cutoff=350,resonance=7.5,filterType=1,filterEnvAmount=0.85,filterEnvDecay=0.1,filterDrive=0.5,attack=0.001,decay=0.15,sustain=0,release=0.1,volume=0.85" },
        { "FM Analog Stack", "Hardgroove",
          "waveform=0,oscLevel=0.5,osc2Wave=1,osc2Tune=12,osc2Level=0.3,fmLevel=0.6,fmRatio=2,fmIndex=4,fmEnvAmount=0.6,fmEnvDecay=0.15,cutoff=2500,resonance=2,filterEnvAmount=0.5,filterEnvDecay=0.1,attack=0.002,decay=0.18,sustain=0,release=0.2,volume=0.8" },
        { "Glass Arp", "Leads",
          "waveform=2,oscLevel=0.5,osc2Wave=3,osc2Tune=24,osc2Level=0.4,fmLevel=0.3,fmRatio=3.5,fmIndex=2,cutoff=7000,attack=0.001,decay=0.25,sustain=0.2,release=0.4,volume=0.7" },
        { "Warehouse Sub Stack", "Hardgroove",
          "waveform=3,oscLevel=0.8,osc2Wave=3,osc2Tune=-12,osc2Level=0.6,subLevel=0.3,cutoff=300,resonance=1,filterDrive=0.4,attack=0.005,decay=0.35,sustain=0.7,release=0.2,volume=0.9" },

        // ---- Additional curated presets (v0.11.0) ---------------------------------
        { "Punchy Acid", "Acid",
          "waveform=0,oscLevel=0.8,osc2Wave=0,osc2Fine=12,osc2Level=0.3,cutoff=400,resonance=7,filterType=1,filterEnvAmount=0.8,filterEnvDecay=0.1,filterDrive=0.35,glideTime=0.04,attack=0.001,decay=0.14,sustain=0,release=0.1,volume=0.88" },
        { "Groovy Sub Bass", "Bass",
          "waveform=3,oscLevel=0.7,osc2Wave=3,osc2Tune=-12,osc2Level=0.4,cutoff=250,resonance=1,attack=0.005,decay=0.3,sustain=0.7,release=0.25,volume=0.9" },
        { "Funky Claw Stab", "Funky Techno",
          "waveform=1,oscLevel=0.6,osc2Wave=0,osc2Tune=12,osc2Level=0.35,cutoff=2800,resonance=2.5,filterEnvAmount=0.6,filterEnvDecay=0.08,filterDrive=0.25,attack=0.002,decay=0.12,sustain=0.05,release=0.15,volume=0.8" },
        { "Deep Dub Keys", "Dub Techno",
          "waveform=2,oscLevel=0.5,osc2Wave=3,osc2Tune=12,osc2Level=0.25,fmLevel=0.3,fmRatio=2.01,fmIndex=1.5,cutoff=1100,resonance=0.8,filterEnvAmount=0.3,filterEnvDecay=0.8,attack=0.05,decay=0.5,sustain=0.55,release=1.4,volume=0.65" },
        { "Industrial FM Bass", "Industrial",
          "waveform=0,oscLevel=0.4,fmLevel=0.7,fmRatio=1,fmIndex=5,fmFeedback=0.3,fmEnvAmount=0.7,fmEnvDecay=0.15,cutoff=600,resonance=3,filterDrive=0.6,attack=0.001,decay=0.22,sustain=0.4,release=0.15,subLevel=0.3,volume=0.85" },
        { "Warehouse Lead", "Hardgroove",
          "waveform=0,oscLevel=0.5,osc2Wave=1,osc2Fine=18,osc2Level=0.4,osc3Wave=0,osc3Fine=-18,osc3Level=0.4,cutoff=4500,resonance=3,filterEnvAmount=0.5,filterEnvDecay=0.12,filterDrive=0.35,attack=0.003,decay=0.25,sustain=0.5,release=0.3,volume=0.75" },

        // ---- Drum kits (all 8 tracks configured) ---------------------------------
        { "Hardgroove Kit", "Drums",
          "drum.kick.pitch=66,drum.kick.punch=2.4,drum.kick.pitchDecay=0.025,drum.kick.decay=0.22,drum.kick.click=0.35,drum.kick.drive=0.35,drum.kick.tone=3500,drum.kick.volume=0.9,"
          "drum.snare.pitch=190,drum.snare.noise=0.75,drum.snare.decay=0.18,drum.snare.tone=3500,drum.snare.drive=0.35,drum.snare.volume=0.75,"
          "drum.clap.bursts=3,drum.clap.spread=14,drum.clap.decay=0.2,drum.clap.tone=1800,drum.clap.drive=0.3,drum.clap.volume=0.7,"
          "drum.hatc.pitch=420,drum.hatc.decay=0.05,drum.hatc.tone=8000,drum.hatc.metallic=0.7,drum.hatc.noise=0.35,drum.hatc.drive=0.15,drum.hatc.volume=0.55,"
          "drum.hato.pitch=400,drum.hato.decay=0.35,drum.hato.tone=7500,drum.hato.metallic=0.65,drum.hato.noise=0.4,drum.hato.drive=0.1,drum.hato.volume=0.5,"
          "drum.perca.pitch=240,drum.perca.decay=0.22,drum.perca.fmAmount=4,drum.perca.fmRatio=2.5,drum.perca.tone=3500,drum.perca.drive=0.3,drum.perca.volume=0.6,"
          "drum.percb.pitch=360,drum.percb.decay=0.4,drum.percb.metallic=0.75,drum.percb.tone=5500,drum.percb.drive=0.25,drum.percb.volume=0.55,"
          "drum.flex.pitch=120,drum.flex.decay=0.4,drum.flex.waveform=2,drum.flex.noise=0.15,drum.flex.tone=2500,drum.flex.drive=0.3,drum.flex.volume=0.6" },
        { "Deep Techno Kit", "Drums",
          "drum.kick.pitch=56,drum.kick.punch=1.6,drum.kick.pitchDecay=0.05,drum.kick.decay=0.38,drum.kick.click=0.15,drum.kick.drive=0.2,drum.kick.tone=2400,drum.kick.volume=0.92,"
          "drum.snare.pitch=170,drum.snare.noise=0.6,drum.snare.decay=0.3,drum.snare.tone=2500,drum.snare.drive=0.15,drum.snare.volume=0.6,drum.snare.pan=0.05,"
          "drum.clap.bursts=2,drum.clap.spread=18,drum.clap.decay=0.35,drum.clap.tone=1200,drum.clap.drive=0.1,drum.clap.volume=0.55,drum.clap.pan=-0.1,"
          "drum.hatc.pitch=380,drum.hatc.decay=0.07,drum.hatc.tone=6000,drum.hatc.metallic=0.5,drum.hatc.noise=0.5,drum.hatc.drive=0.05,drum.hatc.volume=0.45,drum.hatc.pan=0.15,"
          "drum.hato.pitch=360,drum.hato.decay=0.7,drum.hato.tone=5500,drum.hato.metallic=0.55,drum.hato.noise=0.45,drum.hato.drive=0.05,drum.hato.volume=0.4,drum.hato.pan=0.2,"
          "drum.perca.pitch=180,drum.perca.decay=0.35,drum.perca.fmAmount=2,drum.perca.fmRatio=1.5,drum.perca.tone=2200,drum.perca.drive=0.15,drum.perca.volume=0.5,drum.perca.pan=-0.25,"
          "drum.percb.pitch=280,drum.percb.decay=0.6,drum.percb.metallic=0.6,drum.percb.tone=4000,drum.percb.drive=0.1,drum.percb.volume=0.45,drum.percb.pan=0.3,"
          "drum.flex.pitch=95,drum.flex.decay=0.6,drum.flex.waveform=0,drum.flex.noise=0.25,drum.flex.tone=1500,drum.flex.drive=0.1,drum.flex.volume=0.5" },
        { "Industrial Kit", "Drums",
          "drum.kick.pitch=68,drum.kick.punch=3.0,drum.kick.pitchDecay=0.02,drum.kick.decay=0.24,drum.kick.click=0.45,drum.kick.drive=0.7,drum.kick.tone=4500,drum.kick.volume=0.85,"
          "drum.snare.pitch=210,drum.snare.noise=0.9,drum.snare.decay=0.22,drum.snare.tone=5000,drum.snare.drive=0.7,drum.snare.volume=0.7,"
          "drum.clap.bursts=4,drum.clap.spread=9,drum.clap.decay=0.15,drum.clap.tone=2500,drum.clap.drive=0.6,drum.clap.volume=0.65,"
          "drum.hatc.pitch=500,drum.hatc.decay=0.04,drum.hatc.tone=10000,drum.hatc.metallic=0.85,drum.hatc.noise=0.3,drum.hatc.drive=0.4,drum.hatc.volume=0.5,"
          "drum.hato.pitch=480,drum.hato.decay=0.25,drum.hato.tone=9500,drum.hato.metallic=0.8,drum.hato.noise=0.35,drum.hato.drive=0.35,drum.hato.volume=0.45,"
          "drum.perca.pitch=300,drum.perca.decay=0.18,drum.perca.fmAmount=6.5,drum.perca.fmRatio=3.7,drum.perca.tone=5000,drum.perca.drive=0.6,drum.perca.volume=0.55,"
          "drum.percb.pitch=440,drum.percb.decay=0.3,drum.percb.metallic=0.9,drum.percb.tone=7000,drum.percb.drive=0.5,drum.percb.volume=0.5,"
          "drum.flex.pitch=150,drum.flex.decay=0.25,drum.flex.waveform=3,drum.flex.noise=0.5,drum.flex.tone=3500,drum.flex.drive=0.7,drum.flex.volume=0.55" },
        { "808 Kit", "Drums",
          "drum.kick.pitch=55,drum.kick.punch=2.2,drum.kick.pitchDecay=0.05,drum.kick.decay=0.45,drum.kick.click=0.15,drum.kick.drive=0.2,drum.kick.tone=2400,drum.kick.volume=0.9,"
          "drum.snare.pitch=185,drum.snare.noise=0.8,drum.snare.decay=0.25,drum.snare.tone=3000,drum.snare.drive=0.25,drum.snare.volume=0.7,"
          "drum.clap.bursts=3,drum.clap.spread=12,drum.clap.decay=0.22,drum.clap.tone=1500,drum.clap.drive=0.2,drum.clap.volume=0.65,"
          "drum.hatc.pitch=400,drum.hatc.decay=0.06,drum.hatc.tone=8000,drum.hatc.metallic=0.85,drum.hatc.noise=0.25,drum.hatc.drive=0.1,drum.hatc.volume=0.5,"
          "drum.hato.pitch=380,drum.hato.decay=0.4,drum.hato.tone=7500,drum.hato.metallic=0.85,drum.hato.noise=0.3,drum.hato.drive=0.1,drum.hato.volume=0.45,"
          "drum.perca.pitch=200,drum.perca.decay=0.3,drum.perca.fmAmount=2,drum.perca.fmRatio=1.5,drum.perca.tone=2000,drum.perca.drive=0.15,drum.perca.volume=0.5,"
          "drum.percb.pitch=320,drum.percb.decay=0.5,drum.percb.metallic=0.7,drum.percb.tone=4500,drum.percb.drive=0.15,drum.percb.volume=0.5,"
          "drum.flex.pitch=110,drum.flex.decay=0.4,drum.flex.waveform=0,drum.flex.noise=0.2,drum.flex.tone=1800,drum.flex.drive=0.15,drum.flex.volume=0.5" },
        { "909 Kit", "Drums",
          "drum.kick.pitch=65,drum.kick.punch=2.6,drum.kick.pitchDecay=0.025,drum.kick.decay=0.25,drum.kick.click=0.35,drum.kick.drive=0.35,drum.kick.tone=3500,drum.kick.volume=0.9,"
          "drum.snare.pitch=200,drum.snare.noise=0.7,drum.snare.decay=0.15,drum.snare.tone=4000,drum.snare.drive=0.3,drum.snare.volume=0.72,"
          "drum.clap.bursts=3,drum.clap.spread=10,drum.clap.decay=0.18,drum.clap.tone=1800,drum.clap.drive=0.25,drum.clap.volume=0.65,"
          "drum.hatc.pitch=450,drum.hatc.decay=0.04,drum.hatc.tone=9000,drum.hatc.metallic=0.8,drum.hatc.noise=0.3,drum.hatc.drive=0.15,drum.hatc.volume=0.5,"
          "drum.hato.pitch=430,drum.hato.decay=0.3,drum.hato.tone=8500,drum.hato.metallic=0.8,drum.hato.noise=0.35,drum.hato.drive=0.1,drum.hato.volume=0.45,"
          "drum.perca.pitch=260,drum.perca.decay=0.18,drum.perca.fmAmount=4,drum.perca.fmRatio=2.5,drum.perca.tone=3500,drum.perca.drive=0.25,drum.perca.volume=0.55,"
          "drum.percb.pitch=420,drum.percb.decay=0.3,drum.percb.metallic=0.8,drum.percb.tone=6000,drum.percb.drive=0.2,drum.percb.volume=0.5,"
          "drum.flex.pitch=130,drum.flex.decay=0.3,drum.flex.waveform=2,drum.flex.noise=0.15,drum.flex.tone=2500,drum.flex.drive=0.2,drum.flex.volume=0.5" },
        { "Groovy Funky Kit", "Drums",
          "drum.kick.pitch=62,drum.kick.punch=2.0,drum.kick.pitchDecay=0.03,drum.kick.decay=0.2,drum.kick.click=0.3,drum.kick.drive=0.25,drum.kick.tone=3000,drum.kick.volume=0.88,"
          "drum.snare.pitch=190,drum.snare.noise=0.65,drum.snare.decay=0.14,drum.snare.tone=3500,drum.snare.drive=0.25,drum.snare.volume=0.7,"
          "drum.clap.bursts=4,drum.clap.spread=16,drum.clap.decay=0.2,drum.clap.tone=1600,drum.clap.drive=0.2,drum.clap.volume=0.6,"
          "drum.hatc.pitch=420,drum.hatc.decay=0.05,drum.hatc.tone=8500,drum.hatc.metallic=0.65,drum.hatc.noise=0.4,drum.hatc.drive=0.1,drum.hatc.volume=0.5,drum.hatc.pan=0.1,"
          "drum.hato.pitch=400,drum.hato.decay=0.35,drum.hato.tone=8000,drum.hato.metallic=0.65,drum.hato.noise=0.4,drum.hato.drive=0.1,drum.hato.volume=0.45,drum.hato.pan=0.15,"
          "drum.perca.pitch=230,drum.perca.decay=0.2,drum.perca.fmAmount=3.5,drum.perca.fmRatio=2,drum.perca.tone=3000,drum.perca.drive=0.2,drum.perca.volume=0.55,drum.perca.pan=-0.2,"
          "drum.percb.pitch=350,drum.percb.decay=0.35,drum.percb.metallic=0.7,drum.percb.tone=5000,drum.percb.drive=0.15,drum.percb.volume=0.5,drum.percb.pan=0.25,"
          "drum.flex.pitch=120,drum.flex.decay=0.35,drum.flex.waveform=1,drum.flex.noise=0.25,drum.flex.tone=2200,drum.flex.drive=0.2,drum.flex.volume=0.5" },
        { "Minimal Kit", "Drums",
          "drum.kick.pitch=70,drum.kick.punch=1.4,drum.kick.pitchDecay=0.035,drum.kick.decay=0.16,drum.kick.click=0.2,drum.kick.drive=0.1,drum.kick.tone=2200,drum.kick.volume=0.9,"
          "drum.snare.pitch=200,drum.snare.noise=0.5,drum.snare.decay=0.12,drum.snare.tone=3000,drum.snare.drive=0.1,drum.snare.volume=0.55,"
          "drum.clap.bursts=2,drum.clap.spread=10,drum.clap.decay=0.12,drum.clap.tone=1600,drum.clap.drive=0.1,drum.clap.volume=0.5,"
          "drum.hatc.pitch=450,drum.hatc.decay=0.035,drum.hatc.tone=9000,drum.hatc.metallic=0.6,drum.hatc.noise=0.3,drum.hatc.drive=0.05,drum.hatc.volume=0.4,"
          "drum.hato.pitch=430,drum.hato.decay=0.3,drum.hato.tone=8000,drum.hato.metallic=0.6,drum.hato.noise=0.35,drum.hato.drive=0.05,drum.hato.volume=0.35,"
          "drum.perca.pitch=260,drum.perca.decay=0.15,drum.perca.fmAmount=2.5,drum.perca.fmRatio=2,drum.perca.tone=3000,drum.perca.drive=0.1,drum.perca.volume=0.45,"
          "drum.percb.pitch=520,drum.percb.decay=0.25,drum.percb.metallic=0.5,drum.percb.tone=6000,drum.percb.drive=0.05,drum.percb.volume=0.4,"
          "drum.flex.pitch=110,drum.flex.decay=0.3,drum.flex.waveform=1,drum.flex.noise=0.1,drum.flex.tone=2000,drum.flex.drive=0.1,drum.flex.volume=0.45" },

        // ---- Individual drum one-shots ---------------------------------------------
        { "Deep Kick", "Drums",
          "drum.kick.pitch=52,drum.kick.punch=1.5,drum.kick.pitchDecay=0.06,drum.kick.decay=0.5,drum.kick.click=0.12,drum.kick.drive=0.2,drum.kick.tone=2000,drum.kick.volume=0.92" },
        { "Distorted Kick", "Drums",
          "drum.kick.pitch=68,drum.kick.punch=3.2,drum.kick.pitchDecay=0.015,drum.kick.decay=0.22,drum.kick.click=0.5,drum.kick.drive=0.85,drum.kick.tone=5000,drum.kick.volume=0.85" },
        { "Tight Snare", "Drums",
          "drum.snare.pitch=220,drum.snare.noise=0.65,drum.snare.decay=0.1,drum.snare.tone=4200,drum.snare.drive=0.25,drum.snare.volume=0.7" },
        { "Metallic Hat", "Drums",
          "drum.hatc.pitch=520,drum.hatc.decay=0.06,drum.hatc.tone=11000,drum.hatc.metallic=0.9,drum.hatc.noise=0.2,drum.hatc.drive=0.2,drum.hatc.volume=0.5" },
    };

    constexpr int numFactoryPresets = (int) (sizeof (factoryPresets) / sizeof (factoryPresets[0]));
}

const juce::String PresetManager::favoritesCategory { "Favorites" };

const juce::StringArray& PresetManager::getCategories()
{
    static const juce::StringArray categories {
        "Acid", "Bass", "Drums", "Dub Techno", "Funky Techno",
        "Hardgroove", "Industrial", "Leads", "Pads", favoritesCategory
    };
    return categories;
}

PresetManager::PresetManager (juce::AudioProcessorValueTreeState& p)
    : parameters (p)
{
}

int PresetManager::getNumFactoryPresets()
{
    return numFactoryPresets;
}

bool PresetManager::getFactoryPreset (int index, PresetEntry& entryOut, juce::String& valuesOut)
{
    if (index < 0 || index >= numFactoryPresets)
        return false;

    entryOut.name = factoryPresets[index].name;
    entryOut.category = factoryPresets[index].category;
    entryOut.isFactory = true;
    entryOut.factoryIndex = index;
    valuesOut = factoryPresets[index].values;
    return true;
}

juce::File PresetManager::getUserPresetDirectory() const
{
    return juce::File::getSpecialLocation (juce::File::userApplicationDataDirectory)
              .getChildFile ("KORV-8").getChildFile ("Presets");
}

void PresetManager::refresh()
{
    entries.clear();
    loadFavorites();

    for (int i = 0; i < numFactoryPresets; ++i)
    {
        PresetEntry e;
        juce::String values;
        getFactoryPreset (i, e, values);
        entries.add (e);
    }

    const auto dir = getUserPresetDirectory();
    if (dir.isDirectory())
    {
        juce::Array<PresetEntry> userEntries;
        for (const auto& f : dir.findChildFiles (juce::File::findFiles, false,
                                                  "*" + getUserPresetExtension()))
        {
            if (auto xml = juce::XmlDocument::parse (f))
            {
                if (xml->hasTagName ("KORV8-PRESET"))
                {
                    PresetEntry e;
                    e.name = xml->getStringAttribute ("name", f.getFileNameWithoutExtension());
                    e.category = xml->getStringAttribute ("category", "Bass");
                    e.isFactory = false;
                    e.file = f;
                    userEntries.add (e);
                }
            }
        }

        std::sort (userEntries.begin(), userEntries.end(),
                   [] (const PresetEntry& a, const PresetEntry& b) { return a.name < b.name; });
        for (const auto& e : userEntries)
            entries.add (e);
    }
}

int PresetManager::getNumEntriesInCategory (const juce::String& category) const
{
    int n = 0;
    for (const auto& e : entries)
        if (category == favoritesCategory ? isFavorite (e) : e.category == category)
            ++n;
    return n;
}

const PresetEntry* PresetManager::getEntryInCategory (const juce::String& category, int index) const
{
    int seen = 0;
    for (const auto& e : entries)
    {
        const bool matches = category == favoritesCategory ? isFavorite (e)
                                                           : e.category == category;
        if (matches)
        {
            if (seen == index)
                return &e;
            ++seen;
        }
    }
    return nullptr;
}

bool PresetManager::applyValueString (const juce::String& values)
{
    bool anyApplied = false;

    for (const auto& token : juce::StringArray::fromTokens (values, ",", {}))
    {
        const auto pair = juce::StringArray::fromTokens (token, "=", {});
        if (pair.size() != 2)
            continue;

        if (auto* param = parameters.getParameter (pair[0].trim()))
        {
            const auto& range = param->getNormalisableRange();
            const float v = range.snapToLegalValue (pair[1].getFloatValue());
            param->setValueNotifyingHost (range.convertTo0to1 (v));
            anyApplied = true;
        }
    }

    return anyApplied;
}

juce::String PresetManager::captureValueString() const
{
    juce::String result;
    for (const auto& id : allPatchParameterIds())
    {
        if (result.isNotEmpty())
            result += ",";
        result += id + "=" + juce::String (parameters.getRawParameterValue (id)->load(), 6);
    }
    return result;
}

bool PresetManager::loadPreset (const PresetEntry& entry)
{
    juce::String values;

    if (entry.isFactory)
    {
        PresetEntry tmp;
        if (! getFactoryPreset (entry.factoryIndex, tmp, values))
            return false;
    }
    else
    {
        if (! entry.file.existsAsFile())
            return false;
        auto xml = juce::XmlDocument::parse (entry.file);
        if (xml == nullptr || ! xml->hasTagName ("KORV8-PRESET"))
            return false;
        values = xml->getStringAttribute ("values");
    }

    if (! applyValueString (values))
        return false;

    currentPresetName = entry.name;
    currentCategory = entry.category;
    return true;
}

bool PresetManager::saveUserPreset (const juce::String& name, const juce::String& category,
                                    juce::String& errorMessage)
{
    if (name.trim().isEmpty())
    {
        errorMessage = "Preset name is empty.";
        return false;
    }

    const auto dir = getUserPresetDirectory();
    if (! dir.exists())
    {
        const auto result = dir.createDirectory();
        if (result.failed())
        {
            errorMessage = "Cannot create preset directory: " + result.getErrorMessage();
            return false;
        }
    }

    auto xml = std::make_unique<juce::XmlElement> ("KORV8-PRESET");
    xml->setAttribute ("name", name.trim());
    xml->setAttribute ("category", category);
    xml->setAttribute ("version", 1);
    xml->setAttribute ("values", captureValueString());

    const auto file = dir.getChildFile (juce::File::createLegalFileName (name.trim())
                                            + getUserPresetExtension());
    // Atomic replace via JUCE 9's writeTo (File): re-saving a preset must
    // never append a second XML document to the existing file.
    if (! xml->writeTo (file, {}))
    {
        errorMessage = "Cannot write preset file: " + file.getFullPathName();
        return false;
    }

    currentPresetName = name.trim();
    currentCategory = category;
    refresh();
    return true;
}

bool PresetManager::deleteUserPreset (const PresetEntry& entry, juce::String& errorMessage)
{
    if (entry.isFactory)
    {
        errorMessage = "Factory presets cannot be deleted.";
        return false;
    }

    if (! entry.file.existsAsFile() || ! entry.file.deleteFile())
    {
        errorMessage = "Cannot delete preset file: " + entry.file.getFullPathName();
        return false;
    }

    refresh();
    return true;
}

bool PresetManager::selectRelative (const juce::String& category, int currentIndex,
                                    int direction, int& newIndex)
{
    const int count = getNumEntriesInCategory (category);
    if (count == 0)
        return false;

    newIndex = ((currentIndex + direction) % count + count) % count;

    if (auto* entry = getEntryInCategory (category, newIndex))
        return loadPreset (*entry);

    return false;
}

//==============================================================================
// Favorites
//==============================================================================

juce::String PresetManager::favoriteKey (const PresetEntry& entry)
{
    return entry.isFactory ? "F|" + entry.category + "|" + entry.name
                           : "U|" + entry.file.getFullPathName();
}

juce::File PresetManager::getFavoritesFile() const
{
    return juce::File::getSpecialLocation (juce::File::userApplicationDataDirectory)
              .getChildFile ("KORV-8").getChildFile ("Favorites.xml");
}

bool PresetManager::isFavorite (const PresetEntry& entry) const
{
    return favorites.contains (favoriteKey (entry));
}

void PresetManager::setFavorite (const PresetEntry& entry, bool shouldBeFavorite)
{
    const auto key = favoriteKey (entry);
    if (shouldBeFavorite)
    {
        if (! favorites.contains (key))
            favorites.add (key);
    }
    else
    {
        favorites.removeString (key);
    }
    saveFavorites();
}

void PresetManager::loadFavorites()
{
    favorites.clear();
    if (auto xml = juce::XmlDocument::parse (getFavoritesFile()))
    {
        for (int i = 0; i < xml->getNumChildElements(); ++i)
        {
            const auto* item = xml->getChildElement (i);
            if (item->hasTagName ("ITEM"))
                favorites.add (item->getStringAttribute ("key"));
        }
    }
}

void PresetManager::saveFavorites() const
{
    auto xml = std::make_unique<juce::XmlElement> ("FAVORITES");
    for (const auto& key : favorites)
    {
        auto* item = xml->createNewChildElement ("ITEM");
        item->setAttribute ("key", key);
    }

    const auto file = getFavoritesFile();
    file.getParentDirectory().createDirectory();
    // JUCE 9's writeTo (File) performs an atomic replace: never append
    // a second XML document to an existing file.
    xml->writeTo (file, {});
}

} // namespace Korv
