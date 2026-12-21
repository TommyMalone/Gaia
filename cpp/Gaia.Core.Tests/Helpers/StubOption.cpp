#include "Helpers/StubOption.h"

namespace Gaia::Core::Tests::Helpers
{
    using Actions::ActionBase;
    using Considerations::ConsiderationBase;

    StubOption::StubOption(std::vector<std::unique_ptr<ConsiderationBase>> considerations,
                           std::vector<std::unique_ptr<ActionBase>> actions)
    {
        for (std::unique_ptr<ConsiderationBase>& consideration : considerations)
        {
            AddConsideration(std::move(consideration));
        }

        for (std::unique_ptr<ActionBase>& action : actions)
        {
            AddAction(std::move(action));
        }

        // Assembled rather than loaded, so Init is not called. The default tuning is ensured here rather than at
        // enable, so a spec can read the option's weight without a reasoner.
        EnsureTuningConsideration();
    }
}
