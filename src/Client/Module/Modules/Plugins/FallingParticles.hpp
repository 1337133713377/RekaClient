#pragma once

#include "Decoration.hpp"

/// Snow, petals or leaves in front of the game.
class FallingParticles : public Decoration {
    float time = 0; ///< In seconds, with the speed

public:
    FallingParticles() : Decoration("Falling Particles", "Snow, petals, leaves, hearts or confetti in front of your\nscreen.", IDR_CLOUDY_PNG, {"snow", "petals", "rain", "confetti", "christmas"}) {}

protected:
    void draw(ImVec2 screen, float passed) override;
    void customConfig() override;
    void customSettings() override;
};
