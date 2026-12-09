// KMRP for macOS: the Advanced Sound Options page (sound_options.cpp), opened from Sound Options.
// Windows' K1SoundOptions.h.
#pragma once

namespace kmrp {
namespace sound {

// The page's frame: the entry on Sound Options, the page opened and its rows kept current.
void PageFrame(void* manager);
// A panel going away: the entry's button on it, the page's parent.
void PageDestroyed(void* panel);
bool PageOpen();

}  // namespace sound
}  // namespace kmrp
