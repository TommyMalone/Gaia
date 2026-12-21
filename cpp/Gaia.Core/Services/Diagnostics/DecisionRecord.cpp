#include "Services/Diagnostics/DecisionRecord.h"

namespace Gaia::Core::Services::Diagnostics
{
    using Strings::AiString;

    DecisionRecord::DecisionRecord() = default;

    DecisionRecord::DecisionRecord(AiString optionName, float rank, float weight, bool passedScreening)
    {
        _optionName = optionName;
        _rank = rank;
        _weight = weight;
        _passedScreening = passedScreening;
    }

    AiString DecisionRecord::GetOptionName() const
    {
        return _optionName;
    }

    float DecisionRecord::GetRank() const
    {
        return _rank;
    }

    float DecisionRecord::GetWeight() const
    {
        return _weight;
    }

    bool DecisionRecord::PassedScreening() const
    {
        return _passedScreening;
    }
}
