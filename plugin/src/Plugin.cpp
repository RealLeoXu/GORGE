// GORGE - Copyright (c) 2026 Leo Xu. AGPL-3.0, see LICENSE.
#include "CustomAudioProcessor.h"

#ifdef RNBO_INCLUDE_DESCRIPTION_FILE
#include <rnbo_description.h>
#endif

juce::AudioProcessor* JUCE_CALLTYPE createPluginFilter()
{
    nlohmann::json patcher_desc, presets;

#ifdef RNBO_BINARY_DATA_STORAGE_NAME
    extern RNBO::BinaryDataImpl::Storage RNBO_BINARY_DATA_STORAGE_NAME;
    RNBO::BinaryDataImpl::Storage dataStorage = RNBO_BINARY_DATA_STORAGE_NAME;
#else
    RNBO::BinaryDataImpl::Storage dataStorage;
#endif
    RNBO::BinaryDataImpl data(dataStorage);

#ifdef RNBO_INCLUDE_DESCRIPTION_FILE
    patcher_desc = RNBO::patcher_description;
    presets = RNBO::patcher_presets;
#endif

    return new GORGEAudioProcessor(patcher_desc, presets, data);
}
