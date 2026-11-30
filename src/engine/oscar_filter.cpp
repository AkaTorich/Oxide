#include "oscar_filter.h"

namespace oxide
{
    BandNode::BandNode()
    {
        // The node's currents: from the band-pass through 33K in; out through 270K, 22K + 330R (both ends near ground)
        // and the two diodes, which carry 2 Is sinh (v / n kT/q) between them
        const double knee = parts::kDiodeEmission * parts::kThermalVolts;
        auto diodes = [knee] (double v) { return 2.0 * parts::kDiodeSaturation * std::sinh (v / knee); };
        for (int k = 0; k <= kPoints; ++k)
        {
            const double b = -kSpan + (double) k / kScale;
            const double fed = b / parts::kNodeSeries;
            // what leaves the node rises with its voltage: halving finds where it meets what comes in
            double low = -1.5, high = 1.5;
            for (int i = 0; i < 100; ++i)
            {
                const double middle = 0.5 * (low + high);
                if (kConductance * middle + diodes (middle) < fed)
                    low = middle;
                else
                    high = middle;
            }
            const double v = 0.5 * (low + high);
            volts_[(size_t) k] = v;
            amps_[(size_t) k] = diodes (v);
        }
    }

    const BandNode& BandNode::get()
    {
        static const BandNode node;
        return node;
    }
}
