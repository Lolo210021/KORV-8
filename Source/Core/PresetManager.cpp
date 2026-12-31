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
    // parameter set on the current engines (analog + sub/noise + filter).
    // FM/wavetable/drum presets are added as those engines land.
    const FactoryPresetData factoryPresets[] =
    {
        // ---- Acid -----------------------------------------------------------
        { "Classic Acid Bass", "Acid",
          "waveform=0,cutoff=400,resonance=7,filterType=1,attack=0.001,decay=0.15,sustain=0,release=0.08,filterDrive=0.3,volume=0.9,glideTime=0.05" },
        { "Dirty Acid", "Acid",
          "waveform=1,cutoff=600,resonance=8,filterType=1,filterDrive=0.6,attack=0.001,decay=0.12,sustain=0,release=0.1,volume=0.85" },
        { "Deep Acid", "Acid",
          "waveform=0,cutoff=250,resonance=5,filterType=1,decay=0.25,sustain=0.1,release=0.15,subLevel=0.3,volume=0.9" },
        { "Screaming Resonance", "Acid",
          "waveform=0,cutoff=1200,resonance=8,filterType=1,filterDrive=0.4,attack=0.001,decay=0.3,sustain=0.2,release=0.2,volume=0.8" },

        // ---- Dub Techno ------------------------------------------------------
        { "Deep Dub Chord", "Dub Techno",
          "waveform=2,cutoff=700,resonance=0.7,attack=0.08,decay=0.5,sustain=0.6,release=1.2,volume=0.7" },
        { "Dub Stab", "Dub Techno",
          "waveform=1,cutoff=900,resonance=1.5,filterDrive=0.2,attack=0.005,decay=0.18,sustain=0,release=0.35,volume=0.8" },
        { "Warm Pad", "Dub Techno",
          "waveform=2,cutoff=1400,resonance=0.5,attack=0.8,decay=1.0,sustain=0.8,release=2.5,noiseLevel=0.05,volume=0.6" },

        // ---- Hardgroove --------------------------------------------------------
        { "Driving Bass", "Hardgroove",
          "waveform=0,cutoff=500,resonance=2,filterType=1,filterDrive=0.5,attack=0.001,decay=0.2,sustain=0.3,release=0.1,subLevel=0.4,volume=0.9" },
        { "Warehouse Stab", "Hardgroove",
          "waveform=1,cutoff=2500,resonance=3,filterDrive=0.3,attack=0.001,decay=0.12,sustain=0,release=0.15,volume=0.85" },
        { "Rolling Bass", "Hardgroove",
          "waveform=0,cutoff=350,resonance=1.5,subLevel=0.6,attack=0.001,decay=0.18,sustain=0.4,release=0.12,glideTime=0.08,volume=0.9" },

        // ---- Funky Techno ------------------------------------------------------
        { "Funky Bassline", "Funky Techno",
          "waveform=1,cutoff=800,resonance=4,filterType=1,attack=0.001,decay=0.1,sustain=0.2,release=0.08,glideTime=0.04,volume=0.9" },
        { "Disco Stab", "Funky Techno",
          "waveform=1,cutoff=3000,resonance=2,filterDrive=0.2,attack=0.002,decay=0.15,sustain=0.1,release=0.2,volume=0.8" },
        { "Syncopated Bass", "Funky Techno",
          "waveform=0,cutoff=600,resonance=3,glideTime=0.12,attack=0.001,decay=0.14,sustain=0.25,release=0.1,subLevel=0.3,volume=0.9" },

        // ---- Industrial ----------------------------------------------------------
        { "Industrial Bass", "Industrial",
          "waveform=0,cutoff=450,resonance=2.5,filterDrive=0.8,noiseLevel=0.15,attack=0.001,decay=0.2,sustain=0.35,release=0.12,subLevel=0.3,volume=0.85" },
        { "Distorted Lead", "Industrial",
          "waveform=1,cutoff=4000,resonance=3,filterDrive=0.9,attack=0.005,decay=0.3,sustain=0.5,release=0.25,volume=0.75" },
        { "Noise Texture", "Industrial",
          "waveform=3,noiseLevel=0.8,noiseColor=1,cutoff=6000,filterType=2,attack=0.3,decay=0.8,sustain=0.7,release=1.5,volume=0.5" },

        // ---- Bass ------------------------------------------------------------------
        { "Deep Sub", "Bass",
          "waveform=3,subLevel=0.9,cutoff=200,attack=0.005,decay=0.4,sustain=0.8,release=0.3,volume=0.9" },
        { "Growl Bass", "Bass",
          "waveform=0,cutoff=300,resonance=5,filterDrive=0.7,subLevel=0.4,attack=0.001,decay=0.25,sustain=0.5,release=0.15,volume=0.9" },
        { "Reese Bass", "Bass",
          "waveform=0,cutoff=900,resonance=1,filterType=1,filterDrive=0.4,attack=0.01,decay=0.6,sustain=0.7,release=0.4,subLevel=0.5,volume=0.85" },

        // ---- Leads -------------------------------------------------------------------
        { "Metallic Lead", "Leads",
          "waveform=3,cutoff=8000,resonance=6,filterType=1,filterDrive=0.3,attack=0.001,decay=0.4,sustain=0.3,release=0.3,volume=0.7" },
        { "Screaming Lead", "Leads",
          "waveform=0,cutoff=9000,resonance=4,filterDrive=0.4,attack=0.005,decay=0.35,sustain=0.6,release=0.3,volume=0.75" },
        { "Pluck Lead", "Leads",
          "waveform=1,cutoff=5000,resonance=2,attack=0.001,decay=0.09,sustain=0,release=0.12,volume=0.8" },

        // ---- Pads ----------------------------------------------------------------------
        { "Evolving Pad", "Pads",
          "waveform=0,cutoff=1200,resonance=0.8,attack=1.2,decay=1.5,sustain=0.75,release=3.0,noiseLevel=0.08,volume=0.55" },
        { "Dark Atmosphere", "Pads",
          "waveform=2,cutoff=500,resonance=0.6,attack=2.0,decay=2.0,sustain=0.8,release=4.0,noiseLevel=0.12,noiseColor=1,volume=0.5" },
    };

    constexpr int numFactoryPresets = (int) (sizeof (factoryPresets) / sizeof (factoryPresets[0]));
}

const juce::StringArray& PresetManager::getCategories()
{
    // "Drums" is added when the drum engine lands (no empty categories).
    static const juce::StringArray categories {
        "Acid", "Bass", "Dub Techno", "Funky Techno",
        "Hardgroove", "Industrial", "Leads", "Pads"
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
        if (e.category == category)
            ++n;
    return n;
}

const PresetEntry* PresetManager::getEntryInCategory (const juce::String& category, int index) const
{
    int seen = 0;
    for (const auto& e : entries)
    {
        if (e.category == category)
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
    juce::FileOutputStream stream (file);
    if (stream.openedOk())
        xml->writeTo (stream, {});

    if (stream.getStatus().failed())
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

} // namespace Korv
