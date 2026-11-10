#include "Settings.h"
#include "SharedKey.h"

namespace vocalyst
{

static juce::PropertiesFile::Options makeOptions()
{
    juce::PropertiesFile::Options o;
    o.applicationName = "Vocalyst";
    o.filenameSuffix = "xml";
    o.folderName = "Vocalyst";
    o.osxLibrarySubFolder = "Application Support";
    o.storageFormat = juce::PropertiesFile::storeAsXML;
    o.millisecondsBeforeSaving = 200;
    return o;
}

Settings::Settings()
    : props (sharedkey::vocalystDataDirectory().getChildFile ("settings.xml"), makeOptions())
{
    lastSeen = props.getFile().getLastModificationTime();
}

Settings& Settings::get()
{
    static Settings instance;
    return instance;
}

void Settings::save()
{
    props.saveIfNeeded();
    lastSeen = props.getFile().getLastModificationTime();
}

void Settings::resetToDefaults()
{
    props.clear();
    save();
    sendChangeMessage();
}

bool Settings::reloadIfChanged()
{
    const auto t = props.getFile().getLastModificationTime();
    if (t == lastSeen) return false;
    lastSeen = t;
    if (props.needsToBeSaved()) return false;   // local edits pending: keep them
    props.reload();
    sendChangeMessage();
    return true;
}

} // namespace vocalyst
