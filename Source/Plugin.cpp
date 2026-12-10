#include "VocalChopperProcessor.h"

juce::AudioProcessor* JUCE_CALLTYPE createPluginFilter() { return new VocalChopperProcessor(); }
