#pragma once

#include <JuceHeader.h>

namespace Korv
{

struct PresetEntry
{
    juce::String name;
    juce::String category;
    bool isFactory = false;
    int factoryIndex = -1;   // index into the factory table, -1 for user presets
    juce::File file;         // user presets only
};

/**
    Preset management: factory library (compiled in) + user presets
    (XML files in the user application data directory).

    Preset values are stored denormalised ("cutoff=800,resonance=6,..."),
    which keeps factory data readable and user files human-editable.
    Loading converts through each parameter's NormalisableRange, so choice
    parameters (stored as their option index) and float parameters share
    one code path. masterGain is intentionally not part of a patch.

    All methods are message-thread only (file I/O, parameter updates).
*/
class PresetManager
{
public:
    explicit PresetManager (juce::AudioProcessorValueTreeState& parametersToUse);

    static const juce::StringArray& getCategories();

    /** Rescans the factory table and the user preset directory. */
    void refresh();

    const juce::Array<PresetEntry>& getEntries() const noexcept { return entries; }
    int getNumEntriesInCategory (const juce::String& category) const;
    const PresetEntry* getEntryInCategory (const juce::String& category, int index) const;

    bool loadPreset (const PresetEntry& entry);

    bool saveUserPreset (const juce::String& name, const juce::String& category,
                         juce::String& errorMessage);
    bool deleteUserPreset (const PresetEntry& entry, juce::String& errorMessage);

    /** Moves within a category (wraps around), loads the preset and updates
        the current name/category. Returns false when the category is empty. */
    bool selectRelative (const juce::String& category, int currentIndex,
                         int direction, int& newIndex);

    // ---- Favorites -------------------------------------------------------------
    /** Stable key identifying an entry across sessions. */
    static juce::String favoriteKey (const PresetEntry& entry);
    bool isFavorite (const PresetEntry& entry) const;
    void setFavorite (const PresetEntry& entry, bool shouldBeFavorite);

    /** Virtual category listing all favorited presets. */
    static const juce::String favoritesCategory;

    juce::String getCurrentPresetName() const { return currentPresetName; }
    void setCurrentPresetName (const juce::String& name) { currentPresetName = name; }
    juce::String getCurrentCategory() const { return currentCategory; }
    void setCurrentCategory (const juce::String& c) { currentCategory = c; }

    juce::File getUserPresetDirectory() const;
    static juce::String getUserPresetExtension() { return ".korvpreset"; }

    // Factory table access (also used by the automated tests).
    static int getNumFactoryPresets();
    static bool getFactoryPreset (int index, PresetEntry& entryOut, juce::String& valuesOut);

private:
    bool applyValueString (const juce::String& values);
    juce::String captureValueString() const;

    juce::File getFavoritesFile() const;
    void loadFavorites();
    void saveFavorites() const;

    juce::AudioProcessorValueTreeState& parameters;
    juce::Array<PresetEntry> entries;
    juce::StringArray favorites; // favoriteKey() entries
    juce::String currentPresetName { "Init Patch" };
    juce::String currentCategory   { "Bass" };

    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR (PresetManager)
};

} // namespace Korv
