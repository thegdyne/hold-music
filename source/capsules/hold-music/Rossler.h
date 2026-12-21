#pragma once

#include "../../library/rumination-lab/sound/Glide.h"
#include <algorithm>
#include <cmath>

// Drift: a Rossler attractor, a = 0.2, b = 0.2, c = 5.7. One smooth loop with no side switching, so it moves the buffer's
// loop fluidly. x and y, folded to -1 to 1, move Position and Size. To go into the library beside Lorenz.h once Hold
// Music has proved it.
namespace capsule
{
class Rossler
{
public:
    void start() noexcept
    {
        x = 1.0;
        y = z = 0.0;
        shownX = shownY = 0.0;
    }

    // Runs for `seconds` at `turns` a second, roughly: one turn of the loop is about 5.9 of its own time.
    void advance (double seconds, double turns) noexcept
    {
        const auto pace = turns * 5.9 * seconds;
        const auto steps = std::max (1, static_cast<int> (std::ceil (pace / 0.02)));
        for (int i = 0; i < steps; ++i)
            step (pace / steps);
        shownX = std::sin (std::clamp (x / 11.0, -1.5, 1.5));
        shownY = std::sin (std::clamp (y / 11.0, -1.5, 1.5));
    }

    double outX() const noexcept { return shownX; }
    double outY() const noexcept { return shownY; }

private:
    // A midpoint step.
    void step (double h) noexcept
    {
        constexpr auto a = 0.2, b = 0.2, c = 5.7;
        const auto mx = x + 0.5 * h * (-y - z), my = y + 0.5 * h * (x + a * y), mz = z + 0.5 * h * (b + z * (x - c));
        x += h * (-my - mz);
        y += h * (mx + a * my);
        z += h * (b + mz * (mx - c));
        if (! (rumination::isSane (x) && rumination::isSane (y) && rumination::isSane (z) && std::abs (x) < 40.0 && std::abs (z) < 60.0))
            start();
    }

    double x = 1.0, y = 0.0, z = 0.0, shownX = 0.0, shownY = 0.0;
};
}
