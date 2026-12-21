#include "Reasoners/ReasonerBase.h"

#include <algorithm>

#include "Factories/AiCreationData.h"
#include "Factories/ConceptualAbstraction.h"
#include "Factories/FactorySet.h"
#include "Porting/GaiaAssert.h"
#include "Porting/Invariant.h"
#include "Services/Diagnostics/ReasonerMonitor.h"
#include "Services/Log/LogSeverity.h"
#include "Services/Log/LogSinkExtensions.h"
#include "Specifications/SpecificationNode.h"

namespace Gaia::Core::Reasoners
{
    using Factories::AiCreationData;
    using Factories::ConceptualAbstraction;
    using Factories::SlotDescription;
    using Options::OptionBase;
    using Services::Diagnostics::ReasonerMonitor;
    using Services::Log::ILogSink;
    using Services::Log::LogSeverity;
    using Specifications::SpecificationNode;
    using Strings::AiString;

    struct ReasonerBase::StaticFields
    {
        SlotDescription OptionSlot =
            SlotDescription("Option", "Option", ConceptualAbstraction::Options, 0, SlotDescription::Unbounded);
    };

    const ReasonerBase::StaticFields& ReasonerBase::GetStaticFields()
    {
        static const StaticFields staticFields;
        return staticFields;
    }

    constinit Services::Log::TraceLogSink ReasonerBase::DefaultLogSink;

    ReasonerBase::ReasonerBase() = default;

    ReasonerBase::~ReasonerBase() = default;

    const SlotDescription& ReasonerBase::OptionSlot()
    {
        return GetStaticFields().OptionSlot;
    }

    const std::vector<std::unique_ptr<OptionBase>>& ReasonerBase::GetOptions() const
    {
        return _mutableOptions;
    }

    std::vector<std::unique_ptr<OptionBase>>& ReasonerBase::GetMutableOptions()
    {
        return _mutableOptions;
    }

    const std::vector<std::unique_ptr<OptionBase>>& ReasonerBase::GetMutableOptions() const
    {
        return _mutableOptions;
    }

    ReasonerMonitor* ReasonerBase::GetMonitor() const
    {
        return _monitor;
    }

    void ReasonerBase::SetMonitor(ReasonerMonitor* value)
    {
        _monitor = value;
    }

    ILogSink& ReasonerBase::GetLogSink() const
    {
        return *_logSink;
    }

    void ReasonerBase::SetLogSink(ILogSink& value)
    {
        _logSink = &value;
    }

    AiString ReasonerBase::GetLogChannel() const
    {
        return _logChannel;
    }

    void ReasonerBase::SetLogChannel(AiString value)
    {
        _logChannel = value;
    }

    bool ReasonerBase::IsEnabled() const
    {
        return _isEnabled;
    }

    void ReasonerBase::SetIsEnabled(bool value)
    {
        _isEnabled = value;
    }

    float ReasonerBase::GetLastDecisionRoll() const
    {
        return _lastDecisionRoll;
    }

    void ReasonerBase::SetLastDecisionRoll(float value)
    {
        _lastDecisionRoll = value;
    }

    OptionBase* ReasonerBase::GetSelectedOption() const
    {
        return _selectedOption;
    }

    void ReasonerBase::SetSelectedOption(OptionBase* value)
    {
        _selectedOption = value;
    }

    bool ReasonerBase::IsDone() const
    {
        return false;
    }

    bool ReasonerBase::IsSelectionDone() const
    {
        return GetSelectedOption() != nullptr && GetSelectedOption()->IsDone();
    }

    bool ReasonerBase::Init(AiCreationData& creationData)
    {
        if (!LoadOptions(creationData))
        {
            return false;
        }

        return OnInit(creationData);
    }

    bool ReasonerBase::OnInit([[maybe_unused]] AiCreationData& creationData)
    {
        return true;
    }

    bool ReasonerBase::LoadOptions(AiCreationData& creationData)
    {
        SpecificationNode& node = creationData.GetNode();

        SetLogSink(creationData.GetLogSink());
        SetLogChannel(creationData.GetLogChannel());

        // Every child is an Option, since the factory refused anything else against the description.
        for (const std::shared_ptr<SpecificationNode>& child : node.GetChildren())
        {
            // Port: the child's creation data is a named local, since TryCreate takes it by reference, and so is the
            // option the C# declares inside the call as out OptionBase? option.
            AiCreationData childData = creationData.ForChild(*child);
            std::unique_ptr<OptionBase> option;

            if (!creationData.GetFactories().GetOptions().TryCreate(childData, option))
            {
                return false;
            }

            WarnWhenAnEarlierOptionSharesTheName(*option, *child);
            AddOption(std::move(option));
        }

        return true;
    }

    void ReasonerBase::WarnWhenAnEarlierOptionSharesTheName(const OptionBase& option, const SpecificationNode& node)
    {
        if (!GetLogSink().IsEnabled(LogSeverity::Warning))
        {
            return;
        }

        for (int index = 0; index < static_cast<int>(GetMutableOptions().size()); index++)
        {
            if (GetMutableOptions()[static_cast<std::size_t>(index)]->GetName() == option.GetName())
            {
                Services::Log::LogWarning(GetLogSink(), GetLogChannel(),
                                          "Line " + Porting::FormatInvariant(node.GetLineNumber()) + ", the " +
                                              node.GetNameSpelling() + " element shares the name " +
                                              option.GetName().GetText() +
                                              " with an earlier option, their log lines and records cannot be told "
                                              "apart");
                return;
            }
        }
    }

    void ReasonerBase::AddOption(std::unique_ptr<OptionBase> option)
    {
        // Port only: C# fails on a null option with a NullReferenceException. The C++ asserts, and refuses the
        // null once the assert is compiled out, rather than dereference it.
        if (option == nullptr)
        {
            GAIA_ASSERT(option != nullptr, "A null option cannot be added.");
            return;
        }

        GetMutableOptions().push_back(std::move(option));
    }

    void ReasonerBase::Clear()
    {
        // Port only: keeps the selected option alive past the clear, as the garbage collector does in C#.
        for (std::unique_ptr<OptionBase>& option : GetMutableOptions())
        {
            if (option.get() == GetSelectedOption())
            {
                _clearedSelectedOption = std::move(option);
            }
        }

        GetMutableOptions().clear();
    }

    void ReasonerBase::Enable()
    {
        SetIsEnabled(true);

        // An option assembled in code never runs Init, which is where a loaded option gets its default tuning
        // consideration, so it is supplied here instead.
        for (const std::unique_ptr<OptionBase>& option : GetMutableOptions())
        {
            option->EnsureTuningConsideration();
        }

        OnEnable();
    }

    void ReasonerBase::OnEnable()
    {
    }

    void ReasonerBase::Disable()
    {
        SetIsEnabled(false);
        SelectOption(nullptr);
        OnDisable();
    }

    void ReasonerBase::OnDisable()
    {
    }

    void ReasonerBase::SelectOption(OptionBase* option)
    {
        if (option == GetSelectedOption())
        {
            return;
        }

        GAIA_ASSERT(option == nullptr ||
                        std::any_of(GetMutableOptions().begin(), GetMutableOptions().end(),
                                    [option](const std::unique_ptr<OptionBase>& held) { return held.get() == option; }),
                    "The option is not one of this reasoner's options.");

        if (GetSelectedOption() != nullptr && GetLogSink().IsEnabled(LogSeverity::Message))
        {
            Services::Log::LogMessage(GetLogSink(), GetLogChannel(),
                                      "deselected " + GetSelectedOption()->GetName().GetText());
        }

        if (GetSelectedOption() != nullptr)
        {
            GetSelectedOption()->Deselect();
        }

        SetSelectedOption(option);

        // Port only: frees an option Clear kept alive, now that nothing names it.
        _clearedSelectedOption.reset();

        if (option != nullptr && GetLogSink().IsEnabled(LogSeverity::Message))
        {
            Services::Log::LogMessage(GetLogSink(), GetLogChannel(), "selected " + option->GetName().GetText());
        }

        if (GetSelectedOption() != nullptr)
        {
            GetSelectedOption()->Select();
        }
    }

    void ReasonerBase::Update()
    {
        if (IsEnabled())
        {
            SetLastDecisionRoll(0.0f);

            Sense();
            EvaluateOptions();
            Think();

            if (GetMonitor() != nullptr)
            {
                GetMonitor()->OnCycle(*this);
            }

            Act();
        }
    }

    void ReasonerBase::Sense()
    {
    }

    void ReasonerBase::Think()
    {
    }

    void ReasonerBase::Act()
    {
        if (GetSelectedOption() != nullptr)
        {
            GetSelectedOption()->Update();
        }
    }

    void ReasonerBase::EvaluateOptions()
    {
        for (const std::unique_ptr<OptionBase>& option : GetMutableOptions())
        {
            option->Calculate();
        }
    }
}
