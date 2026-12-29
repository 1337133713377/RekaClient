#pragma once

#include <string>

namespace Audio {
    /// Plays a sound file. Returns at once: the file is loaded in the background.
    void play(std::string file);

    /// Stops every sound and closes the sound device. Call it when no background task runs any more.
    void cleanup();
}
